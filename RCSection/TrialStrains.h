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

#include <RCSection/GeneralSection.h>
#include <RCSection/MomentCapacitySolver.h>
#include <GeomModel/Plane3d.h>
#include <GeomModel/Primitives.h>

namespace WBFL
{
   namespace RCSection
   {
      /// The incremental strain planes that are tried in a moment capacity analysis.
      ///
      /// Every trial has a point where the strain is known and a curvature:
      ///
      ///    strain = known strain - curvature * distance
      ///
      /// where distance is measured from the known point, perpendicular to the neutral axis, towards the compression side.
      /// The solution method determines what is known and what is varied:
      ///
      /// | Method                 | Known point              | Known strain | Trial value                            | Curvature
      /// |------------------------|--------------------------|--------------|----------------------------------------|----------
      /// | FixedCurvature         | (0,0)                    | trial value  | strain at (0,0)                        | given
      /// | FixedCompressionStrain | extreme compression point| given        | strain at the extreme tension point    | from the two strains
      /// | FixedTensionStrain     | extreme tension point    | given        | strain at the extreme compression point| from the two strains
      /// | FixedStrain            | (0,strainLocation)       | given        | curvature                              | trial value
      class TrialStrains
      {
      public:
         using SolutionMethod = MomentCapacitySolver::SolutionMethod;

         TrialStrains(const IGeneralSection& section, Float64 angle, Float64 k_or_ec, Float64 strainLocation, SolutionMethod solutionMethod);

         SolutionMethod GetSolutionMethod() const { return m_SolutionMethod; }
         Float64 GetAngle() const { return m_Angle; }

         /// Returns true if the compression side is up or, for a vertical neutral axis, to the left
         bool IsCompressionTopOrLeft() const;

         /// Curvature or strain that's held fixed
         Float64 GetFixedValue() const { return m_FixedValue; }

         /// Location on the section that is furthest from the neutral axis on the compression and tension sides
         const WBFL::Geometry::Point2d& GetExtremeCompressionPoint() const { return m_ExtremeCompressionPoint; }
         const WBFL::Geometry::Point2d& GetExtremeTensionPoint() const { return m_ExtremeTensionPoint; }

         /// Depth of the section, perpendicular to the neutral axis
         Float64 GetDepth() const { return m_Depth; }

         /// Curvature of the incremental strain plane for a trial value
         Float64 GetCurvature(Float64 trial) const;

         /// Incremental strain plane for a trial value
         WBFL::Geometry::Plane3d GetStrainPlane(Float64 trial) const;

         /// Curvature of a strain plane
         Float64 GetCurvature(const WBFL::Geometry::Plane3d& strainPlane) const;

      private:
         SolutionMethod m_SolutionMethod;
         Float64 m_Angle;
         Float64 m_FixedValue;
         Float64 m_NormalX, m_NormalY; // unit vector perpendicular to the neutral axis, towards the compression side
         WBFL::Geometry::Point2d m_KnownPoint; // where the strain is known
         WBFL::Geometry::Point2d m_ExtremeCompressionPoint;
         WBFL::Geometry::Point2d m_ExtremeTensionPoint;
         Float64 m_Depth;
      };
   };
};
