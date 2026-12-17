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
#include <CoordGeom/SurfaceProfile.h>

using namespace WBFL::COGO;

std::shared_ptr<SurfaceProfile> SurfaceProfile::Create()
{
   return std::shared_ptr<SurfaceProfile>(new SurfaceProfile);
}

void SurfaceProfile::SetSurface(std::weak_ptr<const Surface> surface)
{
   m_Surface = surface;
}

std::shared_ptr<const Surface> SurfaceProfile::GetSurface() const
{
   return m_Surface.lock();
}

void SurfaceProfile::SetStation(const Station& station)
{
   m_Station = station;
}

const Station& SurfaceProfile::GetStation() const
{
   return m_Station;
}

void SurfaceProfile::SetSkewAngle(const Angle& skewAngle)
{
   m_SkewAngle = skewAngle;
}

const Angle& SurfaceProfile::GetSkewAngle() const
{
   return m_SkewAngle;
}

void SurfaceProfile::SetDirection(const Direction& direction)
{
   m_Direction = direction;
}

const Direction& SurfaceProfile::GetDirection() const
{
   return m_Direction;
}

std::shared_ptr<SurfacePoint> SurfaceProfile::CreateSurfacePoint(const Station& station, Float64 normalOffset, Float64 cutlineOffset, Float64 elevation, const WBFL::Geometry::Point2d& location) 
{
   m_SurfacePoints.emplace_back(SurfacePoint::Create(station, normalOffset, cutlineOffset, elevation, location));
   auto surface_point = m_SurfacePoints.back();
   surface_point->SetSurface(GetSurface());
   return surface_point;
}

IndexType SurfaceProfile::GetSurfacePointCount() const
{
   return m_SurfacePoints.size();
}

std::shared_ptr<SurfacePoint> SurfaceProfile::GetSurfacePoint(IndexType surfacePointIdx)
{
   PRECONDITION_INDEX(surfacePointIdx, m_SurfacePoints.size());
   return m_SurfacePoints[surfacePointIdx];
}

std::shared_ptr<const SurfacePoint> SurfaceProfile::GetSurfacePoint(IndexType surfacePointIdx) const
{
   PRECONDITION_INDEX(surfacePointIdx, m_SurfacePoints.size());
   return m_SurfacePoints[surfacePointIdx];
}

Float64 SurfaceProfile::GetSurfacePointElevationChange(IndexType surfacePoint1Idx, IndexType surfacePoint2Idx) const
{
   // computes the change in elevation between two surface points
   auto surface_point_1 = GetSurfacePoint(surfacePoint1Idx);
   auto surface_point_2 = GetSurfacePoint(surfacePoint2Idx);
   return surface_point_2->GetElevation() - surface_point_1->GetElevation();
}

Float64 SurfaceProfile::GetElevationChange(IndexType surfacePointIdx, Float64 offset) const
{
   // Computes the change in elevation between a surface point and an offset measured from the surface point
   PRECONDITION_INDEX(surfacePointIdx, m_SurfacePoints.size());

   Float64 delta = 0;
   Float64 remaining = fabs(offset); // distance left to go
   if (0 <= offset)
   {
      // working left to right from the specified surface point
      for (IndexType idx = surfacePointIdx; idx < m_SurfacePoints.size() - 1 && 0 < remaining; idx++)
      {
         auto dist = Min(remaining, GetSegmentLength(idx)); // the point we are looking for may be in this segment
         if (0 < dist) delta += dist * GetSegmentSlope(idx);
         remaining -= dist;
      }
   }
   else
   {
      // working right to left from the specified surface point
      for (IndexType idx = surfacePointIdx; 0 < idx && 0 < remaining; idx--)
      {
         auto dist = Min(remaining, GetSegmentLength(idx - 1));
         if (0 < dist) delta -= dist * GetSegmentSlope(idx - 1); // slopes are positive upwards to the right
         remaining -= dist;
      }
   }

   return delta;
}

Float64 SurfaceProfile::GetSlope(IndexType surfacePointIdx, Float64 offset) const
{
   PRECONDITION_INDEX(surfacePointIdx, m_SurfacePoints.size());

   // if the offset is beyond the surface boundary the slope is 0
   Float64 edge = 0; // distance to the near edge of the segment
   Float64 distance = fabs(offset);
   if (0 <= offset)
   {
      // working left to right from the specified surface point
      for (IndexType idx = surfacePointIdx; idx < m_SurfacePoints.size() - 1; idx++)
      {
         auto length = GetSegmentLength(idx);
         if (::InRange(edge, distance, edge + length)) return GetSegmentSlope(idx);
         edge += length;
      }
   }
   else
   {
      // working right to left from the specified surface point
      for (IndexType idx = surfacePointIdx; 0 < idx; idx--)
      {
         auto length = GetSegmentLength(idx - 1);
         if (::InRange(edge, distance, edge + length)) return GetSegmentSlope(idx - 1);
         edge += length;
      }
   }

   return 0.0;
}

Float64 SurfaceProfile::GetSegmentLength(IndexType segmentIdx) const
{
   return GetSurfacePoint(segmentIdx)->GetLocation().Distance(GetSurfacePoint(segmentIdx + 1)->GetLocation());
}

Float64 SurfaceProfile::GetSegmentSlope(IndexType segmentIdx) const
{
   auto surface_point_1 = GetSurfacePoint(segmentIdx);
   auto surface_point_2 = GetSurfacePoint(segmentIdx+1);

   auto pnt1 = surface_point_1->GetPoint();
   auto pnt2 = surface_point_2->GetPoint();

   auto dist = surface_point_2->GetLocation().Distance(surface_point_1->GetLocation());

   auto dz = pnt2.Z() - pnt1.Z();

   return IsZero(dist) ? Float64_Max : dz / dist;
}

Float64 SurfaceProfile::GetSurfacePointOffset(IndexType surfacePointIdx) const
{
   return GetSurfacePoint(surfacePointIdx)->GetCutlineOffset();
}

std::pair<Float64,Float64> SurfaceProfile::GetSurfacePointOffsetAndElevation(IndexType surfacePointIdx) const
{
   auto sp = GetSurfacePoint(surfacePointIdx);
   return std::make_pair(sp->GetCutlineOffset(), sp->GetElevation());
}
