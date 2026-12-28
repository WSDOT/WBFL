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

#include <GenericBridgeModel/GirderSection.h>
#include <GeomModel/BoxBeam.h>
#include <GeomModel/DeckedSlabBeam.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Base for girders with two webs between one top and one bottom flange
      class GENERICBRIDGEMODELCLASS TwoWebBoxSection : public GirderSection
      {
      public:
         WebIndexType GetWebCount() const override;
         Float64 GetExteriorWebDistance() const override;
         FlangeIndexType GetTopFlangeCount() const override;
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override; ///< off the centerline when one side has a blockout
         Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const override;
         FlangeIndexType GetBottomFlangeCount() const override;
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;

      protected:
         using GirderSection::GirderSection;
      };

      /// @brief A box beam (WBFL::Geometry::BoxBeam). With a blockout on one side it isn't symmetric.
      class GENERICBRIDGEMODELCLASS BoxBeamSection : public GirderSectionOf<BoxBeamSection, WBFL::Geometry::BoxBeam, TwoWebBoxSection>, public AsymmetricSection, public FillableSection
      {
      public:
         explicit BoxBeamSection(const WBFL::Geometry::BoxBeam& beam);
         void Fill() override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateSolidShape() const override;
         IndexType GetVoidCount() const override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateVoidShape(IndexType voidIdx) const override;
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override;
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         Float64 GetShearWidth() const override;
         Float64 GetEffectiveWebThickness() const override; ///< the width of the box
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         SplittingZone GetSplittingZone() const override; ///< the least of the height and the width of the box
         bool RemoveSacrificialDepth(Float64 depth) override;

         Heights GetHeights() const override;
         std::vector<WBFL::Geometry::Point2d> GetTopStressPoints() const override;
         std::vector<WBFL::Geometry::Point2d> GetBottomStressPoints() const override;
      };

      /// @brief A decked slab beam (WBFL::Geometry::DeckedSlabBeam)
      class GENERICBRIDGEMODELCLASS DeckedSlabBeamSection : public GirderSectionOf<DeckedSlabBeamSection, WBFL::Geometry::DeckedSlabBeam, TwoWebBoxSection>, public FillableSection
      {
      public:
         explicit DeckedSlabBeamSection(const WBFL::Geometry::DeckedSlabBeam& beam);
         void Fill() override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateSolidShape() const override;
         IndexType GetVoidCount() const override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateVoidShape(IndexType voidIdx) const override;
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override; ///< zero
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override;
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         SplittingZone GetSplittingZone() const override; ///< the width of the bottom
         bool RemoveSacrificialDepth(Float64 depth) override;
      };
   }; // GenericBridge
}; // WBFL
