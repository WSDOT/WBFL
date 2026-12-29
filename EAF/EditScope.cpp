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

#include "stdafx.h"
#include <EAF\EditScope.h>
#include <EAF\TxnManager.h>
#include <EAF\MacroTxn.h>
#include <EAF\EAFExceptions.h>
#include <System\Checks.h>
#include <algorithm>
#include <exception>

using namespace WBFL::EAF;

namespace
{
   // The exceptions made while the edit that was rolled back last was open: numbers above First, up to Last (XBase::GetSequence).
   // None if it wasn't put back completely. An edit is made on one thread.
   struct PutBackEdit
   {
      Uint64 First{ 0 };
      Uint64 Last{ 0 };
   };
   thread_local PutBackEdit g_PutBackEdit;

   // Counts the rollbacks that couldn't be completed, so an outer scope on another target knows of one inside it
   thread_local IndexType g_IncompleteRollbacks = 0;
}

std::_tstring EditTarget::GetEditLogCategory() const
{
   return _T("EAF.Edits");
}

WBFL::System::ValidationReport EditTarget::GetValidationReport() const
{
   return {};
}

WBFL::System::ValidationReport EditTarget::GetProblemsToList() const
{
   return GetValidationReport();
}

IndexType EditTarget::GetEditDepth() const noexcept
{
   return const_cast<EditTarget*>(this)->GetRoot().m_Depth;
}

EditTarget& EditTarget::GetRoot() noexcept
{
   return m_pGroup ? m_pGroup->GetRoot() : *this;
}

EditTarget::~EditTarget()
{
   if (m_pGroup)
   {
      m_pGroup->Remove(*this);
   }

   if (m_pTxnManager)
   {
      m_pTxnManager->ReleaseEditTarget();
   }
}

EditTargetGroup::~EditTargetGroup()
{
   while (!m_Targets.empty())
   {
      Remove(*m_Targets.back());
   }
}

void EditTargetGroup::Add(EditTarget& target)
{
   PRECONDITION(&target != this);
   PRECONDITION(!IsEditing()); // finish the open edit first
   PRECONDITION(!target.IsEditing());
   PRECONDITION(target.m_pGroup == nullptr);
   PRECONDITION(target.m_pTxnManager == nullptr); // the group has the transaction manager

   m_Targets.push_back(&target);
   target.m_pGroup = this;
}

void EditTargetGroup::Remove(EditTarget& target) noexcept
{
   if (target.m_pGroup != this)
   {
      return;
   }

   std::erase(m_Targets, &target);
   target.m_pGroup = nullptr;
   if (auto* pTxnManager = GetRoot().m_pTxnManager)
   {
      pTxnManager->ClearHistories();
   }
}

std::_tstring EditTargetGroup::GetEditLogCategory() const
{
   return m_Targets.empty() ? EditTarget::GetEditLogCategory() : m_Targets.front()->GetEditLogCategory();
}

WBFL::System::ValidationReport EditTargetGroup::GetValidationReport() const
{
   WBFL::System::ValidationReport report;
   for (const auto* pTarget : m_Targets)
   {
      report.Append(pTarget->GetValidationReport());
   }
   return report;
}

WBFL::System::ValidationReport EditTargetGroup::GetProblemsToList() const
{
   WBFL::System::ValidationReport report;
   for (const auto* pTarget : m_Targets)
   {
      report.Append(pTarget->GetProblemsToList());
   }
   return report;
}

void EditTargetGroup::BeginEdit()
{
   // An event handler that edits while the edit before it is being committed: some of the targets still have to be told of that one
   PRECONDITIONX(!m_bCommitting, _T("An edit can't be started by the events of another edit"));

   size_t nBegun = 0;
   try
   {
      for (; nBegun < m_Targets.size(); nBegun++)
      {
         m_Targets[nBegun]->BeginEdit();
      }
   }
   catch (...) // conformance: the targets already begun are ended; the exception goes on unchanged
   {
      while (0 < nBegun)
      {
         m_Targets[--nBegun]->RollbackEdit();
      }
      throw;
   }
}

void EditTargetGroup::CompleteEdit()
{
   for (auto* pTarget : m_Targets)
   {
      if (pTarget->HasEditChanges())
      {
         pTarget->CompleteEdit();
      }
   }
}

void EditTargetGroup::CheckEdit()
{
   for (auto* pTarget : m_Targets)
   {
      if (pTarget->HasEditChanges()) // a target can't refuse a change to another one's data
      {
         pTarget->CheckEdit();
      }
   }
}

bool EditTargetGroup::HasEditChanges() const
{
   return std::any_of(m_Targets.begin(), m_Targets.end(), [](const auto* pTarget) { return pTarget->HasEditChanges(); });
}

std::unique_ptr<Transaction> EditTargetGroup::CreateEditTransaction(const std::_tstring& name)
{
   auto macro = std::make_unique<MacroTxn>();
   macro->Name(name);
   for (auto* pTarget : m_Targets)
   {
      if (pTarget->HasEditChanges())
      {
         auto txn = pTarget->CreateEditTransaction(name);
         PRECONDITION_NOT_NULL(txn);
         macro->AddTransaction(std::move(txn));
      }
   }
   return macro;
}

void EditTargetGroup::CommitEdit()
{
   // every target is told, also if one fails: the data of all of them is committed
   m_bCommitting = true;
   std::exception_ptr first;
   for (auto* pTarget : m_Targets)
   {
      try
      {
         pTarget->CommitEdit();
      }
      catch (...) // conformance: rethrown when the other targets have been told
      {
         if (!first)
         {
            first = std::current_exception();
         }
      }
   }
   m_bCommitting = false;
   if (first)
   {
      std::rethrow_exception(first);
   }
}

bool EditTargetGroup::IsRollbackComplete() const noexcept
{
   return std::all_of(m_Targets.begin(), m_Targets.end(), [](const auto* pTarget) { return pTarget->IsRollbackComplete(); });
}

void EditTargetGroup::RollbackEdit() noexcept
{
   std::for_each(m_Targets.rbegin(), m_Targets.rend(), [](auto* pTarget) { pTarget->RollbackEdit(); });
}

EditScope::EditScope(EditTarget& target, std::_tstring name) :
   EditScope(target, std::move(name), Kind::Edit)
{
}

EditScope::EditScope(EditTarget& target, std::_tstring name, Kind kind) :
   m_Target(target.GetRoot()), m_Kind(kind), m_Name(std::move(name)), m_UncaughtExceptions(std::uncaught_exceptions()),
   m_IncompleteRollbacks(g_IncompleteRollbacks)
{
   if (m_Target.m_Depth == 0)
   {
      // the log scope first: if it can't be made, nothing has been started that needs undoing
      m_LogScope.emplace(_T("Edit: ") + m_Name);
      m_Target.BeginEdit(); // if it throws, the scope doesn't open
      m_Target.m_bInnerAbandoned = false;
      m_bOutermost = true;
   }
   m_Target.m_Depth++;
}

EditScope::~EditScope()
{
   if (m_bOpen)
   {
      End(false);
   }
}

void EditScope::Commit()
{
   PRECONDITION(m_bOpen); // committed or rolled back already

   if (!m_bOutermost)
   {
      End(true);
      return;
   }

   // an inner scope ended without a commit, and its failure was caught and ignored: the edit can't be kept
   PRECONDITION(!m_Target.m_bInnerAbandoned);

   if (m_Kind != Kind::Restore)
   {
      if (m_Target.HasEditChanges())
      {
         m_Target.CompleteEdit(); // if it throws, the scope rolls back as it ends
      }
      m_Target.CheckEdit(); // if it throws, the scope rolls back as it ends
   }

   // the history's node is made before the commit, so keeping it can't fail afterwards
   TxnManager::TxnContainer node;
   auto* pTxnManager = m_Kind == Kind::Edit ? m_Target.m_pTxnManager : nullptr;
   if (pTxnManager && m_Target.HasEditChanges())
   {
      node = TxnManager::CreateEditNode(m_Target.CreateEditTransaction(m_Name)); // if it fails, the scope rolls back as it ends
   }

   // logged before the commit: if logging fails, nothing is committed and the scope rolls back as it ends
   WBFL_LOG(m_Target.GetEditLogCategory(), Info, _T("Edit: {}"), m_Name);

   End(true);

   if (!node.empty())
   {
      pTxnManager->Record(node);
   }

   try
   {
      m_Target.CommitEdit();
   }
   catch (const XShutDown&)
   {
      throw;
   }
   catch (...) // conformance: a failure after the data is committed becomes SHUTDOWN, with the cause kept
   {
      throw XShutDown(XShutDown::Reason::CorruptState, _T(__FILE__), __LINE__, { {_T("edit"), m_Name} }, std::current_exception());
   }

   if (m_Target.m_pTxnManager)
   {
      m_Target.m_pTxnManager->OnCommitted();
   }
}

void EditScope::Rollback() noexcept
{
   if (m_bOpen)
   {
      End(false);
   }
}

bool EditScope::WasPutBack(const std::exception_ptr& ex) noexcept
{
   if (!ex)
   {
      return false;
   }

   try
   {
      std::rethrow_exception(ex);
   }
   catch (const WBFL::System::XBase& e)
   {
      // An error of another thread can have a number in the range by chance
      return e.GetThreadId() == ::GetCurrentThreadId() && g_PutBackEdit.First < e.GetSequence() && e.GetSequence() <= g_PutBackEdit.Last;
   }
   catch (...) // conformance: only looks at the type; the caller handles the exception
   {
      return false;
   }
}

void EditScope::End(bool bCommitted) noexcept
{
   m_bOpen = false;
   m_Target.m_Depth--;

   if (!m_bOutermost)
   {
      if (!bCommitted)
      {
         m_Target.m_bInnerAbandoned = true;
      }
      return;
   }

   m_Target.m_bInnerAbandoned = false;
   if (!bCommitted)
   {
      m_Target.RollbackEdit();

      if (!m_Target.IsRollbackComplete())
      {
         g_IncompleteRollbacks++;
      }
      const bool bComplete = g_IncompleteRollbacks == m_IncompleteRollbacks;
      g_PutBackEdit = bComplete ? PutBackEdit{ m_FirstSequence, WBFL::System::XBase::GetLastSequence() } : PutBackEdit{};

      try
      {
         bool bException = m_UncaughtExceptions < std::uncaught_exceptions();
         WBFL_LOG(m_Target.GetEditLogCategory(), Warning, _T("Edit rolled back{}: {}"), bException ? _T(" (an exception)") : _T(""), m_Name);
      }
      catch (...) // conformance: logging must not throw out of a destructor; the rollback itself is done
      {
      }
   }
   // m_LogScope ends with the scope object: log scopes must end in the reverse order they began
}
