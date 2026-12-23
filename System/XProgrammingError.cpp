///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysLib.h>
#include <System\XProgrammingError.h>

using namespace WBFL::System;

XProgrammingError::XProgrammingError(Reason kind, const std::_tstring& condition, const std::_tstring& values, const std::_tstring& function,
   const std::_tstring& file, Uint32 line, ContextFields context) :
   XBaseT(kind, file, line, std::move(context)),
   m_Condition(condition),
   m_Values(values),
   m_Function(function)
{
}

const std::_tstring& XProgrammingError::GetCondition() const noexcept
{
   return m_Condition;
}

const std::_tstring& XProgrammingError::GetValues() const noexcept
{
   return m_Values;
}

const std::_tstring& XProgrammingError::GetFunction() const noexcept
{
   return m_Function;
}

std::_tstring XProgrammingError::GetReasonText() const
{
   std::_tostringstream os;
   switch (GetReasonCode())
   {
   case Reason::General:         os << _T("precondition failed"); break;
   case Reason::IndexOutOfRange: os << _T("index out of range"); break;
   case Reason::OutOfRange:      os << _T("value out of range"); break;
   case Reason::NullArgument:    os << _T("null argument"); break;
   case Reason::NotFound:        os << _T("item not found"); break;
   default:                      os << _T("programming error ") << GetReason(); break;
   } // coverage: not reached: every path above returns or throws

   if (!m_Function.empty())
      os << _T(" in ") << m_Function;

   if (!m_Condition.empty())
   {
      os << _T(": ") << m_Condition << _T(" failed");
      if (!m_Values.empty())
         os << _T(": ") << m_Values;
   }

   return os.str();
}
