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
#include <EAF\EAFExceptions.h>

using namespace WBFL::EAF;

std::_tstring XUnwind::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::General:        return _T("The request failed");
   case Reason::ModelHasErrors: return _T("The model has errors");
   }
   return XBaseT::GetReasonText();
}

std::_tstring XUnwind::GetUserMessage() const
{
   return m_UserMessage;
}

void XUnwind::SetUserMessage(std::_tstring message)
{
   m_UserMessage = std::move(message);
}

WBFL::System::LogSeverity XUnwind::GetLogSeverity() const noexcept
{
   return WBFL::System::LogSeverity::Error;
}

std::_tstring XShutDown::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::General:                 return _T("The program can't go on safely");
   case Reason::ComponentCreationFailed: return _T("A required component couldn't be created");
   case Reason::CorruptState:            return _T("The program's data may be inconsistent");
   }
   return XBaseT::GetReasonText();
}

std::_tstring XShutDown::GetUserMessage() const
{
   return m_UserMessage;
}

void XShutDown::SetUserMessage(std::_tstring message)
{
   m_UserMessage = std::move(message);
}

bool XShutDown::AttemptSave() const noexcept
{
   return m_bAttemptSave;
}

void XShutDown::SetAttemptSave(bool bAttemptSave) noexcept
{
   m_bAttemptSave = bAttemptSave;
}
