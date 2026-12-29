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
#include <EAF\EAFUINotificationService.h>
#include <EAF\EAFCommandLineBoundary.h>
#include <afxtaskdialog.h>

using namespace WBFL::EAF;
using namespace WBFL::EAF::UI;

NotificationService::NotificationService() :
   m_Log(LogCategory)
{
}

bool NotificationService::CanAsk() const
{
   return !CommandLine::IsActive();
}

void NotificationService::Notify(NotificationSeverity severity, const std::_tstring& message)
{
   if (CommandLine::IsActive())
   {
      if (severity == NotificationSeverity::Error)
      {
         CommandLine::ReportError(message); // logs it too
      }
      else
      {
         m_Log.Notify(severity, message);
      }
      return;
   }

   m_Log.Notify(severity, message);

   UINT icon = MB_ICONINFORMATION;
   switch (severity)
   {
   case NotificationSeverity::Information: icon = MB_ICONINFORMATION; break;
   case NotificationSeverity::Warning:     icon = MB_ICONWARNING;     break;
   case NotificationSeverity::Error:       icon = MB_ICONEXCLAMATION; break;
   default: CHECK(false); break;
   }
   AfxMessageBox(message.c_str(), MB_OK | icon);
}

IndexType NotificationService::Ask(const std::_tstring& question, const std::vector<std::_tstring>& choices, IndexType defaultChoice)
{
   PRECONDITION_INDEX(defaultChoice, choices.size());

   if (CommandLine::IsActive() || !CTaskDialog::IsSupported())
   {
      return m_Log.Ask(question, choices, defaultChoice); // logs the question and the default answer
   }

   WBFL_LOG(LogCategory, Info, _T("Asking: {}"), question);

   constexpr int firstID = 1000; // the buttons' command IDs
   CTaskDialog dlg(question.c_str(), CString(), AfxGetAppName(), 0 /*no common buttons*/, 0 /*plain buttons, not command links*/);
   for (IndexType i = 0; i < choices.size(); i++)
   {
      dlg.AddCommandControl(firstID + (int)i, choices[i].c_str());
   }
   dlg.SetDefaultCommandControl(firstID + (int)defaultChoice);

   INT_PTR result = dlg.DoModal();
   IndexType answer = (firstID <= result && result < firstID + (INT_PTR)choices.size()) ? (IndexType)(result - firstID) : defaultChoice;
   WBFL_LOG(LogCategory, Info, _T("Answer: {}"), choices[answer]);
   return answer;
}
