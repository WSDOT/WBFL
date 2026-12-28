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
#include <GenericBridgeModel/BridgeDeck.h>

using namespace WBFL::GenericBridge;

DeckRebar::DeckRebar(std::vector<DeckRebarPattern> patterns) :
   m_Patterns(std::move(patterns))
{
   for (const auto& pattern : m_Patterns)
   {
      PRECONDITION_NOT_NULL(pattern.Bar);
      PRECONDITION(0.0 < pattern.Spacing);
   }
}

DeckRebar::DeckRebar(std::vector<DeckRebarPattern> patterns, const OverPier& pier) :
   DeckRebar(std::move(patterns))
{
   PRECONDITION(0.0 <= pier.LeftCutoff);
   PRECONDITION(0.0 <= pier.RightCutoff);
   m_Pier = pier;
}

const std::vector<DeckRebarPattern>& DeckRebar::GetPatterns() const
{
   return m_Patterns;
}

const std::optional<DeckRebar::OverPier>& DeckRebar::GetPier() const
{
   return m_Pier;
}

void BridgeDeck::SetComposite(bool isComposite)
{
   m_IsComposite = isComposite;
}

bool BridgeDeck::IsComposite() const
{
   return m_IsComposite;
}

void BridgeDeck::AddRebar(const DeckRebar& rebar)
{
   m_Rebar.push_back(rebar);
}

const std::vector<DeckRebar>& BridgeDeck::GetRebar() const
{
   return m_Rebar;
}

void CastDeck::SetOverhang(BridgeSide side, const Overhang& overhang)
{
   PRECONDITION(0.0 <= overhang.EdgeDepth);
   m_Overhang[static_cast<size_t>(side)] = overhang;
}

const CastDeck::Overhang& CastDeck::GetOverhang(BridgeSide side) const
{
   return m_Overhang[static_cast<size_t>(side)];
}

void CastDeck::SetCastingRegions(CastingRegionBoundary boundary, std::vector<CastingRegion> regions)
{
   for (const auto& region : regions) PRECONDITION_NOT_NULL(region.Concrete);
   m_Boundary = boundary;
   m_Regions = std::move(regions);
}

CastingRegionBoundary CastDeck::GetCastingRegionBoundary() const
{
   return m_Boundary;
}

const std::vector<CastingRegion>& CastDeck::GetCastingRegions() const
{
   return m_Regions;
}

CastSlab::CastSlab(Float64 depth) :
   m_Depth(depth)
{
   PRECONDITION(0.0 <= depth);
}

Float64 CastSlab::GetGrossDepth() const
{
   return m_Depth;
}

PrecastSlab::PrecastSlab(Float64 panelDepth, Float64 castDepth) :
   m_PanelDepth(panelDepth), m_CastDepth(castDepth)
{
   PRECONDITION(0.0 <= panelDepth);
   PRECONDITION(0.0 <= castDepth);
}

Float64 PrecastSlab::GetPanelDepth() const
{
   return m_PanelDepth;
}

Float64 PrecastSlab::GetCastDepth() const
{
   return m_CastDepth;
}

Float64 PrecastSlab::GetGrossDepth() const
{
   return m_PanelDepth + m_CastDepth;
}

OverlaySlab::OverlaySlab(Float64 depth, std::shared_ptr<const Material> material) :
   m_Depth(depth), m_Material(std::move(material))
{
   PRECONDITION(0.0 <= depth);
   PRECONDITION_NOT_NULL(m_Material);
}

const std::shared_ptr<const Material>& OverlaySlab::GetMaterial() const
{
   return m_Material;
}

Float64 OverlaySlab::GetGrossDepth() const
{
   return m_Depth;
}
