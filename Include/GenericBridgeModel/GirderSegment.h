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

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <GenericBridgeModel/GirderSection.h>
#include <GenericBridgeModel/HaunchDepthFunction.h>
#include <GenericBridgeModel/Material.h>
#include <GeomModel/Section.h>
#include <memory>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Which side to look at when a section changes suddenly at a location
      enum class SectionBias { Left, Right };

      enum class FilletShape { Tapered, Square };

      /// @brief Length of a segment between its supports. The ends of the segment are at a distance from the centerlines of the supports.
      struct SegmentLayout
      {
         Float64 Length; ///< between the centerlines of the supports (piers or temporary supports)
         Float64 StartOffset; ///< from the centerline of the start support to the start of the segment
         Float64 EndOffset; ///< from the end of the segment to the centerline of the end support
      };

      /// @brief A precast girder segment: the shape of the girder along its length, and its material
      ///
      /// Locations are measured along the segment from its start. It doesn't know where it is in the bridge, so its sections are in the
      /// coordinates of the girder. To put one in the bridge, move it to its place there.
      ///
      /// To add a type of segment, also outside of this library, derive from this class and supply OnCreateGirderSection and, if the
      /// section changes, GetChangePoints.
      class GENERICBRIDGEMODELCLASS GirderSegment
      {
      public:
         virtual ~GirderSegment() = default;
         GirderSegment(const GirderSegment&) = delete;
         GirderSegment& operator=(const GirderSegment&) = delete;

         const SegmentLayout& GetLayout() const;
         Float64 GetLength() const; ///< from end to end of the segment
         const std::shared_ptr<const Material>& GetMaterial() const;

         /// @name Sections
         /// @{

         /// @brief Creates the section of the girder at a location. Locations past the ends are allowed: the girder continues there.
         std::unique_ptr<GirderSection> CreateGirderSection(Float64 Xs, SectionBias bias) const;

         /// @brief Creates the section of the girder at a location, with its material in a stage
         WBFL::Geometry::Section CreateSection(StageIndexType stageIdx, Float64 Xs, SectionBias bias) const;

         /// @brief Adds the material to a section of this segment, for example after it was moved to its place in the bridge
         virtual WBFL::Geometry::Section CreateSection(StageIndexType stageIdx, Float64 Xs, const GirderSection& section) const;
         /// @}

         /// @name Quantities
         /// @{
         struct VolumeAndSurfaceArea
         {
            Float64 Volume;
            Float64 SurfaceArea; ///< of the outside, with both ends
         };

         /// @param ductArea area of the ducts for tendons in the girder. They are holes from end to end.
         VolumeAndSurfaceArea GetVolumeAndSurfaceArea(Float64 ductArea = 0.0) const;

         /// @brief Surface area inside of the voids
         Float64 GetVoidSurfaceArea() const;
         /// @}

         /// @brief Creates the elevation view of the segment. X is along the segment from its start. Y is up, from the top of the girder at its ends.
         std::unique_ptr<WBFL::Geometry::Polygon> CreateProfile() const;

         /// @brief Elevation of the top of the girder in the elevation view. It is zero at the ends, and changes along the girder with the precamber and a flange that gets thicker.
         Float64 GetTopElevation(Float64 Xs) const;

         /// @name Precamber, which is built into the segment. Its shape is a parabola.
         /// @{
         void SetPrecamber(Float64 precamber); ///< at the middle of the segment, positive upwards
         Float64 GetPrecamber() const;
         Float64 GetPrecamber(Float64 Xs) const;
         static Float64 GetPrecamber(Float64 Xs, Float64 length, Float64 precamber); ///< for a segment that isn't modeled
         /// @}

         /// @name Haunch between the girder and the deck
         /// @{
         void SetHaunchDepthFunction(std::shared_ptr<const HaunchDepthFunction> function); ///< null for no haunch
         Float64 GetHaunchDepth(Float64 Xs) const;

         /// @brief Fillet between the haunch and the bottom of the deck
         void SetFillet(Float64 size, FilletShape shape);
         Float64 GetFillet() const;
         FilletShape GetFilletShape() const;
         /// @}

         /// @brief Rotation of the section in the bridge, as a slope. It is zero if the girder is plumb.
         void SetOrientation(Float64 orientation);
         Float64 GetOrientation() const;

      protected:
         /// @param layout the length must be more than the offsets
         /// @param section the section of the girder, or the one the others are made from
         /// @param material the material of the segment
         GirderSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material);

         const GirderSection& GetBaseSection() const;

         virtual std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const = 0;

         /// @brief Locations between the ends where the section starts to change, stops changing, or is suddenly different, in any order.
         /// Between them, the volume and surface area are calculated as if the section varies linearly.
         virtual std::vector<Float64> GetChangePoints() const;

         /// @brief Length of the voids
         virtual Float64 GetVoidLength() const;

         /// @brief Height of the elevation view
         virtual Float64 GetProfileDepth(Float64 Xs) const;

         /// @brief Height of the top of the girder above its ends, without the precamber
         virtual Float64 GetTopRise(Float64 Xs) const;

      private:
         std::vector<Float64> GetPointsWithEnds() const; ///< the change points and both ends, in order

         SegmentLayout m_Layout;
         std::unique_ptr<const GirderSection> m_Section;
         std::shared_ptr<const Material> m_Material;
         Float64 m_Precamber{ 0.0 };
         std::shared_ptr<const HaunchDepthFunction> m_HaunchDepthFunction;
         Float64 m_Fillet{ 0.0 };
         FilletShape m_FilletShape{ FilletShape::Tapered };
         Float64 m_Orientation{ 0.0 };
      };

      /// @brief A segment with the same section from end to end
      class GENERICBRIDGEMODELCLASS PrismaticSegment : public GirderSegment
      {
      public:
         PrismaticSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material);

      protected:
         std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override;
      };
   }; // GenericBridge
}; // WBFL
