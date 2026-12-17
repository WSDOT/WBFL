///////////////////////////////////////////////////////////////////////
// CoordGeom - Coordinate Geometry Library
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

#include <Math\Math.h>

namespace WBFL
{
   namespace COGO
   {
      /// Sums the series for a coordinate of a point on a clothoid, as a fraction of the distance from the clothoid's point of infinite radius.
      /// Every term that matters is included, so the coordinates are accurate for any angle.
      /// @param angle angle turned from the point of infinite radius (not negative)
      /// @param k 0 for the coordinate along the tangent at the point of infinite radius, 1 for the coordinate normal to it
      inline Float64 SpiralSeries(Float64 angle, int k)
      {
         // x/s = 1 - a^2/(5*2!) + a^4/(9*4!) - ...  y/s = a/3 - a^3/(7*3!) + a^5/(11*5!) - ...
         Float64 power = (k == 0 ? 1.0 : angle); // a^k/k!
         Float64 sum = power / (2 * k + 1);
         Float64 term = sum;
         while (1.0e-16 < fabs(term) || k < angle) // the terms only get smaller once k is more than the angle
         {
            power *= -angle * angle / ((k + 1) * (k + 2));
            k += 2;
            term = power / (2 * k + 1);
            sum += term;
         }
         return sum;
      }

      /// Finds where a line crosses a spiral.
      /// @param distance function that gives the signed distance between the line and the point at a distance along the curve
      /// @param parallel function that changes sign where the curve is parallel to the line
      /// @param start distance along the curve to the start of the spiral
      /// @param end distance along the curve to the end of the spiral
      /// @return the distances along the curve to the crossings, in order
      inline std::vector<Float64> IntersectSpiral(const WBFL::Math::Function& distance, const WBFL::Math::Function& parallel, Float64 start, Float64 end)
      {
         // Brent's method converges quickly, so ask for roots well beyond the precision that matters: the results then
         // don't depend on where a root finder happens to stop
         constexpr Float64 ROOT_TOLERANCE = 1.0e-10;
         WBFL::Math::BrentsRootFinder rootFinder;

         // Between its ends and the place where it's parallel to the line, a spiral only gets closer to the line or only
         // gets farther from it, so there is at most one crossing in each part.
         std::vector<Float64> limits{ start };
         if (parallel.Evaluate(start) * parallel.Evaluate(end) < 0)
         {
            Float64 limit = rootFinder.FindRootInRange(parallel, start, end, 0.0000001);
            if (0 < distance.Evaluate(start) * distance.Evaluate(end) && IsZero(distance.Evaluate(limit), 0.001))
            {
               return { limit }; // the line is tangent to the spiral
            }
            limits.push_back(limit);
         }
         limits.push_back(end);

         std::vector<Float64> crossings;
         for (auto iter = std::next(limits.begin()); iter != limits.end(); iter++)
         {
            auto left = *std::prev(iter);
            auto right = *iter;
            if (distance.Evaluate(left) * distance.Evaluate(right) <= 0)
            {
               crossings.push_back(rootFinder.FindRootInRange(distance, left, right, ROOT_TOLERANCE));
            }
         }
         return crossings;
      }
   };
};
