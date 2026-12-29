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

#pragma once

/// \file InputRules.h
/// Checks of one input value, for use in validators. Each adds an error to the report if the value breaks the rule.
/// A value that isn't a number, or is infinite, breaks all of them.

#include <System\SysExp.h>
#include <System\ValidationReport.h>

namespace WBFL
{
   namespace System
   {
      /// Returns true if the value is a finite number and greater than zero
      bool SYSFUNC IsPositive(Float64 value) noexcept;

      /// Returns true if the value is a finite number and not less than zero
      bool SYSFUNC IsZeroOrMore(Float64 value) noexcept;

      /// The value must be greater than zero
      /// @param rule identifies the rule, e.g. "PGS.Concrete.Fc" (ValidationEntry::Rule)
      /// @param what starts the message, e.g. "The concrete strength"
      void SYSFUNC RequirePositive(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context = {});

      /// The value must not be less than zero
      void SYSFUNC RequireZeroOrMore(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context = {});

      /// The value must be a finite number
      void SYSFUNC RequireNumber(ValidationReport& report, Float64 value, LPCTSTR rule, const std::_tstring& what, ContextFields context = {});
   };
};
