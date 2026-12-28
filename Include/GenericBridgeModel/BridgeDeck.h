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

#include <GenericBridgeModel/Material.h>
#include <GenericBridgeModel/RailingSystem.h>
#include <GenericBridgeModel/ReinforcingSteel.h>
#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Bars along the bridge in the deck, all at one elevation
      struct DeckRebarPattern
      {
         std::shared_ptr<const Rebar> Bar;
         Float64 Spacing; ///< between the bars, more than zero
         Float64 Location; ///< from the bottom of the deck to the bars
         bool IsLumped{ false }; ///< the bars are given as an area for each unit of width, instead of individual bars
      };

      /// @brief Reinforcement along the bridge in the deck. All of its bars start and end together.
      class GENERICBRIDGEMODELCLASS DeckRebar
      {
      public:
         /// @brief The negative moment bars over a pier. Their ends are parallel to it.
         struct OverPier
         {
            PierIDType PierID;
            Float64 LeftCutoff; ///< from the pier to the end of the bars before it, not negative
            Float64 RightCutoff; ///< from the pier to the end of the bars after it, not negative
         };

         /// @brief Bars from end to end of the bridge
         explicit DeckRebar(std::vector<DeckRebarPattern> patterns);

         /// @brief Bars over a pier
         DeckRebar(std::vector<DeckRebarPattern> patterns, const OverPier& pier);

         const std::vector<DeckRebarPattern>& GetPatterns() const;
         const std::optional<OverPier>& GetPier() const; ///< empty for bars from end to end of the bridge

      private:
         std::vector<DeckRebarPattern> m_Patterns;
         std::optional<OverPier> m_Pier;
      };

      /// @brief The deck of a bridge
      class GENERICBRIDGEMODELCLASS BridgeDeck
      {
      public:
         virtual ~BridgeDeck() = default;

         virtual Float64 GetGrossDepth() const = 0; ///< with the sacrificial depth

         void SetComposite(bool isComposite);
         bool IsComposite() const; ///< it works together with the girders

         void AddRebar(const DeckRebar& rebar);
         const std::vector<DeckRebar>& GetRebar() const;

      private:
         bool m_IsComposite{ true };
         std::vector<DeckRebar> m_Rebar;
      };

      /// @brief A part of the deck that is cast at one time
      ///
      /// Its ends are located from piers. The distances are along the alignment, positive ahead on station.
      struct CastingRegion
      {
         PierIDType StartPierID;
         Float64 StartDistance; ///< from the start pier to the start of the region
         PierIDType EndPierID;
         Float64 EndDistance; ///< from the end pier to the end of the region
         std::shared_ptr<const Material> Concrete;
      };

      /// @brief The direction of the lines between casting regions
      enum class CastingRegionBoundary { ParallelToPiers, NormalToAlignment };

      /// @brief A deck that is cast in place, at least in part
      class GENERICBRIDGEMODELCLASS CastDeck : public BridgeDeck
      {
      public:
         /// @brief The outside of the overhang, past the exterior girder
         struct Overhang
         {
            /// @brief Where the bottom of the overhang ends at the exterior girder
            enum class Taper { None, TopOfTopFlange, BottomOfTopFlange };

            Float64 EdgeDepth{ 0.0 }; ///< depth of the deck at its edge, not negative
            Taper TaperType{ Taper::None };
         };

         void SetOverhang(BridgeSide side, const Overhang& overhang);
         const Overhang& GetOverhang(BridgeSide side) const;

         /// @param boundary the direction of the lines between the regions
         /// @param regions the regions in the order along the bridge, without spaces between them
         void SetCastingRegions(CastingRegionBoundary boundary, std::vector<CastingRegion> regions);
         CastingRegionBoundary GetCastingRegionBoundary() const;
         const std::vector<CastingRegion>& GetCastingRegions() const;

      private:
         std::array<Overhang, 2> m_Overhang;
         CastingRegionBoundary m_Boundary{ CastingRegionBoundary::ParallelToPiers };
         std::vector<CastingRegion> m_Regions;
      };

      /// @brief A deck that is cast in place in its full depth
      class GENERICBRIDGEMODELCLASS CastSlab : public CastDeck
      {
      public:
         explicit CastSlab(Float64 depth);
         Float64 GetGrossDepth() const override;

      private:
         Float64 m_Depth;
      };

      /// @brief Precast panels between the girders with a cast in place topping
      class GENERICBRIDGEMODELCLASS PrecastSlab : public CastDeck
      {
      public:
         PrecastSlab(Float64 panelDepth, Float64 castDepth);
         Float64 GetPanelDepth() const;
         Float64 GetCastDepth() const;
         Float64 GetGrossDepth() const override;

      private:
         Float64 m_PanelDepth;
         Float64 m_CastDepth;
      };

      /// @brief An overlay on girders that are next to each other
      class GENERICBRIDGEMODELCLASS OverlaySlab : public BridgeDeck
      {
      public:
         OverlaySlab(Float64 depth, std::shared_ptr<const Material> material);
         const std::shared_ptr<const Material>& GetMaterial() const;
         Float64 GetGrossDepth() const override;

      private:
         Float64 m_Depth;
         std::shared_ptr<const Material> m_Material;
      };
   }; // GenericBridge
}; // WBFL
