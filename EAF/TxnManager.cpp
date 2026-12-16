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

// Runs one step (execute, undo or redo) in an edit scope on the edit target, if there is one.
// A step that throws is logged, and its exception goes on unchanged; the caller changes the histories only after this returns.
template <class F>
void TxnManager::RunStep(LPCTSTR failedVerb, const std::_tstring& txnName, const std::_tstring& editName, F&& step)
{
   try
   {
      std::optional<EditScope> scope;
      if (m_pEditTarget)
      {
         scope.emplace(*m_pEditTarget, editName);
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

   // the history's node is made before the transaction runs, so keeping it can't fail afterwards
   TxnContainer node;
   node.emplace_back();

   const auto name = txn->Name();
   RunStep(_T("Transaction"), name, name, [&txn] { txn->Execute(); });

   node.back() = std::move(txn);
   m_TxnHistory.splice(m_TxnHistory.end(), node);
   m_Mode = Mode::Repeat;

   LogStep(_T("executed"), name);
}

void TxnManager::Undo()
{
   PRECONDITION(CanUndo()); // call CanUndo first
   TxnContainer::iterator iter = FindFirstUndoableTxn();

   auto& txn = *iter;
   const auto name = txn->Name();
   RunStep(_T("Undo"), name, _T("Undo ") + name, [&txn] { txn->Undo(); });

   // the transaction moves to the undo history only once it's undone
   m_UndoHistory.splice(m_UndoHistory.end(), m_TxnHistory, iter);
   m_Mode = Mode::Redo;

   LogStep(_T("undone"), name);
}

void TxnManager::Redo()
{
   PRECONDITION(m_Mode == Mode::Redo);
   PRECONDITION(!m_UndoHistory.empty()); // call CanRedo first

   auto iter = std::prev(m_UndoHistory.end());
   auto& txn = *iter;
   const auto name = txn->Name();
   RunStep(_T("Redo"), name, _T("Redo ") + name, [&txn] { txn->Execute(); });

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
   return FindFirstUndoableTxn() != m_TxnHistory.end();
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
   auto iter = FindFirstUndoableTxn();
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

TxnManager::TxnContainer::iterator TxnManager::FindFirstUndoableTxn()
{
   // want the first undoable transcation from the end of the list so we need to search backward using reverse iterators
   auto result = std::find_if(std::rbegin(m_TxnHistory), std::rend(m_TxnHistory), [](auto& txn) {return txn->IsUndoable(); });

   // we need to return a forward iterator, if nothing was found, return the end iterator, otherwise
   // get the base of the reverse iterator using result.base(). this is a forward iterator point to one
   // location ahead of the found element (this is just how reverse iterators work). use the prefix form of the decrement
   // operator to move the result iterator back one spot then get the base iterator
   return result == std::rend(m_TxnHistory) ? std::end(m_TxnHistory) : --result.base();
}

TxnManager::TxnContainer::const_iterator TxnManager::FindFirstUndoableTxn() const
{
   auto result = std::find_if(std::rbegin(m_TxnHistory), std::rend(m_TxnHistory), [](const auto& txn) {return txn->IsUndoable(); });
   return result == std::rend(m_TxnHistory) ? std::end(m_TxnHistory) : --result.base();
}
