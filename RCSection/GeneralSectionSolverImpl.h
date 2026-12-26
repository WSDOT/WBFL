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
#include <RCSection/GeneralSectionSlice.h>
#include <RCSection/GeneralSectionSolution.h>
#include <GeomModel/Line2d.h>
#include <GeomModel/Primitives.h>
#include "SectionSlicer.h"

namespace WBFL
{
   namespace RCSection
   {
      class GeneralSectionSolverImpl
      {
      public:
         void SetSection(const std::shared_ptr<const IGeneralSection>& section);
         const std::shared_ptr<const IGeneralSection>& GetSection() const;

         void SetSlices(IndexType nSlices);
         IndexType GetSlices() const;

         std::unique_ptr<GeneralSectionSolution> Solve(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;

      private:
         std::shared_ptr<const IGeneralSection> m_Section;
         IndexType m_nSlices{ 100 };

         // A slice with what's needed to find its stress
         struct Fiber
         {
            SectionSlicer::Slice Slice;
            WBFL::Geometry::Point2d Centroid; // in the coordinates of the section
            Float64 InitialStrain; // at the centroid
            Float64 Le; // elongation length (typically 1 unit, but can be different for unbonded reinforcement elements)
            std::shared_ptr<const WBFL::Materials::StressStrainModel> FgMaterial;
            std::shared_ptr<const WBFL::Materials::StressStrainModel> BgMaterial;
         };

         // The rotated shapes are kept from one solution to the next, because most analyses only move the neutral axis.
         // They are rotated again when the direction of the neutral axis changes.
         mutable bool m_bDecomposed{ false };
         mutable SectionSlicer m_Slicer;
         mutable Float64 m_Angle{ 0.0 }; // direction of the neutral axis when the shapes were rotated
         mutable WBFL::Geometry::Line2d m_NeutralAxis;
         struct RotatedShape
         {
            Fiber Whole; // used when the shape doesn't have to be cut
            Float64 Top; // elevations in slicing coordinates
            Float64 Bottom;
            std::vector<WBFL::Materials::StrainRange> FgRanges;
            std::vector<WBFL::Materials::StrainRange> BgRanges;
         };
         mutable std::vector<RotatedShape> m_Shapes;

         void RotateSection(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;

         /// Cuts the shapes into slices where the strain goes from one range of the material's stress-strain curve to the next.
         /// The number of slices in a range depends on how the stress varies.
         std::vector<Fiber> CutSection(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;

         /// Elevations, in slicing coordinates, where a shape is cut
         std::vector<Float64> GetCuts(const RotatedShape& shape, const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;
         WBFL::Geometry::Line2d GetNeutralAxis(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;
         IndexType GetSliceCount(WBFL::Materials::StressVariation variation) const;
         Fiber CreateFiber(SectionSlicer::Slice&& slice) const;
         std::unique_ptr<GeneralSectionSlice> AnalyzeFiber(const Fiber& fiber, const WBFL::Geometry::Plane3d& incrementalStrainPlane) const;
      };
   };
};
