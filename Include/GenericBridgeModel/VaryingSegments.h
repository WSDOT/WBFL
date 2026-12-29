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

#include <GenericBridgeModel/GirderSegment.h>
#include <GenericBridgeModel/FlangedGirderSections.h>
#include <optional>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The end blocks of a segment, where its web is wider
      struct GENERICBRIDGEMODELCLASS EndBlocks
      {
         struct Block
         {
            Float64 Length{ 0.0 }; ///< from the end of the segment
            Float64 TransitionLength{ 0.0 }; ///< beyond the length, where the width changes back to the width of the web
            Float64 Width{ 0.0 };
         };

         Block Start;
         Block End;

         /// @brief Throws if the end blocks can't be in a segment of this length
         void CheckFit(Float64 segmentLength) const;

         /// @brief Width of the web at a location
         /// @param Xs location from the start of the segment
         /// @param bias the side of the location
         /// @param segmentLength length of the segment
         /// @param web width of the web between the end blocks
         WebWidth GetWebWidth(Float64 Xs, SectionBias bias, Float64 segmentLength, const WebWidth& web) const;

         /// @brief The locations where the end blocks and their transitions end
         std::vector<Float64> GetChangePoints(Float64 segmentLength) const;
      };

      /// @brief An I-girder with a wider web at its ends
      class GENERICBRIDGEMODELCLASS WideWebEndBlockSegment : public GirderSegment
      {
      public:
         /// @param layout the length and the offsets of the segment
         /// @param section a section that is also a WidenableWebSection
         /// @param material the material of the segment
         /// @throws XGenericBridge if the end blocks are longer than the segment
         /// @param endBlocks the end blocks
         WideWebEndBlockSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, const EndBlocks& endBlocks);
         const EndBlocks& GetEndBlocks() const;

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
         std::vector<Float64> GetChangePoints() const override;

      private:
         EndBlocks m_EndBlocks;
      };

      /// @brief A box beam, voided slab or U-girder that is solid at its ends
      class GENERICBRIDGEMODELCLASS SolidEndBlockSegment : public GirderSegment
      {
      public:
         /// @param layout the length and the offsets of the segment
         /// @param section a section that is also a FillableSection
         /// @param material the material of the segment
         /// @param startLength length of the solid part at the start
         /// @param endLength length of the solid part at the end
         /// @throws XGenericBridge if the end blocks are longer than the segment
         SolidEndBlockSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, Float64 startLength, Float64 endLength);
         Float64 GetStartLength() const;
         Float64 GetEndLength() const;

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
         std::vector<Float64> GetChangePoints() const override;
         Float64 GetVoidLength() const override;

      private:
         Float64 m_StartLength;
         Float64 m_EndLength;
      };

      /// @brief An I-girder with dimensions that change linearly from one end to the other
      class GENERICBRIDGEMODELCLASS TaperedSegment : public GirderSegment
      {
      public:
         TaperedSegment(const SegmentLayout& layout, const FlangedGirderSection& start, const FlangedGirderSection& end, std::shared_ptr<const Material> material);

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
         Float64 GetProfileDepth(Float64 Xs) const override;

      private:
         FlangedGirderSection m_Start;
         FlangedGirderSection m_End;
      };

      /// @brief The longitudinal joints between decked girders
      struct LongitudinalJoint
      {
         enum class CrossSection
         {
            ConstantDepth, ///< the depth is given
            FromAdjacentGirders, ///< as deep as the edges of the flanges it connects
            FromAdjacentGirdersWithKeyway ///< the same, but it also fills the keyway between girders that touch
         };
         CrossSection Type;
         Float64 Depth; ///< for a constant depth
         std::shared_ptr<const Material> JointMaterial;
      };

      /// @brief A decked girder with a top flange that is thicker at the ends or in the middle. The top is a parabola.
      class GENERICBRIDGEMODELCLASS ThickenedFlangeSegment : public GirderSegment
      {
      public:
         enum class Thickening { Ends, Center };

         /// @param layout the length and the offsets of the segment
         /// @param section a section that is also a DeckedSection
         /// @param material the material of the segment
         /// @param type where the flange is thicker
         /// @param thickening the additional thickness there, zero if the flange isn't thickened
         ThickenedFlangeSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, Thickening type, Float64 thickening);

         Thickening GetThickeningType() const;
         Float64 GetThickening() const;
         Float64 GetThickening(Float64 Xs) const;

         /// @brief Slope of the top flange. If it is crowned, it is the average of both sides.
         virtual Float64 GetTopFlangeSlope() const;

         void SetLongitudinalJoint(const LongitudinalJoint& joint);
         const std::optional<LongitudinalJoint>& GetLongitudinalJoint() const;

         using GirderSegment::CreateSection;

         /// @brief Adds the materials of the girder and of its joints. The joints of a section depend on the girders next to it, so the bridge sets them.
         WBFL::Geometry::Section CreateSection(StageIndexType stageIdx, Float64 Xs, const GirderSection& section) const override;

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
         std::vector<Float64> GetChangePoints() const override;
         Float64 GetProfileDepth(Float64 Xs) const override;
         Float64 GetTopRise(Float64 Xs) const override;

      private:
         Thickening m_Type;
         Float64 m_Thickening;
         std::optional<LongitudinalJoint> m_Joint;

         const DeckedSection& GetDeckedSection() const;
      };
   }; // GenericBridge
}; // WBFL
