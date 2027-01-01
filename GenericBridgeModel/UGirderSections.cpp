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
#include <GenericBridgeModel/UGirderSections.h>
#include <GeomModel/Primitives3d.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

UGirderSectionBase::UGirderSectionBase(std::shared_ptr<FlangedBeam> beam) :
   GirderSection(std::move(beam))
{
}

const FlangedBeam& UGirderSectionBase::GetFlangedBeam() const
{
   return static_cast<const FlangedBeam&>(GetShape());
}

Float64 UGirderSectionBase::GetNominalHeight() const
{
   return GetFlangedBeam().GetHeight();
}

LeftRight UGirderSectionBase::GetTopWidth() const
{
   const auto width = GetFlangedBeam().GetTopWidth() / 2;
   return { width, width };
}

LeftRight UGirderSectionBase::GetBottomWidth() const
{
   const auto width = GetFlangedBeam().GetBottomWidth() / 2;
   return { width, width };
}

Float64 UGirderSectionBase::GetMinTopFlangeThickness() const
{
   return GetFlangedBeam().GetMinTopFlangeThickness();
}

Float64 UGirderSectionBase::GetMinBottomFlangeThickness() const
{
   return GetFlangedBeam().GetMinBottomFlangeThickness();
}

WebIndexType UGirderSectionBase::GetWebCount() const
{
   return 2;
}

Float64 UGirderSectionBase::GetWebThickness(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 2);
   const auto slope = GetWebSlope();
   return GetFlangedBeam().GetAvgWebWidth() * sqrt(1 + 1 / (slope * slope)); // also right for a vertical web, where the slope is infinite
}

Float64 UGirderSectionBase::GetWebLocation(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 2);
   const auto location = GetNominalHeight() / GetWebSlope() - GetWebThickness(webIdx) / 2 + GetBottomWidth().Total() / 2;
   return webIdx == 0 ? -location : location;
}

Float64 UGirderSectionBase::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return GetWebLocation(1) - GetWebLocation(0);
}

Plane3d UGirderSectionBase::GetWebPlane(WebIndexType webIdx) const
{
   const auto top = GetWebLocation(webIdx);
   const auto bottom = (webIdx == 0 ? -1 : 1) * (GetBottomWidth().Total() - GetWebThickness(webIdx)) / 2;
   return Plane3d(Point3d(top, 0, 0), Point3d(bottom, -GetNominalHeight(), 0), Point3d(top, 0, 100));
}

Float64 UGirderSectionBase::GetExteriorWebDistance() const
{
   return GetWebSpacing(0) / 2;
}

std::vector<Rect2d> UGirderSectionBase::GetWebWidthProjectionsForDebonding() const
{
   const auto bottom = -GetNominalHeight();
   const auto top = bottom + GetMinBottomFlangeThickness() + GetBottomFlangeFillet() / 2;
   const auto edge = GetBottomWidth().Right;
   const auto width = GetWebThickness(0);
   return { Rect2d(-edge, bottom, -edge + width, top), Rect2d(edge - width, bottom, edge, top) };
}

FlangeIndexType UGirderSectionBase::GetTopFlangeCount() const
{
   return 2;
}

Float64 UGirderSectionBase::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   const auto location = (GetTopWidth().Total() - GetTopFlangeWidth(flangeIdx)) / 2;
   return flangeIdx == 0 ? -location : location;
}

Float64 UGirderSectionBase::GetTopFlangeWidth(FlangeIndexType flangeIdx) const
{
   return GetFlangedBeam().GetTopFlangeWidth(flangeIdx);
}

Float64 UGirderSectionBase::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 2);
   return GetMinTopFlangeThickness();
}

Float64 UGirderSectionBase::GetTopFlangeSpacing(SpacingIndexType spaceIdx) const
{
   return GetWebSpacing(spaceIdx);
}

FlangeIndexType UGirderSectionBase::GetBottomFlangeCount() const
{
   return 1;
}

Float64 UGirderSectionBase::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.0;
}

Float64 UGirderSectionBase::GetBottomFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBottomWidth().Total();
}

Float64 UGirderSectionBase::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetMinBottomFlangeThickness();
}

SplittingZone UGirderSectionBase::GetSplittingZone() const
{
   const auto height = GetNominalHeight();
   const auto width = (std::min)(GetBottomWidth().Total(), GetTopWidth().Total());
   return height <= width ? SplittingZone{ height, SplittingDirection::Vertical } : SplittingZone{ width, SplittingDirection::Horizontal };
}

//////////////////////////////////////////////////////////////////////

UGirderSection::UGirderSection(const UBeam& beam) :
   GirderSectionOf(beam)
{
}

Float64 UGirderSection::GetWebSlope() const
{
   return GetBeam().GetSlope(1);
}

Float64 UGirderSection::GetBottomFlangeFillet() const
{
   return GetBeam().GetD3();
}

std::vector<WebSection> UGirderSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto width = 2 * GetWebThickness(0);
   return { { -(std::max)(beam.GetD4() + beam.GetD5(), beam.GetD6() + beam.GetD7()), width, _T("Top Flange - Web") },
      { -beam.GetD1() + beam.GetD2() + beam.GetD3(), width, _T("Bottom Flange - Web") } };
}

bool UGirderSection::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < GetBeam().GetD4());
   ModifyBeam().SetD4(GetBeam().GetD4() - depth);
   return true;
}

//////////////////////////////////////////////////////////////////////

UGirderSection2::UGirderSection2(const UBeam2& beam) :
   GirderSectionOf(beam)
{
}

void UGirderSection2::Fill()
{
   ModifyBeam().UseOutlineOnly(true);
}

Float64 UGirderSection2::GetWebSlope() const
{
   return GetBeam().GetSlope(1);
}

Float64 UGirderSection2::GetBottomFlangeFillet() const
{
   return GetBeam().GetD3();
}

std::vector<WebSection> UGirderSection2::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto width = 2 * GetWebThickness(0);
   const auto flange = beam.GetD4() + beam.GetD5();
   const auto transition = beam.GetD6(); // depth to the end of the taper on the inside of the web

   std::vector<WebSection> sections;
   if (IsLE(transition, flange))
   {
      sections.push_back({ -flange, width, _T("Top Flange - Web") });
   }
   else
   {
      // Going up from the transition, both faces of the web move away from the centerline, the outside one faster
      const auto widening = (transition - flange) * (1 / GetWebSlope() - beam.GetW7() / transition);
      sections.push_back({ -flange, width + 2 * widening, _T("Top Flange - Web") });
      sections.push_back({ -transition, width, _T("Interior Web Transition") });
   }
   sections.push_back({ -beam.GetD1() + beam.GetD2() + beam.GetD3(), width, _T("Bottom Flange - Web") });
   return sections;
}

bool UGirderSection2::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < (std::min)(GetBeam().GetD1(), GetBeam().GetD5()));
   ModifyBeam().SetD1(GetBeam().GetD1() - depth);
   ModifyBeam().SetD5(GetBeam().GetD5() - depth);
   return true;
}
