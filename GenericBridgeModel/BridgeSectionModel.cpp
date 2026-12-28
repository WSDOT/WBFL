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
#include <GenericBridgeModel/BridgeSectionModel.h>
#include <GenericBridgeModel/DeckSurface.h>
#include <GeomModel/Rectangle.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::Section;
using WBFL::Geometry::SectionComponent;
using WBFL::Geometry::Shape;

BridgeSectionModel::BridgeSectionModel(const Bridge& bridge) :
   m_Bridge(&bridge)
{
}

Section BridgeSectionModel::CreateSection(Float64 Xb, SectionBias bias, StageIndexType stageIdx, Railings railings) const
{
   Section section;
   const Float64 bottomOfDeck = AddGirders(section, Xb, bias, stageIdx);
   AddDeck(section, Xb, bias, stageIdx, bottomOfDeck);
   if (railings != Railings::None) AddRailings(section, Xb, stageIdx, railings == Railings::StructurallyContinuous);
   return section;
}

Float64 BridgeSectionModel::AddGirders(Section& section, Float64 Xb, SectionBias bias, StageIndexType stageIdx) const
{
   const GirderSectionModel model(*m_Bridge);
   const auto alignment = m_Bridge->GetGeometry().GetBridgeAlignment();
   const auto first = m_Bridge->GetGeometry().GetPierLine(0)->GetStation();
   auto get_location = [&](const Point2d& point) { return alignment->DistanceBetweenStations(first, std::get<0>(alignment->StationAndOffset(point))); };
   const Float64 bridgeLength = m_Bridge->GetLength();

   Float64 bottomOfDeck = -Float64_Max;
   for (const auto& [memberID, member] : m_Bridge->GetMembers())
   {
      for (SegmentIndexType segIdx = 0; segIdx < member->GetSegmentCount(); segIdx++)
      {
         const auto girderLine = m_Bridge->GetGirderLine(memberID, segIdx);
         const Float64 start = get_location(girderLine->GetPierPoint(WBFL::COGO::EndType::Start));
         const Float64 end = get_location(girderLine->GetPierPoint(WBFL::COGO::EndType::End));

         // where two segments meet, only one of them is in the section
         const bool isAfterStart = IsLT(start, Xb) || (IsEqual(start, Xb) && (bias == SectionBias::Right || IsZero(Xb)));
         const bool isBeforeEnd = IsLT(Xb, end) || (IsEqual(Xb, end) && (bias == SectionBias::Left || IsEqual(Xb, bridgeLength)));
         if (!isAfterStart || !isBeforeEnd) continue;

         const Float64 Xs = girderLine->GetGirderLength() * (Xb - start) / (end - start);
         const auto girder = model.CreateGirderSection({ memberID, { segIdx, Xs }, bias, SectionCoordinates::Bridge }, stageIdx, SectionProperties::Gross);
         bottomOfDeck = (std::max)(bottomOfDeck, girder.GetBoundingBox().Top());
         for (IndexType i = 0; i < girder.GetComponentCount(); i++)
         {
            const auto& component = girder.GetComponent(i);
            section.AddComponent(component.GetShape(), component.GetForegroundModE(), component.GetForegroundDensity(), component.GetBackgroundModE(), component.GetBackgroundDensity(), component.GetComponentType());
         }
      }
   }

   for (IndexType i = 0; i < section.GetComponentCount(); i++)
   {
      auto& shape = section.GetComponent(i).GetShape();
      shape.Move(Shape::LocatorPoint::TopCenter, { shape.GetLocatorPoint(Shape::LocatorPoint::TopCenter).X(), bottomOfDeck });
   }
   return bottomOfDeck;
}

void BridgeSectionModel::AddDeck(Section& section, Float64 Xb, SectionBias bias, StageIndexType stageIdx, Float64 bottomOfDeck) const
{
   const auto deck = m_Bridge->GetDeck();
   if (deck == nullptr || !deck->IsComposite()) return;

   std::shared_ptr<const Material> material;
   if (const auto* overlay = dynamic_cast<const OverlaySlab*>(deck.get())) material = overlay->GetMaterial();
   else if (const auto* cast = dynamic_cast<const CastDeck*>(deck.get()))
   {
      if (const auto regionIdx = m_Bridge->FindCastingRegion(Xb, bias)) material = cast->GetCastingRegions()[*regionIdx].Concrete;
   }
   if (material == nullptr) return;

   const auto& geometry = m_Bridge->GetGeometry();
   const auto station = geometry.GetBridgeAlignment()->IncrementStationBy(geometry.GetPierLine(0)->GetStation(), Xb);
   const BridgePlanGeometry plan(*m_Bridge);
   const Float64 left = plan.GetDeckEdgeOffset(BridgeSide::Left, station).Offset;
   const Float64 right = plan.GetDeckEdgeOffset(BridgeSide::Right, station).Offset;
   WBFL::Geometry::Rectangle shape(Point2d(0, 0), right - left, m_Bridge->GetStructuralDeckDepth());
   shape.Move(Shape::LocatorPoint::BottomLeft, { left, bottomOfDeck });
   section.AddComponent(shape, material->GetE(stageIdx), material->GetDensity(stageIdx), 0.0, 0.0, SectionComponent::ComponentType::Structural);
}

void BridgeSectionModel::AddRailings(Section& section, Float64 Xb, StageIndexType stageIdx, bool structuralOnly) const
{
   const auto& geometry = m_Bridge->GetGeometry();
   const auto station = geometry.GetBridgeAlignment()->IncrementStationBy(geometry.GetPierLine(0)->GetStation(), Xb);
   for (const auto side : { BridgeSide::Left, BridgeSide::Right })
   {
      const auto& railing = m_Bridge->GetRailingSystem(side);
      if (railing == nullptr) continue;
      const auto shape = structuralOnly ? railing->CreateStructuralShape() : railing->CreateShape();
      if (shape == nullptr) continue;
      const auto edge = BridgePlanGeometry(*m_Bridge).GetDeckEdgeOffset(side, station);
      shape->Offset(edge.Offset, DeckSurface(*m_Bridge).GetElevation(edge.Station, edge.Offset) - m_Bridge->GetInitialOverlayDepth());
      const auto& material = railing->GetExteriorBarrier().GetMaterial();
      section.AddComponent(*shape, material->GetE(stageIdx), material->GetDensity(stageIdx), 0.0, 0.0, SectionComponent::ComponentType::Structural);
   }
}
