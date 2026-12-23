///////////////////////////////////////////////////////////////////////
// Math - Utility library of mathematical services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <Math\MathLib.h>
#include <Math\PiecewiseFunction.h>
#include <Math\XFunction.h>
#include <GeomModel\LineSegment2d.h>
#include <GeomModel\GeomOp2d.h>
#include <algorithm>

using namespace WBFL::Math;
using WBFL::Geometry::Point2d;

static const Float64 FLT_TOLER=1.0e-06; // close enough

namespace
{
   // The first point that isn't left of x (with MathEx's tolerance), or end
   std::vector<Point2d>::const_iterator FirstPointAtOrRightOf(const std::vector<Point2d>& points, Float64 x)
   {
      return std::lower_bound(points.begin(), points.end(), x, [](const Point2d& p, Float64 x) { return !::IsLE(x, p.X()); });
   }

   // The index of the right end of the segment that holds x: the first point at or right of x, but at least 1.
   // x must be in the range of the points, which must have at least two.
   IndexType SegmentEnd(const std::vector<Point2d>& points, Float64 x)
   {
      return Max((IndexType)1, (IndexType)(FirstPointAtOrRightOf(points, x) - points.begin()));
   }

   // y at x on the line through p1 and p2
   Float64 Interpolate(const Point2d& p1, const Point2d& p2, Float64 x)
   {
      CHECK(!IsEqual(p1.X(), p2.X())); // vertical segments not allowed
      return LinInterp(x - p1.X(), p1.Y(), p2.Y(), p2.X() - p1.X());
   }
}

PiecewiseFunction::PiecewiseFunction()
{
}

PiecewiseFunction::PiecewiseFunction(const std::vector<Point2d>& points) :
m_Points(points)
{
   SortPoints();
}

Float64 PiecewiseFunction::Evaluate(Float64 x) const
{
   if (m_Points.empty())
   {
      THROW_FUNCTION(Undefined, {{_T("x"), x}});
   }

   const Point2d& first = m_Points.front();
   const Point2d& last = m_Points.back();
   bool bLeft = x < first.X();
   if (bLeft || last.X() < x)
   {
      if (m_OutOfRangeBehavior == OutOfRangeBehavior::ThrowException)
      {
         THROW_FUNCTION(Undefined, {{_T("x"), x}});
      }

      // a one-point function has no line to extend, so it extends its value
      if (m_OutOfRangeBehavior == OutOfRangeBehavior::ExtendOuterValue || m_Points.size() == 1)
      {
         return bLeft ? first.Y() : last.Y();
      }

      // Extrapolate: extend the end segment
      auto n = m_Points.size();
      return bLeft ? Interpolate(m_Points[0], m_Points[1], x) : Interpolate(m_Points[n - 2], m_Points[n - 1], x);
   }

   // in range; at the ends, no interpolation is needed
   if (IsEqual(x, first.X()))
   {
      return first.Y();
   }
   if (IsEqual(x, last.X()))
   {
      return last.Y();
   }

   // x is strictly inside the range, so the segment's right end is an interior point or the last point
   // and its left end is left of x: the segment isn't vertical
   auto right = FirstPointAtOrRightOf(m_Points, x);
   CHECK(right != m_Points.begin() && right != m_Points.end());
   return Interpolate(*(right - 1), *right, x);
}

std::unique_ptr<Function> PiecewiseFunction::Clone() const
{
   std::unique_ptr<PiecewiseFunction> pfunc = std::make_unique<PiecewiseFunction>(m_Points);
   pfunc->m_OutOfRangeBehavior = m_OutOfRangeBehavior;

   return pfunc;
}

Range PiecewiseFunction::GetRange() const
{
   if (m_Points.empty())
   {
      return Range();
   }

   return Range(m_Points.front().X(),Range::BoundType::Bound,
                m_Points.back().X() ,Range::BoundType::Bound);
}

void WBFL::Math::PiecewiseFunction::SetOutOfRangeBehavior(OutOfRangeBehavior behavior)
{
   m_OutOfRangeBehavior = behavior;
}

WBFL::Math::PiecewiseFunction::OutOfRangeBehavior WBFL::Math::PiecewiseFunction::GetOutOfRangeBehavior() const
{
   return m_OutOfRangeBehavior;
}

IndexType PiecewiseFunction::GetPointCount() const
{
   return m_Points.size();
}

const Point2d& PiecewiseFunction::GetPoint(IndexType idx) const
{
   PRECONDITION_INDEX(idx, m_Points.size());
   return m_Points[idx];
}

const std::vector<Point2d>& PiecewiseFunction::GetPoints() const
{
   return m_Points;
}

void PiecewiseFunction::SetPoints(const std::vector<Point2d>& points)
{
   m_Points = points;
   SortPoints();
}

IndexType PiecewiseFunction::AddPoint(const Point2d& point)
{
   // the points are in order, so there's no need to sort them. The new point goes after the points with the same x,
   // so the points of a step keep the order they were given in
   auto position = std::upper_bound(m_Points.begin(), m_Points.end(), point.X(), [](Float64 x, const Point2d& p) { return x < p.X(); });
   m_Points.insert(position, point);
   return m_Points.size();
}

IndexType PiecewiseFunction::AddPoint(Float64 X,Float64 Y)
{
   return AddPoint(Point2d(X,Y));
}

IndexType PiecewiseFunction::AddPoints(const std::vector<Point2d>& points)
{
   m_Points.insert(m_Points.end(),points.begin(), points.end());
   SortPoints();
   return m_Points.size();
}

void PiecewiseFunction::Clear()
{
   m_Points.clear();
}

Int16 PiecewiseFunction::Intersect(const PiecewiseFunction& rOther,const Range& range, Point2d* p) const
{
   if (m_Points.size() < 2 || rOther.m_Points.size() < 2)
   {
      return 0; // no segments
   }

   // the range the functions have in common
   Range r = range.Intersection(GetRange()).Intersection(rOther.GetRange());
   if (r.IsNull())
   {
      return 0;
   }

   // the segments of each function that hold the common range (by the index of their right ends)
   IndexType this_curr  = SegmentEnd(m_Points, r.GetLeftBoundLocation());
   IndexType this_last  = SegmentEnd(m_Points, r.GetRightBoundLocation());
   IndexType other_curr = SegmentEnd(rOther.m_Points, r.GetLeftBoundLocation());
   IndexType other_last = SegmentEnd(rOther.m_Points, r.GetRightBoundLocation());

   // walk over the segments, left to right, and look for an intersection
   while (true)
   {
      WBFL::Geometry::LineSegment2d this_seg(m_Points[this_curr-1],m_Points[this_curr]);
      WBFL::Geometry::LineSegment2d other_seg(rOther.m_Points[other_curr-1],rOther.m_Points[other_curr]);
      Point2d intersection_point;
      Int16 st = WBFL::Geometry::GeometricOperations::Intersect(this_seg, other_seg, &intersection_point);
      if (st != 0 && range.IsInRange(intersection_point.X())) // the intersection could be outside the range
      {
         *p = intersection_point;
         return st;
      }

      if (this_curr == this_last && other_curr == other_last)
      {
         return 0; // no intersection found
      }

      // move to the next segment of the function whose segment ends first (this one's, when they end together),
      // never past either function's last segment
      bool bOtherEndsFirst = rOther.m_Points[other_curr].X() < m_Points[this_curr].X();
      if (other_curr < other_last && (this_curr == this_last || bOtherEndsFirst))
      {
         other_curr++;
      }
      else
      {
         this_curr++;
      }
   }
}

void PiecewiseFunction::GetMaximumsInRange(const Range& range, Float64* pMin, Float64* pMax) const
{
   Float64 left_bnd = range.GetLeftBoundLocation();
   Float64 right_bnd = range.GetRightBoundLocation();

   if (m_Points.empty() || FLT_TOLER <= right_bnd - m_Points.back().X())
   {
      // the range ends right of the function
      THROW_FUNCTION(Undefined, {{_T("left"), left_bnd}, {_T("right"), right_bnd}});
   }

   Float64 left_y = Evaluate(left_bnd);
   Float64 min_y(left_y);
   Float64 max_y(left_y);

   // the points from the left end of the range to its right end
   bool bRightAtPoint = false;
   for (auto point = FirstPointAtOrRightOf(m_Points, left_bnd); point != m_Points.end() && point->X() <= right_bnd; point++)
   {
      min_y = Min(min_y, point->Y());
      max_y = Max(max_y, point->Y());
      if (right_bnd - point->X() < FLT_TOLER)
      {
         bRightAtPoint = true; // the range ends at this point
         break;
      }
   }

   if (!bRightAtPoint)
   {
      // the range ends inside a segment
      Float64 right_y = Evaluate(right_bnd);
      min_y = Min(min_y, right_y);
      max_y = Max(max_y, right_y);
   }

   *pMin = min_y;
   *pMax = max_y;
}

void PiecewiseFunction::MirrorAboutY(Float64 xLocation)
{
   // Mirror all points around xLocation. This is done with two operations:
   // 1) reverse order of points (so they stay in order of x)
   // 2) New x values = 2*xLocation - x
   std::reverse(m_Points.begin(), m_Points.end());

   for(auto& point : m_Points)
   {
      Float64 x = point.X();
      point.X() = 2*xLocation - x;
   }
}

void PiecewiseFunction::ResetOuterRange(const Range& range)
{
   Float64 xleft = range.GetLeftBoundLocation();
   Float64 xright = range.GetRightBoundLocation();

   auto size = m_Points.size();

   // New range must fit at outer edges of function
   if (size < 2 || m_Points[1].X()<=xleft || xright<=m_Points[size-2].X())
   {
      THROW_FUNCTION(Undefined, {{_T("left"), xleft}, {_T("right"), xright}});
   }

   // Set the new range
   m_Points[0].X() = xleft;
   m_Points.back().X() = xright;
}

void PiecewiseFunction::SortPoints()
{
   // stable, so the points of a step keep the order they were given in
   std::stable_sort(m_Points.begin(), m_Points.end(), [](const auto& p1, const auto& p2) {return p1.X() < p2.X(); });
}
