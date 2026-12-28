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
#include <GenericBridgeModel/Bridge.h>
#include <GenericBridgeModel/XGenericBridge.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

Bridge::Bridge(std::shared_ptr<const WBFL::COGO::BridgeFramingGeometry> geometry) :
   m_Geometry(std::move(geometry))
{
   PRECONDITION_NOT_NULL(m_Geometry);
   PRECONDITIONX(m_Geometry->GetBridgeAlignment() != nullptr, _T("the bridge doesn't have an alignment"));
   PRECONDITIONX(2 <= m_Geometry->GetPierLineCount(), _T("the bridge has less than two piers"));
}

const WBFL::COGO::BridgeFramingGeometry& Bridge::GetGeometry() const
{
   return *m_Geometry;
}

const WBFL::COGO::PierLine& Bridge::FindPierLine(PierIDType pierID) const
{
   const auto pierLine = m_Geometry->FindPierLine(pierID);
   if (!pierLine) THROW_GENERICBRIDGE(PierLine, { { _T("pier ID"), pierID } });
   return *pierLine; // the framing geometry owns it
}

Float64 Bridge::GetLocation(const WBFL::COGO::Station& station) const
{
   return m_Geometry->GetBridgeAlignment()->DistanceBetweenStations(m_Geometry->GetPierLine(0)->GetStation(), station);
}

PierIndexType Bridge::GetPierCount() const
{
   return m_Geometry->GetPierLineCount();
}

Float64 Bridge::GetPierLocation(PierIndexType pierIdx) const
{
   PRECONDITION_INDEX(pierIdx, GetPierCount());
   return GetLocation(m_Geometry->GetPierLine(pierIdx)->GetStation());
}

Float64 Bridge::FindPierLocation(PierIDType pierID) const
{
   return GetLocation(FindPierLine(pierID).GetStation());
}

Float64 Bridge::GetLength() const
{
   return GetPierLocation(GetPierCount() - 1);
}

Float64 Bridge::GetSpanLength(SpanIndexType spanIdx) const
{
   PRECONDITION_INDEX(spanIdx, GetPierCount() - 1);
   return GetPierLocation(spanIdx + 1) - GetPierLocation(spanIdx);
}

void Bridge::SetPier(PierIDType pierID, std::shared_ptr<const Pier> pier)
{
   FindPierLine(pierID);
   m_Piers[pierID] = std::move(pier);
}

std::shared_ptr<const Pier> Bridge::FindPier(PierIDType pierID) const
{
   const auto found = m_Piers.find(pierID);
   return found == m_Piers.end() ? nullptr : found->second;
}

void Bridge::AddMember(std::unique_ptr<SuperstructureMember> member, std::vector<IDType> girderLineIDs)
{
   PRECONDITION_NOT_NULL(member);
   PRECONDITIONX(girderLineIDs.size() == member->GetSegmentCount(), _T("there must be a girder line for each segment"));
   const auto memberID = member->GetID();
   PRECONDITIONX(!m_Members.contains(memberID), _T("the bridge already has a girder with this ID"));
   for (const auto girderLineID : girderLineIDs)
   {
      if (!m_Geometry->FindGirderLine(girderLineID)) THROW_GENERICBRIDGE(GirderLine, { { _T("girder ID"), memberID }, { _T("girder line ID"), girderLineID } });
   }
   m_GirderLineIDs.emplace(memberID, std::move(girderLineIDs));
   m_Members.emplace(memberID, std::move(member));
}

const std::map<GirderIDType, std::unique_ptr<SuperstructureMember>>& Bridge::GetMembers() const
{
   return m_Members;
}

const SuperstructureMember& Bridge::GetMember(GirderIDType memberID) const
{
   const auto found = m_Members.find(memberID);
   PRECONDITION_FOUND(found != m_Members.end(), memberID);
   return *found->second;
}

SuperstructureMember& Bridge::GetMember(GirderIDType memberID)
{
   return const_cast<SuperstructureMember&>(std::as_const(*this).GetMember(memberID));
}

std::shared_ptr<const WBFL::COGO::GirderLine> Bridge::GetGirderLine(GirderIDType memberID, SegmentIndexType segIdx) const
{
   const auto found = m_GirderLineIDs.find(memberID);
   PRECONDITION_FOUND(found != m_GirderLineIDs.end(), memberID);
   PRECONDITION_INDEX(segIdx, found->second.size());
   return m_Geometry->FindGirderLine(found->second[segIdx]);
}

Point2d Bridge::LocatePoint(GirderIDType memberID, SegmentIndexType segIdx, Float64 Xs) const
{
   const auto girderLine = GetGirderLine(memberID, segIdx);
   const auto& start = girderLine->GetEndPoint(WBFL::COGO::EndType::Start);
   const Float64 direction = girderLine->GetDirection().GetValue();
   return Point2d(start.X() + Xs * cos(direction), start.Y() + Xs * sin(direction));
}

void Bridge::SetDeck(std::shared_ptr<const BridgeDeck> deck)
{
   if (deck)
   {
      for (const auto& rebar : deck->GetRebar())
      {
         if (rebar.GetPier()) FindPierLine(rebar.GetPier()->PierID);
      }
      if (const auto* castDeck = dynamic_cast<const CastDeck*>(deck.get()))
      {
         for (const auto& region : castDeck->GetCastingRegions())
         {
            FindPierLine(region.StartPierID);
            FindPierLine(region.EndPierID);
         }
      }
   }
   m_Deck = std::move(deck);
}

const std::shared_ptr<const BridgeDeck>& Bridge::GetDeck() const
{
   return m_Deck;
}

Float64 Bridge::GetStructuralDeckDepth() const
{
   PRECONDITION_NOT_NULL(m_Deck);
   return m_Deck->GetGrossDepth() - m_SacrificialDepth.Depth;
}

void Bridge::SetSacrificialDepth(const SacrificialDepth& depth)
{
   PRECONDITION(0.0 <= depth.Depth);
   m_SacrificialDepth = depth;
}

const Bridge::SacrificialDepth& Bridge::GetSacrificialDepth() const
{
   return m_SacrificialDepth;
}

void Bridge::SetWearingSurface(const WearingSurface& wearingSurface)
{
   PRECONDITION(0.0 <= wearingSurface.Depth);
   PRECONDITION(0.0 <= wearingSurface.Density);
   m_WearingSurface = wearingSurface;
}

const Bridge::WearingSurface& Bridge::GetWearingSurface() const
{
   return m_WearingSurface;
}

Float64 Bridge::GetInitialOverlayDepth() const
{
   const bool isFutureOverlay = m_SacrificialDepth.Stage != INVALID_INDEX && m_SacrificialDepth.Stage != m_WearingSurface.Stage;
   return m_WearingSurface.Stage == INVALID_INDEX || isFutureOverlay ? 0.0 : m_WearingSurface.Depth;
}

void Bridge::SetRailingSystem(BridgeSide side, std::shared_ptr<const RailingSystem> railingSystem)
{
   if (railingSystem) PRECONDITIONX(railingSystem->GetSide() == side, _T("the railing system was made for the other side"));
   m_RailingSystems[static_cast<size_t>(side)] = std::move(railingSystem);
}

const std::shared_ptr<const RailingSystem>& Bridge::GetRailingSystem(BridgeSide side) const
{
   return m_RailingSystems[static_cast<size_t>(side)];
}

bool Bridge::ContainsLocation(const DeckRebar& rebar, Float64 Xb, Float64 offset) const
{
   const auto& pier = rebar.GetPier();
   if (!pier) return ::InRange(0.0, Xb, GetLength());
   const auto& pierLine = FindPierLine(pier->PierID);
   const Float64 location = GetLocation(pierLine.GetStation()) + offset * tan(pierLine.GetSkewAngle().GetValue());
   return ::InRange(location - pier->LeftCutoff, Xb, location + pier->RightCutoff);
}

const CastDeck& Bridge::GetCastDeck() const
{
   const auto* deck = dynamic_cast<const CastDeck*>(m_Deck.get());
   PRECONDITIONX(deck != nullptr, _T("the bridge doesn't have a cast in place deck"));
   return *deck;
}

Bridge::Range Bridge::GetCastingRegionRange(IndexType regionIdx) const
{
   const auto& regions = GetCastDeck().GetCastingRegions();
   PRECONDITION_INDEX(regionIdx, regions.size());
   const auto& region = regions[regionIdx];
   return { FindPierLocation(region.StartPierID) + region.StartDistance, FindPierLocation(region.EndPierID) + region.EndDistance };
}

std::vector<Point2d> Bridge::GetCastingRegionPerimeter(IndexType regionIdx, IndexType nMinPointsPerSide) const
{
   const auto& deck = GetCastDeck();
   PRECONDITION_INDEX(regionIdx, deck.GetCastingRegions().size());
   const auto boundary = m_Geometry->GetDeckBoundary();
   PRECONDITIONX(boundary != nullptr, _T("the framing geometry doesn't have a deck boundary"));
   const auto& region = deck.GetCastingRegions()[regionIdx];
   return boundary->GetPerimeter(nMinPointsPerSide, region.StartPierID, region.StartDistance, region.EndPierID, region.EndDistance, deck.GetCastingRegionBoundary() == CastingRegionBoundary::ParallelToPiers);
}

std::optional<IndexType> Bridge::FindCastingRegion(Float64 Xb, SectionBias bias) const
{
   const IndexType nRegions = GetCastDeck().GetCastingRegions().size();
   if (nRegions == 1) return 0;
   for (IndexType regionIdx = 0; regionIdx < nRegions; regionIdx++)
   {
      const auto range = GetCastingRegionRange(regionIdx);
      if (!::InRange(range.Start, Xb, range.End)) continue;
      const bool isNext = bias == SectionBias::Right && ::IsEqual(Xb, range.End) && regionIdx + 1 < nRegions;
      return isNext ? regionIdx + 1 : regionIdx;
   } // coverage: every path above returns or continues
   return std::nullopt;
}

std::optional<IndexType> Bridge::FindCastingRegion(GirderIDType memberID, SegmentIndexType segIdx, Float64 Xs, SectionBias bias) const
{
   const auto& deck = GetCastDeck();
   const auto point = LocatePoint(memberID, segIdx, Xs);
   if (deck.GetCastingRegions().size() == 1) return 0;
   if (deck.GetCastingRegionBoundary() == CastingRegionBoundary::ParallelToPiers) return FindCastingRegionParallelToPiers(point, bias);
   return FindCastingRegion(ProjectOntoAlignment(point), bias);
}

// The location of a point along the bridge. Near the ends of the bridge, the point is moved to the alignment parallel to the pier,
// because the deck ends along it.
Float64 Bridge::ProjectOntoAlignment(const Point2d& point) const
{
   const auto alignment = m_Geometry->GetBridgeAlignment();
   auto station = alignment->StationAndOffset(point).first;

   PierIndexType closestIdx = 0;
   Float64 closest = Float64_Max;
   for (PierIndexType pierIdx = 0; pierIdx < GetPierCount(); pierIdx++)
   {
      const Float64 distance = fabs(alignment->DistanceBetweenStations(m_Geometry->GetPierLine(pierIdx)->GetStation(), station));
      if (distance < closest)
      {
         closest = distance;
         closestIdx = pierIdx;
      }
   }

   if (closestIdx == 0 || closestIdx == GetPierCount() - 1)
   {
      const Float64 direction = m_Geometry->GetPierLine(closestIdx)->GetDirection().GetValue();
      const WBFL::Geometry::Line2d line(point, Point2d(point.X() + cos(direction), point.Y() + sin(direction)));
      const auto [found, onAlignment] = alignment->Intersect(line, point, true, true);
      if (found) station = alignment->StationAndOffset(onAlignment).first;
   }
   return GetLocation(station);
}

// The distance along the alignment from a line between two regions to a point. It is negative if the point is before the line.
Float64 Bridge::GetDistanceFromBoundary(PierIDType pierID, Float64 distance, const Point2d& point) const
{
   const auto alignment = m_Geometry->GetBridgeAlignment();
   const auto& pierLine = FindPierLine(pierID);
   const auto station = alignment->IncrementStationBy(pierLine.GetStation(), distance);
   const auto origin = alignment->LocatePoint(station, WBFL::COGO::OffsetType::Normal, 0.0, WBFL::COGO::Direction(0.0));

   // point = origin + a*(direction of the alignment) + b*(direction of the pier). Solve for a.
   const Float64 along = alignment->GetBearing(station).GetValue();
   const Float64 pier = pierLine.GetDirection().GetValue();
   return (cos(pier) * (point.Y() - origin.Y()) - sin(pier) * (point.X() - origin.X())) / (cos(pier) * sin(along) - sin(pier) * cos(along));
}

std::optional<IndexType> Bridge::FindCastingRegionParallelToPiers(const Point2d& point, SectionBias bias) const
{
   const auto& regions = GetCastDeck().GetCastingRegions();
   for (IndexType regionIdx = 0; regionIdx < regions.size(); regionIdx++)
   {
      const auto& region = regions[regionIdx];
      bool isAfterStart = true;
      if (0 < regionIdx)
      {
         const Float64 distance = GetDistanceFromBoundary(region.StartPierID, region.StartDistance, point);
         isAfterStart = ::IsZero(distance) ? bias == SectionBias::Right : 0.0 < distance;
      }
      bool isBeforeEnd = true;
      if (regionIdx + 1 < regions.size())
      {
         const Float64 distance = GetDistanceFromBoundary(region.EndPierID, region.EndDistance, point);
         isBeforeEnd = ::IsZero(distance) ? bias == SectionBias::Left : distance < 0.0;
      }
      if (isAfterStart && isBeforeEnd) return regionIdx;
   }
   return std::nullopt;
}
