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
#include <EAF\ValidationStatus.h>
#include <EAF\EditScope.h>
#include <EAF\StatusCenter.h>
#include <EAF\TxnManager.h>
#include <System\Logger.h>
#include <System\ValidationReport.h>

using namespace WBFL::EAF;
using WBFL::System::ValidationSeverity;

ValidationStatus::ValidationStatus(StatusCenter& statusCenter, const TxnManager& txnManager) :
   m_StatusCenter(statusCenter), m_TxnManager(txnManager),
   m_GroupID(statusCenter.CreateStatusGroupID()),
   m_InfoID(statusCenter.RegisterCallbackItem(std::make_shared<StatusItemCallback>(StatusSeverityType::Information))),
   m_WarningID(statusCenter.RegisterCallbackItem(std::make_shared<StatusItemCallback>(StatusSeverityType::Warning))),
   m_ErrorID(statusCenter.RegisterCallbackItem(std::make_shared<StatusItemCallback>(StatusSeverityType::Error)))
{
}

void ValidationStatus::Update() noexcept
{
   try
   {
      const auto* pTarget = m_TxnManager.GetEditTarget();
      const auto report = pTarget ? pTarget->GetProblemsToList() : WBFL::System::ValidationReport();
      auto text = report.GetText();
      if (text == m_Listed)
      {
         return;
      }

      m_Listed.clear(); // if the list can't be finished, the next update makes it again
      m_StatusCenter.RemoveByStatusGroupID(m_GroupID);
      for (const auto& entry : report.GetEntries())
      {
         if (entry.Severity != ValidationSeverity::Info)
         {
            WBFL_LOG(m_TxnManager.GetLogCategory(), Warning, _T("{} {}: {}"), WBFL::System::GetValidationSeverityName(entry.Severity), entry.Rule, entry.Message);
         }
         const auto callbackID = entry.Severity == ValidationSeverity::Error ? m_ErrorID : entry.Severity == ValidationSeverity::Warning ? m_WarningID : m_InfoID;
         m_StatusCenter.Add(std::make_shared<DefaultStatusItem>(m_GroupID, callbackID, entry.Message.c_str()));
      }
      m_Listed = std::move(text);
   }
   catch (...) // conformance: logged; see Update in the header
   {
      WBFL::System::Logger::Exception(_T("EAF.Edits"), std::current_exception(), WBFL::System::LogSeverity::Error);
   }
}
