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

#include <GenericBridgeModel/BridgePlanGeometry.h>
#include <GenericBridgeModel/DeckSurface.h>
#include <GeomModel/CompositeShape.h>
#include <GeomModel/Polygon.h>
#include <memory>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Creates the true shapes of the deck and the railing systems in a cut across the bridge, for drawings and quantities
      ///
      /// The cut goes through the alignment at a station, in a direction. Without a direction, it is normal to the alignment. X is measured
      /// along the cut from the alignment, negative to the left, and Y is the elevation.
      class GENERICBRIDGEMODELCLASS DeckShapeModel
      {
      public:
         using Side = BridgePlanGeometry::Side;
         using Location = BridgePlanGeometry::Location;
         using OptionalDirection = BridgePlanGeometry::OptionalDirection;

         /// @brief The bottom of the slab
         enum class Bottom
         {
            Overhangs, ///< with the overhangs outside of the exterior girders, and at the gross depth between them
            Haunches ///< with the overhangs, and with the haunch on top of every girder in the cut
         };

         struct Quantities
         {
            Float64 Volume{ 0.0 };
            Float64 SurfaceArea{ 0.0 }; ///< without the ends
         };

         /// @param bridge the bridge. It must exist as long as this object.
         explicit DeckShapeModel(const WBFL::GenericBridge::Bridge& bridge);

         /// @brief The slab. The bridge must have a deck.
         /// @throw XGenericBridge if the cut doesn't cross the edges of the deck
         std::unique_ptr<WBFL::Geometry::Polygon> CreateSlabShape(const WBFL::COGO::Station& station, const OptionalDirection& direction, Bottom bottom) const;

         /// @brief The haunch over one mating surface of a girder, with its fillets, in a cut normal to the girder. X is measured from the centerline of the girder.
         std::unique_ptr<WBFL::Geometry::Polygon> CreateHaunchShape(GirderIDType memberID, const Location& location, MatingSurfaceIndexType surfaceIdx) const;

         /// @brief The railing system, turned with the slope of the roadway at the edge of the deck. There must be one on that side.
         std::unique_ptr<WBFL::Geometry::CompositeShape> CreateRailingShape(Side side, const WBFL::COGO::Station& station, const OptionalDirection& direction = std::nullopt) const;

         /// @brief Quantities of the slab with its haunches, from the first pier to the last
         /// @param nSectionsPerSpan number of parts a span is divided in
         Quantities GetQuantities(IndexType nSectionsPerSpan) const;

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;
         BridgePlanGeometry m_Geometry;
         DeckSurface m_Surface;

         class Cut;
         struct GirderInCut;
         GirderInCut CreateGirderInCut(const Cut& cut, const BridgePlanGeometry::GirderCrossing& crossing) const;
         void AddOutsideEdge(WBFL::Geometry::Polygon& slab, const Cut& cut, const GirderInCut& girder, Side side) const;
         void AddOverhangsAndRidges(WBFL::Geometry::Polygon& slab, const Cut& cut) const;
         void AddHaunches(WBFL::Geometry::Polygon& slab, const Cut& cut) const;
         const WBFL::GenericBridge::BridgeDeck& GetDeck() const;
         WBFL::GenericBridge::CastDeck::Overhang GetOverhang(Side side) const;
      };
   }; // GenericBridgeTools
}; // WBFL
