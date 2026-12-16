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

#include <Math\MathLib.h>
#include <Math\CDRatio.h>

using namespace WBFL::Math;

Float64 CDRatio::Compute(Float64 capacity,Float64 demand)
{
   return IsZero(demand) ? DBL_MAX : capacity/demand;
}

bool CDRatio::IsCDRatioLess(CDRatio::Sense sense, Float64 capacity1, Float64 demand1, Float64 capacity2, Float64 demand2)
{
   // the capacities have the sign of the sense
   CHECK(sense == CDRatio::Sense::Positive ? (0.0 <= capacity1 && 0.0 <= capacity2) : (capacity1 <= 0.0 && capacity2 <= 0.0));

   // We must deal with all of the edge cases
   bool icz1 = IsZero(capacity1);
   bool icz2 = IsZero(capacity2);
   if (icz1 && icz2)
   {
      // Both capacities are zero. Largest demand wins
      return sense == Sense::Positive ? demand1 <= demand2 : demand2 < demand1;
   }

   if (icz1)
   {
      // Capacity 1 is zero, and capacity 2 is not. Zero always wins
      return true;
   }

   if (icz2)
   {
      // Capacity 2 is zero, and capacity 1 is not. Zero always wins
      return false;
   }

   // We have two non-zero capacities.
   // Make sure we don't divide by zero
   bool idz1 = IsZero(demand1);
   bool idz2 = IsZero(demand2);
   if (idz1 && idz2)
   {
      // Both demands are zero. smallest capacity wins
      return sense == Sense::Positive ? capacity1 <= capacity2 : capacity2 < capacity1;
   }

   if (idz1)
   {
      return false; // c/0 == inf
   }

   if (idz2)
   {
      return true;
   }

   // We have numbers...
   Float64 cd1 = capacity1/demand1;
   Float64 cd2 = capacity2/demand2;

   // But, have to deal with negative c/d's
   if (cd2 < 0.0)
   {
      // a positive c/d 1 is less; otherwise both are negative
      return 0.0 < cd1 ? true : cd1 < cd2;
   }

   // c/d 2 is positive: a negative c/d 1 isn't less; otherwise compare two positive c/d's
   return cd1 < 0.0 ? false : cd1 < cd2;
}

std::pair<Float64,int> CDRatio::MinCDRatio(CDRatio::Sense sense, Float64 capacity1, Float64 demand1, Float64 capacity2, Float64 demand2, Float64 capacity3, Float64 demand3, Float64 capacity4, Float64 demand4)
{
   bool b1LessThan2 = CDRatio::IsCDRatioLess(sense,capacity1,demand1,capacity2,demand2);
   bool b3LessThan4 = CDRatio::IsCDRatioLess(sense,capacity3,demand3,capacity4,demand4);
   // we now have it narrowed down to two cases

   int corner;
   Float64 cd;
   bool bLess = CDRatio::IsCDRatioLess(sense,b1LessThan2 ? capacity1 : capacity2, b1LessThan2 ? demand1 : demand2,b3LessThan4 ? capacity3 : capacity4,b3LessThan4 ? demand3 : demand4);
   if ( bLess )
   {
      if ( b1LessThan2 )
      {
         corner = 0; // c/d 1 is smallest
         cd = Compute(capacity1,demand1);
      }
      else
      {
         corner = 1; // c/d 2 is smallest
         cd = Compute(capacity2,demand2);
      }
   }
   else
   {
      if ( b3LessThan4 )
      {
         corner = 2; // c/d 3 is smallest
         cd = Compute(capacity3,demand3);
      }
      else
      {
         corner = 3; // c/d 4 is smallest
         cd = Compute(capacity4,demand4);
      }
   }

   return { cd,corner };
}
