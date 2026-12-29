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
#include <GenericBridgeModel/VoidedSlabSections.h>
#include <MathEx.h>
#include <algorithm>
#include <cmath>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

LeftRight VoidedSlabSectionBase::GetBottomWidth() const
{
   return GetTopWidth();
}

WebIndexType VoidedSlabSectionBase::GetWebCount() const
{
   return 0;
}

Float64 VoidedSlabSectionBase::GetWebThickness(WebIndexType webIdx) const
{
   const auto nVoids = GetVoidCount();
   PRECONDITION_INDEX(webIdx, nVoids + 1);
   if (nVoids == 0) return GetTopWidth().Total();
   const auto webs = GetWebs();
   return webIdx == 0 || webIdx == nVoids ? webs.Exterior : webs.Interior;
}

Float64 VoidedSlabSectionBase::GetMinWebThickness() const
{
   if (GetVoidCount() == 0) return GetTopWidth().Total();
   const auto webs = GetWebs();
   return (std::min)(webs.Exterior, webs.Interior);
}

Float64 VoidedSlabSectionBase::GetShearWidth() const
{
   const auto nVoids = GetVoidCount();
   if (nVoids == 0) return GetTopWidth().Total();
   const auto webs = GetWebs();
   return 2 * webs.Exterior + (nVoids - 1) * webs.Interior;
}

Float64 VoidedSlabSectionBase::GetExteriorWebDistance() const
{
   Float64 distance = 0;
   for (IndexType voidIdx = 0; voidIdx < GetVoidCount(); voidIdx++)
      distance += GetWebSpacing(voidIdx);
   return distance / 2;
}

std::vector<Rect2d> VoidedSlabSectionBase::GetWebWidthProjectionsForDebonding() const
{
   const auto nVoids = GetVoidCount();
   if (nVoids == 0) return {};

   const auto bottom = -GetNominalHeight();
   const auto top = bottom + GetDepthBelowVoids();
   const auto edge = GetTopWidth().Right;
   const auto exterior = GetProjectedWebWidth(0);

   std::vector<Rect2d> projections;
   projections.emplace_back(-edge, bottom, -edge + exterior, top);
   for (WebIndexType webIdx = 1; webIdx < nVoids; webIdx++)
   {
      const auto x = GetWebLocation(webIdx);
      const auto width = GetProjectedWebWidth(webIdx);
      projections.emplace_back(x - width / 2, bottom, x + width / 2, top);
   }
   projections.emplace_back(edge - exterior, bottom, edge, top);
   return projections;
}

FlangeIndexType VoidedSlabSectionBase::GetTopFlangeCount() const
{
   return 0;
}

Float64 VoidedSlabSectionBase::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetTopFlangeCount());
   return 0.0; // coverage: there is no top flange, so the index is always refused
} // coverage: there is no top flange, so the index is always refused

Float64 VoidedSlabSectionBase::GetTopFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetTopFlangeCount());
   return 0.0; // coverage: there is no top flange, so the index is always refused
} // coverage: there is no top flange, so the index is always refused

Float64 VoidedSlabSectionBase::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetTopFlangeCount());
   return 0.0; // coverage: there is no top flange, so the index is always refused
} // coverage: there is no top flange, so the index is always refused

Float64 VoidedSlabSectionBase::GetTopFlangeSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, GetTopFlangeCount());
   return 0.0; // coverage: there is no top flange, so the index is always refused
} // coverage: there is no top flange, so the index is always refused

FlangeIndexType VoidedSlabSectionBase::GetBottomFlangeCount() const
{
   return 0;
}

Float64 VoidedSlabSectionBase::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

Float64 VoidedSlabSectionBase::GetBottomFlangeWidth(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

Float64 VoidedSlabSectionBase::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, GetBottomFlangeCount());
   return 0.0; // coverage: there is no bottom flange, so the index is always refused
} // coverage: there is no bottom flange, so the index is always refused

MatingSurfaceIndexType VoidedSlabSectionBase::GetMatingSurfaceCount() const
{
   return 1;
}

Float64 VoidedSlabSectionBase::GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool /*girderOnly*/) const
{
   PRECONDITION_INDEX(surfaceIdx, 1);
   return 0.0;
}

Float64 VoidedSlabSectionBase::GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool /*girderOnly*/) const
{
   PRECONDITION_INDEX(surfaceIdx, 1);
   return GetTopWidth().Total();
}

SplittingZone VoidedSlabSectionBase::GetSplittingZone() const
{
   return { GetTopWidth().Total(), SplittingDirection::Horizontal };
}

//////////////////////////////////////////////////////////////////////

VoidedSlabSection::VoidedSlabSection(const VoidedSlab& beam) :
   GirderSectionOf(beam)
{
}

void VoidedSlabSection::Fill()
{
   ModifyBeam().SetVoidCount(0);
}

std::unique_ptr<Shape> VoidedSlabSection::CreateSolidShape() const
{
   return GetBeam().GetSlabShape()->CreateClone();
}

IndexType VoidedSlabSection::GetVoidCount() const
{
   return GetBeam().GetVoidCount();
}

std::unique_ptr<Shape> VoidedSlabSection::CreateVoidShape(IndexType voidIdx) const
{
   PRECONDITION_INDEX(voidIdx, GetVoidCount());
   return GetBeam().GetVoidShape(voidIdx)->CreateClone();
}

Float64 VoidedSlabSection::GetNominalHeight() const
{
   return GetBeam().GetHeight();
}

LeftRight VoidedSlabSection::GetTopWidth() const
{
   const auto width = GetBeam().GetWidth() / 2;
   return { width, width };
}

Float64 VoidedSlabSection::GetMinTopFlangeThickness() const
{
   return GetDepthBelowVoids();
}

Float64 VoidedSlabSection::GetMinBottomFlangeThickness() const
{
   return GetDepthBelowVoids();
}

Float64 VoidedSlabSection::GetWebLocation(WebIndexType webIdx) const
{
   const auto nVoids = GetVoidCount();
   PRECONDITION_INDEX(webIdx, nVoids + 1);
   const auto W = GetBeam().GetWidth();
   if (nVoids == 0) return 0.0;
   const auto webs = GetWebs();
   if (webIdx == 0) return webs.Exterior / 2 - W / 2;
   if (webIdx == nVoids) return W / 2 - webs.Exterior / 2;
   return webs.Exterior + (webIdx - 1) * webs.Interior + webIdx * GetBeam().GetVoidDiameter() + webs.Interior / 2 - W / 2;
}

Float64 VoidedSlabSection::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   const auto nVoids = GetVoidCount();
   PRECONDITION_INDEX(spaceIdx, (std::max)(nVoids, IndexType(1)));
   return nVoids == 0 ? 0.0 : GetBeam().GetVoidSpacing();
}

std::vector<WebSection> VoidedSlabSection::GetWebSections() const
{
   if (GetVoidCount() == 0) return {};
   const auto width = GetBeam().GetWidth();
   const auto gap = GetDepthBelowVoids();
   return { { -gap, width, _T("Top of Voids") }, { -GetNominalHeight() + gap, width, _T("Bottom of Voids") } };
}

VoidedSlabSectionBase::Webs VoidedSlabSection::GetWebs() const
{
   PRECONDITION(0 < GetVoidCount());
   const auto S = GetBeam().GetVoidSpacing(), D = GetBeam().GetVoidDiameter();
   return { (GetBeam().GetWidth() - D - (GetVoidCount() - 1) * S) / 2, S - D };
}

Float64 VoidedSlabSection::GetProjectedWebWidth(WebIndexType webIdx) const
{
   return GetWebThickness(webIdx);
}

Float64 VoidedSlabSection::GetDepthBelowVoids() const
{
   return (GetBeam().GetHeight() - GetBeam().GetVoidDiameter()) / 2;
}

//////////////////////////////////////////////////////////////////////

LeftRight MixedVoidSlabSectionBase::GetTopWidth() const
{
   const auto width = GetVoidLayout().SlabWidth / 2;
   return { width, width };
}

Float64 MixedVoidSlabSectionBase::GetWebLocation(WebIndexType webIdx) const
{
   const auto nVoids = GetVoidCount();
   PRECONDITION_INDEX(webIdx, nVoids + 1);
   if (nVoids == 0) return 0.0;

   // the slab is symmetric: locate the web in the left half
   if (nVoids < 2 * webIdx) return -GetWebLocation(nVoids - webIdx);

   const auto voids = GetVoidLayout();
   const auto left = -voids.SlabWidth / 2;
   const auto edge = GetProjectedWebWidth(0);
   if (webIdx == 0) return left + edge / 2;

   const auto next = left + edge + voids.ExteriorWidth; // right side of the first void
   if (webIdx == 1) return next + GetProjectedWebWidth(1) / 2;
   return next + GetProjectedWebWidth(1) + (webIdx - 2) * voids.InteriorSpacing + voids.InteriorWidth + GetProjectedWebWidth(webIdx) / 2;
}

Float64 MixedVoidSlabSectionBase::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   const auto nVoids = GetVoidCount();
   PRECONDITION_INDEX(spaceIdx, (std::max)(nVoids, IndexType(1)));
   if (nVoids == 0) return 0.0;
   return spaceIdx <= 1 || nVoids - 1 <= spaceIdx ? GetVoidLayout().ExteriorSpacing : GetVoidLayout().InteriorSpacing;
}

std::vector<WebSection> MixedVoidSlabSectionBase::GetWebSections() const
{
   if (GetVoidCount() == 0) return {};
   const auto width = GetVoidLayout().SlabWidth;
   return { { -GetMinTopFlangeThickness(), width, _T("Top of Voids") }, { -GetNominalHeight() + GetMinBottomFlangeThickness(), width, _T("Bottom of Voids") } };
}

VoidedSlabSectionBase::Webs MixedVoidSlabSectionBase::GetWebs() const
{
   const auto voids = GetVoidLayout();
   const auto nVoids = GetVoidCount();
   PRECONDITION(0 < nVoids);
   const auto De = voids.ExteriorWidth, Di = voids.InteriorWidth;
   const auto Se = voids.ExteriorSpacing, Si = voids.InteriorSpacing;
   const auto W = voids.SlabWidth - 2 * voids.ShearKeyWidth;
   if (nVoids == 1) return { (W - De) / 2, 0.0 };
   if (nVoids == 2) return { (W - Se - De) / 2, Se - De };
   if (nVoids == 3) return { (W - 2 * Se - De) / 2, Se - Di / 2 - De / 2 };
   return { (W - 2 * Se - (nVoids - 3) * Si - De) / 2, Si - Di };
}

Float64 MixedVoidSlabSectionBase::GetProjectedWebWidth(WebIndexType webIdx) const
{
   const auto voids = GetVoidLayout();
   const auto nVoids = GetVoidCount();
   PRECONDITION(0 < nVoids);
   PRECONDITION_INDEX(webIdx, nVoids + 1);
   const auto De = voids.ExteriorWidth, Di = voids.InteriorWidth;
   const auto Se = voids.ExteriorSpacing, Si = voids.InteriorSpacing;
   if (webIdx == 0 || webIdx == nVoids)
   {
      const auto length = nVoids == 1 ? 0.0 : nVoids == 2 ? Se : 2 * Se + (nVoids - 3) * Si; // between the centers of the first and last void
      return (voids.SlabWidth - length - De) / 2;
   }
   if (nVoids == 2) return Se - De;
   return webIdx == 1 || webIdx == nVoids - 1 ? Se - (De + Di) / 2 : Si - Di;
}

//////////////////////////////////////////////////////////////////////

VoidedSlabSection2::VoidedSlabSection2(const VoidedSlab2& beam) :
   GirderSectionOf(beam)
{
}

void VoidedSlabSection2::Fill()
{
   ModifyBeam().SetVoidCount(0);
}

std::unique_ptr<Shape> VoidedSlabSection2::CreateSolidShape() const
{
   return GetBeam().GetSlabShape()->CreateClone();
}

IndexType VoidedSlabSection2::GetVoidCount() const
{
   return GetBeam().GetVoidCount();
}

std::unique_ptr<Shape> VoidedSlabSection2::CreateVoidShape(IndexType voidIdx) const
{
   PRECONDITION_INDEX(voidIdx, GetVoidCount());
   return GetBeam().GetVoidShape(voidIdx)->CreateClone();
}

Float64 VoidedSlabSection2::GetNominalHeight() const
{
   return GetBeam().GetHeight();
}

Float64 VoidedSlabSection2::GetMinTopFlangeThickness() const
{
   const auto& beam = GetBeam();
   return beam.GetHeight() - (std::max)(beam.GetExteriorVoidElevation() + beam.GetExteriorVoidDiameter() / 2, beam.GetInteriorVoidElevation() + beam.GetInteriorVoidDiameter() / 2);
}

Float64 VoidedSlabSection2::GetMinBottomFlangeThickness() const
{
   const auto& beam = GetBeam();
   return (std::min)(beam.GetExteriorVoidElevation() - beam.GetExteriorVoidDiameter() / 2, beam.GetInteriorVoidElevation() - beam.GetInteriorVoidDiameter() / 2);
}

bool VoidedSlabSection2::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION(depth < GetBeam().GetHeight());
   ModifyBeam().SetHeight(GetBeam().GetHeight() - depth);
   ModifyBeam().SetC2((std::max)(GetBeam().GetC2() - depth, 0.0));
   return true;
}

MixedVoidSlabSectionBase::VoidLayout VoidedSlabSection2::GetVoidLayout() const
{
   const auto& beam = GetBeam();
   return { beam.GetWidth(), beam.GetC1(), beam.GetExteriorVoidDiameter(), beam.GetInteriorVoidDiameter(), beam.GetExteriorVoidSpacing(), beam.GetInteriorVoidSpacing() };
}

Float64 VoidedSlabSection2::GetDepthBelowVoids() const
{
   // The COM library uses the elevation of the exterior voids for the interior ones too. Kept until it is decided what it should be.
   const auto& beam = GetBeam();
   return beam.GetExteriorVoidElevation() - (std::max)(beam.GetExteriorVoidDiameter(), beam.GetInteriorVoidDiameter()) / 2;
}
