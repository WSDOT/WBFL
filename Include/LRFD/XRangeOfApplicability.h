///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdExp.h>
#include <System\Exception.h>

namespace WBFL
{
   namespace LRFD
   {
      /// Reasons for XRangeOfApplicability
      enum class XRangeOfApplicabilityReason
      {
         Spacing,            ///< Girder spacing (S)
         SlabDepth,          ///< Slab depth (ts)
         SpanLength,         ///< Span length (L)
         NumGirders,         ///< Number of girders (Nb)
         CurbLineOffset,     ///< de
         LongStiffness,      ///< Kg
         SkewAngle,          ///< Excessive Skew Angle
         SkewAngleDiff,      ///< Difference in skew angles between adjacent piers
         GirderDepth,        ///< Girder depth (d)
         NumLanes,           ///< Number of lanes (Nl)
         TorsionalConstant,  ///< J
         MomentOfInertia,    ///< I
         BeamWidth           ///< b
      };

      /// @brief The range of applicability of live load distribution factors is violated.
      /// The reason text says which limit, with its article or table, in words that can be shown to the user.
      class LRFDCLASS XRangeOfApplicability : public WBFL::System::XBaseT<XRangeOfApplicability, XRangeOfApplicabilityReason>
      {
      public:
         using Reason = XRangeOfApplicabilityReason;

         XRangeOfApplicability(Reason reason, const std::_tstring& file, Uint32 line, const std::_tstring& reasonText);

         std::_tstring GetReasonText() const override;

      private:
         std::_tstring m_ReasonText;
      };
   };
};
