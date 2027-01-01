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
#include <GeomModel/VoidedSlab.h>
#include <GeomModel/VoidedSlab2.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Base for solid slabs and slabs with round voids
      ///
      /// A slab doesn't have webs or flanges: GetWebCount, GetTopFlangeCount and GetBottomFlangeCount are zero. The parts beside and
      /// between the voids work as webs in shear. The web questions answer for them, from 0 to the number of voids.
      class GENERICBRIDGEMODELCLASS VoidedSlabSectionBase : public GirderSection
      {
      public:
         LeftRight GetBottomWidth() const override; ///< the same as the top
         WebIndexType GetWebCount() const override; ///< zero
         Float64 GetWebThickness(WebIndexType webIdx) const override;
         Float64 GetMinWebThickness() const override;
         Float64 GetShearWidth() const override;
         Float64 GetWebSpacing(SpacingIndexType spaceIdx) const override;
         Float64 GetExteriorWebDistance() const override;
         std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override; ///< none for a solid slab
         FlangeIndexType GetTopFlangeCount() const override; ///< zero
         Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const override;
         Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const override;
         FlangeIndexType GetBottomFlangeCount() const override; ///< zero
         Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const override;
         Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const override;
         MatingSurfaceIndexType GetMatingSurfaceCount() const override; ///< one
         Float64 GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const override;
         Float64 GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const override;
         SplittingZone GetSplittingZone() const override; ///< the width

      protected:
         using GirderSection::GirderSection;

         struct Webs { Float64 Exterior; Float64 Interior; };
         virtual Webs GetWebs() const = 0; ///< the thicknesses used for shear

         /// @brief Width at the bottom of the slab of the part at a web
         virtual Float64 GetProjectedWebWidth(WebIndexType webIdx) const = 0;

         /// @brief Height of the concrete below the voids, for debonding
         virtual Float64 GetDepthBelowVoids() const = 0;
      };

      /// @brief A slab with equal voids at an equal spacing (WBFL::Geometry::VoidedSlab)
      class GENERICBRIDGEMODELCLASS VoidedSlabSection : public GirderSectionOf<VoidedSlabSection, WBFL::Geometry::VoidedSlab, VoidedSlabSectionBase>, public FillableSection
      {
      public:
         explicit VoidedSlabSection(const WBFL::Geometry::VoidedSlab& beam);
         void Fill() override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateSolidShape() const override;
         IndexType GetVoidCount() const override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateVoidShape(IndexType voidIdx) const override;
         Float64 GetNominalHeight() const override;
         LeftRight GetTopWidth() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         std::vector<WebSection> GetWebSections() const override;

      protected:
         Webs GetWebs() const override;
         Float64 GetProjectedWebWidth(WebIndexType webIdx) const override;
         Float64 GetDepthBelowVoids() const override;
      };

      /// @brief Base for slabs with exterior voids that differ from the interior ones. The voids can have any shape.
      class GENERICBRIDGEMODELCLASS MixedVoidSlabSectionBase : public VoidedSlabSectionBase
      {
      public:
         LeftRight GetTopWidth() const override;
         Float64 GetWebLocation(WebIndexType webIdx) const override;
         std::vector<WebSection> GetWebSections() const override;

      protected:
         using VoidedSlabSectionBase::VoidedSlabSectionBase;

         /// @brief One or two voids are exterior voids. The dimensions of the interior voids have no meaning then.
         bool HasInteriorVoids() const;

         /// @brief Horizontal dimensions of the voids
         struct VoidLayout
         {
            Float64 SlabWidth;
            Float64 ShearKeyWidth;
            Float64 ExteriorWidth; ///< width of an exterior void
            Float64 InteriorWidth; ///< width of an interior void
            Float64 ExteriorSpacing; ///< from the center of an exterior void to the next one
            Float64 InteriorSpacing; ///< between the centers of interior voids
         };
         virtual VoidLayout GetVoidLayout() const = 0;

         Webs GetWebs() const override;
         Float64 GetProjectedWebWidth(WebIndexType webIdx) const override;
      };

      /// @brief A slab with round exterior voids that differ from the interior ones (WBFL::Geometry::VoidedSlab2)
      class GENERICBRIDGEMODELCLASS VoidedSlabSection2 : public GirderSectionOf<VoidedSlabSection2, WBFL::Geometry::VoidedSlab2, MixedVoidSlabSectionBase>, public FillableSection
      {
      public:
         explicit VoidedSlabSection2(const WBFL::Geometry::VoidedSlab2& beam);
         void Fill() override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateSolidShape() const override;
         IndexType GetVoidCount() const override;
         std::unique_ptr<WBFL::Geometry::Shape> CreateVoidShape(IndexType voidIdx) const override;
         Float64 GetNominalHeight() const override;
         Float64 GetMinTopFlangeThickness() const override;
         Float64 GetMinBottomFlangeThickness() const override;
         bool RemoveSacrificialDepth(Float64 depth) override;

      protected:
         VoidLayout GetVoidLayout() const override;
         Float64 GetDepthBelowVoids() const override;
      };
   }; // GenericBridge
}; // WBFL
