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
#include <GenericBridgeModel/MultiWebSections.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

Float64 MultiWebSectionBase::GetMinBottomFlangeThickness() const
{
   return 0.0;
}

Float64 MultiWebSectionBase::GetExteriorWebDistance() const
{
   Float64 distance = 0;
   for (WebIndexType webIdx = 1; webIdx < GetWebCount(); webIdx++)
      distance += GetWebSpacing(webIdx - 1);
   return distance / 2;
}

std::vector<Rect2d> MultiWebSectionBase::GetWebWidthProjectionsForDebonding() const
{
   return {};
}

FlangeIndexType MultiWebSectionBase::GetTopFlangeCount() const
{
   return 1;
}

Float64 MultiWebSectionBase::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.0;
}

Float64 MultiWebSectionBase::GetTopFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetTopWidth().Total();
}

Float64 MultiWebSectionBase::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetMinTopFlangeThickness();
}

Float64 MultiWebSectionBase::GetTopFlangeSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return 0.0;
}

FlangeIndexType MultiWebSectionBase::GetBottomFlangeCount() const
{
   return 0;
}

Float64 MultiWebSectionBase::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

Float64 MultiWebSectionBase::GetBottomFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

Float64 MultiWebSectionBase::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

SplittingZone MultiWebSectionBase::GetSplittingZone() const
{
   return { GetNominalHeight(), SplittingDirection::Vertical };
}

//////////////////////////////////////////////////////////////////////

MultiWebSection::MultiWebSection(const MultiWeb& beam) :
   GirderSectionOf(beam)
{
}

Point2d MultiWebSection::GetWorkPoint() const
{
   return *GetShape().GetHookPoint(); // this beam, unlike the others, has its hook point at the top
}

Float64 MultiWebSection::GetNominalHeight() const
{
   return GetBeam().GetHeight();
}

LeftRight MultiWebSection::GetTopWidth() const
{
   const auto width = GetBeam().GetTopFlangeWidth() / 2;
   return { width, width };
}

LeftRight MultiWebSection::GetBottomWidth() const
{
   const auto& beam = GetBeam();
   const auto nWebs = beam.GetWebCount();
   const auto width = (nWebs * beam.GetT1() + (nWebs - 1) * beam.GetW2() - (beam.GetT1() - beam.GetT2())) / 2;
   return { width, width };
}

Float64 MultiWebSection::GetMinTopFlangeThickness() const
{
   return GetBeam().GetD1();
}

WebIndexType MultiWebSection::GetWebCount() const
{
   return GetBeam().GetWebCount();
}

Float64 MultiWebSection::GetWebLocation(WebIndexType webIdx) const
{
   return GetBeam().GetWebLocation(webIdx);
}

Float64 MultiWebSection::GetWebThickness(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, GetWebCount());
   return GetBeam().GetT2();
}

Float64 MultiWebSection::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   const auto nWebs = GetWebCount();
   PRECONDITION_INDEX(spaceIdx, (std::max)(nWebs, WebIndexType(2)) - 1);
   return nWebs == 1 ? 0.0 : GetBeam().GetT1() + GetBeam().GetW2();
}

std::vector<WebSection> MultiWebSection::GetWebSections() const
{
   return { { -GetBeam().GetD1(), GetWebCount() * GetBeam().GetT1(), _T("Top Flange - Web") } };
}

bool MultiWebSection::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < GetBeam().GetD1());
   ModifyBeam().SetD1(GetBeam().GetD1() - depth);
   return true;
}

//////////////////////////////////////////////////////////////////////

MultiWebSection2::MultiWebSection2(const MultiWeb2& beam) :
   GirderSectionOf(beam)
{
}

Float64 MultiWebSection2::GetNominalHeight() const
{
   return GetBeam().GetHeight();
}

LeftRight MultiWebSection2::GetTopWidth() const
{
   const auto width = GetBeam().GetTopFlangeWidth() / 2;
   return { width, width };
}

LeftRight MultiWebSection2::GetBottomWidth() const
{
   const auto& beam = GetBeam();
   const auto width = beam.GetTopFlangeWidth() / 2 - (beam.GetW1() + beam.GetT1());
   return { width, width };
}

Float64 MultiWebSection2::GetMinTopFlangeThickness() const
{
   return GetBeam().GetH3();
}

WebIndexType MultiWebSection2::GetWebCount() const
{
   return GetBeam().GetWebCount();
}

Float64 MultiWebSection2::GetWebLocation(WebIndexType webIdx) const
{
   return GetBeam().GetWebLocation(webIdx);
}

Float64 MultiWebSection2::GetWebThickness(WebIndexType webIdx) const
{
   return GetBeam().GetAvgWebWidth(webIdx);
}

Float64 MultiWebSection2::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   const auto& beam = GetBeam();
   const auto nWebs = GetWebCount();
   PRECONDITION_INDEX(spaceIdx, nWebs - 1);
   return spaceIdx == 0 || spaceIdx == nWebs - 2 ? beam.GetT2() / 2 + beam.GetT3() + beam.GetW2() + beam.GetT4() + beam.GetT5() / 2 :
      2 * beam.GetT4() + beam.GetW2() + beam.GetT5();
}

Float64 MultiWebSection2::GetMinWebThickness() const
{
   return (std::min)(GetWebThickness(0), GetWebThickness(1)); // this beam has at least two webs
}

std::vector<WebSection> MultiWebSection2::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto nWebs = beam.GetWebCount();
   constexpr WebIndexType nExterior = 2;
   const auto fillet = nWebs == nExterior ? beam.GetF1() : beam.GetF2();
   const auto width = nExterior * (beam.GetT1() + beam.GetT2() + beam.GetT3()) + (nWebs - nExterior) * (2 * beam.GetT4() + beam.GetT5());
   const auto flange = beam.GetH2() + beam.GetH3();
   return { { -flange, width + nWebs * 2 * fillet, _T("Top Flange - Fillet") }, { -(flange + beam.GetF1()), width, _T("Top Fillet - Web") } };
}

bool MultiWebSection2::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < GetBeam().GetH3());
   ModifyBeam().SetH3(GetBeam().GetH3() - depth);
   return true;
}
