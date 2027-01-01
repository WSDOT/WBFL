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

#pragma once

#include <GenericBridgeModel/Bridge.h>
#include <CoordGeom/Direction.h>
#include <CoordGeom/Station.h>
#include <optional>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Answers questions about the plan view of a bridge: where the deck, the curbs and the girders are, and the distances between them
      ///
      /// A cut goes through the alignment at a station, in a direction. Without a direction, it is normal to the alignment.
      /// Offsets are measured normal to the alignment and are negative to the left.
      class GENERICBRIDGEMODELCLASS BridgePlanGeometry
      {
      public:
         using Side = WBFL::GenericBridge::BridgeSide;
         using Location = WBFL::GenericBridge::SuperstructureMember::SegmentLocation;
         using OptionalDirection = std::optional<WBFL::COGO::Direction>;

         enum class CurbLine
         {
            Exterior, ///< the curb of the barrier along the edge of the deck
            Roadway ///< the curb along the roadway
         };

         struct StationOffset
         {
            WBFL::COGO::Station Station;
            Float64 Offset;
         };

         /// @param bridge the bridge. It must exist as long as this object.
         explicit BridgePlanGeometry(const WBFL::GenericBridge::Bridge& bridge);

         /// @name Edges of the deck
         /// @throw XGenericBridge if the cut doesn't cross the edge of the deck
         /// @{
         WBFL::Geometry::Point2d GetDeckEdgePoint(Side side, const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;
         StationOffset GetDeckEdgeOffset(Side side, const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;

         /// @brief The curb line. Its distance from the edge of the deck is measured normal to the alignment. The bridge must have a railing system on that side.
         StationOffset GetCurbOffset(Side side, CurbLine curbLine, const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;
         /// @}

         /// @name Girders
         /// @{
         StationOffset GetStationAndOffset(GirderIDType memberID, const Location& location) const;

         /// @brief The shortest distance from the alignment at a station to the line through a segment. Negative if the segment is to the left.
         Float64 GetSegmentOffset(GirderIDType memberID, SegmentIndexType segIdx, const WBFL::COGO::Station& station) const;

         /// @brief The angle in plan between the first segment of a girder and another one, in radians, positive if the girder turns to the right. It is the planAngle of Tendon::GetSlope.
         Float64 GetPlanAngle(GirderIDType memberID, SegmentIndexType segIdx) const;

         /// @brief The point where a cut crosses a segment
         /// @param isExtended true to continue the segment past its ends
         /// @return empty if the cut doesn't cross it
         std::optional<WBFL::Geometry::Point2d> FindSegmentPoint(GirderIDType memberID, SegmentIndexType segIdx, const WBFL::COGO::Station& station, const OptionalDirection& direction, bool isExtended) const;

         /// @brief Where a cut crosses a girder
         struct GirderCrossing
         {
            GirderIDType MemberID;
            Location At; ///< past the end of the segment if the cut goes through a closure joint, or past the end of the girder
            WBFL::Geometry::Point2d Point;
            Float64 DistancePastEnd; ///< zero if the cut goes through the girder, otherwise from the end of the girder to the cut
         };

         /// @brief Where a cut crosses the girders. Girders that don't reach the cut are continued to it. Girders parallel to the cut are left out.
         /// @return in the order of the IDs of the girders
         std::vector<GirderCrossing> FindGirderCrossings(const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;

         /// @brief The distance from a girder to the edge of the deck, along the cut at a station. Negative if the edge is on the other side of the girder.
         /// @throw XGenericBridge if the cut doesn't cross the edge of the deck
         Float64 GetDeckOverhangAtStation(Side side, GirderIDType memberID, const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;

         /// @brief The distance from a girder to the edge of the deck, along the cut through a location on the girder
         /// @throw XGenericBridge if the cut doesn't cross the edge of the deck
         Float64 GetDeckOverhang(Side side, GirderIDType memberID, const Location& location, const OptionalDirection& direction = std::nullopt) const;

         /// @brief Where the line normal to a girder crosses another girder
         struct GirderBeside
         {
            Location At; ///< on the other girder. It is before its start or past its end if the line crosses it there.
            Float64 Distance;
         };

         /// @brief The place on another girder that is beside this one
         /// @return empty if a line normal to this girder doesn't cross the other one
         std::optional<GirderBeside> FindGirderBeside(GirderIDType memberID, const Location& location, GirderIDType otherID) const;

         /// @brief The distance to another girder, normal to this one
         /// @return empty if a line normal to this girder doesn't cross the other one
         std::optional<Float64> GetGirderSpacing(GirderIDType memberID, const Location& location, GirderIDType otherID) const;

         /// @brief The width of the deck that belongs to a girder: half way to the next girder, or to the edge of the deck
         /// @throw XGenericBridge if a neighbor isn't beside the girder, or the edge of the deck isn't
         WBFL::GenericBridge::LeftRight GetTributaryWidth(GirderIDType memberID, const Location& location) const;
         /// @}

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;

         struct Cut;
         Cut CreateCut(const WBFL::COGO::Station& station, const OptionalDirection& direction) const;
         WBFL::Geometry::Point2d FindDeckEdge(Side side, const Cut& cut) const;
         Float64 GetOverhang(Side side, const WBFL::COGO::GirderLine& girderLine, const WBFL::Geometry::Point2d& onGirder, const WBFL::Geometry::Point2d& edge) const;
      };
   }; // GenericBridgeTools
}; // WBFL
