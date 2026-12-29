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
#include <GenericBridgeModel/XGenericBridge.h>

using namespace WBFL::GenericBridgeTools;
using WBFL::GenericBridge::LeftRight;
using WBFL::COGO::EndType;
using WBFL::COGO::GirderLine;
using WBFL::COGO::Station;
using WBFL::Geometry::Point2d;
using Side = BridgePlanGeometry::Side;

struct BridgePlanGeometry::Cut
{
   Point2d Origin; // on the alignment
   Float64 Direction;
};

namespace
{
   // where a line crosses the line through two points
   struct Crossing
   {
      Point2d Point;
      Float64 Distance; // from the first point toward the second one
   };

   std::optional<Crossing> FindCrossing(const Point2d& origin, Float64 direction, const Point2d& start, const Point2d& end)
   {
      const Float64 length = start.Distance(end);
      const Float64 dx = (end.X() - start.X()) / length;
      const Float64 dy = (end.Y() - start.Y()) / length;
      const Float64 determinant = dx * sin(direction) - dy * cos(direction);
      if (::IsZero(determinant)) return std::nullopt; // parallel
      const Float64 distance = ((origin.X() - start.X()) * sin(direction) - (origin.Y() - start.Y()) * cos(direction)) / determinant;
      return Crossing{ Point2d(start.X() + distance * dx, start.Y() + distance * dy), distance };
   }

   const Point2d& PierPoint(const GirderLine& girderLine, EndType end)
   {
      return girderLine.GetPierPoint(end);
   }

   std::optional<Crossing> FindCrossingBetweenPiers(const Point2d& origin, Float64 direction, const GirderLine& girderLine)
   {
      return FindCrossing(origin, direction, PierPoint(girderLine, EndType::Start), PierPoint(girderLine, EndType::End));
   }
}

BridgePlanGeometry::BridgePlanGeometry(const WBFL::GenericBridge::Bridge& bridge) :
   m_Bridge(&bridge)
{
}

BridgePlanGeometry::Cut BridgePlanGeometry::CreateCut(const Station& station, const OptionalDirection& direction) const
{
   const auto alignment = m_Bridge->GetGeometry().GetBridgeAlignment();
   return { alignment->LocatePoint(station, WBFL::COGO::OffsetType::AlongDirection, 0.0, WBFL::COGO::Direction(0.0)), (direction ? *direction : alignment->GetNormal(station)).GetValue() };
} // coverage: the line above returns; the compiler puts clean up code here

Point2d BridgePlanGeometry::FindDeckEdge(Side side, const Cut& cut) const
{
   const auto boundary = m_Bridge->GetGeometry().GetDeckBoundary();
   PRECONDITIONX(boundary != nullptr, _T("the framing geometry doesn't have a deck boundary"));
   const auto path = boundary->GetEdgePath(side == Side::Left ? WBFL::COGO::SideType::Left : WBFL::COGO::SideType::Right, true);
   const WBFL::Geometry::Line2d line(cut.Origin, Point2d(cut.Origin.X() + cos(cut.Direction), cut.Origin.Y() + sin(cut.Direction)));
   const auto [found, point] = path->Intersect(line, cut.Origin, true, true);
   if (!found) THROW_GENERICBRIDGE(DeckEdge);
   return point;
}

Point2d BridgePlanGeometry::GetDeckEdgePoint(Side side, const Station& station, const OptionalDirection& direction) const
{
   return FindDeckEdge(side, CreateCut(station, direction));
}

BridgePlanGeometry::StationOffset BridgePlanGeometry::GetDeckEdgeOffset(Side side, const Station& station, const OptionalDirection& direction) const
{
   const auto [edgeStation, offset] = m_Bridge->GetGeometry().GetBridgeAlignment()->StationAndOffset(GetDeckEdgePoint(side, station, direction));
   return { edgeStation, offset };
}

BridgePlanGeometry::StationOffset BridgePlanGeometry::GetCurbOffset(Side side, CurbLine curbLine, const Station& station, const OptionalDirection& direction) const
{
   const auto& railing = m_Bridge->GetRailingSystem(side);
   PRECONDITIONX(railing != nullptr, _T("the bridge doesn't have a railing system on this side"));
   const Float64 width = curbLine == CurbLine::Exterior ? railing->GetExteriorCurbWidth() : railing->GetCurbWidth();
   auto edge = GetDeckEdgeOffset(side, station, direction);
   edge.Offset += side == Side::Left ? width : -width;
   return edge;
}

BridgePlanGeometry::StationOffset BridgePlanGeometry::GetStationAndOffset(GirderIDType memberID, const Location& location) const
{
   const auto [station, offset] = m_Bridge->GetGeometry().GetBridgeAlignment()->StationAndOffset(m_Bridge->LocatePoint(memberID, location.Segment, location.Xs));
   return { station, offset };
}

Float64 BridgePlanGeometry::GetSegmentOffset(GirderIDType memberID, SegmentIndexType segIdx, const Station& station) const
{
   const auto girderLine = m_Bridge->GetGirderLine(memberID, segIdx);
   const auto origin = CreateCut(station, std::nullopt).Origin;
   const auto& start = PierPoint(*girderLine, EndType::Start);
   const Float64 direction = girderLine->GetDirection().GetValue();
   return cos(direction) * (origin.Y() - start.Y()) - sin(direction) * (origin.X() - start.X());
}

Float64 BridgePlanGeometry::GetPlanAngle(GirderIDType memberID, SegmentIndexType segIdx) const
{
   Float64 angle = 0.0;
   for (SegmentIndexType i = 1; i <= segIdx; i++)
   {
      angle += m_Bridge->GetGirderLine(memberID, i - 1)->GetDirection().AngleBetween(m_Bridge->GetGirderLine(memberID, i)->GetDirection()).GetValue();
   }
   return angle;
}

std::optional<Point2d> BridgePlanGeometry::FindSegmentPoint(GirderIDType memberID, SegmentIndexType segIdx, const Station& station, const OptionalDirection& direction, bool isExtended) const
{
   const auto cut = CreateCut(station, direction);
   const auto girderLine = m_Bridge->GetGirderLine(memberID, segIdx);
   const auto crossing = FindCrossing(cut.Origin, cut.Direction, girderLine->GetEndPoint(EndType::Start), girderLine->GetEndPoint(EndType::End));
   if (!crossing) return std::nullopt;
   if (!isExtended && !::InRange(0.0, crossing->Distance, girderLine->GetGirderLength())) return std::nullopt;
   return crossing->Point;
}

std::vector<BridgePlanGeometry::GirderCrossing> BridgePlanGeometry::FindGirderCrossings(const Station& station, const OptionalDirection& direction) const
{
   const auto cut = CreateCut(station, direction);
   std::vector<GirderCrossing> crossings;
   for (const auto& [memberID, member] : m_Bridge->GetMembers())
   {
      std::optional<GirderCrossing> nearest;
      Float64 leastDistance = Float64_Max;
      const SegmentIndexType nSegments = member->GetSegmentCount();
      for (SegmentIndexType segIdx = 0; segIdx < nSegments; segIdx++)
      {
         const auto girderLine = m_Bridge->GetGirderLine(memberID, segIdx);
         const auto crossing = FindCrossing(cut.Origin, cut.Direction, girderLine->GetEndPoint(EndType::Start), girderLine->GetEndPoint(EndType::End));
         if (!crossing) continue;
         const Float64 beforeStart = (std::max)(-crossing->Distance, 0.0);
         const Float64 pastEnd = (std::max)(crossing->Distance - girderLine->GetGirderLength(), 0.0);
         if (leastDistance <= beforeStart + pastEnd) continue;
         leastDistance = beforeStart + pastEnd;
         const Float64 pastGirder = (segIdx == 0 ? beforeStart : 0.0) + (segIdx == nSegments - 1 ? pastEnd : 0.0);
         nearest = { memberID, { segIdx, crossing->Distance }, crossing->Point, ::IsZero(pastGirder) ? 0.0 : pastGirder };
      }
      if (nearest) crossings.push_back(*nearest);
   }
   return crossings;
}

Float64 BridgePlanGeometry::GetOverhang(Side side, const GirderLine& girderLine, const Point2d& onGirder, const Point2d& edge) const
{
   const Float64 direction = girderLine.GetDirection().GetValue();
   const Float64 left = cos(direction) * (edge.Y() - onGirder.Y()) - sin(direction) * (edge.X() - onGirder.X());
   const bool isOutside = side == Side::Left ? 0.0 <= left : left <= 0.0;
   const Float64 distance = onGirder.Distance(edge);
   return isOutside ? distance : -distance;
}

Float64 BridgePlanGeometry::GetDeckOverhangAtStation(Side side, GirderIDType memberID, const Station& station, const OptionalDirection& direction) const
{
   const auto cut = CreateCut(station, direction);
   const auto edge = FindDeckEdge(side, cut);
   const SegmentIndexType nSegments = m_Bridge->GetMember(memberID).GetSegmentCount();
   PRECONDITIONX(0 < nSegments, _T("the girder doesn't have segments"));
   for (SegmentIndexType segIdx = 0; segIdx < nSegments; segIdx++)
   {
      const auto girderLine = m_Bridge->GetGirderLine(memberID, segIdx);
      const auto crossing = FindCrossingBetweenPiers(cut.Origin, cut.Direction, *girderLine);
      if (crossing && ::InRange(0.0, crossing->Distance, girderLine->GetLayoutLength())) return GetOverhang(side, *girderLine, crossing->Point, edge);
   }

   // the cut is past the ends of the girder: continue its last segment
   const auto girderLine = m_Bridge->GetGirderLine(memberID, nSegments - 1);
   const auto crossing = FindCrossingBetweenPiers(cut.Origin, cut.Direction, *girderLine);
   return GetOverhang(side, *girderLine, crossing ? crossing->Point : PierPoint(*girderLine, EndType::Start), edge);
}

Float64 BridgePlanGeometry::GetDeckOverhang(Side side, GirderIDType memberID, const Location& location, const OptionalDirection& direction) const
{
   const auto cut = CreateCut(GetStationAndOffset(memberID, location).Station, direction);
   const auto edge = FindDeckEdge(side, cut);
   const auto girderLine = m_Bridge->GetGirderLine(memberID, location.Segment);
   const auto crossing = FindCrossingBetweenPiers(cut.Origin, cut.Direction, *girderLine);
   PRECONDITIONX(crossing.has_value(), _T("the cut is parallel to the girder"));
   return GetOverhang(side, *girderLine, crossing->Point, edge);
}

std::optional<BridgePlanGeometry::GirderBeside> BridgePlanGeometry::FindGirderBeside(GirderIDType memberID, const Location& location, GirderIDType otherID) const
{
   const auto point = m_Bridge->LocatePoint(memberID, location.Segment, location.Xs);
   const Float64 normal = m_Bridge->GetGirderLine(memberID, location.Segment)->GetDirection().GetValue() + PI_OVER_2;
   const SegmentIndexType nSegments = m_Bridge->GetMember(otherID).GetSegmentCount();
   for (SegmentIndexType segIdx = 0; segIdx < nSegments; segIdx++)
   {
      const auto girderLine = m_Bridge->GetGirderLine(otherID, segIdx);
      const auto crossing = FindCrossingBetweenPiers(point, normal, *girderLine);
      if (!crossing) continue;
      // the first and the last segment continue past the ends of the girder
      const bool isAfterStart = segIdx == 0 || ::IsLE(0.0, crossing->Distance);
      const bool isBeforeEnd = segIdx == nSegments - 1 || ::IsLE(crossing->Distance, girderLine->GetLayoutLength());
      if (!isAfterStart || !isBeforeEnd) continue;
      const auto start = girderLine->GetEndPoint(EndType::Start);
      const Float64 direction = girderLine->GetDirection().GetValue();
      const Float64 Xs = (crossing->Point.X() - start.X()) * cos(direction) + (crossing->Point.Y() - start.Y()) * sin(direction);
      return GirderBeside{ { segIdx, Xs }, point.Distance(crossing->Point) };
   }
   return std::nullopt; // coverage: only if every segment of the other girder is square to this one
}

std::optional<Float64> BridgePlanGeometry::GetGirderSpacing(GirderIDType memberID, const Location& location, GirderIDType otherID) const
{
   const auto beside = FindGirderBeside(memberID, location, otherID);
   return beside ? std::optional(beside->Distance) : std::nullopt;
}

LeftRight BridgePlanGeometry::GetTributaryWidth(GirderIDType memberID, const Location& location) const
{
   const auto& member = m_Bridge->GetMember(memberID);
   auto get_width = [&](Side side, GirderIDType neighborID)
   {
      if (neighborID == INVALID_ID) return GetDeckOverhang(side, memberID, location);
      const auto spacing = GetGirderSpacing(memberID, location, neighborID);
      if (!spacing) THROW_GENERICBRIDGE(Neighbor, { { _T("girder ID"), memberID }, { _T("neighbor ID"), neighborID } });
      return *spacing / 2;
   };
   LeftRight width{ get_width(Side::Left, member.GetLeftID()), get_width(Side::Right, member.GetRightID()) };

   // If the edge of the deck is inside of an exterior girder, that part of the width on the other side is missing
   const bool hasLeft = member.GetLeftID() != INVALID_ID;
   const bool hasRight = member.GetRightID() != INVALID_ID;
   if (!hasLeft && hasRight && width.Left < 0.0) width = { 0.0, (std::max)(width.Right + width.Left, 0.0) };
   if (hasLeft && !hasRight && width.Right < 0.0) width = { (std::max)(width.Left + width.Right, 0.0), 0.0 };
   return width;
}
