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
      /// Reasons for XFixedPointIteration.
      enum class XFixedPointIterationReason
      {
         MaxIterExceeded ///< The iteration didn't converge in the maximum number of iterations; context: last
      };

      /// A fixed point iteration failed. It carries the last value the iteration reached (also a context field, "last").
      class MATHCLASS XFixedPointIteration : public WBFL::System::XBaseT<XFixedPointIteration, XFixedPointIterationReason>
      {
      public:
         using Reason = XFixedPointIterationReason;

         XFixedPointIteration(Reason reason, Float64 last, const std::_tstring& file, Uint32 line);

         std::_tstring GetReasonText() const override;

         /// Returns the last value the iteration reached.
         Float64 GetLast() const noexcept;

      private:
         Float64 m_Last{ 0.0 };
      };
   };
};

/// Throws XFixedPointIteration with the last value the iteration reached
#define THROW_FIXEDPOINTITERATION(reason, last) throw WBFL::Math::XFixedPointIteration(WBFL::Math::XFixedPointIteration::Reason::reason, last, _T(__FILE__), __LINE__)
