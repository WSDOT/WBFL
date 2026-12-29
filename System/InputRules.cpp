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
#include <System\InputRules.h>
#include <cmath>

// The comparisons are written so that a value that isn't a number fails them

bool WBFL::System::IsPositive(Float64 value) noexcept
{
   return std::isfinite(value) && 0 < value;
}

bool WBFL::System::IsZeroOrMore(Float64 value) noexcept
{
   return std::isfinite(value) && 0 <= value;
}

void WBFL::System::RequirePositive(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context)
{
   if (!IsPositive(value)) report.AddError(rule, what + _T(" must be greater than zero."), std::move(context));
}

void WBFL::System::RequireZeroOrMore(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context)
{
   if (!IsZeroOrMore(value)) report.AddError(rule, what + _T(" can't be less than zero."), std::move(context));
}

void WBFL::System::RequireNumber(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context)
{
   if (!std::isfinite(value)) report.AddError(rule, what + _T(" must be a number."), std::move(context));
}
