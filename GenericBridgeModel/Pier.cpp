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
#include <GenericBridgeModel/Pier.h>
#include <GeomModel/CompositeShape.h>
#include <GeomModel/GeomOp2d.h>
#include <GeomModel/LineSegment2d.h>
#include <GeomModel/Polygon.h>
#include <GeomModel/Rectangle.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::LineSegment2d;
using WBFL::Geometry::Point2d;

namespace
{
   void RemoveDuplicates(std::vector<Point2d>& points)
   {
      points.erase(std::unique(points.begin(), points.end()), points.end());
   }

   /// Moves the end of a line to where it crosses a segment. A line that doesn't cross it isn't changed.
   void CutOff(Point2d& end, const Point2d& next, const Point2d& segmentStart, const Point2d& segmentEnd)
   {
      Point2d intersection;
      if (WBFL::Geometry::GeometricOperations::Intersect(LineSegment2d(segmentStart, segmentEnd), LineSegment2d(end, next), &intersection) == 1)
         end = intersection;
   }

   std::shared_ptr<WBFL::Geometry::Rectangle> CreateRectangle(Float64 center, Float64 top, Float64 width, Float64 height)
   {
      auto rectangle = std::make_shared<WBFL::Geometry::Rectangle>(Point2d(0.0, 0.0), width, height);
      rectangle->SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter, Point2d(center, top));
      return rectangle;
   }
}

CrossBeamGeometry::CrossBeamGeometry(const Pier& pier)
{
   const auto& crossBeam = pier.GetCrossBeam();
   const auto& columns = pier.GetColumnLayout();
   const auto& dimensions = crossBeam.GetDimensions();
   m_Origin = pier.ConvertCrossBeamToPier(0.0);
   m_UpperHeight = dimensions.UpperHeight;
   m_UpperWidth = dimensions.UpperWidth;
   m_LowerWidth = dimensions.LowerWidth;
   m_SlopedEnds = crossBeam.GetSlopedEnds();
   if (pier.GetType() == PierType::Expansion)
   {
      for (const auto& line : pier.GetBearingLines()) m_UpperHalves.push_back(line.Offset);
      if (m_UpperHalves.empty()) m_UpperHalves.push_back(0.0);
   }

   const auto elevation = [&](Float64 x, Float64 depth) { return Point2d(x, pier.GetDeckElevation(x) - pier.GetDeckThickness() - depth); };
   const auto createTop = [&](Float64 left, Float64 right, Float64 depth)
   {
      std::vector<Point2d> top{ elevation(left, depth) };
      for (const auto& point : pier.GetDeckProfile())
      {
         if (left < point.X() && point.X() < right) top.push_back(elevation(point.X(), depth));
      }
      top.push_back(elevation(right, depth));
      RemoveDuplicates(top);
      return top;
   };

   const auto& taper = dimensions.EndTaper;
   const auto& overhang = columns.GetOverhang();
   const Float64 left = m_Origin - taper.Left;
   const Float64 right = left + overhang.Left + columns.GetLayout().GetWidth() + overhang.Right;

   // when the parts are connected, the tapered ends continue up to the top
   LeftRight extension{ 0.0, 0.0 };
   if (pier.GetType() == PierType::Integral)
   {
      if (0.0 < taper.Left) extension.Left = taper.Left * m_UpperHeight / dimensions.EndHeight.Left;
      if (0.0 < taper.Right) extension.Right = taper.Right * m_UpperHeight / dimensions.EndHeight.Right;
   }

   m_Top = createTop(left - extension.Left, right + extension.Right, 0.0);
   m_LowerTop = createTop(left, right, m_UpperHeight);
   m_Bottom = crossBeam.CreateBottom(m_LowerTop, columns);
   RemoveDuplicates(m_Bottom.Points);

   m_LowerTopElevation.AddPoints(m_LowerTop);
   m_BottomElevation.AddPoints(m_Bottom.Points);
}

const std::vector<Point2d>& CrossBeamGeometry::GetSurface(CrossBeamSurface surface) const
{
   switch (surface)
   {
   case CrossBeamSurface::Top: return m_Top;
   case CrossBeamSurface::LowerTop: return m_LowerTop;
   case CrossBeamSurface::Bottom: return m_Bottom.Points;
   } // coverage: every known surface returns above
   PRECONDITIONX(false, _T("unknown surface of a cross beam"));
   return m_Top; // coverage: the line above always throws
}

Float64 CrossBeamGeometry::GetLength(CrossBeamSurface surface) const
{
   const auto& points = GetSurface(surface);
   return points.back().X() - points.front().X();
}

std::vector<Point2d> CrossBeamGeometry::CreateOffsetSurface(CrossBeamSurface surface, Float64 offset) const
{
   auto points = GetSurface(surface);
   if (points.size() < 2) return points; // the cross beam doesn't have a length
   for (auto& point : points) point.Offset(0.0, offset);

   const auto& bottom = m_Bottom.Points;
   const auto last = points.size() - 1;
   CutOff(points[0], points[1], m_Top.front(), bottom.front());
   CutOff(points[last], points[last - 1], m_Top.back(), bottom.back());
   if (m_SlopedEnds.Left) CutOff(points[0], points[1], bottom[0], bottom[1]);
   if (m_SlopedEnds.Right) CutOff(points[last], points[last - 1], bottom[bottom.size() - 1], bottom[bottom.size() - 2]);
   RemoveDuplicates(points);
   return points;
}

std::unique_ptr<WBFL::Geometry::Shape> CrossBeamGeometry::CreateProfile(CrossBeamParts parts) const
{
   auto profile = std::make_unique<WBFL::Geometry::Polygon>();
   profile->AddPoints(parts == CrossBeamParts::Lower ? m_LowerTop : m_Top);
   profile->AddPoints({ m_Bottom.Points.rbegin(), m_Bottom.Points.rend() });
   return profile;
}

Float64 CrossBeamGeometry::GetDepth(Float64 Xxb, CrossBeamParts parts) const
{
   const Float64 x = m_Origin + Xxb;
   const auto arc = std::find_if(m_Bottom.Arcs.begin(), m_Bottom.Arcs.end(), [x](const auto& part) { return part.Start <= x && x <= part.End; });
   const Float64 bottom = arc == m_Bottom.Arcs.end() ? m_BottomElevation.Evaluate(x) : arc->Arc.Evaluate(x);
   const Float64 depth = m_LowerTopElevation.Evaluate(x) - bottom;
   return parts == CrossBeamParts::Lower ? depth : depth + m_UpperHeight;
}

std::unique_ptr<WBFL::Geometry::Shape> CrossBeamGeometry::CreateSection(Float64 Xxb, CrossBeamParts parts) const
{
   const Float64 top = m_LowerTopElevation.Evaluate(m_Origin + Xxb);
   const auto lower = CreateRectangle(0.0, top, m_LowerWidth, GetDepth(Xxb, CrossBeamParts::Lower));
   if (parts == CrossBeamParts::Lower) return lower->CreateClone();

   auto section = std::make_unique<WBFL::Geometry::CompositeShape>();
   section->AddShape(lower);
   if (m_UpperHalves.empty()) section->AddShape(CreateRectangle(0.0, top + m_UpperHeight, m_UpperWidth, m_UpperHeight));
   for (Float64 center : m_UpperHalves) section->AddShape(CreateRectangle(center, top + m_UpperHeight, m_UpperWidth / 2, m_UpperHeight));
   return section;
}

//////////////////////////////////////////////////////////////////////

void Pier::OnChanged()
{
   m_CrossBeamGeometry.reset();
   m_RebarLayout.reset();
}

void Pier::SetType(PierType type)
{
   m_Type = type;
   OnChanged();
}

PierType Pier::GetType() const
{
   return m_Type;
}

void Pier::SetSkewAngle(Float64 skewAngle)
{
   PRECONDITION(fabs(skewAngle) < PI_OVER_2);
   m_SkewAngle = skewAngle;
   OnChanged();
}

Float64 Pier::GetSkewAngle() const
{
   return m_SkewAngle;
}

void Pier::SetCurbLineOffset(const LeftRight& offset)
{
   PRECONDITION(offset.Left <= offset.Right);
   m_CurbLineOffset = offset;
   OnChanged();
}

LeftRight Pier::GetCurbLineOffset() const
{
   return m_CurbLineOffset;
}

LeftRight Pier::GetSkewedCurbLineOffset() const
{
   const Float64 cosSkew = cos(m_SkewAngle);
   return { m_CurbLineOffset.Left / cosSkew, m_CurbLineOffset.Right / cosSkew };
}

void Pier::SetDeck(std::vector<Point2d> profile, Float64 thickness)
{
   PRECONDITIONX(!profile.empty(), _T("the deck needs a profile"));
   PRECONDITIONX(std::is_sorted(profile.begin(), profile.end(), [](const auto& a, const auto& b) { return a.X() < b.X(); }), _T("the points must be from left to right"));
   PRECONDITION(0.0 <= thickness);
   m_DeckProfile = std::move(profile);
   m_DeckThickness = thickness;
   OnChanged();
}

const std::vector<Point2d>& Pier::GetDeckProfile() const
{
   return m_DeckProfile;
}

Float64 Pier::GetDeckThickness() const
{
   return m_DeckThickness;
}

Float64 Pier::GetDeckElevation(Float64 Xp) const
{
   PRECONDITIONX(!m_DeckProfile.empty(), _T("the pier doesn't have a deck yet"));
   return WBFL::Math::PiecewiseFunction(m_DeckProfile).Evaluate(Xp);
}

void Pier::SetColumnLayout(const ColumnLayout& columns)
{
   m_ColumnLayout = columns;
   OnChanged();
}

const ColumnLayout& Pier::GetColumnLayout() const
{
   PRECONDITIONX(m_ColumnLayout.has_value(), _T("the pier doesn't have columns yet"));
   return *m_ColumnLayout;
}

void Pier::SetCrossBeam(std::shared_ptr<const CrossBeam> crossBeam)
{
   PRECONDITION_NOT_NULL(crossBeam);
   m_CrossBeam = std::move(crossBeam);
   OnChanged();
}

const CrossBeam& Pier::GetCrossBeam() const
{
   PRECONDITIONX(m_CrossBeam != nullptr, _T("the pier doesn't have a cross beam yet"));
   return *m_CrossBeam;
}

void Pier::SetBearingLines(std::vector<BearingLine> bearingLines)
{
   m_BearingLines = std::move(bearingLines);
   OnChanged();
}

const std::vector<BearingLine>& Pier::GetBearingLines() const
{
   return m_BearingLines;
}

Float64 Pier::ConvertPierToCurbLine(Float64 Xp) const
{
   return Xp - GetSkewedCurbLineOffset().Left;
}

Float64 Pier::ConvertCurbLineToPier(Float64 Xcl) const
{
   return Xcl + GetSkewedCurbLineOffset().Left;
}

Float64 Pier::ConvertPierToCrossBeam(Float64 Xp) const
{
   return Xp - ConvertCrossBeamToPier(0.0);
}

Float64 Pier::ConvertCrossBeamToPier(Float64 Xxb) const
{
   // the overhang is measured from the first column to the top corner of the lower cross beam
   const auto& columns = GetColumnLayout();
   return columns.GetLayout().GetOffset(0) - columns.GetOverhang().Left + GetCrossBeam().GetDimensions().EndTaper.Left + Xxb;
}

const CrossBeamGeometry& Pier::GetCrossBeamGeometry() const
{
   if (!m_CrossBeamGeometry) m_CrossBeamGeometry = std::make_shared<CrossBeamGeometry>(*this);
   return *m_CrossBeamGeometry;
}

CrossBeamParts Pier::GetStructuralParts(StageIndexType stageIdx) const
{
   return 0 < stageIdx && m_Type == PierType::Integral ? CrossBeamParts::All : CrossBeamParts::Lower;
}

Float64 Pier::GetColumnLocation(ColumnIndexType colIdx) const
{
   return ConvertPierToCrossBeam(GetColumnLayout().GetLayout().GetOffset(colIdx));
}

Float64 Pier::GetTopOfColumnElevation(ColumnIndexType colIdx) const
{
   return GetDeckElevation(GetColumnLayout().GetLayout().GetOffset(colIdx)) - m_DeckThickness - GetCrossBeamGeometry().GetDepth(GetColumnLocation(colIdx), CrossBeamParts::All);
}

Float64 Pier::GetBaseOfColumnElevation(ColumnIndexType colIdx) const
{
   return GetColumnLayout().GetColumn(colIdx).GetBaseElevation(GetTopOfColumnElevation(colIdx));
}

Float64 Pier::GetColumnHeight(ColumnIndexType colIdx) const
{
   return GetColumnLayout().GetColumn(colIdx).GetHeight(GetTopOfColumnElevation(colIdx));
}

Float64 Pier::GetColumnLength(ColumnIndexType colIdx) const
{
   return GetColumnLayout().GetColumn(colIdx).GetLength(GetTopOfColumnElevation(colIdx));
}

const TransverseLayout& Pier::GetBearings(IndexType lineIdx) const
{
   PRECONDITION_INDEX(lineIdx, m_BearingLines.size());
   return m_BearingLines[lineIdx].Bearings;
}

Float64 Pier::GetBearingLocation(IndexType lineIdx, IndexType brgIdx) const
{
   return ConvertPierToCrossBeam(GetBearings(lineIdx).GetOffset(brgIdx));
}

Float64 Pier::GetBearingElevation(IndexType lineIdx, IndexType brgIdx) const
{
   return GetDeckElevation(GetBearings(lineIdx).GetOffset(brgIdx)) - m_DeckThickness - GetCrossBeam().GetDimensions().UpperHeight;
}

void Pier::SetRebarLayout(std::shared_ptr<const RebarLayout> rebarLayout)
{
   m_RebarLayout = std::move(rebarLayout);
}

const std::shared_ptr<const RebarLayout>& Pier::GetRebarLayout() const
{
   return m_RebarLayout;
}

//////////////////////////////////////////////////////////////////////

CrossBeamRebarRow::CrossBeamRebarRow(const Pier& pier, Float64 start, Float64 end, CrossBeamSurface surface, Float64 cover, const Bars& bars) :
   RebarRow(start, end, bars), m_Surface(surface)
{
   const Float64 distance = cover + bars.Rebar->GetNominalDiameter() / 2;
   m_Line = pier.GetCrossBeamGeometry().CreateOffsetSurface(surface, surface == CrossBeamSurface::Bottom ? distance : -distance);
   const Float64 origin = pier.ConvertCrossBeamToPier(0.0);
   for (auto& point : m_Line) point.Offset(-origin, 0.0);
}

Point2d CrossBeamRebarRow::OnGetAnchorPoint(Float64 distFromStart) const
{
   return Point2d(0.0, WBFL::Math::PiecewiseFunction(m_Line).Evaluate(GetStart() + distFromStart));
}

std::vector<Point2d> CrossBeamRebarRow::GetProfile() const
{
   const WBFL::Math::PiecewiseFunction line(m_Line);
   std::vector<Point2d> profile;

   // the bars can't be drawn past the ends of the cross beam
   const Float64 start = (std::max)(GetStart(), m_Line.front().X());
   const Float64 end = (std::min)(GetEnd(), m_Line.back().X());
   if (end < start) return profile;

   profile.emplace_back(start, line.Evaluate(start));
   std::copy_if(m_Line.begin(), m_Line.end(), std::back_inserter(profile), [=](const auto& point) { return start < point.X() && point.X() < end; });
   profile.emplace_back(end, line.Evaluate(end));
   RemoveDuplicates(profile);
   return profile;
}

std::vector<Point2d> CrossBeamRebarRow::GetHookedProfile(const LeftRight& extension) const
{
   auto profile = GetProfile();
   if (profile.size() < 2) return profile;

   // Turns into the cross beam: down from the top and up from the bottom
   const auto createHook = [this](const Point2d& previous, const Point2d& end, HookType hook, Float64 length, bool bLeftEnd)
   {
      Float64 angle = 0.0;
      switch (hook)
      {
      case HookType::Hook90: angle = ToRadians(105.0); break;
      case HookType::Hook135: angle = ToRadians(135.0); break;
      case HookType::Hook180: angle = ToRadians(165.0); break;
      default: PRECONDITIONX(false, _T("unknown type of hook"));
      } // coverage: every path above breaks or throws
      if (bLeftEnd == (m_Surface == CrossBeamSurface::Bottom)) angle *= -1;
      const Float64 direction = atan2(end.Y() - previous.Y(), end.X() - previous.X()) + angle;
      return Point2d(end.X() + length * cos(direction), end.Y() + length * sin(direction));
   };

   const auto& bars = GetBars();
   const auto n = profile.size();
   std::optional<Point2d> left, right;
   if (bars.LeftHook != HookType::None) left = createHook(profile[1], profile[0], bars.LeftHook, extension.Left, true);
   if (bars.RightHook != HookType::None) right = createHook(profile[n - 2], profile[n - 1], bars.RightHook, extension.Right, false);
   if (left) profile.insert(profile.begin(), *left);
   if (right) profile.push_back(*right);
   return profile;
}
