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
#include <EAF\MacroTxn.h>
#include <algorithm>
#include <System\Logger.h>

using namespace WBFL::EAF;

namespace
{
   constexpr LPCTSTR MacroLogCategory = _T("EAF.Edits");
}

void MacroTxn::Execute()
{
   IndexType nDone = 0;
   try
   {
      for (auto& txn : m_Transactions)
      {
         txn->Execute();
         nDone++;
      }
   }
   catch (...) // conformance: the steps already executed are undone; the exception goes on unchanged
   {
      UndoSteps(nDone);
      throw;
   }
}

void MacroTxn::Undo()
{
   // the last transaction executed is the first one undone
   IndexType next = m_Transactions.size(); // steps [next,size) have been undone
   try
   {
      while (0 < next)
      {
         m_Transactions[next - 1]->Undo();
         next--;
      }
   }
   catch (...) // conformance: the steps already undone are executed again; the exception goes on unchanged
   {
      RedoSteps(next);
      throw;
   }
}

void MacroTxn::UndoSteps(IndexType count) noexcept
{
   bool bComplete = true;
   for (IndexType i = count; 0 < i; i--)
   {
      auto& txn = m_Transactions[i - 1];
      try
      {
         if (txn->IsUndoable())
         {
            txn->Undo();
         }
         else
         {
            bComplete = false;
            WBFL_LOG(MacroLogCategory, Error, _T("{}: step \"{}\" can't be undone after a later step failed"), m_Name, txn->Name());
         }
      }
      catch (...) // conformance: rollback goes on with the other steps; the failure is logged
      {
         bComplete = false;
         WBFL::System::Logger::Exception(MacroLogCategory, std::current_exception(), WBFL::System::LogSeverity::Error);
      }
   }

   try
   {
      if (bComplete)
      {
         WBFL_LOG(MacroLogCategory, Warning, _T("{}: a step failed; the {} steps before it were undone"), m_Name, count);
      }
      else
      {
         WBFL_LOG(MacroLogCategory, Error, _T("{}: a step failed and the steps before it couldn't all be undone"), m_Name);
      }
   }
   catch (...) // conformance: logging must not throw out of a noexcept rollback
   {
   }
}

void MacroTxn::RedoSteps(IndexType first) noexcept
{
   bool bComplete = true;
   for (IndexType i = first; i < m_Transactions.size(); i++)
   {
      auto& txn = m_Transactions[i];
      try
      {
         txn->Execute();
      }
      catch (...) // conformance: the other steps are still executed again; the failure is logged
      {
         bComplete = false;
         WBFL::System::Logger::Exception(MacroLogCategory, std::current_exception(), WBFL::System::LogSeverity::Error);
      }
   }

   try
   {
      if (bComplete)
      {
         WBFL_LOG(MacroLogCategory, Warning, _T("Undo {}: a step failed; the {} steps undone before it were executed again"), m_Name, m_Transactions.size() - first);
      }
      else
      {
         WBFL_LOG(MacroLogCategory, Error, _T("Undo {}: a step failed and the steps undone before it couldn't all be executed again"), m_Name);
      }
   }
   catch (...) // conformance: logging must not throw out of a noexcept rollback
   {
   }
}

std::_tstring MacroTxn::Name() const
{
   return m_Name;
}

void MacroTxn::Name(const std::_tstring& name)
{
   m_Name = name;
}

std::unique_ptr<Transaction> MacroTxn::CreateClone() const
{
   std::unique_ptr<MacroTxn> pClone(std::make_unique<MacroTxn>());
   pClone->Name(m_Name);

   // use the reference version of AddTransaction so the individual transactions are cloned
   std::for_each(std::begin(m_Transactions), std::end(m_Transactions), [&pClone](auto& txn) {pClone->AddTransaction(*txn); });

   return pClone;
}

void MacroTxn::Log(std::_tostream& os) const
{
   os << Name() << ": ";
   auto begin = m_Transactions.begin();
   auto end   = m_Transactions.end();
   while ( begin != end )
   {
      auto& pTxn = *begin++;
      pTxn->Log(os);

      if (begin != end) os << ", ";
   }
}

void MacroTxn::AddTransaction(Transaction& txn)
{
   m_Transactions.emplace_back(txn.CreateClone());
}

void MacroTxn::AddTransaction(std::unique_ptr<Transaction>&& pTxn)
{
   PRECONDITION_NOT_NULL(pTxn);
   m_Transactions.emplace_back(std::move(pTxn));
}

bool MacroTxn::IsUndoable() const
{
   // All steps must be undoable if the macro is undoable.
   return std::all_of(m_Transactions.cbegin(), m_Transactions.cend(), [](const auto& txn) { return txn->IsUndoable(); });
}

bool MacroTxn::ChangesOnlyInput() const
{
   return std::all_of(m_Transactions.begin(), m_Transactions.end(), [](const auto& txn) { return txn->ChangesOnlyInput(); });
}

bool MacroTxn::IsRepeatable() const
{
   // All steps must be repeatable if the macro is repeatable.
   return std::all_of(m_Transactions.cbegin(), m_Transactions.cend(), [](const auto& txn) { return txn->IsRepeatable(); });
}

IndexType MacroTxn::GetTxnCount() const
{
   return m_Transactions.size();
}
