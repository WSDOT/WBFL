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
#include <CoordGeom/GirderLine.h>
#include <CoordGeom/BridgeFramingGeometry.h>
#include <CoordGeom/Alignment.h>
#include <CoordGeom/PathSegment.h>
#include <CoordGeom/COGO.h>
#include <CoordGeom/XCoordGeom.h>

using namespace WBFL::COGO;

GirderLine::GirderLine(std::weak_ptr<const BridgeFramingGeometry> bridge,
   IDType girderLineID,
   IDType layoutLineID,
   GirderLineType type,
   IDType startPierID,
   MeasurementType startPierMeasurementType,
   MeasurementLocation startPierMeasurementLocation,
   IDType endPierID,
   MeasurementType endPierMeasurementType,
   MeasurementLocation endPierMeasurementLocation
) : 
   m_pBridge(bridge),
   m_ID(girderLineID),
   m_LayoutLineID(layoutLineID),
   m_Type(type)
{
   m_PierID[+EndType::Start] = startPierID;
   m_MeasurementType[+EndType::Start] = startPierMeasurementType;
   m_MeasurementLocation[+EndType::Start] = startPierMeasurementLocation;

   m_PierID[+EndType::End] = endPierID;
   m_MeasurementType[+EndType::End] = endPierMeasurementType;
   m_MeasurementLocation[+EndType::End] = endPierMeasurementLocation;

   UpdateGeometry();
}

std::shared_ptr<GirderLine> GirderLine::Create(const GirderLine& girderLine)
{
   return std::shared_ptr<GirderLine>(new GirderLine(girderLine));
}

std::shared_ptr<GirderLine> GirderLine::Create(std::weak_ptr<const BridgeFramingGeometry> bridge,
   IDType girderLineID,
   IDType layoutLineID,
   GirderLineType type,
   IDType startPierID,
   MeasurementType startPierMeasurementType,
   MeasurementLocation startPierMeasurementLocation,
   IDType endPierID,
   MeasurementType endPierMeasurementType,
   MeasurementLocation endPierMeasurementLocation
)
{
   std::shared_ptr<GirderLine> girder_line(new GirderLine(bridge, girderLineID, layoutLineID, type, startPierID, startPierMeasurementType, startPierMeasurementLocation, endPierID, endPierMeasurementType, endPierMeasurementLocation));
   return girder_line;
}

IDType GirderLine::GetID() const
{
   return m_ID;
}

IDType GirderLine::GetLayoutLineID() const
{
   return m_LayoutLineID;
}

std::shared_ptr<const PierLine> GirderLine::GetPierLine(EndType endType) const
{
   return m_PierLine[+endType];
}

Float64 GirderLine::GetGirderLength() const
{
   return m_GirderLength;
}

Float64 GirderLine::GetSpanLength() const
{
   return m_SpanLength;
}

Float64 GirderLine::GetLayoutLength() const
{
   return m_LayoutLength;
}

const WBFL::Geometry::Point2d& GirderLine::GetPierPoint(EndType endType) const
{
   return m_PierPoint[+endType];
}

const WBFL::Geometry::Point2d& GirderLine::GetBearingPoint(EndType endType) const
{
   return m_BearingPoint[+endType];
}

const WBFL::Geometry::Point2d& GirderLine::GetEndPoint(EndType endType) const
{
   return m_EndPoint[+endType];
}

std::tuple<WBFL::Geometry::Point2d, WBFL::Geometry::Point2d, WBFL::Geometry::Point2d, WBFL::Geometry::Point2d, WBFL::Geometry::Point2d, WBFL::Geometry::Point2d> GirderLine::GetEndPoints() const
{
   return std::make_tuple(GetPierPoint(EndType::Start), GetEndPoint(EndType::Start), GetBearingPoint(EndType::Start),
      GetBearingPoint(EndType::End), GetEndPoint(EndType::End), GetPierPoint(EndType::End));
}

std::shared_ptr<const Path> GirderLine::GetPath() const
{
   return m_Path;
}

const Direction& GirderLine::GetDirection() const
{
   return m_Direction;
}

Float64 GirderLine::GetBearingOffset(EndType endType) const
{
   return m_BearingOffset[+endType];
}

Float64 GirderLine::GetEndDistance(EndType endType) const
{
   return m_EndDistance[+endType];
}

std::shared_ptr<const BridgeFramingGeometry> GirderLine::GetBridge()
{
   return m_pBridge.lock();
}

void GirderLine::UpdateGeometry()
{
   CreatePath();
   LocatePoints();
}

void GirderLine::CreatePath()
{
   // The girder line path goes from CL Pier to CL Pier
   auto bridge = GetBridge();

   auto layout_path = bridge->FindLayoutLine(m_LayoutLineID);
   PRECONDITION_FOUND(layout_path, m_LayoutLineID);

   // Get the pier lines that this girder line intersects with
   m_PierLine[+EndType::Start] = bridge->FindPierLine(m_PierID[+EndType::Start]);
   m_PierLine[+EndType::End] = bridge->FindPierLine(m_PierID[+EndType::End]);

   PRECONDITION_FOUND(m_PierLine[+EndType::Start], m_PierID[+EndType::Start]);
   PRECONDITION_FOUND(m_PierLine[+EndType::End], m_PierID[+EndType::End]);

   // Get CL Pier - Alignment intersection points
   m_PierPoint[+EndType::Start] = m_PierLine[+EndType::Start]->GetAlignmentPoint();
   m_PierPoint[+EndType::End] = m_PierLine[+EndType::End]->GetAlignmentPoint();

   if (m_Type == GirderLineType::Chord)
   {
      // girder line is a straight line cord between the intersection of the CL-piers
      auto start_line = GetGirderSpacingLine(EndType::Start);
      auto end_line = GetGirderSpacingLine(EndType::End);

      // intersect the spacing layout lines with the girder path
      auto [bSuccess1,pnt1] = layout_path->Intersect(start_line, m_PierPoint[+EndType::Start], true, true);
      if (!bSuccess1) THROW_COGO(NoIntersection);

      auto [bSuccess2,pnt2] = layout_path->Intersect(end_line, m_PierPoint[+EndType::End], true, true);
      if (!bSuccess2) THROW_COGO(NoIntersection);

      // create a work line through the points on the girder spacing measurement line
      WBFL::Geometry::Line2d line(pnt1, pnt2);

      // intersect the CL Piers with the girder work line
      m_PierPoint[+EndType::Start] = COGO::IntersectLines(m_PierLine[+EndType::Start]->GetCenterLine(), line);
      m_PierPoint[+EndType::End] = COGO::IntersectLines(m_PierLine[+EndType::End]->GetCenterLine(), line);

      // girder line is a straight line cord between the intersection of the CL-piers
      auto line_segment = PathSegment::Create(m_PierPoint[+EndType::Start], m_PierPoint[+EndType::End]);
      m_Path = Path::Create();
      m_Path->AddPathElement(line_segment);
   }
   else
   {
      // girder line is a sub-path of the layout path

      // determine where the girder path starts and ends... it goes between the points where the layout path crosses the CL piers
      for (auto endType : { EndType::Start, EndType::End })
      {
         auto [bSuccess, pnt] = layout_path->Intersect(m_PierLine[+endType]->GetCenterLine(), m_PierPoint[+endType], true, true);
         if (!bSuccess) THROW_COGO(NoIntersection);
         m_PierPoint[+endType] = pnt;
      }
      auto [start_distance, start_offset] = layout_path->DistanceAndOffset(m_PierPoint[+EndType::Start]);
      auto [end_distance, end_offset] = layout_path->DistanceAndOffset(m_PierPoint[+EndType::End]);

      auto subpath_elements = layout_path->CreateSubpath(start_distance, end_distance);
      m_Path = Path::Create();
      for (auto& subpath_element : subpath_elements)
      {
         m_Path->AddPathElement(subpath_element);
      }
   }

   m_LayoutLength = m_Path->GetLength();
   m_Direction = COGO::MeasureDirection(m_PierPoint[+EndType::Start], m_PierPoint[+EndType::End]);
}

void GirderLine::LocatePoints()
{
   // Bearings and girder ends are located by their distance from the pier, along the girder line
   std::array<Float64, 2> bearing; // distance from the CL pier to the CL bearing
   std::array<Float64, 2> end; // distance from the CL pier to the end of the girder
   for (auto endType : { EndType::Start, EndType::End })
   {
      const auto& connection_geometry = m_PierLine[+endType]->GetConnectionGeometry(endType == EndType::Start ? PierFaceType::Ahead : PierFaceType::Back);

      // converts a distance that is normal to the pier to a distance along the girder line
      auto girder_direction = m_Path->GetBearing(endType == EndType::Start ? 0.0 : m_LayoutLength);
      auto pier_normal = m_PierLine[+endType]->GetDirection().IncrementBy(-PI_OVER_2);
      Float64 cos_skew = cos(pier_normal.AngleBetween(girder_direction));
      auto along_girder = [cos_skew](Float64 distance, MeasurementType type) {return type == MeasurementType::NormalToItem ? distance / cos_skew : distance; };

      bearing[+endType] = along_girder(connection_geometry.BearingOffset, connection_geometry.BearingOffsetMeasurementType);

      Float64 end_distance = along_girder(connection_geometry.EndDistance, connection_geometry.EndDistanceMeasurementType);
      end[+endType] = (connection_geometry.EndDistanceMeasurementLocationType == MeasurementLocation::PierLine ? end_distance : bearing[+endType] - end_distance);

      // locate a point at a distance from the pier
      auto locate = [this, endType](Float64 distance) {return m_Path->PointOnCurve(endType == EndType::Start ? distance : m_LayoutLength - distance); };
      m_BearingPoint[+endType] = locate(bearing[+endType]);
      m_EndPoint[+endType] = locate(end[+endType]);

      m_BearingOffset[+endType] = bearing[+endType];
      m_EndDistance[+endType] = fabs(bearing[+endType] - end[+endType]); // using fabs because distances are always positive values
   }

   m_SpanLength = m_LayoutLength - bearing[+EndType::Start] - bearing[+EndType::End];
   m_GirderLength = m_LayoutLength - end[+EndType::Start] - end[+EndType::End];

   // The end distance is longer than the girder... something is messed up with the bridge geometry
   CHECK(m_EndDistance[+EndType::Start] + m_EndDistance[+EndType::End] < m_GirderLength);
}

WBFL::Geometry::Line2d GirderLine::GetGirderSpacingLine(EndType endType)
{
   PierFaceType pierFace = (endType == EndType::Start ? PierFaceType::Ahead : PierFaceType::Back);
   const auto& connection_geometry = m_PierLine[+endType]->GetConnectionGeometry(pierFace);

   WBFL::Geometry::Line2d girder_spacing_line;

   if (m_MeasurementType[+endType] == MeasurementType::AlongItem)
   {
      // Girder spacing is measured along the CL Pier or CL Bearing
      if (m_MeasurementLocation[+endType] == MeasurementLocation::PierLine)
      {
         // Girder spacing was measured along the CL Pier so layout lines
         // were defined based on this.
         // Intersect the centerline of the pier with the layout line
         girder_spacing_line = m_PierLine[+endType]->GetCenterLine();
      }
      else
      {
         // girder spacing is measured along CL Bearing
         // locate the CL Bearing line
         CHECK(m_MeasurementLocation[+endType] == MeasurementLocation::CenterlineBearing);

         MeasurementType brgOffsetMeasurement = connection_geometry.BearingOffsetMeasurementType;

         Float64 brgOffset = connection_geometry.BearingOffset;

         if (brgOffsetMeasurement == MeasurementType::NormalToItem)
         {
            // CL Bearing is located "brgOffset" from the CL Pier, measured normal to the pier
            // The CL Bearing line is parallel to the CL Pier line
            girder_spacing_line = m_PierLine[+endType]->GetCenterLine();

            // offset to make it the CL Bearing line
            girder_spacing_line.Offset(pierFace == PierFaceType::Ahead ? -brgOffset : brgOffset);
         }
         else
         {
            // CL Bearing line is located "brgOffset" along the centerline of this girder, measured
            // from the point where the centerline of this girder intersects with the CL pier
            // The CL Bearing line is parallel to the CL Pier line.

            // This input combination is not supported
            THROW_COGO(InvalidArgument);
         }
      }
   }
   else
   {
      // Girder spacing is measured normal to the alignment at the CL Pier or CL Bearing
      CHECK(m_MeasurementType[+endType] == MeasurementType::NormalToItem);

      if (m_MeasurementLocation[+endType] == MeasurementLocation::PierLine)
      {
         // Girder spacing was measured along the normal to the alignment where
         // the CL Pier intersects the alignment

         // get the alignment
         auto alignment = GetBridge()->GetBridgeAlignment();

         // get the station at the pier
         const auto& pier_station = m_PierLine[+endType]->GetStation();

         // get the normal to the alignment at this station
         auto alignment_normal = alignment->GetNormal(pier_station);

         // get the intersection of the pier and the alignment
         const auto& alignment_point = m_PierLine[+endType]->GetAlignmentPoint();

         // create line objects to represent the normal
         girder_spacing_line.SetExplicit(alignment_point, WBFL::Geometry::Vector2d(1.0, alignment_normal));
      }
      else
      {
         // Girder spacing was measured along the normal to the alignment where
         // the CL Bearing intersects the alignment

         CHECK(m_MeasurementLocation[+endType] == MeasurementLocation::CenterlineBearing);

         MeasurementType brgOffsetMeasurement = connection_geometry.BearingOffsetMeasurementType;

         Float64 brgOffset = connection_geometry.BearingOffset;

         if (brgOffsetMeasurement == MeasurementType::NormalToItem)
         {
            // CL Bearing is located "brgOffset" from the CL Pier, measured normal to the pier
            // The CL Bearing line is parallel to the CL Pier line
            const auto& centerline = m_PierLine[+endType]->GetCenterLine();

            // offset to make it the CL Bearing line
            auto cl_bearing = centerline.OffsetBy(pierFace == PierFaceType::Ahead ? -brgOffset : brgOffset);

            // get alignment
            auto alignment = GetBridge()->GetBridgeAlignment();

            // intersect CL bearing with alignment
            const auto& pier_point = m_PierLine[+endType]->GetAlignmentPoint();
            auto [bSuccess, brg_point] = alignment->Intersect(cl_bearing, pier_point, true, true);
            if (!bSuccess) THROW_COGO(NoIntersection);

            // get station and offset of CL Bearing/Alignment intersection point
            auto [cl_bearing_station,offset] = alignment->StationAndOffset(brg_point);
            CHECK(IsZero(offset));

            // get the normal at this station
            auto normal = alignment->GetNormal(cl_bearing_station);

            // create the work line
            girder_spacing_line.SetExplicit(brg_point, WBFL::Geometry::Vector2d(1.0, normal));
         }
         else
         {
            // CL Bearing line is located "brgOffset" along the centerline of this girder, measured
            // from the point where the centerline of this girder intersects with the CL pier
            // The CL Bearing line is parallel to the CL Pier line

            // This input combination is not supported
            THROW_COGO(InvalidArgument);
         }
      }
   }

   return girder_spacing_line;
}
