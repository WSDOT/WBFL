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
#include <EAF\NotificationService.h>
#include <System\Checks.h>

using namespace WBFL::EAF;

void INotificationService::SetAnswer(const std::_tstring& question, std::optional<std::_tstring> answer)
{
   if (answer)
      m_Answers.insert_or_assign(question, std::move(*answer));
   else
      m_Answers.erase(question);
}

std::optional<std::_tstring> INotificationService::GetAnswer(const std::_tstring& question) const
{
   const auto found = m_Answers.find(question);
   return found == m_Answers.end() ? std::nullopt : std::make_optional(found->second);
}

LoggingNotificationService::LoggingNotificationService(std::_tstring category) :
   m_Category(std::move(category))
{
}

void LoggingNotificationService::Notify(NotificationSeverity severity, const std::_tstring& message)
{
   switch (severity)
   {
   case NotificationSeverity::Information: WBFL_LOG(m_Category, Info, _T("{}"), message); break;
   case NotificationSeverity::Warning:     WBFL_LOG(m_Category, Warning, _T("{}"), message); break;
   case NotificationSeverity::Error:       WBFL_LOG(m_Category, Error, _T("{}"), message); break;
   }
}

IndexType LoggingNotificationService::Ask(const std::_tstring& question, const std::vector<std::_tstring>& choices, IndexType defaultChoice)
{
   PRECONDITION_INDEX(defaultChoice, choices.size());
   WBFL_LOG(m_Category, Info, _T("{} Answered \"{}\" (no one to ask)"), question, choices[defaultChoice]);
   return defaultChoice;
}
