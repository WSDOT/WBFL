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

#include <RCSection/CrackedSectionSolution.h>
#include <RCSection/GeneralSection.h>
#include <GeomModel/Primitives.h>
#include "SectionSlicer.h"

namespace WBFL
{
   namespace RCSection
   {
      class CrackedSectionSolverImpl
      {
      public:
         void SetSection(const std::shared_ptr<const IGeneralSection>& section);
         const std::shared_ptr<const IGeneralSection>& GetSection() const;

         void SetSlices(IndexType nSlices);
         IndexType GetSlices() const;

         void SetSliceGrowthFactor(Float64 sliceGrowthFactor);
         Float64 GetSliceGrowthFactor() const;

         void SetTolerance(Float64 tolerance);
         Float64 GetTolerance() const;

         void SetMaxIterations(IndexType maxIter);
         IndexType GetMaxIterations() const;

         std::unique_ptr<CrackedSectionSolution> Solve(Float64 naAngle) const;

      private:
         std::shared_ptr<const IGeneralSection> m_Section;
         IndexType m_nSlices{ 100 };
         Float64 m_SliceGrowthFactor{ 1.0 }; // all slices are equal height
         IndexType m_MaxIter{ 50 };
         Float64 m_Tolerance{ 0.001 };

         // Centroid and slices of the section when it's cracked below a trial neutral axis
         struct Trial
         {
            WBFL::Geometry::Point2d Centroid;
            std::vector<std::unique_ptr<CrackedSectionSlice>> Slices;
         };

         // stiffness of a shape's materials on each side of the neutral axis
         struct Stiffness
         {
            Float64 E{ 0.0 }; // in compression
            Float64 Etension{ 0.0 }; // in tension: zero if the material doesn't carry tension
            explicit Stiffness(const std::shared_ptr<const WBFL::Materials::StressStrainModel>& material);
         };

         Trial AnalyzeSection(const SectionSlicer& slicer, const std::vector<SectionSlicer::Slice>& slices, const std::vector<std::pair<Stiffness, Stiffness>>& stiffness, Float64 Yguess) const;
      };
   };
};
