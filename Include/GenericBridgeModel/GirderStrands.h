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

#include <GenericBridgeModel/GirderSegment.h>
#include <GenericBridgeModel/StrandGrid.h>
#include <array>
#include <optional>
#include <utility>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Where a pair of harping points is, one in each half of the girder
      struct GENERICBRIDGEMODELCLASS HarpingPoints
      {
         /// @brief What the distance is measured from
         enum class Reference
         {
            EndOfGirder, ///< toward the middle of the girder
            CenterOfGirder, ///< toward the ends of the girder
            Bearing ///< from the bearing at each end, toward the middle of the girder
         };

         enum class Measure { Distance, FractionOfGirderLength, FractionOfSpanLength };

         Float64 Start{ 0.0 }; ///< for the harping point near the start of the girder, not negative
         Float64 End{ 0.0 }; ///< for the harping point near the end of the girder, not negative
         Reference From{ Reference::EndOfGirder };
         Measure As{ Measure::Distance };
         std::optional<Float64> MinDistance; ///< smallest distance from the reference

         /// @brief The locations of both harping points, from the start of the girder. They are always on the girder.
         /// @param girderLength length of the girder
         /// @param startEndDistance from the start of the girder to the bearing
         /// @param endEndDistance from the bearing to the end of the girder
         std::pair<Float64, Float64> GetLocations(Float64 girderLength, Float64 startEndDistance, Float64 endEndDistance) const;
      };

      /// @brief The number of strands at each grid point at the harping points, for harped strands at the ends of the girder
      ///
      /// With an odd number of strands, the first grid point has a single strand at the ends. The strands have to be moved to other places at the harping points.
      /// @param endFill the strands at the ends of the girder
      /// @param sameGrid true if the grid is the same at the ends and at the harping points
      GENERICBRIDGEMODELFUNC StrandFill CreateHarpingPointFill(const StrandFill& endFill, bool sameGrid);

      /// @brief The way that a group of strands runs through a girder
      ///
      /// The strands are given at one or more sections of the girder. Between these sections they are straight, or have the curve of the girder.
      /// Before the first and after the last one they are level, or have the curve of the girder.
      ///
      /// For girders with precamber see Brice, Seguirant, Mizumori and Khaleghi, "Fabrication and design of precambered precast, prestressed
      /// concrete bridge girders", PCI Journal, May-June 2020.
      class GENERICBRIDGEMODELCLASS StrandPath
      {
      public:
         enum class Alignment
         {
            Straight, ///< a straight line between the sections, such as harped strands. The precamber changes their place in the cross section.
            FollowsGirder ///< a constant distance from the bottom of the girder for straight strands, which deviators hold in the form, or from its top for post-tensioned temporary strands in ducts
         };

         struct Section
         {
            Float64 Xs; ///< location, from the start of the girder
            std::vector<WBFL::Geometry::Point2d> Strands; ///< in the coordinates of the girder there
         };

         StrandPath() = default; ///< no strands

         /// @param sections at least one, in the order along the girder. Each has the same number of strands, in the same order.
         /// @param alignment how the strands run between the sections
         StrandPath(std::vector<Section> sections, Alignment alignment);

         StrandIndexType GetStrandCount() const;
         const std::vector<Section>& GetSections() const;
         Alignment GetAlignment() const;

         /// @brief The strands at a location, in the coordinates of the girder there
         std::vector<WBFL::Geometry::Point2d> GetStrands(const GirderSegment& segment, Float64 Xs) const;

         /// @brief The slopes of the strands at a location, positive if they go up toward the end of the girder. At a section, the slopes before it.
         std::vector<Float64> GetSlopes(const GirderSegment& segment, Float64 Xs) const;

      private:
         std::vector<Section> m_Sections;
         Alignment m_Alignment{ Alignment::FollowsGirder };

         Float64 GetTopElevation(const GirderSegment& segment, Float64 Xs) const; ///< of the girder, above the line that the strands follow
      };

      enum class StrandType { Straight, Harped, Temporary };

      /// @brief The prestressing strands of a girder segment
      ///
      /// Locations are measured from the start of the segment.
      class GENERICBRIDGEMODELCLASS GirderStrands
      {
      public:
         /// @brief The lengths over which a strand is debonded
         struct Debonded
         {
            Float64 Start{ 0.0 }; ///< from the start of the girder
            Float64 End{ 0.0 }; ///< from the end of the girder
         };

         /// @param segment the segment. It must exist as long as the strands.
         explicit GirderStrands(const GirderSegment& segment);

         /// @param type the type of the strands. Its strands are replaced.
         /// @param path where the strands are
         /// @param debonded for each strand, or empty if all are bonded from end to end
         void SetStrands(StrandType type, StrandPath path, std::vector<Debonded> debonded = {});

         const StrandPath& GetPath(StrandType type) const;

         StrandIndexType GetStrandCount(StrandType type) const;

         /// @brief The strands in the cross section, bonded or not
         std::vector<WBFL::Geometry::Point2d> GetStrands(StrandType type, Float64 Xs) const;

         const Debonded& GetDebonded(StrandType type, StrandIndexType strandIdx) const;

         /// @brief Returns true if a strand is bonded at a location. It is bonded right where its debonding ends.
         bool IsBonded(StrandType type, StrandIndexType strandIdx, Float64 Xs) const;

         /// @brief The strands that are bonded at a location
         std::vector<StrandIndexType> GetBondedStrands(StrandType type, Float64 Xs) const;

         /// @brief The center of gravity of the bonded strands. Empty if there are none.
         std::optional<WBFL::Geometry::Point2d> GetCG(StrandType type, Float64 Xs) const;

         /// @brief The center of gravity of the bonded strands of several types. Empty if there are none.
         std::optional<WBFL::Geometry::Point2d> GetCG(const std::vector<StrandType>& types, Float64 Xs) const;

         /// @brief The steepest slope of the strands at a location, up toward the end of the girder is positive. 0 if there are no strands.
         Float64 GetMaxSlope(StrandType type, Float64 Xs) const;

         /// @brief The slope of the center of gravity of the strands at a location. 0 if there are no strands.
         Float64 GetAverageSlope(StrandType type, Float64 Xs) const;

         /// @brief The elevation of a strand along the girder, where it is bonded, in the elevation view of the segment
         std::vector<WBFL::Geometry::Point2d> CreateProfile(StrandType type, StrandIndexType strandIdx) const;

         /// @brief The elevation of the center of gravity of the strands along the girder, in the elevation view of the segment
         ///
         /// Where strands become bonded it has two points at the same location. There are no points where no strand is bonded.
         std::vector<WBFL::Geometry::Point2d> CreateCGProfile(const std::vector<StrandType>& types) const;

      private:
         struct Group
         {
            StrandPath Path;
            std::vector<Debonded> Debonding;
         };

         const GirderSegment* m_Segment;
         std::array<Group, 3> m_Groups;

         const Group& GetGroup(StrandType type) const;
         std::vector<Float64> GetProfileLocations(const std::vector<StrandType>& types) const;
      };
   }; // GenericBridge
}; // WBFL
