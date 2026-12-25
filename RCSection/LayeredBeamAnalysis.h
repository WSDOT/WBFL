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

#include <RCSection/LayeredBeam.h>
#include <functional>

namespace WBFL
{
   namespace RCSection
   {
      /// The parts that the analyses of a LayeredBeam have in common
      namespace LayeredBeamAnalysis
      {
         /// The part of the slab or beam above a horizontal line
         struct Part
         {
            Float64 Area = 0.0;
            Float64 Depth = 0.0; ///< from the top of the section to the centroid
            Float64 Ixx = 0.0; ///< about the centroid
         };

         /// The part of the slab that is less than depth below the top of the section
         Part GetSlabAbove(const LayeredBeam& beam, Float64 depth);

         /// The part of the beam that is less than depth below the top of the section
         Part GetBeamAbove(const LayeredBeam& beam, Float64 depth);

         /// Finds the depth of the neutral axis.
         ///
         /// The imbalance is a function of the depth. It must be dimensionless, with values in the order of 1, and it must grow with the depth.
         /// It's negative as long as the tension is larger than the compression.
         /// \return the depth, or 0 if there is no tension
         Float64 FindNeutralAxis(
            const LayeredBeam& beam,
            LPCTSTR analysis, ///< name of the analysis for the log and for exceptions
            const std::function<Float64(Float64)>& imbalance
         );
      };
   };
};
