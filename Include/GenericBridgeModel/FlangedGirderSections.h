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
#include <GenericBridgeModel/SectionJoints.h>
#include <GeomModel/FlangedBeam.h>
#include <GeomModel/PrecastBeam.h>
#include <GeomModel/NUBeam.h>
#include <GeomModel/BulbTee.h>
#include <GeomModel/NUDeckedIBeam.h>
#include <GeomModel/PCIDeckedIBeam.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Base for girders with one web between a top and a bottom flange. It asks the beam shape for the dimensions.
      class GENERICBRIDGEMODELCLASS SingleWebSection : public GirderSection
      {
      public:
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         LeftRight GetBottomWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override;

         WebIndexType GetWebCount() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         Float64 GetWebThickness(WebIndexType webIdx) const override; ///< the average thickness
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         Float64 GetMinWebThickness() const override;
         Float64 GetExteriorWebDistance() const override;

         FlangeIndexType GetTopFlangeCount() const override;
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const override;
         FlangeIndexType GetBottomFlangeCount() const override;
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const override;

         SplittingZone GetSplittingZone() const override; ///< the nominal height

      protected:
         explicit SingleWebSection(std::shared_ptr<WBFL::Geometry::FlangedBeam> beam);

      private:
         const WBFL::Geometry::FlangedBeam& GetFlangedBeam() const;
      };

      /// @brief An I-girder with straight fillets (WBFL::Geometry::PrecastBeam)
      class GENERICBRIDGEMODELCLASS FlangedGirderSection : public GirderSectionOf<FlangedGirderSection, WBFL::Geometry::PrecastBeam, SingleWebSection>, public WidenableWebSection, public VariableDepthSection
      {
      public:
         explicit FlangedGirderSection(const WBFL::Geometry::PrecastBeam& beam);
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         WebWidth GetWebWidth() const override;
         void WidenWeb(const WebWidth& width) override;
         void SetDepths(Float64 height, Float64 bottomFlangeDepth) override;
      };

      /// @brief A Nebraska University girder, with curved fillets (WBFL::Geometry::NUBeam)
      class GENERICBRIDGEMODELCLASS NUGirderSection : public GirderSectionOf<NUGirderSection, WBFL::Geometry::NUBeam, SingleWebSection>, public WidenableWebSection, public VariableDepthSection
      {
      public:
         explicit NUGirderSection(const WBFL::Geometry::NUBeam& beam);
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         WebWidth GetWebWidth() const override;
         void WidenWeb(const WebWidth& width) override; ///< the web has one width, the one at the top
         void SetDepths(Float64 height, Float64 bottomFlangeDepth) override;
      };

      /// @brief Base for girders with one web and a top flange that is the deck. They can have longitudinal joints.
      class GENERICBRIDGEMODELCLASS DeckedBulbTeeSectionBase : public SingleWebSection, public JointedSection, public FlangePoints, public DeckedSection
      {
      public:
         void Offset(Float64 dx, Float64 dy) override;
         void Rotate(const WBFL::Geometry::Point2d& center, Float64 angle) override;

         void SetJoints(std::shared_ptr<const WBFL::Geometry::Polygon> left, std::shared_ptr<const WBFL::Geometry::Polygon> right) override;
         std::shared_ptr<const WBFL::Geometry::Polygon> GetLeftJoint() const override;
         std::shared_ptr<const WBFL::Geometry::Polygon> GetRightJoint() const override;
         std::vector<WBFL::Geometry::Point2d> GetJointEdge(BridgeSide side) const override; ///< the corners of the flange
         bool IsKeywayOpen() const override; ///< false, there isn't a keyway

         std::vector<WBFL::Geometry::Point2d> GetMatingSurfaceProfile(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const override;
         Float64 GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const override;

         /// @brief Takes the depth off the top flange and the joints
         bool RemoveSacrificialDepth(Float64 depth) override;

         LeftRight GetOverhangs() const override; ///< half of the top flange
         Float64 GetCrownLocation() const override; ///< the middle of the top flange
         LeftRight GetCrownSlopes() const override; ///< zero
         Float64 GetMaxHeight() const override;
         Float64 GetCenterlineHeight() const override;
         WBFL::Geometry::Point2d GetBottomCenterPoint() const override;

      protected:
         using SingleWebSection::SingleWebSection;

      private:
         SectionJoints m_Joints;
      };

      /// @brief A decked bulb tee with straight fillets. Its overhangs can differ and its top flange can be crowned (WBFL::Geometry::BulbTee).
      class GENERICBRIDGEMODELCLASS BulbTeeSection : public GirderSectionOf<BulbTeeSection, WBFL::Geometry::BulbTee, DeckedBulbTeeSectionBase>, public AsymmetricSection
      {
      public:
         explicit BulbTeeSection(const WBFL::Geometry::BulbTee& beam);

         WBFL::Geometry::Point2d GetWorkPoint() const override;
         Float64 GetNominalHeight() const override;
         Float64 GetOverallHeight() const override;
         LeftRight GetTopWidth() const override;
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override; ///< the same as the top flange
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;

         Heights GetHeights() const override;
         std::vector<WBFL::Geometry::Point2d> GetTopStressPoints() const override;
         std::vector<WBFL::Geometry::Point2d> GetBottomStressPoints() const override;

         TopFlange GetTopFlangePoints() const override;
         BottomFlange GetBottomFlangePoints() const override;

         LeftRight GetOverhangs() const override;
         Float64 GetCrownLocation() const override;
         LeftRight GetCrownSlopes() const override;
         void AddTopFlangeThickening(Float64 thickening) override;
      };

      /// @brief A decked Nebraska University bulb tee (WBFL::Geometry::NUDeckedIBeam)
      class GENERICBRIDGEMODELCLASS NUDeckedBulbTeeSection : public GirderSectionOf<NUDeckedBulbTeeSection, WBFL::Geometry::NUDeckedIBeam, DeckedBulbTeeSectionBase>
      {
      public:
         explicit NUDeckedBulbTeeSection(const WBFL::Geometry::NUDeckedIBeam& beam);

         WBFL::Geometry::Point2d GetWorkPoint() const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         TopFlange GetTopFlangePoints() const override;
         BottomFlange GetBottomFlangePoints() const override;
         void AddTopFlangeThickening(Float64 thickening) override;
      };

      /// @brief A decked bulb tee of the Precast/Prestressed Concrete Institute (WBFL::Geometry::PCIDeckedIBeam)
      class GENERICBRIDGEMODELCLASS PCIDeckedBulbTeeSection : public GirderSectionOf<PCIDeckedBulbTeeSection, WBFL::Geometry::PCIDeckedIBeam, DeckedBulbTeeSectionBase>
      {
      public:
         explicit PCIDeckedBulbTeeSection(const WBFL::Geometry::PCIDeckedIBeam& beam);

         std::vector<WBFL::Geometry::Point2d> GetJointEdge(BridgeSide side) const override; ///< includes the keyway and the lip below it
         bool IsKeywayOpen() const override;
         WBFL::Geometry::Point2d GetWorkPoint() const override;
         LeftRight GetTopWidth() const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         std::vector<WebSection> GetWebSections() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override;
         TopFlange GetTopFlangePoints() const override;
         BottomFlange GetBottomFlangePoints() const override;
         void AddTopFlangeThickening(Float64 thickening) override;
      };
   }; // GenericBridge
}; // WBFL
