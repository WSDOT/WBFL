///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#pragma once

#include <RCSection/GeneralSection.h>
#include <GeomModel/Primitives.h>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace RCSection
   {
      /// Cuts a section into slices parallel to a neutral axis, for the fiber based solvers.
      ///
      /// The slices are made in slicing coordinates: the section is rotated about (0,0) until the neutral axis is
      /// horizontal, with the compression side up. See \ref WBFL_RCSection_Internals.
      class SectionSlicer
      {
      public:
         struct Slice
         {
            IndexType ShapeIdx{ INVALID_INDEX };                 ///< Index of the shape in the section this slice is cut from
            std::shared_ptr<const WBFL::Geometry::Shape> Shape;  ///< Shape of the slice, in slicing coordinates
            Float64 Area{ 0.0 };
            WBFL::Geometry::Point2d Centroid;                    ///< in slicing coordinates
         };

         /// Rotates the section into slicing coordinates and returns every shape whole
         /// @param section the section
         /// @param angle direction of the neutral axis, counter-clockwise from the X axis
         std::vector<Slice> RotateSection(const IGeneralSection& section, Float64 angle);

         /// Cuts the part between two elevations from a slice, or from a whole shape.
         /// Returns nothing if there's no part of it there.
         std::optional<Slice> Cut(IndexType shapeIdx, const WBFL::Geometry::Shape& shape, Float64 top, Float64 bottom) const;

         /// Cuts the part above or below an elevation from a slice. Returns nothing if there's no part of it there.
         std::optional<Slice> CutAbove(const Slice& slice, Float64 Y) const;
         std::optional<Slice> CutBelow(const Slice& slice, Float64 Y) const;

         /// Top and bottom elevations of the section, in slicing coordinates
         Float64 GetTop() const { return m_BoundingBox.Top(); }
         Float64 GetBottom() const { return m_BoundingBox.Bottom(); }

      private:
         Float64 GetMargin() const { return m_BoundingBox.Height() / 2; } // keeps the top and bottom of the clipping box off the section
         WBFL::Geometry::Rect2d m_BoundingBox; // of the rotated section
      };
   };
};
