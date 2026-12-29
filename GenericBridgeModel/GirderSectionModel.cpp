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
#include <GenericBridgeModel/DeckSurface.h>
#include <GenericBridgeModel/EffectiveFlangeWidth.h>
#include <GenericBridgeModel/GirderSectionModel.h>
#include <GenericBridgeModel/LongitudinalJointModel.h>
#include <GeomModel/Circle.h>
#include <GeomModel/GenericShape.h>
#include <GeomModel/Rectangle.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::GenericShape;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::Section;
using WBFL::Geometry::SectionComponent;
using WBFL::Geometry::Shape;

namespace
{
   constexpr auto Structural = SectionComponent::ComponentType::Structural;

   // Adds steel to the section of a girder or a deck. It is a point with an area, and it makes a hole in the concrete.
   class SteelInConcrete
   {
   public:
      SteelInConcrete(Section& section, StageIndexType stageIdx, SectionProperties properties) :
         m_Section(section), m_StageIdx(stageIdx), m_IsNet(properties == SectionProperties::Net), m_E(section.GetComponent(0).GetForegroundModE()), m_Density(section.GetComponent(0).GetForegroundDensity())
      {
      }

      void AddSteel(Float64 area, const Point2d& location, const Material& steel)
      {
         if (m_IsNet) AddHole(area, location);
         else Add(area, location, steel.GetE(m_StageIdx), steel.GetDensity(m_StageIdx));
      }

      void AddHole(Float64 area, const Point2d& location)
      {
         Add(area, location, 0.0, 0.0);
      }

      // A bar that isn't there yet doesn't make a hole in transformed properties
      void AddBar(Float64 area, const Point2d& location, const Material& steel)
      {
         if (m_IsNet) return AddHole(area, location);
         const Float64 E = steel.GetE(m_StageIdx);
         const Float64 density = steel.GetDensity(m_StageIdx);
         Add(area, location, IsZero(E) ? m_E : E, IsZero(density) ? m_Density : density);
      }

      // origin is the top center of the girder, and z the location along the tendon
      void AddTendon(const Tendon& tendon, const Point2d& origin, Float64 z)
      {
         if (tendon.GetSegments().empty() || !tendon.ContainsLocation(z)) return;
         const auto position = tendon.GetPosition(z);
         const Point2d center(origin.X() + position.X(), origin.Y() + position.Y());
         if (IsZero(tendon.GetStrand()->GetE(m_StageIdx))) m_Section.AddComponent(WBFL::Geometry::Circle(center, tendon.GetDuct().OutsideDiameter / 2), 0.0, 0.0, m_E, m_Density, Structural);
         else AddSteel(tendon.GetArea(), center, *tendon.GetStrand());
      }

   private:
      Section& m_Section;
      StageIndexType m_StageIdx;
      bool m_IsNet;
      Float64 m_E;
      Float64 m_Density;

      void Add(Float64 area, const Point2d& location, Float64 E, Float64 density)
      {
         m_Section.AddComponent(GenericShape(area, location), E, density, m_E, m_Density, Structural);
      }
   };

   // All strands of one type are lumped together, the bonded ones and the debonded ones
   void AddStrands(SteelInConcrete& steel, const SegmentReinforcement& reinforcement, const Point2d& origin, Float64 Xs)
   {
      if (!reinforcement.Strands) return;
      struct Lump
      {
         Float64 Count{ 0 };
         Float64 X{ 0 };
         Float64 Y{ 0 };
         Point2d Locate(const Point2d& origin) const { return { origin.X() + X / Count, origin.Y() + Y / Count }; }
      };
      for (const auto type : { StrandType::Straight, StrandType::Harped, StrandType::Temporary })
      {
         Lump bonded, debonded;
         StrandIndexType strandIdx = 0;
         for (const auto& point : reinforcement.Strands->GetStrands(type, Xs))
         {
            auto& lump = reinforcement.Strands->IsBonded(type, strandIdx++, Xs) ? bonded : debonded;
            lump.Count++;
            lump.X += point.X();
            lump.Y += point.Y();
         }
         const auto& material = reinforcement.StrandMaterials[static_cast<size_t>(type)];
         if (0 < bonded.Count) steel.AddSteel(bonded.Count * material->GetNominalArea(), bonded.Locate(origin), *material);
         if (0 < debonded.Count) steel.AddHole(debonded.Count * material->GetNominalArea(), debonded.Locate(origin));
      }
   }

   // the center of the top flange if the bottom flange is wider, otherwise the reference point of the girder
   Point2d GetDeckReferencePoint(const GirderSection& girder)
   {
      const auto top = girder.GetTopWidth();
      const auto bottom = girder.GetBottomWidth();
      const Float64 centerOfTop = (top.Right - top.Left) / 2;
      const Float64 centerOfGirder = ((std::max)(top.Right, bottom.Right) - (std::max)(top.Left, bottom.Left)) / 2;
      auto point = girder.GetWorkPoint();
      point.Offset(centerOfTop - centerOfGirder, 0.0);
      return point;
   }

   // The strands, bars and tendons are located across the girder from its work point, and down from its highest point. The work point of
   // a girder with a sloped top flange is lower than that.
   Point2d GetReinforcementOrigin(const GirderSection& girder)
   {
      return { girder.GetWorkPoint().X(), girder.GetShape().GetBoundingBox().Top() };
   }
}

//////////////////////////////////////////////////////////////////////

Float64 LimitedFlangeWidthRule::GetEffectiveWidth(const Bridge& bridge, GirderIDType memberID, const Location& location) const
{
   return EffectiveFlangeWidth(bridge, memberID, location).GetWidth();
}

Float64 LimitedFlangeWidthRule::GetTributaryWidth(const Bridge& bridge, GirderIDType memberID, const Location& location) const
{
   return BridgePlanGeometry(bridge).GetTributaryWidth(memberID, location).Total();
}

//////////////////////////////////////////////////////////////////////

GirderSectionModel::GirderSectionModel(const Bridge& bridge, std::shared_ptr<const FlangeWidthRule> rule) :
   m_Bridge(&bridge), m_Rule(std::move(rule))
{
   PRECONDITION_NOT_NULL(m_Rule);
}

const GirderSegment& GirderSectionModel::GetSegment(const Cut& cut) const
{
   return m_Bridge->GetMember(cut.MemberID).GetSegment(cut.At.Segment);
}

std::unique_ptr<GirderSection> GirderSectionModel::CreateGirder(const Cut& cut) const
{
   auto girder = GetSegment(cut).CreateGirderSection(cut.At.Xs, cut.Bias);
   auto move_to = [&girder](const Point2d& to)
   {
      const auto from = girder->GetWorkPoint();
      girder->Offset(to.X() - from.X(), to.Y() - from.Y());
   };

   // the joints depend on where the girders beside this one are
   const LongitudinalJointModel joints(*m_Bridge);
   const bool hasJoints = joints.HasJoints(cut.MemberID, cut.At.Segment);
   if (hasJoints || cut.Coordinates == SectionCoordinates::Bridge) move_to(DeckSurface(*m_Bridge).LocateTopOfGirder(cut.MemberID, cut.At));
   if (hasJoints) joints.AddJoints(cut.MemberID, cut.At, *girder);
   if (cut.Coordinates == SectionCoordinates::Girder) move_to({ 0, 0 });
   return girder;
}

std::unique_ptr<GirderSection> GirderSectionModel::CreateGirder(const Cut& cut, StageIndexType stageIdx) const
{
   auto girder = CreateGirder(cut);
   const Float64 wornDepth = GetWornDepth(stageIdx);
   if (!IsZero(wornDepth) && !girder->RemoveSacrificialDepth(wornDepth)) return nullptr;
   return girder;
}

// The depth that is worn off the top of the girders. Without a deck, the top of the girder is the roadway.
Float64 GirderSectionModel::GetWornDepth(StageIndexType stageIdx) const
{
   const auto& sacrificialDepth = m_Bridge->GetSacrificialDepth();
   const bool isWorn = m_Bridge->GetDeck() == nullptr && sacrificialDepth.Stage != INVALID_INDEX && sacrificialDepth.Stage <= stageIdx;
   return isWorn ? sacrificialDepth.Depth : 0.0;
}

Section GirderSectionModel::CreateGirderSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties) const
{
   const auto& segment = GetSegment(cut);
   auto girder = CreateGirder(cut);
   const auto origin = GetReinforcementOrigin(*girder);

   const Float64 wornDepth = GetWornDepth(stageIdx);
   const bool isWorn = !IsZero(wornDepth);
   const bool isRemoved = isWorn && girder->RemoveSacrificialDepth(wornDepth);
   auto section = segment.CreateSection(stageIdx, cut.At.Xs, *girder);
   if (isWorn && !isRemoved)
   {
      const Float64 top = origin.Y() - wornDepth;
      const WBFL::Geometry::Line2d line(Point2d(origin.X(), top), Point2d(origin.X() + 1.0, top));
      std::shared_ptr<Shape> shape = girder->GetShape().CreateClippedShape(line, WBFL::Geometry::Line2d::Side::Left);
      PRECONDITIONX(shape != nullptr, _T("the sacrificial depth is more than the height of the girder"));
      section.GetComponent(0).SetShape(shape);
   }
   if (properties == SectionProperties::Gross) return section;

   const auto& member = m_Bridge->GetMember(cut.MemberID);
   SteelInConcrete steel(section, stageIdx, properties);
   if (::InRange(0.0, cut.At.Xs, segment.GetLength()))
   {
      const auto& reinforcement = member.GetReinforcement(cut.At.Segment);
      for (const auto& tendon : reinforcement.Tendons) steel.AddTendon(*tendon, origin, cut.At.Xs);
      AddStrands(steel, reinforcement, origin, cut.At.Xs);
   }
   for (const auto& bar : member.CreateRebarSection(cut.At, stageIdx))
      steel.AddSteel(bar.Rebar->GetNominalArea(), { origin.X() + bar.Location.X(), origin.Y() + bar.Location.Y() }, *bar.Rebar);
   const Float64 Xg = member.GetLocation(cut.At);
   for (IndexType tendonIdx = 0; tendonIdx < member.GetTendonCount(); tendonIdx++) steel.AddTendon(member.GetTendon(tendonIdx), origin, Xg);
   return section;
}

GirderSectionModel::CompositeSection GirderSectionModel::CreateCompositeSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties, const DeckOptions& options) const
{
   CompositeSection composite{ CreateGirderSection(cut, stageIdx, properties), std::nullopt };
   const auto deck = CreateDeckSection(cut, stageIdx, properties, options);
   if (!deck) return composite;
   composite.SlabIndex = composite.Section.GetComponentCount();
   for (IndexType i = 0; i < deck->GetComponentCount(); i++)
   {
      const auto& component = deck->GetComponent(i);
      composite.Section.AddComponent(component.GetShape(), component.GetForegroundModE(), component.GetForegroundDensity(), component.GetBackgroundModE(), component.GetBackgroundDensity(), component.GetComponentType());
   }
   return composite;
}

std::optional<Section> GirderSectionModel::CreateDeckSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties, const DeckOptions& options) const
{
   const auto& deck = m_Bridge->GetDeck();
   if (deck == nullptr || !deck->IsComposite()) return std::nullopt;
   const auto material = FindDeckMaterial(cut);
   if (material == nullptr || IsZero(material->GetE(stageIdx))) return std::nullopt;

   const Float64 haunchDepth = GetHaunchDepth(cut.MemberID, cut.At, options.Haunch);
   const auto shape = CreateDeckShape(cut, *CreateGirder(cut), haunchDepth, options.FollowTopFlange);
   Section section;
   section.AddComponent(*shape, material->GetE(stageIdx), material->GetDensity(stageIdx), 0.0, 0.0, Structural);
   if (properties == SectionProperties::Gross) return section;

   const auto bottom = shape->GetLocatorPoint(Shape::LocatorPoint::BottomCenter);
   SteelInConcrete steel(section, stageIdx, properties);
   for (const auto& bar : CreateDeckRebarSection(cut.MemberID, cut.At))
      steel.AddBar(bar.Rebar->GetNominalArea(), { bottom.X(), bottom.Y() + haunchDepth + bar.Location.Y() }, *bar.Rebar); // the effective width doesn't have a definite place, so all bars are at its center
   return section;
}

std::unique_ptr<Shape> GirderSectionModel::CreateDeckShape(const Cut& cut, const GirderSection& girder, Float64 haunchDepth, bool followTopFlange) const
{
   PRECONDITION(0.0 <= haunchDepth);
   const Float64 deckDepth = m_Bridge->GetStructuralDeckDepth();
   const auto profile = girder.GetMatingSurfaceProfile(0, false);
   auto polygon = std::make_unique<WBFL::Geometry::Polygon>();
   if (followTopFlange && !profile.empty())
   {
      const Float64 depth = haunchDepth + deckDepth;
      for (const auto& point : profile) polygon->AddPoint(point.X(), point.Y());
      for (auto point = profile.rbegin(); point != profile.rend(); ++point) polygon->AddPoint(point->X(), point->Y() + depth);
      return polygon;
   }

   const Float64 width = m_Rule->GetEffectiveWidth(*m_Bridge, cut.MemberID, cut.At);
   const auto reference = GetDeckReferencePoint(girder);
   if (IsZero(haunchDepth))
   {
      auto slab = std::make_unique<WBFL::Geometry::Rectangle>(Point2d(0, 0), width, deckDepth);
      slab->Move(Shape::LocatorPoint::BottomCenter, reference);
      return slab;
   }

   const auto origin = girder.GetWorkPoint();
   const Float64 bottomOfDeck = origin.Y() + haunchDepth;
   const MatingSurfaceIndexType nSurfaces = girder.GetMatingSurfaceCount();
   auto get_edge = [&](MatingSurfaceIndexType surfaceIdx, Float64 side) { return origin.X() + girder.GetMatingSurfaceLocation(surfaceIdx, false) + side * girder.GetMatingSurfaceWidth(surfaceIdx, false) / 2; };
   for (MatingSurfaceIndexType surfaceIdx = 0; surfaceIdx < nSurfaces; surfaceIdx++)
   {
      const auto surface = girder.GetMatingSurfaceProfile(surfaceIdx, false);
      if (surface.empty())
      {
         polygon->AddPoint(get_edge(surfaceIdx, -1), bottomOfDeck);
         polygon->AddPoint(get_edge(surfaceIdx, -1), origin.Y());
         polygon->AddPoint(get_edge(surfaceIdx, 1), origin.Y());
         polygon->AddPoint(get_edge(surfaceIdx, 1), bottomOfDeck);
      }
      else
      {
         polygon->AddPoint(surface.front().X(), surface.front().Y() + haunchDepth);
         for (const auto& point : surface) polygon->AddPoint(point.X(), point.Y());
         polygon->AddPoint(surface.back().X(), surface.back().Y() + haunchDepth);
      }
   }
   const Float64 center = (get_edge(0, -1) + get_edge(nSurfaces - 1, 1)) / 2;
   polygon->AddPoint(center + width / 2, bottomOfDeck);
   polygon->AddPoint(center + width / 2, bottomOfDeck + deckDepth);
   polygon->AddPoint(center - width / 2, bottomOfDeck + deckDepth);
   polygon->AddPoint(center - width / 2, bottomOfDeck);
   polygon->Move(Shape::LocatorPoint::BottomCenter, reference);
   return polygon;
}

RebarSection GirderSectionModel::CreateDeckRebarSection(GirderIDType memberID, const Location& location) const
{
   const auto& deck = m_Bridge->GetDeck();
   PRECONDITIONX(deck != nullptr, _T("the bridge doesn't have a deck"));
   if (deck->GetRebar().empty()) return {};

   // The effective width can be more than the tributary width when it accounts for the stiffness of the barriers. There are no bars in that part.
   const Float64 width = (std::min)(m_Rule->GetEffectiveWidth(*m_Bridge, memberID, location), m_Rule->GetTributaryWidth(*m_Bridge, memberID, location));
   const auto place = BridgePlanGeometry(*m_Bridge).GetStationAndOffset(memberID, location);
   const auto& geometry = m_Bridge->GetGeometry();

   // The girder can start before the first pier and end after the last one
   const Float64 Xb = std::clamp(geometry.GetBridgeAlignment()->DistanceBetweenStations(geometry.GetPierLine(0)->GetStation(), place.Station), 0.0, m_Bridge->GetLength());

   RebarSection bars;
   for (const auto& rebar : deck->GetRebar())
   {
      if (!m_Bridge->ContainsLocation(rebar, Xb, place.Offset)) continue;
      const auto& pier = rebar.GetPier();
      const Float64 start = pier ? m_Bridge->FindPierLocation(pier->PierID) - pier->LeftCutoff : 0.0;
      const Float64 end = pier ? m_Bridge->FindPierLocation(pier->PierID) + pier->RightCutoff : m_Bridge->GetLength();
      auto add_bar = [&](Float64 X, const DeckRebarPattern& pattern, std::shared_ptr<const Rebar> bar)
      {
         bars.push_back({ Point2d(X, pattern.Location), Xb - start, end - Xb, HookType::None, HookType::None, std::move(bar) });
      };
      for (const auto& pattern : rebar.GetPatterns())
      {
         if (pattern.IsLumped)
         {
            add_bar(0.0, pattern, std::make_shared<Rebar>(Rebar::CreateLumpSum(pattern.Bar->GetRebar(), pattern.Bar->GetNominalArea() * width, pattern.Bar->GetInstallationStage())));
            continue;
         }
         const auto nBars = static_cast<IndexType>(::Round(width / pattern.Spacing));
         for (IndexType barIdx = 0; barIdx < nBars; barIdx++) add_bar((barIdx - (nBars - 1) / 2.0) * pattern.Spacing, pattern, pattern.Bar);
      }
   }
   return bars;
}

Float64 GirderSectionModel::GetHaunchDepth(GirderIDType memberID, const Location& location, HaunchMethod method) const
{
   const auto& segment = m_Bridge->GetMember(memberID).GetSegment(location.Segment);
   if (method == HaunchMethod::None) return 0.0;
   return method == HaunchMethod::Fillet ? segment.GetFillet() : (std::max)(segment.GetHaunchDepth(location.Xs), 0.0);
}

std::shared_ptr<const Material> GirderSectionModel::FindDeckMaterial(const Cut& cut) const
{
   const auto deck = m_Bridge->GetDeck();
   if (const auto* overlay = dynamic_cast<const OverlaySlab*>(deck.get())) return overlay->GetMaterial();
   const auto* cast = dynamic_cast<const CastDeck*>(deck.get());
   if (cast == nullptr) return nullptr;
   const auto regionIdx = m_Bridge->FindCastingRegion(cut.MemberID, cut.At.Segment, cut.At.Xs, cut.Bias);
   return regionIdx ? cast->GetCastingRegions()[*regionIdx].Concrete : nullptr;
}
