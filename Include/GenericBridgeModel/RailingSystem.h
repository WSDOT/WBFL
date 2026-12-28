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
#include <GenericBridgeModel/Material.h>
#include <GeomModel/CompositeShape.h>
#include <GeomModel/Polygon.h>
#include <memory>
#include <optional>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A side of the bridge, looking ahead on station
      enum class BridgeSide { Left, Right };

      /// @brief A traffic barrier or a railing
      ///
      /// Its shape is for the side of the bridge it is on. X = 0 is the edge of the deck, and Y = 0 is the top of the deck there.
      class GENERICBRIDGEMODELCLASS Barrier
      {
      public:
         /// @brief Distances from the edges of the shape. The interior edge is the one toward the roadway.
         struct Edges
         {
            Float64 Curb; ///< from the interior edge to the line the width of the roadway is measured from
            Float64 InteriorToe; ///< from the interior edge to the interior toe
            Float64 ExteriorToe; ///< from the exterior edge to the exterior toe
         };

         Barrier(const WBFL::Geometry::Shape& shape, const Edges& edges, std::shared_ptr<const Material> material, bool isStructurallyContinuous);

         const WBFL::Geometry::Shape& GetShape() const;
         const Edges& GetEdges() const;
         const std::shared_ptr<const Material>& GetMaterial() const;
         bool IsStructurallyContinuous() const; ///< it adds stiffness to the bridge

         /// @brief The same barrier in another place
         Barrier CreateMoved(Float64 dx, Float64 dy) const;

      private:
         std::shared_ptr<const WBFL::Geometry::Shape> m_Shape;
         Edges m_Edges;
         std::shared_ptr<const Material> m_Material;
         bool m_IsStructurallyContinuous;
      };

      /// @brief What is on one edge of the bridge: a barrier, that can have a sidewalk beside it, that can have a second barrier along the roadway
      class GENERICBRIDGEMODELCLASS RailingSystem
      {
      public:
         enum class SidewalkPlacement
         {
            BetweenBarriers, ///< the barriers stand on the deck
            BeneathBarriers ///< the barriers stand on the sidewalk
         };

         struct Sidewalk
         {
            Float64 ExteriorDepth;
            Float64 InteriorDepth;
            Float64 Width; ///< from the interior edge of the exterior barrier to the edge of the sidewalk or the exterior edge of the interior barrier
            SidewalkPlacement Placement;
            bool IsStructurallyContinuous;
         };

         /// @param side the side of the bridge
         /// @param exterior the barrier along the edge of the deck, on the deck. It is moved on top of the sidewalk if it belongs there.
         /// @param sidewalk the sidewalk, if there is one
         /// @param interior the barrier between the sidewalk and the roadway, if there is one. It is moved to its place.
         RailingSystem(BridgeSide side, const Barrier& exterior, const std::optional<Sidewalk>& sidewalk = std::nullopt, const std::optional<Barrier>& interior = std::nullopt);

         BridgeSide GetSide() const;
         const Barrier& GetExteriorBarrier() const; ///< in its place
         const std::optional<Sidewalk>& GetSidewalk() const;
         const std::optional<Barrier>& GetInteriorBarrier() const; ///< in its place

         /// @brief The shape of the sidewalk. There must be one.
         const WBFL::Geometry::Polygon& GetSidewalkShape() const;

         /// @brief The shape of all parts
         std::unique_ptr<WBFL::Geometry::CompositeShape> CreateShape() const;

         bool IsStructurallyContinuous() const; ///< one of the parts adds stiffness to the bridge

         /// @brief The shape of the parts that add stiffness to the bridge, or nullptr if there are none
         std::unique_ptr<WBFL::Geometry::CompositeShape> CreateStructuralShape() const;

         /// @name Distances from the edge of the deck
         /// @{
         Float64 GetExteriorCurbWidth() const; ///< to the curb of the exterior barrier
         Float64 GetCurbWidth() const; ///< to the curb of the roadway: at the interior barrier, the sidewalk, or the only barrier
         Float64 GetOverlayToeWidth() const; ///< to the edge of the overlay on the roadway
         /// @}

      private:
         BridgeSide m_Side;
         Barrier m_ExteriorBarrier;
         std::optional<Sidewalk> m_Sidewalk;
         std::optional<Barrier> m_InteriorBarrier;
         std::shared_ptr<const WBFL::Geometry::Polygon> m_SidewalkShape;

         void PlaceSidewalk(Float64 exteriorEdge, Float64 interiorEdge);
         Float64 GetInteriorEdge(const Barrier& barrier) const; ///< distance from the edge of the deck
         Float64 GetExteriorEdge(const Barrier& barrier) const; ///< distance from the edge of the deck
         std::unique_ptr<WBFL::Geometry::CompositeShape> CreateShape(bool structuralOnly) const;
         Float64 GetInteriorWidth(Float64 Barrier::Edges::* line) const;
      };
   }; // GenericBridge
}; // WBFL
