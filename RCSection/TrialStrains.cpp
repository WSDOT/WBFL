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
#include "TrialStrains.h"
#include <GeomModel/Line2d.h>

using namespace WBFL::RCSection;

TrialStrains::TrialStrains(const IGeneralSection& section, Float64 angle, Float64 k_or_ec, Float64 strainLocation, SolutionMethod solutionMethod) :
   m_SolutionMethod(solutionMethod), m_Angle(angle), m_FixedValue(k_or_ec), m_NormalX(-sin(angle)), m_NormalY(cos(angle))
{
   // Find the points of the section furthest from a line through (0,0) parallel to the neutral axis.
   // Shape::GetFurthestPoint gives the furthest point on the right side of a line. Compression is on the left side
   // of the neutral axis, so the line for compression is in the opposite direction.
   // The distance is less than zero if the entire shape is on the other side of the line.
   const WBFL::Geometry::Point2d origin(0, 0);
   const WBFL::Geometry::Line2d compression_side_line(origin, WBFL::Geometry::Vector2d(1.0, angle + M_PI));
   const WBFL::Geometry::Line2d tension_side_line(origin, WBFL::Geometry::Vector2d(1.0, angle));

   Float64 compression_distance = -Float64_Max;
   Float64 tension_distance = -Float64_Max;
   const IndexType nShapes = section.GetShapeCount();
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      const auto& shape = section.GetShape(shapeIdx);

      const auto [compression_point, dc] = shape.GetFurthestPoint(compression_side_line, WBFL::Geometry::Line2d::Side::Right);
      if (compression_distance < dc)
      {
         compression_distance = dc;
         m_ExtremeCompressionPoint = compression_point;
      }

      const auto [tension_point, dt] = shape.GetFurthestPoint(tension_side_line, WBFL::Geometry::Line2d::Side::Right);
      if (tension_distance < dt)
      {
         tension_distance = dt;
         m_ExtremeTensionPoint = tension_point;
      }
   }

   m_Depth = compression_distance + tension_distance;

   // for a fixed curvature the known point is (0,0)
   if (m_SolutionMethod == SolutionMethod::FixedCompressionStrain) m_KnownPoint = m_ExtremeCompressionPoint;
   else if (m_SolutionMethod == SolutionMethod::FixedTensionStrain) m_KnownPoint = m_ExtremeTensionPoint;
   else if (m_SolutionMethod == SolutionMethod::FixedStrain) m_KnownPoint.Move(0, strainLocation);
}

bool TrialStrains::IsCompressionTopOrLeft() const
{
   return IsZero(m_NormalY) ? m_NormalX < 0 : 0 < m_NormalY;
}

Float64 TrialStrains::GetCurvature(Float64 trial) const
{
   if (m_SolutionMethod == SolutionMethod::FixedCompressionStrain) return (trial - m_FixedValue) / m_Depth;
   if (m_SolutionMethod == SolutionMethod::FixedTensionStrain) return (m_FixedValue - trial) / m_Depth;
   return m_SolutionMethod == SolutionMethod::FixedStrain ? trial : m_FixedValue;
}

WBFL::Geometry::Plane3d TrialStrains::GetStrainPlane(Float64 trial) const
{
   const Float64 known_strain = (m_SolutionMethod == SolutionMethod::FixedCurvature ? trial : m_FixedValue);
   const Float64 curvature = GetCurvature(trial);

   // strain(x,y) = known strain - curvature*((x,y) - known point).normal, as a plane Ax + By - z + D = 0
   const Float64 A = -curvature * m_NormalX;
   const Float64 B = -curvature * m_NormalY;
   const Float64 D = known_strain - A * m_KnownPoint.X() - B * m_KnownPoint.Y();
   return WBFL::Geometry::Plane3d(A, B, -1.0, D);
}

Float64 TrialStrains::GetCurvature(const WBFL::Geometry::Plane3d& strainPlane) const
{
   return strainPlane.GetZ(0, 0) - strainPlane.GetZ(m_NormalX, m_NormalY);
}
