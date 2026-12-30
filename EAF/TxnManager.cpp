///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include <EAF\TxnManager.h>
#include <EAF\EditScope.h>
#include <System\Logger.h>
#include <algorithm>
#include <optional>

using namespace WBFL::EAF;

namespace
{
   /// A transaction, and what it changed in the edit targets' data, which it doesn't have to undo itself
   class RecordedTransaction : public Transaction
   {
   public:
      RecordedTransaction(std::unique_ptr<Transaction>&& txn, std::unique_ptr<Transaction>&& edit) : m_Txn(std::move(txn)), m_Edit(std::move(edit)) {}

      // the edit is last both ways: the targets then have exactly the data they had
      void Execute() override { m_Txn->Execute(); m_Edit->Execute(); }
      void Undo() override { m_Txn->Undo(); m_Edit->Undo(); }

      // the copy is for Repeat, which changes the data it finds
      std::unique_ptr<Transaction> CreateClone() const override { return m_Txn->CreateClone(); }
      std::_tstring Name() const override { return m_Txn->Name(); }
      bool IsUndoable() const override { return m_Txn->IsUndoable(); }
      bool IsRepeatable() const override { return m_Txn->IsRepeatable(); }
      void Log(std::_tostream& os) const override { m_Txn->Log(os); }

      std::unique_ptr<Transaction> Release() noexcept { return std::move(m_Txn); }

   private:
      std::unique_ptr<Transaction> m_Txn;
      std::unique_ptr<Transaction> m_Edit;
   };
}

TxnManager::TxnManager() = default; // here, where EditTargetGroup is a complete type

TxnManager::~TxnManager()
{
   SetEditTarget(nullptr);
}

void TxnManager::SetEditTarget(EditTarget* pTarget) noexcept
{
   if (m_pEditTarget == pTarget)
   {
      return;
   }

   if (m_pEditTarget)
   {
      m_pEditTarget->m_pTxnManager = nullptr;
      ReleaseEditTarget(); // the histories are about the other target
      m_pGroup.reset(); // its targets are on their own again
   }

   if (pTarget && pTarget->m_pGroup)
   {
      pTarget->m_pGroup->Remove(*pTarget);
   }

   m_pEditTarget = pTarget;

   if (m_pEditTarget)
   {
      if (auto* pOther = m_pEditTarget->m_pTxnManager)
      {
         pOther->ReleaseEditTarget();
      }
      m_pEditTarget->m_pTxnManager = this;
   }
}

void TxnManager::JoinEdits(EditTarget& target)
{
   PRECONDITION((!m_pEditTarget || !m_pEditTarget->IsEditing())); // finish the open edit first
   PRECONDITION(!target.IsEditing());
   PRECONDITION(target.m_pGroup == nullptr); // joined already
   PRECONDITION(target.m_pTxnManager == nullptr); // joined already, or it has another manager

   if (!m_pGroup)
   {
      auto group = std::make_unique<EditTargetGroup>();
      if (auto* pFirst = m_pEditTarget)
      {
         pFirst->m_pTxnManager = nullptr;
         try
         {
            group->Add(*pFirst); // the histories stay: they are about its data
         }
         catch (...) // conformance: the manager keeps the target it had; the exception goes on unchanged
         {
            pFirst->m_pTxnManager = this;
            throw;
         }
      }
      m_pGroup = std::move(group);
      m_pEditTarget = m_pGroup.get();
      m_pGroup->m_pTxnManager = this;
   }

   m_pGroup->Add(target);
}

void TxnManager::LeaveEdits(EditTarget& target) noexcept
{
   if (m_pEditTarget == &target)
   {
      SetEditTarget(nullptr);
   }
   else if (m_pGroup)
   {
      m_pGroup->Remove(target);
   }
}

WBFL::System::ValidationReport TxnManager::GetValidationReport() const
{
   return m_pEditTarget ? m_pEditTarget->GetValidationReport() : WBFL::System::ValidationReport();
}

void TxnManager::ReleaseEditTarget() noexcept
{
   m_pEditTarget = nullptr;
   ClearHistories();
}

void TxnManager::ClearHistories() noexcept
{
   m_TxnHistory.clear();
   m_UndoHistory.clear();
   m_Mode = Mode::Repeat;
}

TxnManager::TxnContainer TxnManager::CreateEditNode(std::unique_ptr<Transaction>&& txn)
{
   PRECONDITION_NOT_NULL(txn); // every edit that is kept is a transaction
   TxnContainer node;
   node.push_back(std::move(txn));
   return node;
}

void TxnManager::Record(TxnContainer& node) noexcept
{
   m_TxnHistory.splice(m_TxnHistory.end(), node);
   m_UndoHistory.clear();
   m_Mode = Mode::Repeat;
}

// Runs one step (execute, undo or redo) in an edit scope on the edit target, if there is one.
// A step that throws is logged, and its exception goes on unchanged; the caller changes the histories only after this returns.
template <class F>
void TxnManager::RunStep(LPCTSTR failedVerb, const std::_tstring& txnName, const std::_tstring& editName, bool bRestore, F&& step)
{
   try
   {
      std::unique_ptr<EditScope> scope; // on the heap because only this class may use the constructor
      if (m_pEditTarget)
      {
         scope.reset(new EditScope(*m_pEditTarget, editName, bRestore ? EditScope::Kind::Restore : EditScope::Kind::Transaction));
      }

      step();

      if (scope)
      {
         scope->Commit();
      }
   }
   catch (...) // conformance: logs which transaction failed; the exception goes on unchanged
   {
      try
      {
         WBFL_LOG(GetLogCategory(), Warning, _T("{} failed: {} (the transaction history is unchanged)"), failedVerb, txnName);
      }
      catch (...) // conformance: a failure to log must not replace the step's exception
      {
      }
      throw;
   }
}

void TxnManager::LogStep(LPCTSTR verb, const std::_tstring& txnName) const noexcept
{
   try
   {
      WBFL_LOG(GetLogCategory(), Info, _T("Transaction {}: {}"), verb, txnName);
   }
   catch (...) // conformance: the step is done and in the history; a failure to log must not report it failed
   {
   }
}

void TxnManager::Execute(const Transaction& txn)
{
   Execute(txn.CreateClone());
}

void TxnManager::Execute(std::unique_ptr<Transaction>&& txn)
{
   PRECONDITION_NOT_NULL(txn);

   // in an open edit, the transaction is part of that edit
   const bool bPartOfEdit = m_pEditTarget && m_pEditTarget->IsEditing();

   // the history's node is made before the transaction runs, so keeping it can't fail afterwards
   TxnContainer node;
   node.emplace_back();

   const auto name = txn->Name();
   std::unique_ptr<RecordedTransaction> recorded;
   bool bNothingChanged = false;
   try
   {
      RunStep(_T("Transaction"), name, name, false, [&]
      {
         txn->Execute();
         if (!bPartOfEdit && m_pEditTarget && m_pEditTarget->HasEditChanges())
         {
            m_pEditTarget->CompleteEdit(); // before the transaction is made, so it has all that changed
         }

         if (!bPartOfEdit && m_pEditTarget)
         {
            if (!m_pEditTarget->HasEditChanges()) // CompleteEdit can also have taken the change back
            {
               bNothingChanged = txn->ChangesOnlyInput();
            }
            else if (auto edit = m_pEditTarget->CreateEditTransaction(name))
            {
               recorded = std::make_unique<RecordedTransaction>(std::move(txn), std::move(edit));
            }
         }
      });
   }
   catch (...) // conformance: the caller keeps its transaction; the exception goes on unchanged
   {
      if (recorded)
      {
         txn = recorded->Release();
      }
      throw;
   }

   if (bNothingChanged)
   {
      // OK without a change. There is nothing to undo, and what was undone before can still be redone
      LogStep(_T("changed nothing"), name);
      return;
   }

   if (!bPartOfEdit) // otherwise the open edit goes in the history when it commits
   {
      if (recorded)
      {
         node.back() = std::move(recorded);
      }
      else
      {
         node.back() = std::move(txn);
      }
      Record(node);
   }
   LogStep(_T("executed"), name);
}

void TxnManager::Undo()
{
   PRECONDITION((!m_pEditTarget || !m_pEditTarget->IsEditing())); // finish the open edit first
   PRECONDITION(CanUndo()); // call CanUndo first
   TxnContainer::iterator iter = FindUndoableTxn();

   auto& txn = *iter;
   const auto name = txn->Name();
   RunStep(_T("Undo"), name, _T("Undo ") + name, true, [&txn] { txn->Undo(); });

   // the transaction moves to the undo history only once it's undone
   m_UndoHistory.splice(m_UndoHistory.end(), m_TxnHistory, iter);
   m_Mode = Mode::Redo;

   LogStep(_T("undone"), name);
}

void TxnManager::Redo()
{
   PRECONDITION((!m_pEditTarget || !m_pEditTarget->IsEditing())); // finish the open edit first
   PRECONDITION(m_Mode == Mode::Redo);
   PRECONDITION(!m_UndoHistory.empty()); // call CanRedo first

   auto iter = std::prev(m_UndoHistory.end());
   auto& txn = *iter;
   const auto name = txn->Name();
   RunStep(_T("Redo"), name, _T("Redo ") + name, true, [&txn] { txn->Execute(); });

   // the transaction moves back to the transaction history only once it's executed
   m_TxnHistory.splice(m_TxnHistory.end(), m_UndoHistory, iter);

   LogStep(_T("redone"), name);
}

void TxnManager::Repeat()
{
   PRECONDITION(m_Mode == Mode::Repeat);
   PRECONDITION(CanRepeat()); // call CanRepeat first

   Execute(*m_TxnHistory.back());  // call the reference version!!! We want a Clone.
}

bool TxnManager::CanUndo() const
{
   return FindUndoableTxn() != m_TxnHistory.end();
}

bool TxnManager::CanRedo() const
{
   return m_Mode == Mode::Redo && !m_UndoHistory.empty();
}

bool TxnManager::CanRepeat() const
{
   return m_Mode == Mode::Repeat && !m_TxnHistory.empty() && m_TxnHistory.back()->IsRepeatable();
}

std::_tstring TxnManager::UndoName() const
{
   auto iter = FindUndoableTxn();
   return iter == m_TxnHistory.end() ? std::_tstring() : (*iter)->Name();
}

std::_tstring TxnManager::RedoName() const
{
   return m_UndoHistory.empty() ? std::_tstring() : m_UndoHistory.back()->Name();
}

std::_tstring TxnManager::RepeatName() const
{
   return m_TxnHistory.empty() ? std::_tstring() : m_TxnHistory.back()->Name();
}

IndexType TxnManager::GetTxnCount() const
{
   return m_TxnHistory.size();
}

IndexType TxnManager::GetUndoCount() const
{
   return m_UndoHistory.size();
}

void TxnManager::WriteTransactionLog(std::_tostream& os) const
{
   WriteLogIntroduction(os);
   std::for_each(std::begin(m_TxnHistory), std::end(m_TxnHistory), [&os](auto& txn) {txn->Log(os); os << std::endl; });
   WriteLogConclusion(os);
}

void TxnManager::ClearTxnHistory()
{
   m_TxnHistory.clear();
}

void TxnManager::ClearUndoHistory()
{
   m_UndoHistory.clear();
}

void TxnManager::Clear()
{
   ClearTxnHistory();
   ClearUndoHistory();
   m_Mode = Mode::Repeat;
}

std::_tstring TxnManager::GetLogCategory() const
{
   return m_pEditTarget ? m_pEditTarget->GetEditLogCategory() : std::_tstring(_T("EAF.Edits"));
}

void TxnManager::WriteLogIntroduction(std::_tostream& /*os*/) const
{
   // Do nothing
}

void TxnManager::WriteLogConclusion(std::_tostream& /*os*/) const
{
   // Do nothing
}

TxnManager::TxnContainer::iterator TxnManager::FindUndoableTxn()
{
   return !m_TxnHistory.empty() && m_TxnHistory.back()->IsUndoable() ? std::prev(m_TxnHistory.end()) : m_TxnHistory.end();
}

TxnManager::TxnContainer::const_iterator TxnManager::FindUndoableTxn() const
{
   return !m_TxnHistory.empty() && m_TxnHistory.back()->IsUndoable() ? std::prev(m_TxnHistory.end()) : m_TxnHistory.end();
}
