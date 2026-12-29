///////////////////////////////////////////////////////////////////////
// Stability
// Copyright Â© 1999-2026  Washington State Department of Transportation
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

#include <Stability/StabilityExp.h>
#include <RCSection/GeneralSectionSolution.h>
#include <Units/IndirectMeasure.h>

namespace WBFL
{
   namespace Reporter
   {
      class Table;
   };

   namespace Stability
   {
      /// @brief The units of a table with the slices of a tension area
      struct TensionAreaTableUnits
      {
         const WBFL::Units::ForceData& Force;
         const WBFL::Units::LengthData& Length;
         const WBFL::Units::PressureData& Stress;
         const WBFL::Units::Length2Data& Area;
      };

      /// @brief Creates a table with the slices of the part of a section that is in tension
      /// @param solution the solution, in centroid coordinates of the section
      /// @param Ytg elevation of the top of the section. Elevations are reported from the top of the section.
      /// @param bSimpleFormat if true, the top and bottom of the slices are listed instead of the points of their shapes
      /// @param units the units of the table
      /// @return The table. The paragraph or table it is added to owns it.
      STABILITYFUNC WBFL::Reporter::Table* CreateTensionAreaTable(const WBFL::RCSection::GeneralSectionSolution& solution, Float64 Ytg, bool bSimpleFormat, const TensionAreaTableUnits& units);
      STABILITYFUNC WBFL::Reporter::Table* CreateTensionAreaTable(const WBFL::RCSection::GeneralSectionSolution& solution, Float64 Ytg, bool bSimpleFormat, const WBFL::Units::IndirectMeasure& units);
   };
};
