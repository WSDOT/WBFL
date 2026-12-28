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

#include <GenericBridgeModel/BridgeDeck.h>
#include <GenericBridgeModel/Pier.h>
#include <GenericBridgeModel/RailingSystem.h>
#include <GenericBridgeModel/SuperstructureMember.h>
#include <CoordGeom/BridgeFramingGeometry.h>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A bridge: girders on piers, with a deck, railing systems and a wearing surface
      ///
      /// The framing geometry has the alignment, the pier lines and the girder lines. The bridge adds the parts to them.
      /// Locations along the bridge, Xb, are measured along the alignment from the first pier.
      class GENERICBRIDGEMODELCLASS Bridge
      {
      public:
         /// @param geometry the framing geometry, with a bridge alignment and at least two pier lines
         explicit Bridge(std::shared_ptr<const WBFL::COGO::BridgeFramingGeometry> geometry);
         Bridge(const Bridge&) = delete;
         Bridge& operator=(const Bridge&) = delete;

         const WBFL::COGO::BridgeFramingGeometry& GetGeometry() const;

         /// @name Piers
         /// @{
         PierIndexType GetPierCount() const;
         Float64 GetPierLocation(PierIndexType pierIdx) const;

         /// @throw XGenericBridge if the bridge doesn't have the pier
         Float64 FindPierLocation(PierIDType pierID) const;

         Float64 GetLength() const; ///< from the first pier to the last, along the alignment
         Float64 GetSpanLength(SpanIndexType spanIdx) const; ///< from pier to pier, along the alignment

         /// @brief Sets the structure of a pier
         /// @throw XGenericBridge if the bridge doesn't have the pier
         void SetPier(PierIDType pierID, std::shared_ptr<const Pier> pier);
         std::shared_ptr<const Pier> FindPier(PierIDType pierID) const; ///< nullptr if its structure wasn't set
         /// @}

         /// @name Girders
         /// @{

         /// @brief Adds a girder
         /// @param member the girder. The bridge doesn't have another one with its ID.
         /// @param girderLineIDs where the segments of the girder are: a girder line of the framing geometry for each one
         /// @throw XGenericBridge if the framing geometry doesn't have one of the girder lines
         void AddMember(std::unique_ptr<SuperstructureMember> member, std::vector<IDType> girderLineIDs);
         const std::map<GirderIDType, std::unique_ptr<SuperstructureMember>>& GetMembers() const; ///< in the order of their IDs
         const SuperstructureMember& GetMember(GirderIDType memberID) const;
         SuperstructureMember& GetMember(GirderIDType memberID);

         /// @brief The girder line of a segment
         std::shared_ptr<const WBFL::COGO::GirderLine> GetGirderLine(GirderIDType memberID, SegmentIndexType segIdx) const;

         /// @brief A location on a segment in the plan view
         WBFL::Geometry::Point2d LocatePoint(GirderIDType memberID, SegmentIndexType segIdx, Float64 Xs) const;
         /// @}

         /// @name Deck
         /// @{

         /// @param deck the deck, or nullptr for a bridge without a deck
         /// @throw XGenericBridge if a casting region or reinforcement is located from a pier that the bridge doesn't have
         void SetDeck(std::shared_ptr<const BridgeDeck> deck);
         const std::shared_ptr<const BridgeDeck>& GetDeck() const;

         /// @brief The depth of the deck that carries load: the gross depth without the sacrificial depth. There must be a deck.
         Float64 GetStructuralDeckDepth() const;

         /// @brief The part of the depth at the top of the deck that will wear away
         struct SacrificialDepth
         {
            Float64 Depth{ 0.0 }; ///< not negative
            StageIndexType Stage{ INVALID_INDEX }; ///< when it is gone
         };
         void SetSacrificialDepth(const SacrificialDepth& depth);
         const SacrificialDepth& GetSacrificialDepth() const;

         struct WearingSurface
         {
            Float64 Depth{ 0.0 }; ///< not negative
            Float64 Density{ 0.0 }; ///< mass per volume, not negative
            StageIndexType Stage{ INVALID_INDEX }; ///< when it is installed
         };
         void SetWearingSurface(const WearingSurface& wearingSurface);
         const WearingSurface& GetWearingSurface() const;

         /// @brief Depth of the overlay that is built with the bridge. The surface of the roadway is then at the top of the overlay, not at the top of the deck.
         /// It is zero if there isn't an overlay, or if it is installed in the future, in another stage than the one when the sacrificial depth is gone.
         Float64 GetInitialOverlayDepth() const;

         /// @param side the side of the bridge
         /// @param railingSystem made for that side, or nullptr for none
         void SetRailingSystem(BridgeSide side, std::shared_ptr<const RailingSystem> railingSystem);
         const std::shared_ptr<const RailingSystem>& GetRailingSystem(BridgeSide side) const;

         /// @brief Returns true if reinforcement of the deck is at a location
         /// @param rebar the reinforcement
         /// @param Xb location along the bridge
         /// @param offset from the alignment, normal to it. Negative is to the left.
         bool ContainsLocation(const DeckRebar& rebar, Float64 Xb, Float64 offset) const;
         /// @}

         /// @name Casting regions. There must be a cast in place deck.
         /// @{
         struct Range
         {
            Float64 Start;
            Float64 End;
         };

         /// @brief Where a casting region is, along the alignment
         Range GetCastingRegionRange(IndexType regionIdx) const;

         /// @brief The outline of a casting region in the plan view. The framing geometry must have a deck boundary.
         std::vector<WBFL::Geometry::Point2d> GetCastingRegionPerimeter(IndexType regionIdx, IndexType nMinPointsPerSide) const;

         /// @brief Finds the casting region at a location along the alignment
         /// @param Xb location along the bridge
         /// @param bias between two regions, Left is the first one and Right is the second one
         /// @return the region, or empty if there isn't one. If the deck has only one region, it is everywhere.
         std::optional<IndexType> FindCastingRegion(Float64 Xb, SectionBias bias) const;

         /// @brief Finds the casting region over a location on a girder segment
         ///
         /// If the lines between the regions are parallel to the piers, the first and the last region go on past the ends of the deck.
         std::optional<IndexType> FindCastingRegion(GirderIDType memberID, SegmentIndexType segIdx, Float64 Xs, SectionBias bias) const;
         /// @}

      private:
         std::shared_ptr<const WBFL::COGO::BridgeFramingGeometry> m_Geometry;
         std::map<PierIDType, std::shared_ptr<const Pier>> m_Piers;
         std::map<GirderIDType, std::unique_ptr<SuperstructureMember>> m_Members;
         std::map<GirderIDType, std::vector<IDType>> m_GirderLineIDs;
         std::shared_ptr<const BridgeDeck> m_Deck;
         SacrificialDepth m_SacrificialDepth;
         WearingSurface m_WearingSurface;
         std::array<std::shared_ptr<const RailingSystem>, 2> m_RailingSystems;

         const WBFL::COGO::PierLine& FindPierLine(PierIDType pierID) const;
         Float64 GetLocation(const WBFL::COGO::Station& station) const;
         const CastDeck& GetCastDeck() const;
         Float64 GetDistanceFromBoundary(PierIDType pierID, Float64 distance, const WBFL::Geometry::Point2d& point) const;
         std::optional<IndexType> FindCastingRegionParallelToPiers(const WBFL::Geometry::Point2d& point, SectionBias bias) const;
         Float64 ProjectOntoAlignment(const WBFL::Geometry::Point2d& point) const;
      };
   }; // GenericBridge
}; // WBFL
