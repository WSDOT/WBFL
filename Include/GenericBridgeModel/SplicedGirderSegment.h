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

#include <GenericBridgeModel/SplicedGirderProfile.h>
#include <GenericBridgeModel/VaryingSegments.h>
#include <optional>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A wider web at a pier under the segment
      struct GENERICBRIDGEMODELCLASS WebThickening
      {
         Float64 PierLocation; ///< from the start of the segment
         Float64 Width; ///< total width of the web at the pier
         Float64 Length; ///< the web has this width up to this distance on both sides of the pier
         Float64 TransitionLength; ///< beyond the length, where the width changes linearly back to the width of the web

         /// @brief Width of the web at a location
         /// @param Xs location, from the start of the segment
         /// @param bias the side of a sudden change to look at
         /// @param web width of the web without the thickening
         WebWidth GetWebWidth(Float64 Xs, SectionBias bias, const WebWidth& web) const;
      };

      /// @brief A segment of a spliced girder. Its depth can vary, it can have end blocks and a wider web at a pier, and closure joints beside it.
      ///
      /// The locations before the start and after the end of the segment are in its closure joints.
      class GENERICBRIDGEMODELCLASS SplicedGirderSegment : public GirderSegment
      {
      public:
         /// @param section the section of the girder. If its depth varies, it is also a VariableDepthSection. If its web gets wider, it is also a WidenableWebSection.
         /// @param material the material of the segment
         /// @param profile the depths of the whole girder
         /// @param segIdx index of this segment in the girder. Its layout is the one in the profile.
         /// @param endBlocks the end blocks
         /// @throws XGenericBridge if the end blocks are longer than the segment
         SplicedGirderSegment(const GirderSection& section, std::shared_ptr<const Material> material, std::shared_ptr<const SplicedGirderProfile> profile, SegmentIndexType segIdx, const EndBlocks& endBlocks = {});

         const std::shared_ptr<const SplicedGirderProfile>& GetProfile() const;
         const EndBlocks& GetEndBlocks() const;

         void SetWebThickening(const std::optional<WebThickening>& thickening);
         const std::optional<WebThickening>& GetWebThickening() const;

         /// @brief What the thickening at a pier adds to each face of the web, on average over the height. Zero where there isn't any.
         Float64 GetAddedWebWidthPerFace(Float64 Xs, SectionBias bias) const;

         Float64 GetHeight(Float64 Xs) const;
         Float64 GetBottomFlangeDepth(Float64 Xs) const;

         /// @brief Sets the materials of the closure joints. Without one, the closure joint has the material of the segment.
         void SetClosureJointMaterials(std::shared_ptr<const Material> start, std::shared_ptr<const Material> end);

         using GirderSegment::CreateSection;
         WBFL::Geometry::Section CreateSection(StageIndexType stageIdx, Float64 Xs, const GirderSection& section) const override;

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
         std::vector<Float64> GetChangePoints() const override;
         Float64 GetProfileDepth(Float64 Xs) const override;

      private:
         std::shared_ptr<const SplicedGirderProfile> m_Profile;
         SegmentIndexType m_SegmentIndex;
         EndBlocks m_EndBlocks;
         std::optional<WebThickening> m_WebThickening;
         std::shared_ptr<const Material> m_StartClosureMaterial;
         std::shared_ptr<const Material> m_EndClosureMaterial;

      };

      /// @brief Volume and surface area of the closure joint between two segments. The area doesn't include the faces against the segments.
      GENERICBRIDGEMODELFUNC GirderSegment::VolumeAndSurfaceArea GetClosureJointVolumeAndSurfaceArea(const GirderSegment& left, const GirderSegment& right);
   }; // GenericBridge
}; // WBFL
