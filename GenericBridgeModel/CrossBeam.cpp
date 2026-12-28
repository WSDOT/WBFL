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
#include <GenericBridgeModel/CrossBeam.h>
#include <GenericBridgeModel/XGenericBridge.h>
#include <Math/PiecewiseFunction.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::PointDefinedArc;

namespace
{
   void CheckNotNegative(const LeftRight& value)
   {
      PRECONDITION(0.0 <= value.Left);
      PRECONDITION(0.0 <= value.Right);
   }

   /// Makes an arc that is below the top of the lower cross beam
   PointDefinedArc CreateArc(const Point2d& start, const Point2d& end, Float64 radius, bool bUpward, const std::vector<Point2d>& top, IndexType arcIdx)
   {
      PointDefinedArc arc;
      if (!arc.Initialize(start.X(), start.Y(), end.X(), end.Y(), radius, bUpward))
         THROW_GENERICBRIDGE(CrossBeamArc, { { _T("arc"), arcIdx } });

      for (IndexType i = 1; i < top.size(); i++)
      {
         // the part of the arc under this part of the top
         const Float64 left = (std::max)(start.X(), top[i - 1].X());
         const Float64 right = (std::min)(end.X(), top[i].X());
         if (right <= left) continue;

         const Float64 slope = (top[i].Y() - top[i - 1].Y()) / (top[i].X() - top[i - 1].X());
         if (!arc.IsBelowLine(left, top[i - 1].Y() + slope * (left - top[i - 1].X()), right, top[i - 1].Y() + slope * (right - top[i - 1].X())))
            THROW_GENERICBRIDGE(CrossBeamArc, { { _T("arc"), arcIdx } });
      }
      return arc;
   }

   /// Adds the points along an arc after its start, up to and including its end
   void AddPoints(const PointDefinedArc& arc, int nSegments, std::vector<Point2d>& points)
   {
      for (int i = 1; i <= nSegments; i++)
      {
         Float64 x, y;
         arc.PointAtFraction(Float64(i) / nSegments, x, y);
         points.emplace_back(x, y);
      }
   }
}

CrossBeam::CrossBeam(const Dimensions& dimensions) :
   m_Dimensions(dimensions)
{
   PRECONDITION(0.0 <= dimensions.UpperHeight);
   PRECONDITION(0.0 <= dimensions.UpperWidth);
   PRECONDITION(0.0 <= dimensions.LowerWidth);
   CheckNotNegative(dimensions.EndHeight);
   CheckNotNegative(dimensions.EndTaper);
   PRECONDITIONX(0.0 < dimensions.EndHeight.Left || dimensions.EndTaper.Left == 0.0, _T("a tapered end needs a height"));
   PRECONDITIONX(0.0 < dimensions.EndHeight.Right || dimensions.EndTaper.Right == 0.0, _T("a tapered end needs a height"));
}

const CrossBeam::Dimensions& CrossBeam::GetDimensions() const
{
   return m_Dimensions;
}

CrossBeam::SlopedEnds CrossBeam::GetSlopedEnds() const
{
   return { false, false };
}

Point2d CrossBeam::GetLeftCorner(const std::vector<Point2d>& top) const
{
   return Point2d(top.front().X() + m_Dimensions.EndTaper.Left, top.front().Y() - m_Dimensions.EndHeight.Left);
}

Point2d CrossBeam::GetRightCorner(const std::vector<Point2d>& top) const
{
   return Point2d(top.back().X() - m_Dimensions.EndTaper.Right, top.back().Y() - m_Dimensions.EndHeight.Right);
}

//////////////////////////////////////////////////////////////////////

BasicCrossBeam::BasicCrossBeam(const Dimensions& dimensions, const LeftRight& slopeHeight, const LeftRight& slopeEnd) :
   CrossBeam(dimensions), m_SlopeHeight(slopeHeight), m_SlopeEnd(slopeEnd)
{
   CheckNotNegative(slopeHeight);
   CheckNotNegative(slopeEnd);
}

CrossBeam::Bottom BasicCrossBeam::CreateBottom(const std::vector<Point2d>& top, const ColumnLayout&) const
{
   const auto& endHeight = GetDimensions().EndHeight;
   const auto leftCorner = GetLeftCorner(top);
   const auto rightCorner = GetRightCorner(top);
   const Float64 leftSlopeEnd = top.front().X() + m_SlopeEnd.Left;
   const Float64 rightSlopeEnd = top.back().X() - m_SlopeEnd.Right;

   Bottom bottom;
   bottom.Points.push_back(leftCorner);
   if (!IsZero(m_SlopeHeight.Left) && !IsZero(m_SlopeEnd.Left))
      bottom.Points.emplace_back(leftSlopeEnd, leftCorner.Y() - m_SlopeHeight.Left);

   // between the sloped parts the bottom breaks where the top does. The depth changes linearly from one end to the other.
   const Float64 firstBreak = (std::max)(leftSlopeEnd, leftCorner.X());
   const Float64 lastBreak = (std::min)(rightSlopeEnd, rightCorner.X());
   const Float64 length = top.back().X() - top.front().X();
   for (const auto& point : top)
   {
      if (::InRange(firstBreak, point.X(), lastBreak))
      {
         const Float64 depth = ::LinInterp(point.X() - top.front().X(), endHeight.Left + m_SlopeHeight.Left, endHeight.Right + m_SlopeHeight.Right, length);
         bottom.Points.emplace_back(point.X(), point.Y() - depth);
      }
   }

   if (!IsZero(m_SlopeHeight.Right) && !IsZero(m_SlopeEnd.Right))
      bottom.Points.emplace_back(rightSlopeEnd, rightCorner.Y() - m_SlopeHeight.Right);
   bottom.Points.push_back(rightCorner);
   return bottom;
}

CrossBeam::SlopedEnds BasicCrossBeam::GetSlopedEnds() const
{
   return { !IsZero(m_SlopeEnd.Left), !IsZero(m_SlopeEnd.Right) };
}

//////////////////////////////////////////////////////////////////////

ScallopedCrossBeam::ScallopedCrossBeam(const Dimensions& dimensions, std::vector<Float64> columnDepths, std::vector<Float64> radii) :
   CrossBeam(dimensions), m_ColumnDepths(std::move(columnDepths)), m_Radii(std::move(radii))
{
   const auto isPositive = [](Float64 value) { return 0.0 < value; };
   PRECONDITIONX(std::all_of(m_ColumnDepths.begin(), m_ColumnDepths.end(), isPositive), _T("the depths must be more than zero"));
   PRECONDITIONX(std::all_of(m_Radii.begin(), m_Radii.end(), isPositive), _T("the radii must be more than zero"));
}

CrossBeam::Bottom ScallopedCrossBeam::CreateBottom(const std::vector<Point2d>& top, const ColumnLayout& columns) const
{
   const auto nColumns = columns.GetCount();
   if (m_ColumnDepths.size() != nColumns || m_Radii.size() != nColumns + 1)
      THROW_GENERICBRIDGE(ScallopCount);

   // the ends of the arcs: the corners and the columns
   const WBFL::Math::PiecewiseFunction topElevation(top);
   std::vector<Point2d> ends{ GetLeftCorner(top) };
   for (ColumnIndexType colIdx = 0; colIdx < nColumns; colIdx++)
   {
      const Float64 x = columns.GetLayout().GetOffset(colIdx);
      ends.emplace_back(x, topElevation.Evaluate(x) - m_ColumnDepths[colIdx]);
   }
   ends.push_back(GetRightCorner(top));

   Bottom bottom;
   bottom.Points.push_back(ends.front());
   for (IndexType arcIdx = 0; arcIdx < m_Radii.size(); arcIdx++)
   {
      if (ends[arcIdx] == ends[arcIdx + 1]) continue; // the overhang ends at the column

      const int nSegments = 24; // the depth is calculated from straight lines between these points
      AddPoints(CreateArc(ends[arcIdx], ends[arcIdx + 1], m_Radii[arcIdx], true, top, arcIdx), nSegments, bottom.Points);
   }
   return bottom;
}

//////////////////////////////////////////////////////////////////////

PointDefinedCrossBeam::PointDefinedCrossBeam(const Dimensions& dimensions, std::vector<BottomPoint> points, std::vector<Line> lines) :
   CrossBeam(dimensions), m_Points(std::move(points)), m_Lines(std::move(lines))
{
   PRECONDITION(m_Lines.size() == m_Points.size() + 1);
   PRECONDITIONX(std::all_of(m_Lines.begin(), m_Lines.end(), [](const auto& line) { return line.Type == LineType::Straight || 0.0 < line.Radius; }), _T("the radius of an arc must be more than zero"));
}

PointDefinedCrossBeam::PointDefinedCrossBeam(const Dimensions& dimensions, std::vector<BottomPoint> points) :
   CrossBeam(dimensions), m_Points(std::move(points)), m_Lines(m_Points.size() + 1)
{
}

CrossBeam::Bottom PointDefinedCrossBeam::CreateBottom(const std::vector<Point2d>& top, const ColumnLayout&) const
{
   const WBFL::Math::PiecewiseFunction topElevation(top);
   const auto leftCorner = GetLeftCorner(top);
   std::vector<Point2d> ends{ leftCorner };
   for (const auto& point : m_Points)
   {
      const Float64 x = leftCorner.X() + point.X;
      ends.emplace_back(x, topElevation.Evaluate(x) - point.Depth);
   }
   ends.push_back(GetRightCorner(top));

   Bottom bottom;
   bottom.Points.push_back(ends.front());
   for (IndexType lineIdx = 0; lineIdx < m_Lines.size(); lineIdx++)
   {
      const auto& start = ends[lineIdx];
      const auto& end = ends[lineIdx + 1];
      if (end.X() < start.X() && !IsEqual(start.X(), end.X()))
         THROW_GENERICBRIDGE(CrossBeamPoints, { { _T("point"), (std::min)(lineIdx, m_Points.size() - 1) } });

      const auto& line = m_Lines[lineIdx];
      if (line.Type == LineType::Straight)
      {
         bottom.Points.push_back(end);
      }
      else
      {
         const auto arc = CreateArc(start, end, line.Radius, line.Type == LineType::ArcUpward, top, lineIdx);
         AddPoints(arc, arc.GetSegmentCount(), bottom.Points);
         bottom.Arcs.push_back({ start.X(), end.X(), arc });
      }
   }
   return bottom;
}
