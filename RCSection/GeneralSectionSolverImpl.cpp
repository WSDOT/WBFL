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
#include <functional>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

namespace
{
   // Points closer than 0.01 mm are the same point when shapes are clipped, so a slice can't be shallower than that.
   // Slices at the strain limits can be almost that shallow. The internal force would jump when a limit gets closer to
   // the edge than this distance, and a very thin compression zone, which is all it takes for a little reinforcement, would be missed.
   constexpr Float64 MinSliceHeight = 0.0005; // of the slices a range is divided into
   constexpr Float64 MinLimitDistance = 0.00002; // from a strain limit to the edge of a shape or another limit
}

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

std::unique_ptr<GeneralSectionSolution> GeneralSectionSolverImpl::Solve(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   PRECONDITION_NOT_NULL(m_Section);

   if (m_Section->GetPrimaryShapeIndex() == INVALID_INDEX)
   {
      // the neutral axis is where the total strain of the primary shape is zero
      THROW_RCSECTION(NoPrimaryShape, { {_T("shapes"), m_Section->GetShapeCount()} });
   }

   RotateSection(incrementalStrainPlane);
   const auto fibers = CutSection(incrementalStrainPlane);

   // distance from the origin to the neutral axis, which is its elevation in slicing coordinates
   const Float64 Yna = m_NeutralAxis.GetImplicit().first;

   std::vector<std::unique_ptr<GeneralSectionSlice>> slices;
   slices.reserve(fibers.size());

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

   for (const auto& fiber : fibers)
   {
      slices.emplace_back(analyze(fiber));
   }

   if (IsZero(C)) cgC.Move(0, 0); else cgC /= C;
   if (IsZero(T)) cgT.Move(0, 0); else cgT /= T;

   WBFL_LOG(SliceCategory, Trace, _T("neutral axis: {:.4f} in from the origin, direction {:.3f} deg; {} slices: Fz = {:.4f} kip, Mx = {:.4f} kip-ft, My = {:.4f} kip-ft"),
      Inch(Yna), Degrees(m_Angle), slices.size(), Kip(Fz), KipFeet(Mx), KipFeet(My));

   auto solution = std::make_unique<GeneralSectionSolution>();
   solution->InitSolution(Fz, Mx, My, m_NeutralAxis, cgC, C, cgT, T, std::move(slices), bExceededStrainLimits);
   return solution;
}

void GeneralSectionSolverImpl::RotateSection(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   // NOTE: See Method of clipping the GeneralSection into analysis slices.docx in the Supporting Documents
   // folder for information about how this solver "slices" the section into slices parallel to a rotated
   // neutral axis

   const auto neutral_axis = GetNeutralAxis(incrementalStrainPlane);
   const bool bSameDirection = m_bDecomposed && WBFL::Geometry::GeometricOperations::SameDirection(m_NeutralAxis, neutral_axis);
   m_NeutralAxis = neutral_axis;
   if (bSameDirection)
   {
      return; // the shapes are already rotated to this direction
   }

   m_bDecomposed = false; // in case an exception is thrown
   m_Angle = m_NeutralAxis.GetExplicit().second.GetDirection();
   auto wholes = m_Slicer.RotateSection(*m_Section, m_Angle);

   m_Shapes.clear();
   m_Shapes.reserve(wholes.size());
   for (auto& whole : wholes)
   {
      const auto box = whole.Shape->GetBoundingBox();
      RotatedShape shape{ CreateFiber(std::move(whole)), box.Top(), box.Bottom() };
      if (shape.Whole.FgMaterial) shape.FgRanges = shape.Whole.FgMaterial->GetStrainRanges();
      if (shape.Whole.BgMaterial) shape.BgRanges = shape.Whole.BgMaterial->GetStrainRanges();
      m_Shapes.emplace_back(std::move(shape));
   }
   m_bDecomposed = true;
}

std::vector<GeneralSectionSolverImpl::Fiber> GeneralSectionSolverImpl::CutSection(const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   std::vector<Fiber> fibers;
   for (const auto& shape : m_Shapes)
   {
      const auto cuts = GetCuts(shape, incrementalStrainPlane);
      if (cuts.empty())
      {
         fibers.push_back(shape.Whole);
         continue;
      }

      const auto& whole = shape.Whole.Slice;
      Float64 top = shape.Top + 1.0; // off the shape, so nothing is missed
      for (size_t i = 0; i <= cuts.size(); i++)
      {
         const Float64 bottom = (i < cuts.size()) ? cuts[i] : shape.Bottom - 1.0;
         if (auto slice = m_Slicer.Cut(whole.ShapeIdx, *whole.Shape, top, bottom))
         {
            fibers.push_back(CreateFiber(std::move(*slice)));
         }
         top = bottom;
      }
   }

   // from the top of the section to the bottom
   std::sort(fibers.begin(), fibers.end(), [](const auto& a, const auto& b) {return b.Centroid.Y() < a.Centroid.Y(); });
   return fibers;
}

std::vector<Float64> GeneralSectionSolverImpl::GetCuts(const RotatedShape& shape, const WBFL::Geometry::Plane3d& incrementalStrainPlane) const
{
   // The strain varies linearly between the top and the bottom of the section
   const Float64 section_top = m_Slicer.GetTop();
   const Float64 section_bottom = m_Slicer.GetBottom();
   const auto initial_strain = m_Section->GetInitialStrain(shape.Whole.Slice.ShapeIdx);
   auto strain = [&](Float64 y)
   {
      WBFL::Geometry::Point2d point(shape.Whole.Slice.Centroid.X(), y);
      point.Rotate(0.0, 0.0, m_Angle);
      return incrementalStrainPlane.GetZ(point.X(), point.Y()) / shape.Whole.Le + (initial_strain ? initial_strain->GetZ(point.X(), point.Y()) : 0.0);
   };
   const Float64 top_strain = strain(section_top);
   const Float64 bottom_strain = strain(section_bottom);
   if (top_strain == bottom_strain)
   {
      return {}; // same stress everywhere
   }
   const Float64 least_strain = Min(top_strain, bottom_strain);
   const Float64 greatest_strain = Max(top_strain, bottom_strain);
   auto elevation = [&](Float64 e) {return section_top + (section_bottom - section_top) * (e - top_strain) / (bottom_strain - top_strain); };

   std::vector<Float64> cuts;
   auto add_cut = [&](Float64 y, Float64 distance)
   {
      if (shape.Bottom + distance < y && y < shape.Top - distance) cuts.push_back(y);
   };

   // where the strain goes from one range to the next
   for (const auto* ranges : { &shape.FgRanges, &shape.BgRanges })
   {
      for (const auto& range : *ranges)
      {
         if (least_strain < range.Max && range.Max < greatest_strain) add_cut(elevation(range.Max), MinLimitDistance);
      }
   }
   const size_t nLimits = cuts.size();

   // Slices within the ranges. These cuts are for the whole depth of the section, so they move steadily with the
   // strain and a small shape, such as a bar, isn't cut into tiny pieces. The background material matters as much as the
   // foreground material. A void, for example, has no material of its own and takes away the force of the concrete it's in.
   for (const auto* ranges : { &shape.FgRanges, &shape.BgRanges })
   {
      for (const auto& range : *ranges)
      {
         const Float64 start = Max(range.Min, least_strain);
         const Float64 end = Min(range.Max, greatest_strain);
         if (end <= start) continue; // the strain doesn't get to this range

         const Float64 y1 = elevation(start);
         const Float64 y2 = elevation(end);
         const auto max_slices = Max((IndexType)1, (IndexType)(fabs(y2 - y1) / MinSliceHeight));
         const auto nSlices = Min(max_slices, GetSliceCount(range.Variation));
         for (IndexType i = 1; i < nSlices; i++)
         {
            add_cut(y1 + (y2 - y1) * (Float64)i / (Float64)nSlices, MinLimitDistance);
         }
      }
   }

   // a cut that's too close to a limit is left out, the limits stay
   std::vector<Float64> limits(cuts.begin(), cuts.begin() + nLimits);
   std::sort(limits.begin(), limits.end(), std::greater<>());
   limits.erase(std::unique(limits.begin(), limits.end(), [](auto a, auto b) {return fabs(a - b) < MinLimitDistance; }), limits.end());
   std::vector<Float64> result(limits);
   for (size_t i = nLimits; i < cuts.size(); i++)
   {
      const Float64 y = cuts[i];
      if (std::none_of(limits.begin(), limits.end(), [y](auto limit) {return fabs(limit - y) < MinLimitDistance; })) result.push_back(y);
   }
   std::sort(result.begin(), result.end(), std::greater<>());
   return result;
}

IndexType GeneralSectionSolverImpl::GetSliceCount(WBFL::Materials::StressVariation variation) const
{
   switch (variation)
   {
   case WBFL::Materials::StressVariation::None:
   case WBFL::Materials::StressVariation::Constant:
      return 1; // the force and its location are exact

   default: // the force is exact if the stress is linear, but it takes slices to locate it
      return m_nSlices;
   }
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
