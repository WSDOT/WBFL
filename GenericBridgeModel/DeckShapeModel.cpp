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
#include <GenericBridgeModel/DeckShapeModel.h>
#include <CoordGeom/SurfaceProfile.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::COGO::Direction;
using WBFL::COGO::Station;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::Shape;
using SlabPolygon = WBFL::Geometry::Polygon;
using Side = DeckShapeModel::Side;
using Taper = CastDeck::Overhang::Taper;

namespace
{
   Float64 GetFilletWidth(const GirderSegment& segment)
   {
      return segment.GetFilletShape() == FilletShape::Tapered ? segment.GetFillet() : 0.0;
   }

   // Points this close are the same point. Two of them would make a degenerate edge in a solid that is made of slab shapes.
   constexpr Float64 PointTolerance = 0.001; // 1 mm

   bool IsStrictlyBetween(Float64 a, Float64 x, Float64 b)
   {
      return a + PointTolerance < x && x < b - PointTolerance;
   }

   // Neighboring parts can end and start at the same point
   void AddPoint(SlabPolygon& polygon, Float64 x, Float64 y)
   {
      const IndexType nPoints = polygon.GetCount();
      if (0 < nPoints)
      {
         const auto& last = polygon.GetPoint(nPoints - 1);
         if (IsEqual(last.X(), x, PointTolerance) && IsEqual(last.Y(), y, PointTolerance)) return;
      }
      polygon.AddPoint(x, y);
   }
}

//////////////////////////////////////////////////////////////////////

class DeckShapeModel::Cut
{
public:
   Cut(const Bridge& bridge, const BridgePlanGeometry& geometry, const DeckSurface& surface, const Station& station, const OptionalDirection& direction) :
      m_Station(station), m_Direction(direction), m_Surface(surface), m_Origin(bridge.GetGeometry().GetBridgeAlignment()->LocatePoint(station, WBFL::COGO::OffsetType::AlongDirection, 0.0, Direction(0.0)))
   {
      const auto alignment = bridge.GetGeometry().GetBridgeAlignment();
      const Float64 ahead = alignment->GetBearing(station).GetValue();
      m_Left = direction ? direction->GetValue() : ahead + PI_OVER_2;
      if (sin(m_Left - ahead) < 0.0) m_Left += M_PI;
      m_DeckEdges = { Measure(geometry.GetDeckEdgePoint(Side::Left, station, direction)), Measure(geometry.GetDeckEdgePoint(Side::Right, station, direction)) };

      if (const auto roadway = surface.GetProfile().FindSurface(surface.GetSurfaceID()))
      {
         const auto profile = roadway->CreateSurfaceProfileSectionCut(station, Direction(ahead + PI_OVER_2).AngleBetween(Direction(m_Left)), true);
         for (IndexType i = 0; i < profile->GetSurfacePointCount(); i++)
         {
            const auto point = profile->GetSurfacePoint(i);
            if (IsInside(point->GetCutlineOffset())) m_RidgePoints.emplace_back(point->GetCutlineOffset(), point->GetElevation());
         }
      }
   }

   const Station& GetStation() const { return m_Station; }
   const OptionalDirection& GetDirection() const { return m_Direction; }
   Float64 GetLeftEdge() const { return m_DeckEdges.first; }
   Float64 GetRightEdge() const { return m_DeckEdges.second; }
   const std::vector<Point2d>& GetRidgePoints() const { return m_RidgePoints; } // between the edges of the deck, from left to right

   bool IsInside(Float64 x) const { return IsStrictlyBetween(GetLeftEdge(), x, GetRightEdge()); }

   Float64 Measure(const Point2d& point) const { return -(point.X() - m_Origin.X()) * cos(m_Left) - (point.Y() - m_Origin.Y()) * sin(m_Left); }
   Point2d Locate(Float64 x) const { return { m_Origin.X() - x * cos(m_Left), m_Origin.Y() - x * sin(m_Left) }; }

   Float64 GetElevation(Float64 x) const { return m_Surface.GetElevation(Locate(x)); }
   Float64 GetCrossSlope(Float64 x) const { return m_Surface.GetCrossSlope(Locate(x)); }

   // How much wider something is in the cut than normal to its direction
   Float64 GetStretch(const Direction& direction) const { return 1.0 / fabs(sin(m_Left - direction.GetValue())); }

private:
   Station m_Station;
   OptionalDirection m_Direction;
   const DeckSurface& m_Surface;
   Point2d m_Origin;
   Float64 m_Left; // direction of the cut to the left of the alignment
   std::pair<Float64, Float64> m_DeckEdges;
   std::vector<Point2d> m_RidgePoints;
};

struct DeckShapeModel::GirderInCut
{
   struct Edge
   {
      Float64 X;
      Float64 Y; // top of the girder
   };
   struct Surface
   {
      std::vector<Edge> Top; // from its left edge to its right edge
      Float64 Center;
   };
   std::vector<Surface> Surfaces;
   SuperstructureMember::Position Position;
   Float64 X;
   Float64 Haunch;
   Float64 Fillet; // width along the cut
   Float64 FilletDepth;
   Float64 FlangeThickness;
   Float64 Stretch;
};

//////////////////////////////////////////////////////////////////////

DeckShapeModel::DeckShapeModel(const Bridge& bridge) :
   m_Bridge(&bridge), m_Geometry(bridge), m_Surface(bridge)
{
}

const BridgeDeck& DeckShapeModel::GetDeck() const
{
   PRECONDITIONX(m_Bridge->GetDeck() != nullptr, _T("the bridge doesn't have a deck"));
   return *m_Bridge->GetDeck();
}

CastDeck::Overhang DeckShapeModel::GetOverhang(Side side) const
{
   const auto* deck = dynamic_cast<const CastDeck*>(&GetDeck());
   return deck ? deck->GetOverhang(side) : CastDeck::Overhang{ GetDeck().GetGrossDepth(), Taper::None };
}

DeckShapeModel::GirderInCut DeckShapeModel::CreateGirderInCut(const Cut& cut, const BridgePlanGeometry::GirderCrossing& crossing) const
{
   const auto& member = m_Bridge->GetMember(crossing.MemberID);
   const auto& segment = member.GetSegment(crossing.At.Segment);
   const Float64 Xs = 0.0 < crossing.DistancePastEnd ? std::clamp(crossing.At.Xs, 0.0, segment.GetLength()) : crossing.At.Xs;
   const auto section = segment.CreateGirderSection(Xs, SectionBias::Left);

   GirderInCut girder;
   girder.Position = member.GetPosition();
   girder.X = cut.Measure(crossing.Point);
   girder.Haunch = segment.GetHaunchDepth(Xs);
   girder.FlangeThickness = section->GetMinTopFlangeThickness();
   girder.Stretch = cut.GetStretch(m_Bridge->GetGirderLine(crossing.MemberID, crossing.At.Segment)->GetDirection());
   girder.Fillet = GetFilletWidth(segment) * girder.Stretch;
   girder.FilletDepth = (std::min)(GetFilletWidth(segment), girder.Haunch);

   const Float64 top = m_Surface.GetElevation(crossing.Point) - GetDeck().GetGrossDepth() - girder.Haunch;
   const auto origin = section->GetWorkPoint();
   for (MatingSurfaceIndexType surfaceIdx = 0; surfaceIdx < section->GetMatingSurfaceCount(); surfaceIdx++)
   {
      GirderInCut::Surface surface;
      auto add_point = [&](Float64 x, Float64 y) { surface.Top.push_back({ girder.X + x * girder.Stretch, top + y + x * segment.GetOrientation() }); };
      const Float64 center = section->GetMatingSurfaceLocation(surfaceIdx, false);
      surface.Center = girder.X + center * girder.Stretch;
      const auto profile = section->GetMatingSurfaceProfile(surfaceIdx, false);
      for (const auto& point : profile) add_point(point.X() - origin.X(), point.Y() - origin.Y());
      if (profile.empty()) for (const Float64 side : { -0.5, 0.5 }) add_point(center + side * section->GetMatingSurfaceWidth(surfaceIdx, false), 0.0);
      girder.Surfaces.push_back(surface);
   }
   return girder;
}

// The end of the bottom of the overhang at the outside edge of an exterior girder
void DeckShapeModel::AddOutsideEdge(SlabPolygon& slab, const Cut& cut, const GirderInCut& girder, Side side) const
{
   const auto overhang = GetOverhang(side);
   const auto& surface = side == Side::Left ? girder.Surfaces.front() : girder.Surfaces.back();
   const Float64 x = side == Side::Left ? surface.Top.front().X : surface.Top.back().X;
   if (overhang.TaperType == Taper::None) AddPoint(slab, x, cut.GetElevation(x) - overhang.EdgeDepth);
   if (overhang.TaperType == Taper::BottomOfTopFlange)
   {
      // The edge of the flange is normal to the roadway: its bottom is toward the high side of the slope on the left, and away from it on the right
      const Float64 dx = cut.GetCrossSlope(x) * girder.FlangeThickness * girder.Stretch;
      AddPoint(slab, x + dx, cut.GetElevation(surface.Center) - GetDeck().GetGrossDepth() - girder.Haunch - girder.FlangeThickness);
   }
}

void DeckShapeModel::AddHaunches(SlabPolygon& slab, const Cut& cut) const
{
   std::vector<GirderInCut> girders;
   for (const auto& crossing : m_Geometry.FindGirderCrossings(cut.GetStation(), cut.GetDirection()))
      if (crossing.DistancePastEnd == 0.0) girders.push_back(CreateGirderInCut(cut, crossing));
   std::sort(girders.begin(), girders.end(), [](const auto& a, const auto& b) { return a.X < b.X; });

   const Float64 depth = GetDeck().GetGrossDepth();
   auto ridge = cut.GetRidgePoints().begin();
   auto add_ridges = [&](Float64 end)
   {
      for (; ridge != cut.GetRidgePoints().end() && ridge->X() < end - PointTolerance; ++ridge) AddPoint(slab, ridge->X(), ridge->Y() - depth);
   };
   auto skip_ridges = [&](Float64 end)
   {
      while (ridge != cut.GetRidgePoints().end() && ridge->X() <= end + PointTolerance) ++ridge;
   };

   for (const auto& girder : girders)
   {
      const Float64 fillet = girder.Fillet;
      const Float64 filletDepth = girder.FilletDepth;
      for (IndexType surfaceIdx = 0; surfaceIdx < girder.Surfaces.size(); surfaceIdx++)
      {
         const auto& surface = girder.Surfaces[surfaceIdx];
         const Float64 left = surface.Top.front().X;
         const Float64 right = surface.Top.back().X;
         if (IsLT(left, cut.GetLeftEdge()) || IsLT(cut.GetRightEdge(), right)) continue; // not under the deck

         if (girder.Position == SuperstructureMember::Position::LeftExterior && surfaceIdx == 0)
         {
            AddOutsideEdge(slab, cut, girder, Side::Left);
         }
         else
         {
            add_ridges(left - fillet);
            AddPoint(slab, left - fillet, cut.GetElevation(left - fillet) - depth);
            AddPoint(slab, left, cut.GetElevation(left) - depth - filletDepth);
         }
         for (const auto& point : surface.Top) AddPoint(slab, point.X, point.Y);
         if (girder.Position == SuperstructureMember::Position::RightExterior && surfaceIdx == girder.Surfaces.size() - 1)
         {
            AddOutsideEdge(slab, cut, girder, Side::Right);
            ridge = cut.GetRidgePoints().end();
         }
         else
         {
            AddPoint(slab, right, cut.GetElevation(right) - depth - filletDepth);
            AddPoint(slab, right + fillet, cut.GetElevation(right + fillet) - depth);
            skip_ridges(right + fillet);
         }
      }
   }
   add_ridges(cut.GetRightEdge());
}

void DeckShapeModel::AddOverhangsAndRidges(SlabPolygon& slab, const Cut& cut) const
{
   // the exterior girders in this span, or the ones that are nearest
   using Crossing = BridgePlanGeometry::GirderCrossing;
   std::optional<Crossing> left, right;
   for (const auto& crossing : m_Geometry.FindGirderCrossings(cut.GetStation(), cut.GetDirection()))
   {
      const auto position = m_Bridge->GetMember(crossing.MemberID).GetPosition();
      if (position == SuperstructureMember::Position::Interior) continue;
      auto& nearest = position == SuperstructureMember::Position::LeftExterior ? left : right;
      if (!nearest || crossing.DistancePastEnd < nearest->DistancePastEnd) nearest = crossing;
   }

   const Float64 depth = GetDeck().GetGrossDepth();
   auto add_ridges = [&](Float64 start, Float64 end)
   {
      for (const auto& ridge : cut.GetRidgePoints()) if (IsStrictlyBetween(start, ridge.X(), end)) AddPoint(slab, ridge.X(), ridge.Y() - depth);
   };
   if (!left || !right || cut.Measure(right->Point) <= cut.Measure(left->Point)) return add_ridges(cut.GetLeftEdge(), cut.GetRightEdge());

   const auto leftGirder = CreateGirderInCut(cut, *left);
   const auto& leftEdge = leftGirder.Surfaces.front().Top.front();
   const Float64 start = leftGirder.Surfaces.front().Top.back().X + leftGirder.Fillet;
   AddOutsideEdge(slab, cut, leftGirder, Side::Left);
   AddPoint(slab, leftEdge.X, leftEdge.Y);
   AddPoint(slab, start, cut.GetElevation(start) - depth);

   const auto rightGirder = CreateGirderInCut(cut, *right);
   const auto& rightEdge = rightGirder.Surfaces.back().Top.back();
   const Float64 end = rightGirder.Surfaces.back().Top.front().X - rightGirder.Fillet;
   add_ridges(start, end);
   AddPoint(slab, end, cut.GetElevation(end) - depth);
   AddPoint(slab, rightEdge.X, rightEdge.Y);
   AddOutsideEdge(slab, cut, rightGirder, Side::Right);
}

std::unique_ptr<SlabPolygon> DeckShapeModel::CreateSlabShape(const Station& station, const OptionalDirection& direction, Bottom bottom) const
{
   const Cut cut(*m_Bridge, m_Geometry, m_Surface, station, direction);
   auto slab = std::make_unique<SlabPolygon>();
   const Float64 right = cut.GetElevation(cut.GetRightEdge());
   const Float64 left = cut.GetElevation(cut.GetLeftEdge());

   // the top from right to left, then the bottom from left to right
   AddPoint(*slab, cut.GetRightEdge(), right - GetOverhang(Side::Right).EdgeDepth);
   AddPoint(*slab, cut.GetRightEdge(), right);
   for (auto ridge = cut.GetRidgePoints().rbegin(); ridge != cut.GetRidgePoints().rend(); ++ridge) AddPoint(*slab, ridge->X(), ridge->Y());
   AddPoint(*slab, cut.GetLeftEdge(), left);
   AddPoint(*slab, cut.GetLeftEdge(), left - GetOverhang(Side::Left).EdgeDepth);
   if (bottom == Bottom::Overhangs) AddOverhangsAndRidges(*slab, cut);
   else AddHaunches(*slab, cut);

   slab->Offset(0.0, -m_Bridge->GetInitialOverlayDepth());
   return slab;
}

std::unique_ptr<SlabPolygon> DeckShapeModel::CreateHaunchShape(GirderIDType memberID, const Location& location, MatingSurfaceIndexType surfaceIdx) const
{
   const auto& member = m_Bridge->GetMember(memberID);
   const auto& segment = member.GetSegment(location.Segment);
   const auto section = segment.CreateGirderSection(location.Xs, SectionBias::Left);
   const MatingSurfaceIndexType nSurfaces = section->GetMatingSurfaceCount();
   PRECONDITION_INDEX(surfaceIdx, nSurfaces);

   const auto point = m_Bridge->LocatePoint(memberID, location.Segment, location.Xs);
   const Float64 direction = m_Bridge->GetGirderLine(memberID, location.Segment)->GetDirection().GetValue();
   const Float64 depth = GetDeck().GetGrossDepth();
   auto get_bottom_of_deck = [&](Float64 x) { return m_Surface.GetElevation(Point2d(point.X() + x * sin(direction), point.Y() - x * cos(direction))) - depth; };

   const Float64 haunch = segment.GetHaunchDepth(location.Xs);
   const Float64 fillet = GetFilletWidth(segment);
   const Float64 filletDepth = (std::min)(fillet, haunch);
   const Float64 center = section->GetMatingSurfaceLocation(surfaceIdx, false);
   const Float64 width = section->GetMatingSurfaceWidth(surfaceIdx, false);
   const Float64 left = center - width / 2;
   const Float64 right = center + width / 2;
   const Float64 top = get_bottom_of_deck(0.0) - haunch;

   auto shape = std::make_unique<SlabPolygon>();
   if (member.GetPosition() != SuperstructureMember::Position::LeftExterior || surfaceIdx != 0)
   {
      AddPoint(*shape, left - fillet, get_bottom_of_deck(left - fillet));
      AddPoint(*shape, left, get_bottom_of_deck(left) - filletDepth);
   }
   const auto profile = section->GetMatingSurfaceProfile(surfaceIdx, false);
   const auto origin = section->GetWorkPoint();
   for (const auto& p : profile) AddPoint(*shape, p.X() - origin.X(), top + p.Y() - origin.Y() + (p.X() - origin.X()) * segment.GetOrientation());
   if (profile.empty()) for (const Float64 x : { left, right }) AddPoint(*shape, x, top + x * segment.GetOrientation());
   if (member.GetPosition() != SuperstructureMember::Position::RightExterior || surfaceIdx != nSurfaces - 1)
   {
      AddPoint(*shape, right, get_bottom_of_deck(right) - filletDepth);
      AddPoint(*shape, right + fillet, get_bottom_of_deck(right + fillet));
   }
   shape->Offset(0.0, -m_Bridge->GetInitialOverlayDepth());
   return shape;
}

std::unique_ptr<WBFL::Geometry::CompositeShape> DeckShapeModel::CreateRailingShape(Side side, const Station& station, const OptionalDirection& direction) const
{
   const auto& railing = m_Bridge->GetRailingSystem(side);
   PRECONDITIONX(railing != nullptr, _T("the bridge doesn't have a railing system on this side"));

   const Cut cut(*m_Bridge, m_Geometry, m_Surface, station, direction);
   const Float64 x = side == Side::Left ? cut.GetLeftEdge() : cut.GetRightEdge();
   const Float64 y = cut.GetElevation(x) - m_Bridge->GetInitialOverlayDepth();
   const Float64 stretch = cut.GetStretch(m_Bridge->GetGeometry().GetBridgeAlignment()->GetBearing(station));

   auto shape = railing->CreateShape();
   shape->Rotate(Point2d(0, 0), atan(cut.GetCrossSlope(x)));
   auto shapeInCut = std::make_unique<WBFL::Geometry::CompositeShape>();
   for (IndexType i = 0; i < shape->GetShapeCount(); i++)
   {
      SlabPolygon part;
      for (const auto& point : shape->GetShape(i)->GetPolyPoints()) part.AddPoint(x + point.X() * stretch, y + point.Y());
      shapeInCut->AddShape(part, shape->GetShapeType(i));
   }
   return shapeInCut;
}

DeckShapeModel::Quantities DeckShapeModel::GetQuantities(IndexType nSectionsPerSpan) const
{
   PRECONDITION(0 < nSectionsPerSpan);
   const auto alignment = m_Bridge->GetGeometry().GetBridgeAlignment();
   const auto first = m_Bridge->GetGeometry().GetPierLine(0)->GetStation();
   auto measure = [&](Float64 Xb)
   {
      const auto slab = CreateSlabShape(alignment->IncrementStationBy(first, Xb), std::nullopt, Bottom::Haunches);
      return Quantities{ slab->GetProperties().GetArea(), slab->GetPerimeter() };
   };

   Quantities total;
   auto previous = measure(0.0);
   for (SpanIndexType spanIdx = 0; spanIdx < m_Bridge->GetPierCount() - 1; spanIdx++)
   {
      const Float64 start = m_Bridge->GetPierLocation(spanIdx);
      const Float64 length = m_Bridge->GetSpanLength(spanIdx) / nSectionsPerSpan;
      for (IndexType i = 1; i <= nSectionsPerSpan; i++)
      {
         const auto next = measure(start + i * length);
         total.Volume += length * (previous.Volume + next.Volume) / 2;
         total.SurfaceArea += length * (previous.SurfaceArea + next.SurfaceArea) / 2;
         previous = next;
      }
   }
   return total;
}
