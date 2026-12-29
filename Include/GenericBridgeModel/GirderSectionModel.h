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
#include <GeomModel/Section.h>
#include <memory>
#include <optional>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Decides how much of the deck works together with a girder. Derive from this class for other rules.
      class GENERICBRIDGEMODELCLASS FlangeWidthRule
      {
      public:
         using Location = WBFL::GenericBridge::SuperstructureMember::SegmentLocation;

         virtual ~FlangeWidthRule() = default;

         /// @brief The width of the deck in the composite section
         virtual Float64 GetEffectiveWidth(const WBFL::GenericBridge::Bridge& bridge, GirderIDType memberID, const Location& location) const = 0;

         /// @brief The width of the deck that belongs to the girder
         virtual Float64 GetTributaryWidth(const WBFL::GenericBridge::Bridge& bridge, GirderIDType memberID, const Location& location) const = 0;
      };

      /// @brief The tributary width, and the effective width of LRFD 4.6.2.6.1 before the 2008 interim provisions. See EffectiveFlangeWidth.
      class GENERICBRIDGEMODELCLASS LimitedFlangeWidthRule : public FlangeWidthRule
      {
      public:
         Float64 GetEffectiveWidth(const WBFL::GenericBridge::Bridge& bridge, GirderIDType memberID, const Location& location) const override;
         Float64 GetTributaryWidth(const WBFL::GenericBridge::Bridge& bridge, GirderIDType memberID, const Location& location) const override;
      };

      /// @brief How strands, tendons and reinforcement are taken into account
      enum class SectionProperties
      {
         Gross, ///< they aren't
         Transformed, ///< as steel in place of the concrete. Debonded strands and tendons that aren't installed are holes.
         Net ///< as holes in the concrete
      };

      enum class SectionCoordinates
      {
         Girder, ///< the top of the girder on its centerline is at the origin
         Bridge ///< X is the offset from the alignment and Y is the elevation
      };

      /// @brief Depth of the haunch between a girder and the deck in calculations
      enum class HaunchMethod
      {
         None, ///< there isn't one
         Fillet, ///< the size of the fillet
         Detailed ///< the depth at the location, but not less than zero
      };

      /// @brief Creates the cross sections of a girder for calculations: alone, and with the deck that works together with it
      class GENERICBRIDGEMODELCLASS GirderSectionModel
      {
      public:
         using Location = WBFL::GenericBridge::SuperstructureMember::SegmentLocation;

         /// @brief Where the section is cut
         struct Cut
         {
            GirderIDType MemberID;
            Location At;
            WBFL::GenericBridge::SectionBias Bias{ WBFL::GenericBridge::SectionBias::Left };
            SectionCoordinates Coordinates{ SectionCoordinates::Girder };
         };

         struct DeckOptions
         {
            HaunchMethod Haunch{ HaunchMethod::None };
            bool FollowTopFlange{ false }; ///< the deck is parallel to the sloped top flange of a decked girder and as wide as it, instead of level
         };

         struct CompositeSection
         {
            WBFL::Geometry::Section Section; ///< the first component is the girder
            std::optional<IndexType> SlabIndex; ///< the component that is the deck. Empty if the deck doesn't work together with the girder.
         };

         /// @param bridge the bridge. It must exist as long as this object.
         /// @param rule for the width of the deck
         explicit GirderSectionModel(const WBFL::GenericBridge::Bridge& bridge, std::shared_ptr<const FlangeWidthRule> rule = std::make_shared<LimitedFlangeWidthRule>());

         /// @brief The girder, in its place. If the bridge doesn't have a deck, the top wears away.
         std::unique_ptr<WBFL::GenericBridge::GirderSection> CreateGirder(const Cut& cut) const;

         /// @brief The girder as it is in a stage, in its place
         /// @return nullptr if the top is worn and this type of girder can only be clipped. Then there is only the shape in the section.
         std::unique_ptr<WBFL::GenericBridge::GirderSection> CreateGirder(const Cut& cut, StageIndexType stageIdx) const;

         /// @brief The section of the girder without the deck
         WBFL::Geometry::Section CreateGirderSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties) const;

         /// @brief The section of the girder with the deck, if the deck works together with the girder in this stage
         CompositeSection CreateCompositeSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties, const DeckOptions& options = {}) const;

         /// @brief The section of the deck alone, in its place on the girder
         /// @return empty if the deck doesn't work together with the girder in this stage
         std::optional<WBFL::Geometry::Section> CreateDeckSection(const Cut& cut, StageIndexType stageIdx, SectionProperties properties, const DeckOptions& options = {}) const;

         /// @brief The shape of the deck on a girder, with the haunch
         /// @param girder the girder in its place
         /// @param haunchDepth depth of the haunch, not negative
         std::unique_ptr<WBFL::Geometry::Shape> CreateDeckShape(const Cut& cut, const WBFL::GenericBridge::GirderSection& girder, Float64 haunchDepth, bool followTopFlange) const;

         /// @brief The bars along the bridge that are in the deck over a girder. X is measured from the center of the slab, and Y from its bottom. The extensions are measured along the bridge.
         WBFL::GenericBridge::RebarSection CreateDeckRebarSection(GirderIDType memberID, const Location& location) const;

         Float64 GetHaunchDepth(GirderIDType memberID, const Location& location, HaunchMethod method) const;

         /// @brief The deck material at a location, or nullptr if there is no deck
         std::shared_ptr<const WBFL::GenericBridge::Material> FindDeckMaterial(const Cut& cut) const;

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;
         std::shared_ptr<const FlangeWidthRule> m_Rule;

         const WBFL::GenericBridge::GirderSegment& GetSegment(const Cut& cut) const;
         Float64 GetWornDepth(StageIndexType stageIdx) const;
      };
   }; // GenericBridgeTools
}; // WBFL
