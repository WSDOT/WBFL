///////////////////////////////////////////////////////////////////////
// Math - Utility library of mathematical services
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

#include <Math\MathExp.h>
#include <System\Exception.h>

namespace WBFL
{
   namespace Math
   {
      /// Reasons for XFunction.
      enum class XFunctionReason
      {
         Undefined ///< The function isn't defined at the evaluation point; context: x
      };

      /// A function can't be evaluated. Thrown by Function::Evaluate() and the functions that build functions.
      class MATHCLASS XFunction : public WBFL::System::XBaseT<XFunction, XFunctionReason>
      {
      public:
         using Reason = XFunctionReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};

/// Throws XFunction, e.g. THROW_FUNCTION(Undefined, {{_T("x"), x}});
#define THROW_FUNCTION(reason, ...) WBFL_THROW(WBFL::Math::XFunction, reason, __VA_ARGS__)
