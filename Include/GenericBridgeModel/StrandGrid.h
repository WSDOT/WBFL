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

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <GeomModel/Primitives.h>
#include <array>
#include <functional>
#include <map>
#include <set>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief An end of a girder, looking along it from its start
      enum class GirderEnd { Start, End };

      /// @brief The places in a girder cross section where strands can be
      ///
      /// The girder is symmetric about X = 0. A grid point with X > 0 stands for two places, at X and at -X. A grid point at X = 0 is one place.
      /// The order of the grid points is the order in which the girder is filled with strands.
      class GENERICBRIDGEMODELCLASS StrandGrid
      {
      public:
         StrandGrid() = default;

         /// @param points the grid points. X must not be negative.
         explicit StrandGrid(const std::vector<WBFL::Geometry::Point2d>& points);

         /// @param point the grid point. X must not be negative.
         void AddPoint(const WBFL::Geometry::Point2d& point);

         const std::vector<WBFL::Geometry::Point2d>& GetPoints() const;

         /// @brief The number of strands at a full grid point, 1 or 2
         StrandIndexType GetMaxStrandCount(GridIndexType gridIdx) const;

         /// @brief The number of strands that fit in the grid
         StrandIndexType GetMaxStrandCount() const;

      private:
         std::vector<WBFL::Geometry::Point2d> m_Points;
      };

      /// @brief The number of strands at each grid point, 0, 1 or 2. Grid points past the end of the list have no strands.
      using StrandFill = std::vector<StrandIndexType>;

      /// @brief Moves the strands of a grid
      struct StrandAdjustment
      {
         Float64 dX{ 0.0 }; ///< moves all strands to the right
         Float64 dY{ 0.0 }; ///< moves all strands up

         /// @brief Replaces the vertical move, for harped strands that move along a sloped web
         ///
         /// Its arguments are a grid point and dY. It returns where the strand in the right half of the girder is, before it is moved by dX.
         std::function<WBFL::Geometry::Point2d(const WBFL::Geometry::Point2d&, Float64)> Move;
      };

      /// @brief A strand grid with strands
      ///
      /// The strands are numbered in the order of the grid points. When there are two strands at a grid point, the left one is first.
      /// One strand at a grid point with X > 0 is at X = 0.
      ///
      /// The strands can't be changed. To try other strands, create another object.
      class GENERICBRIDGEMODELCLASS FilledStrandGrid
      {
      public:
         /// @brief Strands at the same elevation
         struct Row
         {
            Float64 Elevation; ///< in the grid, before the strands are adjusted
            std::vector<StrandIndexType> Strands;
         };

         /// @param grid the grid
         /// @param fill the strands at the grid points. A grid point has at most two strands. If there are two at the center of the girder,
         /// they are bundled and have the same location.
         /// @param adjustment how the strands are moved
         FilledStrandGrid(const StrandGrid& grid, const StrandFill& fill, const StrandAdjustment& adjustment = {});

         const StrandGrid& GetGrid() const;

         /// @brief The number of strands at each grid point. It has an item for every grid point.
         const StrandFill& GetFill() const;

         StrandIndexType GetStrandCount() const;

         /// @brief The strands, where they are after they are adjusted
         const std::vector<WBFL::Geometry::Point2d>& GetStrands() const;

         /// @brief The grid point of a strand
         GridIndexType GetGridIndex(StrandIndexType strandIdx) const;

         /// @brief The strands at a grid point: none, one or two
         std::vector<StrandIndexType> GetStrandsAt(GridIndexType gridIdx) const;

         /// @brief The center of gravity of the strands. (0,0) if there are none.
         WBFL::Geometry::Point2d GetCG() const;

         /// @brief The smallest rectangle around the centers of the strands. There must be at least one strand.
         WBFL::Geometry::Rect2d GetBoundingBox() const;

         /// @brief The rows that have strands, from bottom to top
         const std::vector<Row>& GetRows() const;

      private:
         StrandGrid m_Grid;
         StrandFill m_Fill;
         std::vector<WBFL::Geometry::Point2d> m_Strands;
         std::vector<GridIndexType> m_GridIndex; // for each strand
         std::vector<Row> m_Rows;
      };

      /// @brief The lengths over which strands are debonded, at each end of the girder
      ///
      /// The strands at a grid point are debonded the same.
      class GENERICBRIDGEMODELCLASS StrandDebonding
      {
      public:
         /// @brief The strands of a row that are debonded the same
         struct Configuration
         {
            Float64 Start; ///< debonded length at the start of the girder
            Float64 End; ///< debonded length at the end of the girder
            std::vector<StrandIndexType> Strands;
         };

         /// @brief Debonds the strands at a grid point, or replaces their debonded lengths
         /// @param gridIdx the grid point
         /// @param start debonded length at the start of the girder, not negative
         /// @param end debonded length at the end of the girder, not negative
         void Debond(GridIndexType gridIdx, Float64 start, Float64 end);

         void Clear();

         bool IsDebonded(GridIndexType gridIdx) const;

         /// @brief The debonded length of the strands at a grid point. 0 if they are bonded.
         Float64 GetLength(GridIndexType gridIdx, GirderEnd end) const;

         /// @brief The grid points that have debonded strands, in increasing order
         std::vector<GridIndexType> GetGridPoints() const;

         /// @brief The different debonded lengths at an end of the girder, in the order of their location along the girder
         std::vector<Float64> GetSections(GirderEnd end) const;

         /// @brief The strands that become bonded at a distance from an end of the girder
         /// @param strands the strands
         /// @param end the end of the girder
         /// @param length one of the lengths of GetSections()
         std::vector<StrandIndexType> GetStrandsAtSection(const FilledStrandGrid& strands, GirderEnd end, Float64 length) const;

         /// @brief The number of strands that are debonded at an end of the girder
         StrandIndexType GetStrandCount(const FilledStrandGrid& strands, GirderEnd end) const;

         /// @brief The number of strands of a row that are debonded, at the end of the girder where there are more
         StrandIndexType GetStrandCountInRow(const FilledStrandGrid& strands, RowIndexType rowIdx) const;

         /// @brief The strands that are debonded at a location
         /// @param strands the strands
         /// @param Xs location, from the start of the girder
         /// @param girderLength length of the girder
         ///
         /// A strand is bonded right where its debonding ends. Debonding must not go past the middle of the girder: in the first half of
         /// the girder only the debonding at its start counts, in the second half only the debonding at its end.
         std::vector<StrandIndexType> GetDebondedStrands(const FilledStrandGrid& strands, Float64 Xs, Float64 girderLength) const;

         /// @brief The bonded length of a strand on each side of a location
         struct BondedLengths
         {
            Float64 Left;
            Float64 Right;
         };

         /// @brief The bonded lengths of the strands at a grid point. Both are 0 where the strands are debonded.
         /// @param gridIdx the grid point
         /// @param Xs location, from the start of the girder
         /// @param girderLength length of the girder
         BondedLengths GetBondedLengths(GridIndexType gridIdx, Float64 Xs, Float64 girderLength) const;

         /// @brief Returns true if the strands of a row that are farthest from the center of the girder are debonded
         bool IsExteriorStrandDebonded(const FilledStrandGrid& strands, RowIndexType rowIdx) const;

         /// @brief The debonded strands of a row, grouped by their debonded lengths
         std::vector<Configuration> GetConfigurations(const FilledStrandGrid& strands, RowIndexType rowIdx) const;

      private:
         std::map<GridIndexType, std::array<Float64, 2>> m_Lengths; // of the debonded strands, at the start and the end of the girder
      };
   }; // GenericBridge
}; // WBFL
