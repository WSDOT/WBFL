///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <GenericBridgeModel/GenericBridgeModelLib.h>
#include <GenericBridgeModel/AlternativeTensileStress.h>
#include "TensionStressModel.h"

#include <GeomModel/Line2d.h>
#include <GeomModel/Plane3d.h>
#include <GeomModel/ShapeProperties.h>
#include <LRFD/Rebar.h>
#include <RCSection/GeneralSection.h>
#include <RCSection/GeneralSectionSolver.h>
#include <algorithm>
#include <array>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::Line2d;
using WBFL::Geometry::Plane3d;

namespace
{
   enum class TensionZone { None, Top, Bottom, EntireSection };

   TensionZone FindTensionZone(const AlternativeTensileStressInput& input)
   {
      const std::array<Float64, 4> stresses{ input.pntTopLeft.Z(), input.pntTopRight.Z(), input.pntBottomLeft.Z(), input.pntBottomRight.Z() };
      const auto is_tension = [](Float64 f) { return ::IsLT(0.0, f); };
      if (std::ranges::none_of(stresses, is_tension)) return TensionZone::None;
      if (std::ranges::all_of(stresses, is_tension)) return TensionZone::EntireSection;
      return is_tension(stresses[0]) || is_tension(stresses[1]) ? TensionZone::Top : TensionZone::Bottom;
   }

   // The line where the stress is zero, in centroid coordinates
   struct NeutralAxis
   {
      WBFL::Geometry::Point2d Start; // on the left side of the girder, or at the top if it is vertical
      WBFL::Geometry::Point2d End;
      Float64 Slope;
      Float64 Y; // at the center line of the girder
   };

   NeutralAxis FindNeutralAxis(const AlternativeTensileStressInput& input, const Plane3d& stressPlane)
   {
      const auto [A, B, C, D] = stressPlane.GetConstants(); // Ax + By + Cz + D = 0
      if (IsZero(B) && !IsZero(A)) // the stress varies across the width only
      {
         const Float64 x = stressPlane.GetX(0.0, 0.0);
         // it doesn't cross the center line, so the elevation of the centroid is used
         return { { x, input.pntTopLeft.Y() }, { x, input.pntBottomLeft.Y() }, Float64_Max, 0.0 };
      }

      // there isn't a neutral axis if the stress is uniform
      const auto get_elevation = [&](Float64 x) { return IsZero(B) ? 0.0 : stressPlane.GetY(x, 0.0); };
      const Float64 x1 = input.pntTopLeft.X();
      const Float64 x2 = input.pntTopRight.X();
      const Float64 y1 = get_elevation(x1);
      const Float64 y2 = get_elevation(x2);
      const Float64 slope = (y2 - y1) / (x2 - x1);
      const Float64 m = IsZero(slope) ? 0.0 : slope;
      return { { x1, y1 }, { x2, y2 }, m, y1 - m * x1 };
   }

   // The part of the shape that is in tension. nullptr if there is none.
   std::shared_ptr<const WBFL::Geometry::Shape> CreateTensionArea(const AlternativeTensileStressInput& input, const Plane3d& stressPlane, const NeutralAxis& neutralAxis)
   {
      Line2d line(neutralAxis.Start, neutralAxis.End);

      // the part on the left side of the line is clipped away, so tension must be on the right. evaluate the stress at a point on the left
      constexpr Float64 offset = 10;
      const auto normal = line.GetImplicit().second; // points to the left hand side of the line
      if (0 < stressPlane.GetZ(neutralAxis.Start.X() + offset * normal.X(), neutralAxis.Start.Y() + offset * normal.Y())) line.Reverse();

      // the stresses at the corners are for a girder without chamfers in the flanges. if there is only tension
      // in a corner that is cut off by a chamfer, nothing is left
      return input.shape->CreateClippedShape(line, Line2d::Side::Left);
   }

   // The cross section isn't a simple rectangle, as suggested in LRFD C5.9.2.3.1b, so the stress is integrated numerically. The solver for general sections
   // does this for a plane of strains and a stress-strain model. Use the plane of stresses with a material that has a stress equal to its strain.
   std::shared_ptr<const WBFL::RCSection::GeneralSectionSolution> IntegrateStress(const std::shared_ptr<const WBFL::Geometry::Shape>& tensionArea, const Plane3d& stressPlane)
   {
      auto section = std::make_shared<WBFL::RCSection::GeneralSection>();
      section->AddShape(_T("Tension Area"), tensionArea, std::make_shared<TensionStressModel>(), nullptr, nullptr, 1.0, true);

      WBFL::RCSection::GeneralSectionSolver solver;
      solver.SetSlices(5); // it is only the part in tension, so many slices aren't needed
      solver.SetSection(section);
      return solver.Solve(stressPlane);
   }

   // Area of a bar, reduced if it isn't fully developed
   Float64 CalculateEffectiveArea(const AlternativeTensileStressInput& input, const RebarInSection& bar)
   {
      const Float64 Ab = bar.Rebar->GetNominalArea();
      if (!input.bAdjustForDevelopmentLength) return Ab;
      const auto details = WBFL::LRFD::Rebar::GetRebarDevelopmentLengthDetails(bar.Rebar->GetRebar().GetSize(), Ab, bar.Rebar->GetNominalDiameter(), input.fy, input.concreteType, input.fc, input.bHasFct, input.Fct, input.density, 0.0, false, true);
      return Ab * (std::min)((std::min)(bar.LeftExtension, bar.RightExtension) / details.ld, 1.0);
   }

   // Returns true if the bar is near the face in tension and has so little cover that it always counts
   bool IsWithinCover(const AlternativeTensileStressInput& input, const RebarInSection& bar, TensionZone zone)
   {
      const Float64 height = input.pntTopLeft.Y() - input.pntBottomLeft.Y();
      const Float64 y = bar.Location.Y();
      const Float64 radius = bar.Rebar->GetNominalDiameter() / 2;
      const bool isNearTop = fabs(y) < height / 2;
      if (isNearTop && zone == TensionZone::Top) return -y - radius <= input.MaxCoverToUseHigherTensionStressLimit;
      if (!isNearTop && zone == TensionZone::Bottom) return height + y - radius <= input.MaxCoverToUseHigherTensionStressLimit;
      return false;
   }

   Float64 CalculateProvidedReinforcement(const AlternativeTensileStressInput& input, TensionZone zone, const Plane3d& stressPlane)
   {
      Float64 As = 0.0;
      for (const auto& bar : input.rebarSection)
      {
         CHECK(IsEqual(bar.Rebar->GetYieldStrength(), input.fy));
         const bool isInTension = zone == TensionZone::EntireSection || IsWithinCover(input, bar, zone) || ::IsLE(0.0, stressPlane.GetZ(bar.Location.X(), bar.Location.Y() + input.Ytg));
         if (isInTension) As += CalculateEffectiveArea(input, bar);
      }
      return As;
   }
}

Float64 AlternativeTensileStressInput::GetAllowableBarStress() const
{
   const Float64 fs = bLimitBarStress ? (std::min)(0.5 * fy, fsMax) : 0.5 * fy; // LRFD 5.9.2.3.1b (pre2017: 5.9.4.1.2)
   PRECONDITIONX(0.0 < fs, _T("The bars need a yield strength and a stress limit"));
   return fs;
}

Float64 ConcreteTensionStressLimit::CalculateRequiredConcreteStrength(Float64 f) const
{
   if (f <= 0.0) return 0.0;
   // a stress equal to the maximum is OK, as it is in the checks of the stress
   if (Coefficient <= 0.0 || (MaxStress.has_value() && ::IsLT(*MaxStress, f))) return NoStrengthIsEnough;
   return pow(f / Coefficient, 2); // f = Coefficient*sqrt(f'c)
}

bool AlternativeTensileStressRequirements::CanUseHigherTensionStressLimit() const
{
   return bIsAdequateRebar && 0.0 <= AsRequired; // AsRequired is -1 if the entire section is in compression
}

Float64 AlternativeTensileStressRequirements::CalculateRequiredConcreteStrength(Float64 f, const ConcreteTensionStressLimit& limit, const ConcreteTensionStressLimit& higherLimit) const
{
   return (CanUseHigherTensionStressLimit() ? higherLimit : limit).CalculateRequiredConcreteStrength(f);
}

AlternativeTensileStressRequirements WBFL::GenericBridgeTools::CalculateAlternativeTensileStressRequirements(const AlternativeTensileStressInput& input)
{
   AlternativeTensileStressRequirements result{ input };
   const Float64 allowableBarStress = input.GetAllowableBarStress();
   const auto zone = FindTensionZone(input);
   const Plane3d stressPlane(input.pntTopLeft, input.pntTopRight, input.pntBottomLeft);

   const bool isStressed = !(IsZero(input.pntTopLeft.Z()) && IsZero(input.pntTopRight.Z()) && IsZero(input.pntBottomLeft.Z()) && IsZero(input.pntBottomRight.Z()));
   const auto neutralAxis = isStressed ? FindNeutralAxis(input, stressPlane) : NeutralAxis{ {}, {}, 0.0, input.Ytg };
   result.NAslope = neutralAxis.Slope;
   result.Yna = neutralAxis.Y - input.Ytg;

   if (zone == TensionZone::None)
   {
      result.AsRequired = -1;
      result.bIsAdequateRebar = true;
      return result;
   }

   PRECONDITION_NOT_NULL(input.shape);
   result.tensionArea = zone == TensionZone::EntireSection ? input.shape : CreateTensionArea(input, stressPlane, neutralAxis);
   if (result.tensionArea)
   {
      result.AreaTension = result.tensionArea->GetProperties().GetArea();
      result.tensionForceSolution = IntegrateStress(result.tensionArea, stressPlane);
      result.T = result.tensionForceSolution->GetTensionResultant();
   }
   result.AsRequired = result.T / allowableBarStress;
   result.AsProvided = CalculateProvidedReinforcement(input, zone, stressPlane);
   result.bIsAdequateRebar = ::IsLE(result.AsRequired, result.AsProvided, 0.000001);
   return result;
}
