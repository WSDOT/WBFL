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
#include <GenericBridgeModel/BoxSections.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

WebIndexType TwoWebBoxSection::GetWebCount() const
{
   return 2;
}

Float64 TwoWebBoxSection::GetExteriorWebDistance() const
{
   return GetWebSpacing(0) / 2;
}

FlangeIndexType TwoWebBoxSection::GetTopFlangeCount() const
{
   return 1;
}

Float64 TwoWebBoxSection::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   const auto width = GetTopWidth();
   return (width.Right - width.Left) / 2;
}

Float64 TwoWebBoxSection::GetTopFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetTopWidth().Total();
}

Float64 TwoWebBoxSection::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetMinTopFlangeThickness();
}

Float64 TwoWebBoxSection::GetTopFlangeSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return 0.0;
}

FlangeIndexType TwoWebBoxSection::GetBottomFlangeCount() const
{
   return 1;
}

Float64 TwoWebBoxSection::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.0;
}

Float64 TwoWebBoxSection::GetBottomFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBottomWidth().Total();
}

Float64 TwoWebBoxSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetMinBottomFlangeThickness();
}

//////////////////////////////////////////////////////////////////////

BoxBeamSection::BoxBeamSection(const BoxBeam& beam) :
   GirderSectionOf(beam)
{
}

void BoxBeamSection::Fill()
{
   ModifyBeam().SetVoidCount(0);
}

std::unique_ptr<Shape> BoxBeamSection::CreateSolidShape() const
{
   return GetBeam().GetBoxShape()->CreateClone();
}

IndexType BoxBeamSection::GetVoidCount() const
{
   return GetBeam().GetVoidCount();
}

std::unique_ptr<Shape> BoxBeamSection::CreateVoidShape(IndexType voidIdx) const
{
   PRECONDITION_INDEX(voidIdx, GetVoidCount());
   return GetBeam().GetVoidShape(voidIdx)->CreateClone();
}

Float64 BoxBeamSection::GetNominalHeight() const
{
   return GetBeam().GetH1() + GetBeam().GetH2() + GetBeam().GetH3();
}

LeftRight BoxBeamSection::GetTopWidth() const
{
   LeftRight width;
   GetBeam().GetTopFlangeWidth(&width.Left, &width.Right);
   return width;
}

LeftRight BoxBeamSection::GetBottomWidth() const
{
   LeftRight width;
   GetBeam().GetBottomFlangeWidth(&width.Left, &width.Right);
   return width;
}

Float64 BoxBeamSection::GetMinTopFlangeThickness() const
{
   return GetBeam().GetH1();
}

Float64 BoxBeamSection::GetMinBottomFlangeThickness() const
{
   return GetBeam().GetH3();
}

Float64 BoxBeamSection::GetWebLocation(WebIndexType webIdx) const
{
   const auto location = (GetBeam().GetW3() + GetWebThickness(webIdx)) / 2;
   return webIdx == 0 ? -location : location;
}

Float64 BoxBeamSection::GetWebThickness(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 2);
   const auto& beam = GetBeam();
   const auto W1 = beam.GetW1(), W2 = beam.GetW2(), W4 = beam.GetW4();
   const auto H1 = beam.GetH1(), H2 = beam.GetH2(), H3 = beam.GetH3(), H4 = beam.GetH4(), H7 = beam.GetH7();

   // When the exterior flange next to a small shear key is as high as the web, it is part of the web
   const bool smallShearKey = W1 < W2 / 2 || W4 < W2 / 2;
   const bool shearKeyAtTop = H4 < H1 && H2 + H3 - beam.GetF1() < H7;
   const bool shearKeyAtBottom = H7 < H3 && H1 + H2 - beam.GetF2() < H4;
   if (smallShearKey && shearKeyAtTop) return W2 + W4;
   if (smallShearKey && shearKeyAtBottom) return W1 + W2;
   return W2;
}

Float64 BoxBeamSection::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return GetBeam().GetW3() + GetWebThickness(0);
}

Float64 BoxBeamSection::GetShearWidth() const
{
   return GetBeam().GetWebWidth();
}

Float64 BoxBeamSection::GetEffectiveWebThickness() const
{
   return GetBeam().GetW3() + 2 * GetBeam().GetW2();
}

std::vector<WebSection> BoxBeamSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto W1 = beam.GetW1(), W2 = beam.GetW2(), W4 = beam.GetW4();
   const auto H1 = beam.GetH1(), H3 = beam.GetH3(), H4 = beam.GetH4(), H5 = beam.GetH5(), H6 = beam.GetH6(), H7 = beam.GetH7();
   const auto F1 = beam.GetF1(), F2 = beam.GetF2();
   const auto H = GetNominalHeight();

   // Width of the exterior flange (width W, constant to depth D1, tapered over D2) at a depth
   auto flange = [](Float64 depth, Float64 W, Float64 D1, Float64 D2) { return depth < D1 ? W : depth < D1 + D2 ? (W / D2) * (D1 + D2 - depth) : 0.0; };

   std::vector<WebSection> sections;
   sections.push_back({ -H1, 2 * (W2 + F1 + flange(H1, W1, H4, H5)), _T("Top slab at top of interior fillet") });
   sections.push_back({ -(H1 + F1), 2 * (W2 + flange(H1 + F1, W1, H4, H5)), _T("Top slab at bottom of interior fillet") });
   sections.push_back({ H3 + F2 - H, 2 * (W2 + flange(H3 + F2, W4, H7, H6)), _T("Bottom slab at top of interior fillet") });

   // In the taper, the COM library has the width of the flange at the top of the fillet. Kept until it is decided what it should be.
   const auto bottomFlange = H3 < H7 ? W4 : H3 < H6 + H7 ? (W4 / H6) * (H6 + H7 - H3 - F2) : 0.0;
   sections.push_back({ H3 - H, 2 * (W2 + F2 + bottomFlange), _T("Bottom slab at bottom of interior fillet") });

   const bool smallShearKey = W1 < W2 / 2 || W4 < W2 / 2;
   if (!smallShearKey)
   {
      // levels where the exterior flanges change, that are outside of the slabs. Part of the interior fillet can be there.
      auto fillet = [](Float64 slab, Float64 size, Float64 depth) { return (std::max)(slab + size - depth, 0.0); };
      if (H1 < H4) sections.push_back({ -H4, 2 * (W2 + W1 + fillet(H1, F1, H4)), _T("Top exterior flange") });
      if (H1 < H4 + H5) sections.push_back({ -(H4 + H5), 2 * (W2 + fillet(H1, F1, H4 + H5)), _T("Top flange at web") });
      if (H3 < H6 + H7) sections.push_back({ H6 + H7 - H, 2 * (W2 + (H6 + H7 < H3 + F2 ? H6 + H7 - H3 : 0.0)), _T("Bottom flange at web") });
      if (H3 < H7) sections.push_back({ H7 - H, 2 * (W2 + W4 + fillet(H3, F2, H7)), _T("Bottom exterior flange") });
   }

   std::sort(sections.begin(), sections.end(), [](const auto& a, const auto& b) { return std::tie(b.Elevation, b.Width, b.Description) < std::tie(a.Elevation, a.Width, a.Description); });
   sections.erase(std::unique(sections.begin(), sections.end(), [](const auto& a, const auto& b) { return IsEqual(a.Elevation, b.Elevation) && IsEqual(a.Width, b.Width); }), sections.end());
   return sections;
}

std::vector<Rect2d> BoxBeamSection::GetWebWidthProjectionsForDebonding() const
{
   const auto bottom = -GetNominalHeight();
   const auto top = bottom + GetBeam().GetH3() + GetBeam().GetF2() / 2;
   const auto inside = GetBeam().GetW3() / 2;
   const auto outside = inside + GetBeam().GetW2();
   return { Rect2d(-outside, bottom, -inside, top), Rect2d(inside, bottom, outside, top) };
}

SplittingZone BoxBeamSection::GetSplittingZone() const
{
   const auto height = GetNominalHeight();
   const auto width = 2 * GetBeam().GetW2() + GetBeam().GetW3();
   return height < width ? SplittingZone{ height, SplittingDirection::Vertical } : SplittingZone{ width, SplittingDirection::Horizontal };
}

bool BoxBeamSection::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < (std::min)(GetBeam().GetH1(), GetBeam().GetH4()));
   ModifyBeam().SetH1(GetBeam().GetH1() - depth);
   ModifyBeam().SetH4(GetBeam().GetH4() - depth);
   return true;
}

AsymmetricSection::Heights BoxBeamSection::GetHeights() const
{
   const auto height = GetNominalHeight();
   return { height, height, height };
}

std::vector<Point2d> BoxBeamSection::GetTopStressPoints() const
{
   Point2d leftTop, leftBottom, rightTop, rightBottom;
   GetBeam().GetBoundaryPoints(&leftTop, &leftBottom, &rightTop, &rightBottom);
   return { leftTop, rightTop };
}

std::vector<Point2d> BoxBeamSection::GetBottomStressPoints() const
{
   Point2d leftTop, leftBottom, rightTop, rightBottom;
   GetBeam().GetBoundaryPoints(&leftTop, &leftBottom, &rightTop, &rightBottom);
   return { leftBottom, rightBottom };
}

//////////////////////////////////////////////////////////////////////

DeckedSlabBeamSection::DeckedSlabBeamSection(const DeckedSlabBeam& beam) :
   GirderSectionOf(beam)
{
}

void DeckedSlabBeamSection::Fill()
{
   ModifyBeam().SetVoidCount(0);
}

std::unique_ptr<Shape> DeckedSlabBeamSection::CreateSolidShape() const
{
   return GetBeam().GetSlabShape()->CreateClone();
}

IndexType DeckedSlabBeamSection::GetVoidCount() const
{
   return GetBeam().GetVoidCount();
}

std::unique_ptr<Shape> DeckedSlabBeamSection::CreateVoidShape(IndexType voidIdx) const
{
   PRECONDITION_INDEX(voidIdx, GetVoidCount());
   return GetBeam().GetVoidShape(voidIdx)->CreateClone();
}

Float64 DeckedSlabBeamSection::GetNominalHeight() const
{
   return GetBeam().GetC() + GetBeam().GetTt();
}

LeftRight DeckedSlabBeamSection::GetTopWidth() const
{
   const auto width = GetBeam().GetA() / 2;
   return { width, width };
}

LeftRight DeckedSlabBeamSection::GetBottomWidth() const
{
   const auto width = (GetBeam().GetA() - 2 * GetBeam().GetB()) / 2;
   return { width, width };
}

Float64 DeckedSlabBeamSection::GetMinTopFlangeThickness() const
{
   return GetBeam().GetTt();
}

Float64 DeckedSlabBeamSection::GetMinBottomFlangeThickness() const
{
   return 0.0;
}

Float64 DeckedSlabBeamSection::GetWebLocation(WebIndexType webIdx) const
{
   const auto location = GetBottomWidth().Right - GetWebThickness(webIdx) / 2;
   return webIdx == 0 ? -location : location;
}

Float64 DeckedSlabBeamSection::GetWebThickness(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 2);
   return GetBeam().GetW();
}

Float64 DeckedSlabBeamSection::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return GetBottomWidth().Total() - GetBeam().GetW();
}

Float64 DeckedSlabBeamSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetTb();
}

std::vector<WebSection> DeckedSlabBeamSection::GetWebSections() const
{
   const auto width = 2 * GetBeam().GetW();
   return { { -GetBeam().GetTt(), width, _T("Top Flange - Web") }, { -GetNominalHeight() + GetBeam().GetTb(), width, _T("Bottom Flange - Web") } };
}

std::vector<Rect2d> DeckedSlabBeamSection::GetWebWidthProjectionsForDebonding() const
{
   const auto bottom = -GetNominalHeight();
   const auto top = bottom + GetBeam().GetTb();
   const auto edge = GetBottomWidth().Right;
   const auto web = GetBeam().GetW();
   return { Rect2d(-edge, bottom, -edge + web, top), Rect2d(edge - web, bottom, edge, top) };
}

SplittingZone DeckedSlabBeamSection::GetSplittingZone() const
{
   return { GetBottomWidth().Total(), SplittingDirection::Horizontal };
}

bool DeckedSlabBeamSection::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < GetBeam().GetTt());
   ModifyBeam().SetTt(GetBeam().GetTt() - depth);
   return true;
}
