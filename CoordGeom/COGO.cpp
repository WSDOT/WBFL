///////////////////////////////////////////////////////////////////////
// CoordGeom - Coordinate Geometry Library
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

#include <CoordGeom/CoordGeomLib.h>
#include <CoordGeom/COGO.h>
#include <CoordGeom/CompoundCurve.h>
#include <CoordGeom/XCoordGeom.h>
#include <CoordGeom/Alignment.h>

#include <GeomModel/GeomOp2d.h>
#include <GeomModel/Polygon.h>
#include <GeomModel/Circle2d.h>
#include <GeomModel/Arc.h>

using namespace WBFL::COGO;

namespace
{
   /// Value of a station that must be normalized because there isn't an alignment to interpret its station zone
   Float64 NormalizedValue(const Station& station)
   {
      if (!station.IsNormalized()) THROW_COGO(BadStation);
      return station.GetValue();
   }
}


std::tuple<std::_tstring, std::_tstring, std::_tstring> COGO::ParseAngleTags(const std::_tstring& strFormat)
{
   std::_tstring::size_type posFirst = strFormat.find(_T(","));
   std::_tstring::size_type posSecond = strFormat.find(_T(","), posFirst + 1);

   PRECONDITIONX(posFirst != std::_tstring::npos && posSecond != std::_tstring::npos, _T("The format must have a degree, a minute and a second tag, separated by commas"));

   std::_tstring strDegTag, strMinTag, strSecTag;
   strDegTag.assign(strFormat, 0, posFirst);
   strMinTag.assign(strFormat, posFirst + 1, posSecond - posFirst - 1);
   strSecTag.assign(strFormat, posSecond + 1, std::_tstring::npos);

   return std::make_tuple(strDegTag, strMinTag, strSecTag);;
}


std::tuple<short,unsigned short,Float64> COGO::ToDMS(Float64 value)
{
   value = ToDegrees(value);

   short sign = BinarySign(value);
   value = fabs(value);

   short deg = (short)floor(value);
   value -= deg;
   value *= 60;
   unsigned short min = (unsigned short)floor(value);
   value -= min;
   Float64 sec = value * 60;

   if (IsZero(60. - sec, 0.051)) // 59.95 ==> 60.0, 59.94 ==> 59.9
   {
      sec = 0.;
      min += 1;
   }

   if (min == 60)
   {
      min = 0;
      deg += 1;
   }

   deg *= sign;

   return std::make_tuple(deg, min, sec);
}

Float64 COGO::FromDMS(short deg, unsigned short min, Float64 sec)
{
   if ((min < 0 || 60 <= min) || (sec < 0.0 || 60.0 <= sec))
      THROW_COGO(InvalidAngle);


   Float64 angle;
   angle = BinarySign(deg) * (abs(deg) + (Float64)min / 60. + sec / 3600.);

   angle = ToRadians(angle);

   return angle;
}

Float64 COGO::NormalizeAngle(Float64 angle)
{
   return WBFL::Geometry::GeometricOperations::NormalizeAngle(angle);
}

bool COGO::IsPointBeforeStart(const WBFL::Geometry::Point2d& start, const WBFL::Geometry::Point2d& end, const WBFL::Geometry::Point2d& point)
{
   auto [distance,direction] = ComputeInverse(start, end);

   auto newPoint = WBFL::Geometry::GeometricOperations::GlobalToLocal(start, direction.GetValue(), point);

   return newPoint.X() < 0 ? true : false;
}

bool COGO::IsPointAfterEnd(const WBFL::Geometry::Point2d& start, const WBFL::Geometry::Point2d& end, const WBFL::Geometry::Point2d& point)
{
   auto [distance,direction] = ComputeInverse(start, end);

   auto newPoint = WBFL::Geometry::GeometricOperations::GlobalToLocal(end, direction.GetValue(), point);

   return 0 < newPoint.X() ? true : false;
}

WBFL::Geometry::Line2d COGO::CreateParallelLine(const WBFL::Geometry::Point2d& p, const Direction& direction, Float64 offset)
{
   Float64 dir = direction.GetValue();
   Float64 normal = dir - PI_OVER_2; // normal to the line, in the direction of offset
   auto offset_point = LocateByDistanceAndDirection(p, offset, normal, 0.0); // point the line passes through

   WBFL::Geometry::Vector2d v(1.0,dir); // direction of the line

   return WBFL::Geometry::Line2d(offset_point, v);
}


WBFL::COGO::Angle COGO::MeasureAngle(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& vertex, const WBFL::Geometry::Point2d& to)
{
   return WBFL::Geometry::GeometricOperations::Angle(from, vertex, to);
}

Float64 COGO::MeasureArea(const std::vector<WBFL::Geometry::Point2d>& vPoints)
{
   WBFL::Geometry::Polygon shape;
   shape.AddPoints(vPoints);
   return shape.GetProperties().GetArea();
}

Float64 COGO::MeasureDistance(const WBFL::Geometry::Point2d& p1, const WBFL::Geometry::Point2d& p2)
{
   return p1.Distance(p2);
}

WBFL::COGO::Direction COGO::MeasureDirection(const WBFL::Geometry::Point2d& p1, const WBFL::Geometry::Point2d& p2)
{
   auto [distance,direction] = ComputeInverse(p1, p2);
   return direction;
}

std::pair<Float64,WBFL::COGO::Direction> COGO::ComputeInverse(const WBFL::Geometry::Point2d& p1, const WBFL::Geometry::Point2d& p2)
{
   auto size = p2 - p1;

   Float64 dir = atan2(size.Dy(), size.Dx());
   if (IsZero(dir))
   {
      dir = 0.0;
   }
   else if (dir < 0)
   {
      dir += TWO_PI;
   }

   return std::make_pair(size.Magnitude(), dir);
}

WBFL::Geometry::Point2d COGO::LocateByDistanceAndAngle(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& to, Float64 distance, const WBFL::COGO::Angle& angle, Float64 offset)
{
   // Get the back sight direction
   auto back_sight = MeasureDirection(to, from);
   auto normal = back_sight.IncrementBy(PI_OVER_2); // normal to the back sight

   // Locate a point at the desired offset. This will be the reference point from which we located the desired point
   auto ref_point = LocateByDistanceAndDirection(to, offset, normal, 0.00);

   // Locate the new point. Direction of line is the back sight plus the angle
   back_sight.Increment(angle);
   auto point = LocateByDistanceAndDirection(ref_point, distance, back_sight, 0.00);
   return point;
}

WBFL::Geometry::Point2d COGO::LocateByDistanceAndDeflectionAngle(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& to, Float64 distance, const Angle& defAngle, Float64 offset)
{
   // Get the back sight direction
   auto back_sight = MeasureDirection(to, from);
   auto normal = back_sight.IncrementBy(PI_OVER_2); // normal to the back sight

   // Locate a point at the desired offset. This will be the reference point from which we located the desired point
   auto ref_point = LocateByDistanceAndDirection(to, offset, normal, 0.00);

   // Locate the new point. Direction of line is the back sight plus the angle + 180def
   Float64 dir = defAngle.GetValue();
   dir += M_PI;
   back_sight.Increment(dir);
   auto point = LocateByDistanceAndDirection(ref_point, distance, back_sight, 0.00);
   return point;
}

WBFL::Geometry::Point2d COGO::LocateByDistanceAndDirection(const WBFL::Geometry::Point2d& from, Float64 distance, const Direction& direction, Float64 offset)
{
   auto [x,y] = from.GetLocation();
   Float64 dir = direction.GetValue();

   Float64 sindir = sin(dir);
   Float64 cosdir = cos(dir);

   Float64 dx = distance * cosdir;
   Float64 dy = distance * sindir;

   // Point on line
   x += dx;
   y += dy;

   // Apply offset
   x += offset * sindir;
   y -= offset * cosdir;

   return WBFL::Geometry::Point2d(x, y);
}

WBFL::Geometry::Point2d COGO::LocatePointOnLine(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& to, Float64 distance, Float64 offset)
{
   // Get the direction of the line going from "from" to "to"
   auto line_direction = MeasureDirection(from, to);
   auto normal = line_direction.IncrementBy(-PI_OVER_2); // subtract 90deg to get the direction of the right normal line

   // Locate the offset "from" point
   auto pnt_offset = LocateByDistanceAndDirection(from, offset, normal, 0.0);

   // Locate the point
   auto point = LocateByDistanceAndDirection(pnt_offset, distance, line_direction, 0.00);
   return point;
}

std::pair<WBFL::Geometry::Point2d, WBFL::Geometry::Point2d>  COGO::LocateParallelLineByPoints(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& to, Float64 offset)
{
   WBFL::Geometry::LineSegment2d ls(from, to);
   auto newLS = WBFL::Geometry::GeometricOperations::CreateParallelLineSegment(ls, offset);
   return std::make_pair(newLS.GetStartPoint(), newLS.GetEndPoint());
}

WBFL::Geometry::LineSegment2d COGO::LocateParallelLineSegment(const WBFL::Geometry::LineSegment2d& ls, Float64 offset)
{
   return WBFL::Geometry::GeometricOperations::CreateParallelLineSegment(ls, offset);
}

WBFL::Geometry::Point2d COGO::IntersectBearings(const WBFL::Geometry::Point2d& p1, const Direction& dir1, Float64 offset1, const WBFL::Geometry::Point2d& p2, const Direction& dir2, Float64 offset2)
{
   auto line1 = CreateParallelLine(p1, dir1, offset1);
   auto line2 = CreateParallelLine(p2, dir2, offset2);

   WBFL::Geometry::Point2d point;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(line1, line2, &point);
   if (nIntersections != 1)
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectBearingAndCircle(const WBFL::Geometry::Point2d& p1, const Direction& dir1, Float64 offset1, const WBFL::Geometry::Point2d& center, Float64 radius, const WBFL::Geometry::Point2d& nearest)
{
   PRECONDITION(0.0 < radius);

   auto line = CreateParallelLine(p1, dir1, offset1);

   WBFL::Geometry::Circle2d circle(center, radius);

   WBFL::Geometry::Point2d i1, i2;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(line, circle, &i1, &i2);

   WBFL::Geometry::Point2d point;
   if (nIntersections == 1)
   {
      point = i1;
   }
   else if(nIntersections == 2)
   {
      Float64 d1 = nearest.Distance(i1);
      Float64 d2 = nearest.Distance(i2);
      if (d2 < d1)
      {
         point = i2;
      }
      else
      {
         point = i1;
      }
   }
   else
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectCircles(const WBFL::Geometry::Point2d& center1, Float64 radius1, const WBFL::Geometry::Point2d& center2, Float64 radius2, const WBFL::Geometry::Point2d& nearest)
{
   PRECONDITION(0.0 < radius1);
   PRECONDITION(0.0 < radius2);

   WBFL::Geometry::Circle2d circle1(center1, radius1);
   WBFL::Geometry::Circle2d circle2(center2, radius2);

   WBFL::Geometry::Point2d i1, i2;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(circle1, circle2, &i1, &i2);

   WBFL::Geometry::Point2d point;
   if (nIntersections == 1)
   {
      point = i1;
   }
   else if (nIntersections == 2)
   {
      Float64 d1 = nearest.Distance(i1);
      Float64 d2 = nearest.Distance(i2);
      if (d2 < d1)
      {
         point = i2;
      }
      else
      {
         point = i1;
      }
   }
   else
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectLineByPointsAndCircle(const WBFL::Geometry::Point2d& p1, const WBFL::Geometry::Point2d& p2, Float64 offset, const WBFL::Geometry::Point2d& center, Float64 radius, const WBFL::Geometry::Point2d& nearest)
{
   PRECONDITION(0.0 < radius);

   WBFL::Geometry::Line2d line(p1, p2);
   auto offset_line = WBFL::Geometry::GeometricOperations::CreateParallelLine(line, offset);

   WBFL::Geometry::Circle2d circle(center, radius);

   WBFL::Geometry::Point2d i1, i2;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(offset_line, circle, &i1, &i2);

   WBFL::Geometry::Point2d point;
   if (nIntersections == 1)
   {
      point = i1;
   }
   else if (nIntersections == 2)
   {
      Float64 d1 = nearest.Distance(i1);
      Float64 d2 = nearest.Distance(i2);
      if (d2 < d1)
      {
         point = i2;
      }
      else
      {
         point = i1;
      }
   }
   else
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectLinesByPoints(const WBFL::Geometry::Point2d& p11, const WBFL::Geometry::Point2d& p12, Float64 offset1, const WBFL::Geometry::Point2d& p21, const WBFL::Geometry::Point2d& p22, Float64 offset2)
{
   WBFL::Geometry::Line2d l1(p11, p12);
   auto offset_line_1 = WBFL::Geometry::GeometricOperations::CreateParallelLine(l1, offset1);

   WBFL::Geometry::Line2d l2(p21, p22);
   auto offset_line_2 = WBFL::Geometry::GeometricOperations::CreateParallelLine(l2, offset2);

   WBFL::Geometry::Point2d point;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(offset_line_1, offset_line_2, &point);
   if (nIntersections != 1)
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectLineSegments(const WBFL::Geometry::LineSegment2d& ls1, Float64 offset1, const WBFL::Geometry::LineSegment2d& ls2, Float64 offset2)
{
   return IntersectLinesByPoints(ls1.GetStartPoint(), ls1.GetEndPoint(), offset1, ls2.GetStartPoint(), ls2.GetEndPoint(), offset2);
}

WBFL::Geometry::Point2d COGO::IntersectLineSegmentAndCircle(const WBFL::Geometry::LineSegment2d& ls, Float64 offset, const WBFL::Geometry::Point2d& center, Float64 radius, const WBFL::Geometry::Point2d& nearest)
{
   PRECONDITION(0 < radius);

   WBFL::Geometry::Line2d line(ls.GetStartPoint(),ls.GetEndPoint());
   auto offset_line = WBFL::Geometry::GeometricOperations::CreateParallelLine(line,offset);

   WBFL::Geometry::Circle2d circle(center, radius);

   WBFL::Geometry::Point2d i1, i2;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(offset_line, circle, &i1, &i2);

   WBFL::Geometry::Point2d point;
   if (nIntersections == 1)
   {
      point = i1;
   }
   else if (nIntersections == 2)
   {
      Float64 d1 = nearest.Distance(i1);
      Float64 d2 = nearest.Distance(i2);
      if (d2 < d1)
      {
         point = i2;
      }
      else
      {
         point = i1;
      }
   }
   else
   {
      THROW_COGO(NoIntersection);
   }

   return point;
}

WBFL::Geometry::Point2d COGO::IntersectLineAndCircle(const WBFL::Geometry::Line2d& line, const WBFL::Geometry::Circle2d& circle, const WBFL::Geometry::Point2d& nearest)
{
   WBFL::Geometry::Point2d p1, p2;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(line, circle, &p1, &p2);
   if (nIntersections == 0) THROW_COGO(NoIntersection);
   if (nIntersections == 1) return p1;

   CHECK(nIntersections == 2);
   return nearest.Distance(p2) < nearest.Distance(p1) ? p2 : p1;
}

WBFL::Geometry::Point2d COGO::IntersectLines(const WBFL::Geometry::Line2d& line1, const WBFL::Geometry::Line2d& line2)
{
   WBFL::Geometry::Point2d point;
   auto nIntersections = WBFL::Geometry::GeometricOperations::Intersect(line1, line2, &point);
   if (nIntersections <= 0)
   {
      THROW_COGO(NoIntersection);
   }
   CHECK(nIntersections == 1);
   return point;
}

WBFL::Geometry::Point2d COGO::ProjectPointOnLineByPoints(const WBFL::Geometry::Point2d& point, const WBFL::Geometry::Point2d& start, const WBFL::Geometry::Point2d& end, Float64 offset)
{
   WBFL::Geometry::Line2d line(start, end);
   auto offset_line = WBFL::Geometry::GeometricOperations::CreateParallelLine(line, offset);
   return WBFL::Geometry::GeometricOperations::PointOnLineNearest(offset_line, point);
}

WBFL::Geometry::Point2d COGO::ProjectPointOnLineSegment(const WBFL::Geometry::Point2d& point, const WBFL::Geometry::LineSegment2d& segment, Float64 offset)
{
   WBFL::Geometry::Line2d line(segment.GetStartPoint(), segment.GetEndPoint());
   auto offset_line = WBFL::Geometry::GeometricOperations::CreateParallelLine(line, offset);
   return WBFL::Geometry::GeometricOperations::PointOnLineNearest(offset_line, point);
}

std::vector<WBFL::Geometry::Point2d> COGO::DivideArc(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& vertex, const WBFL::Geometry::Point2d& to, IndexType nParts)
{
   WBFL::Geometry::Arc arc(from, vertex, to);
   return arc.Divide(nParts);
}

std::vector<WBFL::Geometry::Point2d> COGO::DivideBetweenPoints(const WBFL::Geometry::Point2d& from, const WBFL::Geometry::Point2d& to, IndexType nParts)
{
   WBFL::Geometry::LineSegment2d segment(from, to);
   return segment.Divide(nParts);
}

namespace
{
   /// Direction from the center of the first circle to its tangent point. Traveling along the tangent line, from the first circle to the
   /// second one, is a clockwise move around the first circle when sign is CW. The first tangent point is then on the left side of the
   /// line from center1 to center2.
   /// @param offset Distance from center2 to a line through center1 that is parallel to the tangent line. This is the difference between the
   /// radii if the circles are on the same side of the tangent line and the sum if they are on opposite sides
   Direction TangentRadialDirection(const WBFL::Geometry::Point2d& center1, const WBFL::Geometry::Point2d& center2, Float64 offset, TangentSign sign)
   {
      Float64 distance = center1.Distance(center2);
      if (IsZero(distance)) THROW_COGO(CoincidentPoints);

      Float64 x = offset / distance;
      if (IsEqual(fabs(x), 1.0)) x = ::BinarySign(x); // the circles touch
      if (1.0 < fabs(x)) THROW_COGO(NoTangent); // the circles overlap, or one is inside the other

      Angle theta(acos(x));
      auto direction = COGO::MeasureDirection(center1, center2);
      return sign == TangentSign::CW ? direction.IncrementBy(theta) : direction.IncrementBy(-theta);
   }
}

std::pair<WBFL::Geometry::Point2d, WBFL::Geometry::Point2d> COGO::CrossingTangents(const WBFL::Geometry::Point2d& center1, Float64 radius1, const WBFL::Geometry::Point2d& center2, Float64 radius2, TangentSign sign)
{
   PRECONDITION(0 < radius1);
   PRECONDITION(0 < radius2);

   // the tangent line crosses between the circles, so the tangent points are on opposite sides of their circles
   auto radial = TangentRadialDirection(center1, center2, radius1 + radius2, sign);
   return std::make_pair(LocateByDistanceAndDirection(center1, radius1, radial, 0.0), LocateByDistanceAndDirection(center2, -radius2, radial, 0.0));
}

std::pair<WBFL::Geometry::Point2d, WBFL::Geometry::Point2d> COGO::ExternalTangents(const WBFL::Geometry::Point2d& center1, Float64 radius1, const WBFL::Geometry::Point2d& center2, Float64 radius2, TangentSign sign)
{
   PRECONDITION(0 < radius1);
   PRECONDITION(0 < radius2);

   // the tangent points are on the same side of their circles
   auto radial = TangentRadialDirection(center1, center2, radius1 - radius2, sign);
   return std::make_pair(LocateByDistanceAndDirection(center1, radius1, radial, 0.0), LocateByDistanceAndDirection(center2, radius2, radial, 0.0));
}

WBFL::Geometry::Point2d COGO::TangentPoint(const WBFL::Geometry::Point2d& center, Float64 radius, const WBFL::Geometry::Point2d& point, TangentSign sign)
{
   PRECONDITION(0 < radius);

   Float64 distance = center.Distance(point);
   if (IsZero(distance)) THROW_COGO(CoincidentPoints);
   if (distance <= radius) THROW_COGO(PointInCircle);

   return LocateByDistanceAndDirection(center, radius, TangentRadialDirection(center, point, radius, sign), 0.0); // the point is a circle with a radius of zero
}

Int8 COGO::CompareStations(std::shared_ptr<const Alignment> alignment, const Station& s1, const Station& s2)
{
   if (alignment)
   {
      return alignment->CompareStations(s1, s2);
   } // coverage: every path above returns
   else
   {
      return CompareNormalizedStations(s1, s2);
   }
} // coverage: every path above returns

Int8 COGO::CompareNormalizedStations(const Station& s1, const Station& s2)
{
   return ::Sign(NormalizedValue(s2) - NormalizedValue(s1)); // return 0, 1, or -1
}

Float64 COGO::ConvertToNormalizedStation(std::shared_ptr<const Alignment> alignment, const Station& s)
{
   return alignment ? alignment->ConvertToNormalizedStation(s).GetValue() : NormalizedValue(s);
}

Station COGO::ConvertFromNormalizedStation(std::shared_ptr<const Alignment> alignment, Float64 normalizedStation)
{
   return alignment ? alignment->ConvertFromNormalizedStation(normalizedStation) : Station(normalizedStation);
}

Station COGO::ConvertFromNormalizedStation(std::shared_ptr<const Alignment> alignment, const Station& station)
{
   return ConvertFromNormalizedStation(alignment, NormalizedValue(station));
}

Float64 COGO::DistanceBetweenStations(std::shared_ptr<const Alignment> alignment, const Station& s1, const Station& s2)
{
   return alignment ? alignment->DistanceBetweenStations(s1, s2) : NormalizedValue(s2) - NormalizedValue(s1);
}

Station& COGO::IncrementStation(std::shared_ptr<const Alignment> alignment, Station& station, Float64 distance)
{
   if (alignment) return alignment->IncrementStation(station, distance);

   station.SetValue(NormalizedValue(station) + distance);
   return station;
}

Station COGO::IncrementStationBy(std::shared_ptr<const Alignment> alignment, const Station& station, Float64 distance)
{
   return alignment ? alignment->IncrementStationBy(station, distance) : Station(NormalizedValue(station) + distance);
}
