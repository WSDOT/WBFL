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
#include "GeneralSectionSolverImpl.h"
#include "SolverLog.h"
#include <RCSection/XRCSection.h>
#include <GeomModel/GeomOp2d.h>
#include <algorithm>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

void GeneralSectionSolverImpl::SetSection(const std::shared_ptr<const IGeneralSection>& section)
{
   m_Section = section;
   m_bDecomposed = false;
}

const std::shared_ptr<const IGeneralSection>& GeneralSectionSolverImpl::GetSection() const
{
   return m_Section;
}

void GeneralSectionSolverImpl::SetSlices(IndexType nSlices)
{
   PRECONDITION(0 < nSlices);
   if (m_nSlices != nSlices)
   {
      m_nSlices = nSlices;
      m_bDecomposed = false;
   }
}

IndexType GeneralSectionSolverImpl::GetSlices() const
{
   return m_nSlices;
}

void GeneralSectionSolverImpl::SetSliceGrowthFactor(Float64 sliceGrowthFactor)
{
   PRECONDITION(0 <= sliceGrowthFactor);
   if (m_SliceGrowthFactor != sliceGrowthFactor)
   {
      m_SliceGrowthFactor = sliceGrowthFactor;
      m_bDecomposed = false;
   }
}

Float64 GeneralSectionSolverImpl::GetSliceGrowthFactor() const
{
   return m_SliceGrowthFactor;
}

std::unique_ptr<GeneralSectionSolution> GeneralSectionSolverImpl::Solve(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   PRECONDITION_NOT_NULL(m_Section);

   if (m_Section->GetPrimaryShapeIndex() == INVALID_INDEX)
   {
      // the neutral axis is where the total strain of the primary shape is zero
      THROW_RCSECTION(NoPrimaryShape, { {_T("shapes"), m_Section->GetShapeCount()} });
   }

   DecomposeSection(incrementalStrainPlane);

   // distance from the origin to the neutral axis, which is its elevation in slicing coordinates
   const Float64 Yna = m_NeutralAxis.GetImplicit().first;

   std::vector<std::unique_ptr<GeneralSectionSlice>> slices;
   slices.reserve(m_Fibers.size() + m_Section->GetShapeCount());

   Float64 C = 0;
   Float64 T = 0;
   WBFL::Geometry::Point2d cgC; // force times location until all slices are added up
   WBFL::Geometry::Point2d cgT;
   Float64 Fz = 0;
   Float64 Mx = 0;
   Float64 My = 0;
   bool bExceededStrainLimits = false;

   auto analyze = [&](const Fiber& fiber)
   {
      auto slice = AnalyzeFiber(fiber, incrementalStrainPlane);

      const auto [Xcg, Ycg] = fiber.Centroid.GetLocation();
      const Float64 P = slice->GetArea() * (slice->GetForegroundStress() - slice->GetBackgroundStress());
      if (P < 0)
      {
         C += P;
         cgC.Offset(P * Xcg, P * Ycg);
      }
      else
      {
         T += P;
         cgT.Offset(P * Xcg, P * Ycg);
      }

      Fz += P;
      Mx += P * Ycg;
      My -= P * Xcg;
      bExceededStrainLimits |= slice->ExceededStrainLimit();
      return slice;
   };

   for (const auto& fiber : m_Fibers)
   {
      if (fiber.Slice.Spans(Yna))
      {
         // the neutral axis passes through this slice: analyze the parts on each side of it
         std::unique_ptr<GeneralSectionSlice> top_slice, bottom_slice;
         if (auto top = m_Slicer.Cut(fiber.Slice.ShapeIdx, *fiber.Slice.Shape, fiber.Slice.Top, Yna)) top_slice = analyze(CreateFiber(std::move(*top)));
         if (auto bottom = m_Slicer.Cut(fiber.Slice.ShapeIdx, *fiber.Slice.Shape, Yna, fiber.Slice.Bottom)) bottom_slice = analyze(CreateFiber(std::move(*bottom)));

         // slices are listed from the top of the section to the bottom
         if (PI_OVER_2 <= m_Angle && m_Angle < 3 * PI_OVER_2) std::swap(top_slice, bottom_slice);
         if (top_slice) slices.emplace_back(std::move(top_slice));
         if (bottom_slice) slices.emplace_back(std::move(bottom_slice));
      }
      else
      {
         slices.emplace_back(analyze(fiber));
      }
   }

   if (IsZero(C)) cgC.Move(0, 0); else cgC /= C;
   if (IsZero(T)) cgT.Move(0, 0); else cgT /= T;

   WBFL_LOG(SliceCategory, Trace, _T("neutral axis: {:.4f} in from the origin, direction {:.3f} deg; {} slices: Fz = {:.4f} kip, Mx = {:.4f} kip-ft, My = {:.4f} kip-ft"),
      Inch(Yna), Degrees(m_Angle), slices.size(), Kip(Fz), KipFeet(Mx), KipFeet(My));

   auto solution = std::make_unique<GeneralSectionSolution>();
   solution->InitSolution(Fz, Mx, My, m_NeutralAxis, cgC, C, cgT, T, std::move(slices), bExceededStrainLimits);
   return solution;
}

void GeneralSectionSolverImpl::DecomposeSection(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   // NOTE: See Method of clipping the GeneralSection into analysis slices.docx in the Supporting Documents
   // folder for information about how this solver "slices" the section into slices parallel to a rotated
   // neutral axis

   const auto neutral_axis = GetNeutralAxis(incrementalStrainPlane);
   const bool bSameDirection = m_bDecomposed && WBFL::Geometry::GeometricOperations::SameDirection(m_NeutralAxis, neutral_axis);
   m_NeutralAxis = neutral_axis;
   if (bSameDirection)
   {
      return; // the slices are parallel to the neutral axis
   }

   m_bDecomposed = false; // in case an exception is thrown
   m_Angle = m_NeutralAxis.GetExplicit().second.GetDirection();
   auto slices = m_Slicer.CutSection(*m_Section, m_Angle, m_nSlices, m_SliceGrowthFactor);

   m_Fibers.clear();
   m_Fibers.reserve(slices.size());
   for (auto& slice : slices)
   {
      m_Fibers.emplace_back(CreateFiber(std::move(slice)));
   }

   // from the top of the section to the bottom
   std::sort(m_Fibers.begin(), m_Fibers.end(), [](const auto& a, const auto& b) {return b.Centroid.Y() < a.Centroid.Y(); });
   m_bDecomposed = true;
}

WBFL::Geometry::Line2d GeneralSectionSolverImpl::GetNeutralAxis(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   // The total strain of the primary shape is strain(x,y) = e0 + gx*x + gy*y
   const IndexType primaryShapeIdx = m_Section->GetPrimaryShapeIndex();
   const auto initial_strain = m_Section->GetInitialStrain(primaryShapeIdx);
   const Float64 Le = m_Section->GetElongationLength(primaryShapeIdx);
   auto strain = [&](Float64 x, Float64 y) {return incrementalStrainPlane.GetZ(x, y) / Le + (initial_strain ? initial_strain->GetZ(x, y) : 0.0); };

   constexpr Float64 D = 100;
   const Float64 e0 = strain(0, 0);
   Float64 gx = (strain(D, 0) - strain(-D, 0)) / (2 * D);
   Float64 gy = (strain(0, D) - strain(0, -D)) / (2 * D);
   const Float64 g = std::hypot(gx, gy);

   constexpr Float64 min_gradient = 1.0e-10;
   if (g < min_gradient)
   {
      // The strain is uniform, so there's no neutral axis and any direction will do. Use a line that's off the
      // section, with the section on its left side for compression and on its right side for tension.
      constexpr Float64 far_away = 1000;
      WBFL::Geometry::Line2d line(WBFL::Geometry::Point2d(-far_away, -far_away), WBFL::Geometry::Point2d(far_away, -far_away));
      if (0 < e0) line.Reverse();
      return line;
   }

   // round-off in one direction must not turn an axis that's horizontal or vertical
   constexpr Float64 round_off = 1.0e-10;
   if (fabs(gx) < round_off * g) gx = 0.0;
   if (fabs(gy) < round_off * g) gy = 0.0;

   // Strain decreases to the left of the neutral axis (compression is on the left side), so the line's normal,
   // which points to its left, is opposite to the gradient. The distance to the line along the normal is e0/g.
   return WBFL::Geometry::Line2d(e0 / g, WBFL::Geometry::Vector2d(WBFL::Geometry::Size2d(-gx / g, -gy / g)));
}

GeneralSectionSolverImpl::Fiber GeneralSectionSolverImpl::CreateFiber(SectionSlicer::Slice&& slice) const
{
   const IndexType shapeIdx = slice.ShapeIdx;

   Fiber fiber;
   fiber.Centroid = slice.Centroid;
   fiber.Centroid.Rotate(0.0, 0.0, m_Angle);
   fiber.Slice = std::move(slice);

   const auto initial_strain = m_Section->GetInitialStrain(shapeIdx);
   fiber.InitialStrain = initial_strain ? initial_strain->GetZ(fiber.Centroid.X(), fiber.Centroid.Y()) : 0.0;
   fiber.Le = m_Section->GetElongationLength(shapeIdx);
   fiber.FgMaterial = m_Section->GetForegroundMaterial(shapeIdx);
   fiber.BgMaterial = m_Section->GetBackgroundMaterial(shapeIdx);
   return fiber;
}

std::unique_ptr<GeneralSectionSlice> GeneralSectionSolverImpl::AnalyzeFiber(const Fiber& fiber, const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   const Float64 incremental_strain = incrementalStrainPlane.GetZ(fiber.Centroid.X(), fiber.Centroid.Y()) / fiber.Le;
   const Float64 total_strain = incremental_strain + fiber.InitialStrain;

   Float64 fg_stress = 0;
   bool bExceededStrainLimit = false;
   if (fiber.FgMaterial)
   {
      const auto [stress, bStrainWithinLimits] = fiber.FgMaterial->ComputeStress(total_strain);
      fg_stress = stress;
      bExceededStrainLimit = !bStrainWithinLimits;
   }

   Float64 bg_stress = 0;
   if (fiber.BgMaterial)
   {
      // it doesn't matter if the strain limit of the background material is exceeded because it doesn't really exist
      bg_stress = fiber.BgMaterial->ComputeStress(total_strain).first;
   }

   const auto& slice = fiber.Slice;
   WBFL_LOG(SliceCategory, Trace, _T("shape {}: area {:.4f} in2, centroid ({:.4f}, {:.4f}) in, strain {:.8f} initial {:.8f} total, stress {:.4f} ksi ({}) less {:.4f} ksi ({}), force {:.4f} kip{}"),
      slice.ShapeIdx, Inch2(slice.Area), Inch(fiber.Centroid.X()), Inch(fiber.Centroid.Y()), fiber.InitialStrain, total_strain,
      KSI(fg_stress), fiber.FgMaterial ? fiber.FgMaterial->GetName() : std::_tstring(_T("void")),
      KSI(bg_stress), fiber.BgMaterial ? fiber.BgMaterial->GetName() : std::_tstring(_T("none")),
      Kip(slice.Area * (fg_stress - bg_stress)), bExceededStrainLimit ? _T(", strain limit exceeded") : _T(""));

   return std::make_unique<GeneralSectionSlice>(slice.ShapeIdx, slice.Shape, slice.Area, fiber.Centroid, fiber.InitialStrain, incremental_strain, total_strain,
      fg_stress, bg_stress, fiber.FgMaterial, fiber.BgMaterial, bExceededStrainLimit);
}
