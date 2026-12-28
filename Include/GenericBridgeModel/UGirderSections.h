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
#include <GeomModel/FlangedBeam.h>
#include <GeomModel/UBeam.h>
#include <GeomModel/UBeam2.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Base for girders with two sloped webs, a flange on top of each, and one bottom flange
      class GENERICBRIDGEMODELCLASS UGirderSectionBase : public GirderSection
      {
      public:
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override;
         WebIndexType GetWebCount() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override; ///< measured horizontally
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         WBFL::Geometry::Plane3d GetWebPlane(WebIndexType webIdx) const override; ///< follows the slope of the web
         Float64 GetExteriorWebDistance() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         FlangeIndexType GetTopFlangeCount() const override;
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const override;
         FlangeIndexType GetBottomFlangeCount() const override;
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         SplittingZone GetSplittingZone() const override; ///< the least of the height, bottom width and top width

      protected:
         explicit UGirderSectionBase(std::shared_ptr<WBFL::Geometry::FlangedBeam> beam);

         virtual Float64 GetWebSlope() const = 0; ///< rise over run
         virtual Float64 GetBottomFlangeFillet() const = 0; ///< height of the fillets between the bottom flange and the webs

      private:
         const WBFL::Geometry::FlangedBeam& GetFlangedBeam() const;
      };

      /// @brief A U-girder with flanges that extend from both sides of the webs (WBFL::Geometry::UBeam)
      class GENERICBRIDGEMODELCLASS UGirderSection : public GirderSectionOf<UGirderSection, WBFL::Geometry::UBeam, UGirderSectionBase>
      {
      public:
         explicit UGirderSection(const WBFL::Geometry::UBeam& beam);
         std::vector<WebSection> GetWebSections() const override;
         bool RemoveSacrificialDepth(Float64 depth) override;

      protected:
         Float64 GetWebSlope() const override;
         Float64 GetBottomFlangeFillet() const override;
      };

      /// @brief A U-girder with flanges on the inside of the webs (WBFL::Geometry::UBeam2)
      class GENERICBRIDGEMODELCLASS UGirderSection2 : public GirderSectionOf<UGirderSection2, WBFL::Geometry::UBeam2, UGirderSectionBase>, public FillableSection
      {
      public:
         explicit UGirderSection2(const WBFL::Geometry::UBeam2& beam);
         void Fill() override;
         std::vector<WebSection> GetWebSections() const override;
         bool RemoveSacrificialDepth(Float64 depth) override;

      protected:
         Float64 GetWebSlope() const override;
         Float64 GetBottomFlangeFillet() const override;
      };
   }; // GenericBridge
}; // WBFL
