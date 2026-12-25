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
#include "MomentCurvatureSolverImpl.h"
#include "SolverLog.h"
#include <RCSection/XRCSection.h>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

void MomentCurvatureSolverImpl::SetSection(const std::shared_ptr<const IGeneralSection>& section)
{
   m_CapacitySolver.SetSection(section);
}

const std::shared_ptr<const IGeneralSection>& MomentCurvatureSolverImpl::GetSection() const
{
   return m_CapacitySolver.GetSection();
}

void MomentCurvatureSolverImpl::SetSlices(IndexType nSlices)
{
   m_CapacitySolver.SetSlices(nSlices);
}

IndexType MomentCurvatureSolverImpl::GetSlices() const
{
   return m_CapacitySolver.GetSlices();
}

void MomentCurvatureSolverImpl::SetSliceGrowthFactor(Float64 sliceGrowthFactor)
{
   m_CapacitySolver.SetSliceGrowthFactor(sliceGrowthFactor);
}

Float64 MomentCurvatureSolverImpl::GetSliceGrowthFactor() const
{
   return m_CapacitySolver.GetSliceGrowthFactor();
}

void MomentCurvatureSolverImpl::SetTolerance(Float64 tolerance)
{
   m_CapacitySolver.SetTolerance(tolerance);
}

Float64 MomentCurvatureSolverImpl::GetTolerance() const
{
   return m_CapacitySolver.GetTolerance();
}

void MomentCurvatureSolverImpl::SetMaxIterations(IndexType maxIter)
{
   m_CapacitySolver.SetMaxIterations(maxIter);
}

IndexType MomentCurvatureSolverImpl::GetMaxIterations() const
{
   return m_CapacitySolver.GetMaxIterations();
}

void MomentCurvatureSolverImpl::SetInitialCurvatureStep(Float64 k)
{
   PRECONDITION(0 < k);
   m_kInitialStep = k;
}

Float64 MomentCurvatureSolverImpl::GetInitialCurvatureStep() const
{
   return m_kInitialStep;
}

std::unique_ptr<MomentCurvatureSolution> MomentCurvatureSolverImpl::Solve(Float64 Fz, Float64 angle) const
{
   auto solution = std::make_unique<MomentCurvatureSolution>();

   // Curvature is increased until a strain limit is exceeded. Then the step is halved and the analysis goes on from
   // the last good point, until the limit has been exceeded MAX_FAIL+1 times.
   // A section/material combination that never exceeds a strain limit has no other bound, so the number of steps is capped.
   constexpr Uint32 MAX_FAIL = 4;
   constexpr IndexType MAX_CURVATURE_STEPS = 10000;

   Uint32 nFail = 0;
   Float64 k = 0;
   for (IndexType nSteps = 1; nSteps < MAX_CURVATURE_STEPS; nSteps++)
   {
      auto capacity_solution = m_CapacitySolver.Solve(Fz, angle, k, 0.0, MomentCapacitySolver::SolutionMethod::FixedCurvature);
      const auto* general_solution = capacity_solution->GetGeneralSectionSolution();
      if (general_solution->GetSliceCount() == 0)
      {
         // the section has no capacity: the curve is the point (0,0)
         solution->AddPoint(std::move(capacity_solution));
         return solution;
      }

      if (general_solution->ExceededStrainLimits())
      {
         if (nFail == MAX_FAIL || k == 0) // if the axial force alone exceeds the limit, there are no points
         {
            WBFL_LOG(Category, Trace, _T("moment curvature: strain limit exceeded at a curvature of {:.8g} 1/in, {} points"), PerInch(k), solution->GetPointCount());
            return solution;
         }

         k -= GetCurvatureIncrement(nFail);
         nFail++;
      }
      else
      {
         solution->AddPoint(std::move(capacity_solution));
      }

      k += GetCurvatureIncrement(nFail);
   }

   THROW_RCSECTION(StrainLimitNotReached, { {_T("Fz"), Fz}, {_T("angle"), angle}, {_T("steps"), MAX_CURVATURE_STEPS}, {_T("curvature"), k} });
} // coverage: always throws

Float64 MomentCurvatureSolverImpl::GetCurvatureIncrement(Uint32 nFail) const
{
   return m_kInitialStep / pow(2., Float64(nFail));
}
