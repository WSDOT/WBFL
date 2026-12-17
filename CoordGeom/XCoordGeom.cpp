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

#include <CoordGeom/CoordGeomLib.h>
#include <CoordGeom/XCoordGeom.h>

using namespace WBFL::COGO;

std::_tstring XCoordGeom::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::BadDirectionString)       return _T("The text isn't a direction");
   if (reason == Reason::InvalidDirection)         return _T("The direction is out of range");
   if (reason == Reason::InvalidAzimuth)           return _T("The azimuth is out of range");
   if (reason == Reason::InvalidAngle)             return _T("The angle's minutes or seconds are out of range");
   if (reason == Reason::BadAngleString)           return _T("The text isn't an angle");
   if (reason == Reason::BadStation)               return _T("The station isn't valid");
   if (reason == Reason::InvalidIndex)             return _T("The index is out of range");
   if (reason == Reason::InvalidArgument)          return _T("An argument is out of range");
   if (reason == Reason::CubicSplinePoints)        return _T("The cubic spline's points aren't in order");
   if (reason == Reason::SpiralsOverlap)           return _T("The curve's spirals overlap");
   if (reason == Reason::SuperelevationTransition) return _T("The superelevation transitions overlap");
   if (reason == Reason::StationEquationBack)      return _T("The back station isn't after the previous station equation");
   if (reason == Reason::StationRange)             return _T("The station is outside its station equation zone");
   if (reason == Reason::VerticalCurvePoints)      return _T("The vertical curve isn't valid");
   if (reason == Reason::SurfaceSlopeMismatch)     return _T("The surface slopes can't be interpolated");
   if (reason == Reason::NoIntersection)           return _T("There is no intersection");
   if (reason == Reason::CoincidentPoints)         return _T("The points are at the same place");
   if (reason == Reason::PointInCircle)            return _T("The point is inside the circle");
   if (reason == Reason::NoTangent)                return _T("The circles overlap, or one is inside the other, so they don't have these tangents");
   if (reason == Reason::NotFound)                 return _T("There is no item with that ID");
   if (reason == Reason::RecursivePath)            return _T("The path contains itself");

   return XBaseT::GetReasonText();
}
