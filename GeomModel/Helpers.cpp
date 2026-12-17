///////////////////////////////////////////////////////////////////////
// GeomModel - Geometric Modeling of shapes and sections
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
#include <GeomModel/GeomModelLib.h>
#include "Helpers.h"
#include <MathEx.h>

using namespace WBFL::Geometry;

void WBFL::Geometry::GenerateFillet(std::vector<Point2d>& vPoints, Float64 cx, Float64 cy, Float64 r, Float64 startAngle, Float64 delta, IndexType nSpaces)
{
   if (IsZero(r))
   {
      vPoints.emplace_back(cx, cy);
   }
   else
   {
      Float64 dAngle = delta / nSpaces;
      for (IndexType i = 0; i <= nSpaces; i++)
      {
         Float64 x = cx + r * cos(startAngle + i * dAngle);
         Float64 y = cy + r * sin(startAngle + i * dAngle);

         vPoints.emplace_back(x, y);
      }
   }
}

Point2d WBFL::Geometry::GetLocatorPoint(const Rect2d& box, Shape::LocatorPoint lp)
{
   PRECONDITION(lp != Shape::LocatorPoint::HookPoint);
   Point2d pnt;
   switch(lp)
   {
   case Shape::LocatorPoint::TopLeft:
        pnt = box.TopLeft();
        break;

   case Shape::LocatorPoint::TopCenter:
        pnt = box.TopCenter();
        break;

   case Shape::LocatorPoint::TopRight:
        pnt = box.TopRight();
        break;

   case Shape::LocatorPoint::CenterLeft:
        pnt = box.LeftCenter();
        break;

   case Shape::LocatorPoint::CenterCenter:
        pnt = box.Center();
        break;

   case Shape::LocatorPoint::CenterRight:
        pnt = box.RightCenter();
        break;

   case Shape::LocatorPoint::BottomLeft:
        pnt = box.BottomLeft();
        break;

   case Shape::LocatorPoint::BottomCenter:
        pnt = box.BottomCenter();
        break;

   case Shape::LocatorPoint::BottomRight:
        pnt = box.BottomRight();
        break;

   default: // coverage: unreachable, every other locator point is handled
      CHECK(false); // coverage: unreachable
      break; // coverage: unreachable
   }

   return pnt;
}
