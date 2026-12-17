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

#include <CoordGeom/CoordGeomExp.h>
#include <System/Exception.h>

namespace WBFL
{
   namespace COGO
   {
      /// Reasons for XCoordGeom
      enum class XCoordGeomReason
      {
         BadDirectionString,        ///< Direction::FromString was given text that isn't a direction
         InvalidDirection,          ///< A bearing's degrees, minutes or seconds are out of range
         InvalidAzimuth,            ///< An azimuth's degrees, minutes or seconds are out of range
         InvalidAngle,              ///< An angle's minutes or seconds are out of range (0 to less than 60)
         BadAngleString,            ///< Angle::FromString was given text that isn't an angle
         BadStation,                ///< Text that isn't a station, or stations that can't be compared (not normalized)
         InvalidIndex,              ///< An index is out of range
         InvalidArgument,           ///< An argument is out of range
         CubicSplinePoints,         ///< A cubic spline's points don't advance along it
         SpiralsOverlap,            ///< A compound curve's entry and exit spirals turn more than the curve
         SuperelevationTransition,  ///< A superelevation's transitions overlap
         StationEquationBack,       ///< A station equation's back station isn't after the previous equation's ahead station
         StationRange,              ///< A station is outside its station equation zone
         VerticalCurvePoints,       ///< A vertical curve's points or lengths don't make a curve
         SurfaceSlopeMismatch,      ///< Surface slopes can't be interpolated because one is fixed and the other isn't
         NoIntersection,            ///< The lines, curves or paths don't intersect
         CoincidentPoints,          ///< Points that must be apart are at the same place
         PointInCircle,             ///< A point that must be outside a circle (for a tangent) is on or inside it
         NoTangent,                 ///< Two circles don't have the requested tangents because they overlap or one is inside the other
         NotFound,                  ///< There is no item with the given ID; context: the ID
         RecursivePath              ///< A path in the model contains itself, directly or through its other paths; context: the path ID
      };

      /// @brief Coordinate geometry modeling exception
      class COORDGEOMCLASS XCoordGeom : public WBFL::System::XBaseT<XCoordGeom, XCoordGeomReason>
      {
      public:
         using Reason = XCoordGeomReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   }; // COGO
}; // WBFL

/// Throws XCoordGeom, e.g. THROW_COGO(InvalidIndex);
#define THROW_COGO(reason, ...) WBFL_THROW(WBFL::COGO::XCoordGeom, reason, __VA_ARGS__)
