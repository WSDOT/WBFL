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

#include <RCSection/RCSectionLib.h>
#include "LayeredBeamAnalysis.h"
#include "SolverLog.h"
#include <RCSection/XRCSection.h>
#include <GeomModel/ShapeProperties.h>
#include <Math/BrentsRootFinder.h>
#include <Math/XRootFinder.h>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

LayeredBeamAnalysis::Part LayeredBeamAnalysis::GetSlabAbove(const LayeredBeam& beam, Float64 depth)
{
   Part part;
   if (const auto& slab = beam.GetSlab())
   {
      const Float64 t = Min(depth, slab->Thickness);
      part.Area = slab->Width * t;
      part.Depth = t / 2;
      part.Ixx = slab->Width * t * t * t / 12;
   }
   return part;
}

LayeredBeamAnalysis::Part LayeredBeamAnalysis::GetBeamAbove(const LayeredBeam& beam, Float64 depth)
{
   const auto& shape = beam.GetBeam();
   const auto box = shape.GetBoundingBox();

   Part part;
   if (depth <= -box.Top())
   {
      return part; // the line is in the slab
   }

   // the other sides of the rectangle are well outside of the shape, so only the bottom clips it
   const Float64 margin = beam.GetDepth();
   const auto clipped = shape.CreateClippedShape(WBFL::Geometry::Rect2d(box.Left() - margin, -depth, box.Right() + margin, margin));
   if (clipped)
   {
      const auto properties = clipped->GetProperties();
      part.Area = properties.GetArea();
      part.Depth = -properties.GetCentroid().Y();
      part.Ixx = properties.GetIxx();
   }
   return part;
}

Float64 LayeredBeamAnalysis::FindNeutralAxis(const LayeredBeam& beam, LPCTSTR analysis, const std::function<Float64(Float64)>& imbalance)
{
   // The search is for the relative depth, so it doesn't depend on the units
   const Float64 h = beam.GetDepth();
   int iter = 0;
   auto function = [&](Float64 x)
   {
      const Float64 error = imbalance(x * h);
      iter++;
      WBFL_LOG(Category, Trace, _T("{} iteration {}: neutral axis depth {:.6f} in, imbalance {:.8g}"), analysis, iter, Inch(x * h), error);
      return error;
   };

   constexpr Float64 xMin = 1.0e-9;
   if (0 <= function(xMin))
   {
      return 0.0; // no tension, so nothing holds the compression in equilibrium
   }

   // The neutral axis is below the section when prestress is so large that all of the concrete is needed.
   // The strains hardly change after the last step, so there's no use in going further.
   constexpr Float64 xLimit = 1024.0;
   Float64 xMax = 1.0;
   while (function(xMax) < 0)
   {
      if (xLimit <= xMax)
      {
         THROW_RCSECTION(NeutralAxisNotBounded, { {_T("analysis"), analysis}, {_T("depth of section"), h}, {_T("largest neutral axis depth"), xMax * h} });
      }
      xMax *= 2;
   }

   // The search ends when the depth is known, not when the forces are equal: with a material that has a jump
   // in its stress-strain curve, there may not be a depth where they are.
   constexpr Float64 tolerance = 1.0e-12;
   WBFL::Math::BrentsRootFinder rootFinder;
   try
   {
      return h * rootFinder.FindRootInRange(function, xMin, xMax, tolerance);
   }
   catch (const WBFL::Math::XRootFinder&) // coverage: the root is bracketed and the range is halved until it's found; this is for an imbalance that isn't a number
   { // coverage: as above
      THROW_RCSECTION(NotConverged, { {_T("analysis"), analysis}, {_T("iterations"), iter}, {_T("tolerance"), tolerance} }, std::current_exception()); // coverage: as above
   }
}
