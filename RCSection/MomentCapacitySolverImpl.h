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

#include <RCSection/CapacityLimit.h>
#include <RCSection/GeneralSectionSolution.h>
#include <RCSection/GeneralSectionSolver.h>
#include <RCSection/MomentCapacitySolution.h>
#include <RCSection/MomentCapacitySolver.h>
#include <optional>

namespace WBFL
{
   namespace RCSection
   {
      class TrialStrains;

      class MomentCapacitySolverImpl
      {
      public:
         void SetSection(const std::shared_ptr<const IGeneralSection>& section);
         const std::shared_ptr<const IGeneralSection>& GetSection() const;

         void SetSlices(IndexType nSlices);
         IndexType GetSlices() const;

         void SetTolerance(Float64 tolerance);
         Float64 GetTolerance() const;

         void SetMaxIterations(IndexType maxIter);
         IndexType GetMaxIterations() const;

         std::unique_ptr<MomentCapacitySolution> Solve(Float64 Fz, Float64 angle, Float64 k_or_ec, Float64 strainLocation, MomentCapacitySolver::SolutionMethod solutionMethod) const;

         WBFL::Geometry::Point2d GetPlasticCentroid() const;

         const CapacityLimit& GetCompressionLimit() const;
         const CapacityLimit& GetTensionLimit() const;

      private:
         GeneralSectionSolver m_GeneralSolver;
         Float64 m_AxialTolerance{ 0.01 };
         IndexType m_MaxIter{ 100 };

         // The section uniformly strained to its strain limits. These don't depend on the number of slices.
         mutable bool m_bUpdateLimits{ true };
         mutable CapacityLimit m_TensionCapacityLimit;
         mutable CapacityLimit m_CompressionCapacityLimit;
         mutable std::unique_ptr<GeneralSectionSolution> m_TensionSolution;
         mutable std::unique_ptr<GeneralSectionSolution> m_CompressionSolution;
         void UpdateLimits() const;

         // Results for a trial value; see TrialStrains
         struct Trial
         {
            Float64 Value;
            Float64 Error; // out of balance axial force
            WBFL::Geometry::Plane3d StrainPlane;
            std::unique_ptr<GeneralSectionSolution> Solution;
         };

         // Two trials with the solution between them
         struct Bracket
         {
            Trial Lower;
            Trial Upper;
         };

         Trial AnalyzeTrial(const TrialStrains& strains, Float64 trial, Float64 Fz) const;
         Bracket FindBracket(const TrialStrains& strains, Float64 Fz) const;
         std::optional<Bracket> FindStrainBracket(const TrialStrains& strains, Float64 Fz) const;
         Bracket FindBracketBeforeForcesVanish(const TrialStrains& strains, Float64 start, Bracket&& bracket) const;
         bool HasInternalForce(const Trial& trial) const;
         std::optional<Bracket> FindCurvatureBracket(const TrialStrains& strains, Float64 Fz) const;
         std::unique_ptr<MomentCapacitySolution> AnalyzeSection(const TrialStrains& strains, Float64 Fz) const;
         std::unique_ptr<MomentCapacitySolution> CreateSolution(const TrialStrains& strains, const WBFL::Geometry::Plane3d& strainPlane, Float64 curvature, std::unique_ptr<GeneralSectionSolution>&& solution) const;
      };
   };
};
