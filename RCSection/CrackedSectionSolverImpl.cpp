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
#include "CrackedSectionSolverImpl.h"
#include "SolverLog.h"
#include <RCSection/XRCSection.h>
#include <algorithm>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

void CrackedSectionSolverImpl::SetSection(const std::shared_ptr<const IGeneralSection>& section)
{
   m_Section = section;
}

const std::shared_ptr<const IGeneralSection>& CrackedSectionSolverImpl::GetSection() const
{
   return m_Section;
}

void CrackedSectionSolverImpl::SetSlices(IndexType nSlices)
{
   PRECONDITION(0 < nSlices);
   m_nSlices = nSlices;
}

IndexType CrackedSectionSolverImpl::GetSlices() const
{
   return m_nSlices;
}

void CrackedSectionSolverImpl::SetSliceGrowthFactor(Float64 sliceGrowthFactor)
{
   PRECONDITION(0 <= sliceGrowthFactor);
   m_SliceGrowthFactor = sliceGrowthFactor;
}

Float64 CrackedSectionSolverImpl::GetSliceGrowthFactor() const
{
   return m_SliceGrowthFactor;
}

void CrackedSectionSolverImpl::SetTolerance(Float64 tolerance)
{
   PRECONDITION(0 <= tolerance);
   m_Tolerance = tolerance;
}

Float64 CrackedSectionSolverImpl::GetTolerance() const
{
   return m_Tolerance;
}

void CrackedSectionSolverImpl::SetMaxIterations(IndexType maxIter)
{
   PRECONDITION(0 < maxIter);
   m_MaxIter = maxIter;
}

IndexType CrackedSectionSolverImpl::GetMaxIterations() const
{
   return m_MaxIter;
}

CrackedSectionSolverImpl::Stiffness::Stiffness(const std::shared_ptr<const WBFL::Materials::StressStrainModel>& material)
{
   if (material)
   {
      E = material->GetModulusOfElasticity();

      // a material that has stress at its tension strain limit isn't cracked
      const Float64 max_strain = material->GetStrainLimits().second;
      Etension = IsZero(material->ComputeStress(max_strain).first) ? 0.0 : E;
   }
}

std::unique_ptr<CrackedSectionSolution> CrackedSectionSolverImpl::Solve(Float64 naAngle) const
{
   PRECONDITION_NOT_NULL(m_Section);

   SectionSlicer slicer;
   auto slices = slicer.CutSection(*m_Section, naAngle, m_nSlices, m_SliceGrowthFactor);
   std::sort(slices.begin(), slices.end(), [](const auto& a, const auto& b) {return b.Centroid.Y() < a.Centroid.Y(); });

   std::vector<std::pair<Stiffness, Stiffness>> stiffness; // foreground and background of each shape
   const IndexType nShapes = m_Section->GetShapeCount();
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      stiffness.emplace_back(Stiffness(m_Section->GetForegroundMaterial(shapeIdx)), Stiffness(m_Section->GetBackgroundMaterial(shapeIdx)));
   }

   // The neutral axis is at the centroid of the cracked section. Find it with the method of false position.
   Float64 Ylower = slicer.GetBottom();
   Float64 Yupper = slicer.GetTop();

   auto trial = AnalyzeSection(slicer, slices, stiffness, Ylower);
   Float64 result_lower = Ylower - trial.Centroid.Y();
   Float64 result = result_lower;

   trial = AnalyzeSection(slicer, slices, stiffness, Yupper);
   Float64 result_upper = Yupper - trial.Centroid.Y();

   int side = 0;
   IndexType iter = 0;
   for (iter = 0; iter < m_MaxIter; iter++)
   {
      if (IsZero(result, m_Tolerance) && IsZero(result_lower, m_Tolerance) && IsZero(result_upper, m_Tolerance))
         break; // converged

      const Float64 Y = (result_upper * Ylower - result_lower * Yupper) / (result_upper - result_lower);
      trial = AnalyzeSection(slicer, slices, stiffness, Y);
      result = Y - trial.Centroid.Y();
      WBFL_LOG(Category, Trace, _T("cracked section, iteration {}: neutral axis at {:.6f} in, centroid at {:.6f} in"), iter + 1, Inch(Y), Inch(trial.Centroid.Y()));

      if (0 < result * result_upper)
      {
         Yupper = Y;
         result_upper = result;
         if (side == -1) result_lower /= 2;
         side = -1;
      }
      else if (0 < result_lower * result)
      {
         Ylower = Y;
         result_lower = result;
         if (side == 1) result_upper /= 2;
         side = 1;
      }
      else
      {
         break;
      }
   }

   if (m_MaxIter <= iter)
   {
      THROW_RCSECTION(NotConverged, { {_T("analysis"), _T("cracked section")}, {_T("angle"), naAngle}, {_T("iterations"), iter}, {_T("tolerance"), m_Tolerance}, {_T("error"), result} });
   }

   WBFL_LOG(Category, Trace, _T("cracked section: direction {:.3f} deg, centroid ({:.6f}, {:.6f}) in, {} iterations"), Degrees(naAngle), Inch(trial.Centroid.X()), Inch(trial.Centroid.Y()), iter);

   return std::make_unique<CrackedSectionSolution>(trial.Centroid, std::move(trial.Slices));
}

CrackedSectionSolverImpl::Trial CrackedSectionSolverImpl::AnalyzeSection(const SectionSlicer& slicer, const std::vector<SectionSlicer::Slice>& slices, const std::vector<std::pair<Stiffness, Stiffness>>& stiffness, Float64 Yguess) const
{
   Trial trial;
   trial.Slices.reserve(slices.size() + stiffness.size());

   // first moment of area
   Float64 EA = 0;
   Float64 EAx = 0;
   Float64 EAy = 0;

   auto add = [&](const SectionSlicer::Slice& slice)
   {
      // Cracked material isn't there, so it isn't deducted where it's displaced by reinforcement:
      // steel counts as n*As in tension and as (n-1)*As in compression
      const bool bTension = slice.Centroid.Y() < Yguess;
      const auto& [fg, bg] = stiffness[slice.ShapeIdx];
      const Float64 Efg = bTension ? fg.Etension : fg.E;
      const Float64 Ebg = bTension ? bg.Etension : bg.E;

      const Float64 ea = (Efg - Ebg) * slice.Area;
      EA += ea;
      EAx += ea * slice.Centroid.X();
      EAy += ea * slice.Centroid.Y();

      WBFL_LOG(SliceCategory, Trace, _T("shape {}: area {:.4f} in2, centroid ({:.4f}, {:.4f}) in, {}, E = {:.2f} ksi less {:.2f} ksi"),
         slice.ShapeIdx, Inch2(slice.Area), Inch(slice.Centroid.X()), Inch(slice.Centroid.Y()), bTension ? _T("tension") : _T("compression"), KSI(Efg), KSI(Ebg));

      trial.Slices.emplace_back(std::make_unique<CrackedSectionSlice>(slice.ShapeIdx, slice.Shape, slice.Area, slice.Centroid, Efg, Ebg));
   };

   for (const auto& slice : slices)
   {
      if (slice.Spans(Yguess))
      {
         // the neutral axis passes through this slice: add the parts on each side of it
         if (auto top = slicer.Cut(slice.ShapeIdx, *slice.Shape, slice.Top, Yguess)) add(*top);
         if (auto bottom = slicer.Cut(slice.ShapeIdx, *slice.Shape, Yguess, slice.Bottom)) add(*bottom);
      }
      else
      {
         add(slice);
      }
   }

   if (!IsZero(EA))
   {
      trial.Centroid.Move(EAx / EA, EAy / EA);
   }

   return trial;
}
