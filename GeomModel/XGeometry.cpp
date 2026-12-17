///////////////////////////////////////////////////////////////////////
// Geometry - Modeling of geometric primitives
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
#include <GeomModel/XGeometry.h>

using namespace WBFL::Geometry;

std::_tstring XGeometry::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::InvalidArgument)    return _T("An argument is out of range");
   if (reason == Reason::InvalidIndex)       return _T("The index is out of range");
   if (reason == Reason::CoincidentPoints)   return _T("The points are at the same place");
   if (reason == Reason::ColinearLines)      return _T("The lines are colinear");
   if (reason == Reason::InvalidRadius)      return _T("The radius is negative");
   if (reason == Reason::InvalidMidOrdinate) return _T("The mid-ordinate isn't between 0 and twice the radius");
   if (reason == Reason::InvalidShape)       return _T("The shape can't be used here");
   if (reason == Reason::InvalidDimension)   return _T("A dimension of the shape is out of range");
   if (reason == Reason::ZeroMagnitude)      return _T("The vector has zero length");
   if (reason == Reason::NoSolutions)        return _T("There is no solution");
   if (reason == Reason::NotNormalized)      return _T("The rectangle isn't normalized");

   return XBaseT::GetReasonText();
}
