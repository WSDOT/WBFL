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
      /// Reasons for XRootFinder.
      enum class XRootFinderReason
      {
         RootNotPresent,  ///< The function can't be evaluated in the range, so there is no root there; the XFunction is the cause
         BracketFailed,   ///< The range doesn't bracket a root (the function doesn't change sign); context: the range
         MaxIterExceeded  ///< No root was found in the maximum number of iterations; context: the range
      };

      /// A root finder failed.
      class MATHCLASS XRootFinder : public WBFL::System::XBaseT<XRootFinder, XRootFinderReason>
      {
      public:
         using Reason = XRootFinderReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};

/// Throws XRootFinder, e.g. THROW_ROOTFINDER(BracketFailed, {{_T("a"), a}, {_T("b"), b}});
#define THROW_ROOTFINDER(reason, ...) WBFL_THROW(WBFL::Math::XRootFinder, reason, __VA_ARGS__)
