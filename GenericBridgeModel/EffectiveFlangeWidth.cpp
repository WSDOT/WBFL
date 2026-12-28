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
#include <GenericBridgeModel/BridgePlanGeometry.h>
#include <GenericBridgeModel/EffectiveFlangeWidth.h>
#include <GenericBridgeModel/XGenericBridge.h>

using namespace WBFL::GenericBridgeTools;
using WBFL::GenericBridge::Bridge;
using WBFL::GenericBridge::GirderSection;
using WBFL::GenericBridge::LeftRight;
using WBFL::GenericBridge::SectionBias;
using WBFL::GenericBridge::SuperstructureMember;
using Side = WBFL::GenericBridge::BridgeSide;

namespace
{
   std::unique_ptr<GirderSection> CreateSection(const Bridge& bridge, GirderIDType memberID, const SuperstructureMember::SegmentLocation& location)
   {
      return bridge.GetMember(memberID).GetSegment(location.Segment).CreateGirderSection(location.Xs, SectionBias::Left);
   }

   std::vector<EffectiveFlangeWidth::Flange> CreateFlanges(const Bridge& bridge, GirderIDType memberID, const SuperstructureMember::SegmentLocation& location)
   {
      const BridgePlanGeometry geometry(bridge);
      const auto& member = bridge.GetMember(memberID);
      const auto section = CreateSection(bridge, memberID, location);
      const FlangeIndexType nFlanges = section->GetTopFlangeCount();
      const Float64 tWeb = section->GetEffectiveWebThickness();

      const auto position = member.GetPosition();
      if (nFlanges == 1 && position != SuperstructureMember::Position::Interior)
      {
         const Float64 overhang = geometry.GetDeckOverhang(position == SuperstructureMember::Position::LeftExterior ? Side::Left : Side::Right, memberID, location);
         return { { tWeb, section->GetTopFlangeWidth(0), { overhang, overhang } } };
      }

      // from the centerline of the girder to the middle between its outside flange and the one of the next girder, or to the edge of the slab
      auto get_edge = [&](Side side, GirderIDType neighborID)
      {
         if (neighborID == INVALID_ID) return geometry.GetDeckOverhang(side, memberID, location);
         const auto spacing = geometry.GetGirderSpacing(memberID, location, neighborID);
         if (!spacing) THROW_GENERICBRIDGE(Neighbor, { { _T("girder ID"), memberID }, { _T("neighbor ID"), neighborID } });
         const auto neighbor = CreateSection(bridge, neighborID, location);
         return side == Side::Left ?
            (*spacing - section->GetTopFlangeLocation(0) - neighbor->GetTopFlangeLocation(neighbor->GetTopFlangeCount() - 1)) / 2 :
            (*spacing + section->GetTopFlangeLocation(nFlanges - 1) + neighbor->GetTopFlangeLocation(0)) / 2;
      };

      std::vector<EffectiveFlangeWidth::Flange> flanges;
      Float64 left = get_edge(Side::Left, member.GetLeftID()) + section->GetTopFlangeLocation(0);
      for (FlangeIndexType flangeIdx = 0; flangeIdx < nFlanges; flangeIdx++)
      {
         const Float64 right = flangeIdx == nFlanges - 1 ?
            get_edge(Side::Right, member.GetRightID()) - section->GetTopFlangeLocation(flangeIdx) :
            section->GetTopFlangeSpacing(flangeIdx) / 2;
         flanges.push_back({ tWeb, section->GetTopFlangeWidth(flangeIdx), { left, right } });
         left = right;
      }
      return flanges;
   }
}

EffectiveFlangeWidth::EffectiveFlangeWidth(Float64 spanLength, Float64 slabDepth, std::vector<Flange> flanges) :
   m_SpanLength(spanLength), m_SlabDepth(slabDepth), m_Flanges(std::move(flanges))
{
   PRECONDITION(0.0 < spanLength);
   PRECONDITION(0.0 < slabDepth);
   PRECONDITION(!m_Flanges.empty());
}

EffectiveFlangeWidth::EffectiveFlangeWidth(const Bridge& bridge, GirderIDType memberID, const SuperstructureMember::SegmentLocation& location) :
   EffectiveFlangeWidth(bridge.GetGirderLine(memberID, location.Segment)->GetSpanLength(), bridge.GetStructuralDeckDepth(), CreateFlanges(bridge, memberID, location))
{
   PRECONDITIONX(bridge.GetDeck()->IsComposite(), _T("the deck isn't composite"));
}

Float64 EffectiveFlangeWidth::GetSpanLength() const
{
   return m_SpanLength;
}

Float64 EffectiveFlangeWidth::GetSlabDepth() const
{
   return m_SlabDepth;
}

const std::vector<EffectiveFlangeWidth::Flange>& EffectiveFlangeWidth::GetFlanges() const
{
   return m_Flanges;
}

Float64 EffectiveFlangeWidth::GetSpanLimit() const
{
   return m_SpanLength / 4;
}

Float64 EffectiveFlangeWidth::GetSlabLimit() const
{
   Float64 width = 0.0;
   for (const auto& flange : m_Flanges) width += 12 * m_SlabDepth + (std::max)(flange.WebThickness, flange.Width / 2);
   return width;
}

Float64 EffectiveFlangeWidth::GetSlabWidth() const
{
   Float64 width = 0.0;
   for (const auto& flange : m_Flanges) width += flange.SlabWidth.Total();
   return width;
}

Float64 EffectiveFlangeWidth::GetWidth() const
{
   return (std::min)({ GetSpanLimit(), GetSlabLimit(), GetSlabWidth() });
}
