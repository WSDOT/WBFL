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
#include <EAF\EAFExceptions.h>
#include <System\Checks.h>
#include <exception>

using namespace WBFL::EAF;

std::_tstring EditTarget::GetEditLogCategory() const
{
   return _T("EAF.Edits");
}

EditTarget::~EditTarget()
{
   if (m_pTxnManager)
   {
      m_pTxnManager->ReleaseEditTarget();
   }
}

std::unique_ptr<Transaction> EditTarget::CreateEditTransaction(const std::_tstring& /*name*/)
{
   return nullptr;
}

EditScope::EditScope(EditTarget& target, std::_tstring name, EditUndo undo) :
   EditScope(target, std::move(name), undo, Kind::Edit)
{
}

EditScope::EditScope(EditTarget& target, std::_tstring name, EditUndo undo, Kind kind) :
   m_Target(target), m_Undo(undo), m_Kind(kind), m_Name(std::move(name)), m_UncaughtExceptions(std::uncaught_exceptions())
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
      m_Target.CheckEdit(); // if it throws, the scope rolls back as it ends
   }

   // the history's node is made before the commit, so keeping it can't fail afterwards
   TxnManager::TxnContainer node;
   auto* pTxnManager = m_Kind == Kind::Edit ? m_Target.m_pTxnManager : nullptr;
   if (pTxnManager && m_Target.HasEditChanges())
   {
      node = TxnManager::CreateEditNode(m_Undo == EditUndo::Yes ? m_Target.CreateEditTransaction(m_Name) : nullptr, m_Name);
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
}

void EditScope::Rollback() noexcept
{
   if (m_bOpen)
   {
      End(false);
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
