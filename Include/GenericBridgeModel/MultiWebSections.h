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
#include <GeomModel/MultiWeb.h>
#include <GeomModel/MultiWeb2.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Base for girders with any number of webs below one top flange, and no bottom flange
      class GENERICBRIDGEMODELCLASS MultiWebSectionBase : public GirderSection
      {
      public:
         Float64 GetMinBottomFlangeThickness() const override; ///< zero
         Float64 GetExteriorWebDistance() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override; ///< none
         FlangeIndexType GetTopFlangeCount() const override;
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const override;
         FlangeIndexType GetBottomFlangeCount() const override; ///< zero
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         SplittingZone GetSplittingZone() const override; ///< the height

      protected:
         using GirderSection::GirderSection;
      };

      /// @brief A girder with equal webs, such as a double tee or ribbed girder (WBFL::Geometry::MultiWeb)
      class GENERICBRIDGEMODELCLASS MultiWebSection : public GirderSectionOf<MultiWebSection, WBFL::Geometry::MultiWeb, MultiWebSectionBase>
      {
      public:
         explicit MultiWebSection(const WBFL::Geometry::MultiWeb& beam);
         WBFL::Geometry::Point2d GetWorkPoint() const override;
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         WebIndexType GetWebCount() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override; ///< at the bottom
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         bool RemoveSacrificialDepth(Float64 depth) override;
      };

      /// @brief A girder with exterior webs that differ from the interior ones, such as a double tee with blockouts (WBFL::Geometry::MultiWeb2)
      class GENERICBRIDGEMODELCLASS MultiWebSection2 : public GirderSectionOf<MultiWebSection2, WBFL::Geometry::MultiWeb2, MultiWebSectionBase>
      {
      public:
         explicit MultiWebSection2(const WBFL::Geometry::MultiWeb2& beam);
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         WebIndexType GetWebCount() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override; ///< the average thickness
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         Float64 GetMinWebThickness() const override;
         std::vector<WebSection> GetWebSections() const override;
         bool RemoveSacrificialDepth(Float64 depth) override;
      };
   }; // GenericBridge
}; // WBFL
