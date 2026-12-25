///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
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

#include <RCSection/RCSectionExp.h>
#include <System/Exception.h>

namespace WBFL
{
   namespace RCSection
   {
      /// Reasons for XRCSection: a section can't be analyzed, or an analysis has no solution.
      /// Mistakes in calling the library (no section, no slices, an index that doesn't exist) are failed
      /// preconditions (WBFL::System::XProgrammingError), not XRCSection.
      enum class XRCSectionReason
      {
         NoPrimaryShape,            ///< The section has no shapes, or none of them is the primary shape; context: shapes
         NoDepth,                   ///< The section has no depth perpendicular to the neutral axis; context: angle
         NoCompressionCapacity,     ///< The section has no compression capacity, so it has no plastic centroid
         AxialForceExceedsCapacity, ///< The axial force is more than the section can carry; context: Fz, compression capacity, tension capacity
         NeutralAxisNotBounded,     ///< There's no position of the neutral axis that balances the axial force; context: method, fixed value, Fz, angle
         NotConverged,              ///< The solution didn't converge in the maximum number of iterations; context: analysis, angle, iterations, tolerance, error
         StrainLimitNotReached      ///< A moment curvature analysis never reached a strain limit; context: Fz, angle, steps, curvature
      };

      /// A section can't be analyzed, or an analysis has no solution
      class RCSCLASS XRCSection : public WBFL::System::XBaseT<XRCSection, XRCSectionReason>
      {
      public:
         using Reason = XRCSectionReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};

/// Throws XRCSection, e.g. THROW_RCSECTION(NoPrimaryShape, {{_T("shapes"), nShapes}});
#define THROW_RCSECTION(reason, ...) WBFL_THROW(WBFL::RCSection::XRCSection, reason, __VA_ARGS__)
