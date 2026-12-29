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

#include <GenericBridgeModel/StrandGrid.h>
#include <GeomModel/Shape.h>
#include <memory>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Moves harped strands up and down in the webs of a girder
      ///
      /// The webs are given as regions of the cross section. A strand moves along the slope of the web it is in.
      class GENERICBRIDGEMODELCLASS HarpedStrandMover
      {
      public:
         /// @brief Two elevations, the lower one first
         struct Range
         {
            Float64 Bottom;
            Float64 Top;
         };

         /// @brief Adds a region where harped strands can be. If regions overlap, the first one is used.
         /// @param shape the region, in the coordinates of the strand grid
         /// @param run how far a strand moves to the right when it moves up by 1. 0 for a vertical web.
         void AddRegion(std::shared_ptr<const WBFL::Geometry::Shape> shape, Float64 run = 0.0);

         /// @brief The shapes of the regions, for drawing them
         std::vector<std::shared_ptr<const WBFL::Geometry::Shape>> GetRegionShapes() const;

         /// @brief Returns true if a point is in one of the regions
         bool Contains(const WBFL::Geometry::Point2d& point) const;

         /// @brief Moves a strand up by dY. A strand that isn't in a region moves vertically.
         WBFL::Geometry::Point2d Move(const WBFL::Geometry::Point2d& strand, Float64 dY) const;

         /// @brief Returns true if a strand is in a region and its elevation is within the limits after it is moved up by dY
         bool CanMove(const WBFL::Geometry::Point2d& strand, Float64 dY, const Range& limits) const;

         /// @brief Creates the adjustment that moves the strands of a grid up by dY
         StrandAdjustment CreateAdjustment(Float64 dY) const;

         /// @brief How far strands can be moved before one of them is past a limit
         /// @param strands the strands, before they are moved
         /// @param limits the lowest and the highest elevation of the strands
         /// @return the farthest moves down (normally negative) and up (normally positive). Empty if there are no strands.
         static std::optional<Range> GetAdjustmentRange(const FilledStrandGrid& strands, const Range& limits);

      private:
         struct Region
         {
            std::shared_ptr<const WBFL::Geometry::Shape> Shape;
            Float64 Run;
         };
         std::vector<Region> m_Regions;

         const Region* FindRegion(const WBFL::Geometry::Point2d& point) const;
      };
   }; // GenericBridge
}; // WBFL
