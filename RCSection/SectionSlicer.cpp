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

#include <RCSection/RCSectionLib.h>
#include "SectionSlicer.h"
#include <GeomModel/ShapeProperties.h>

using namespace WBFL::RCSection;

std::vector<SectionSlicer::Slice> SectionSlicer::CutSection(const IGeneralSection& section, Float64 angle, IndexType nSlices, Float64 sliceGrowthFactor)
{
   // Rotate the shapes so the neutral axis is horizontal, and find the overall size of the section
   m_BoundingBox = WBFL::Geometry::Rect2d();
   std::vector<std::unique_ptr<WBFL::Geometry::Shape>> shapes;
   const IndexType nShapes = section.GetShapeCount();
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      auto shape = section.GetShape(shapeIdx).CreateClone();
      shape->Rotate(0, 0, -angle);

      if (shapeIdx == 0)
         m_BoundingBox = shape->GetBoundingBox();
      else
         m_BoundingBox.Union(shape->GetBoundingBox());

      shapes.emplace_back(std::move(shape));
   }

   // Slice heights vary linearly: height(i) = (1 + k*i)*basic height. See \ref WBFL_RCSection_SliceGrowthFactor
   const Float64 n = (Float64)nSlices;
   const Float64 k = (nSlices == 1 ? 0.0 : (sliceGrowthFactor - 1) / (n - 1));
   const Float64 basic_slice_height = m_BoundingBox.Height() / (n + k * n * (n - 1) / 2); // n(n-1)/2 = 0 + 1 + 2 + ... + (n-1)

   std::vector<Slice> slices;
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      Float64 slice_top = m_BoundingBox.Top();
      for (IndexType sliceIdx = 0; sliceIdx < nSlices; sliceIdx++)
      {
         const Float64 slice_height = (k * sliceIdx + 1) * basic_slice_height;
         Float64 slice_bottom = slice_top - slice_height;

         // expand the first and last slice just so nothing is missed
         if (sliceIdx == 0) slice_top += slice_height / 2;
         if (sliceIdx == nSlices - 1) slice_bottom -= slice_height / 2;

         if (auto slice = Cut(shapeIdx, *shapes[shapeIdx], slice_top, slice_bottom))
         {
            slices.emplace_back(std::move(*slice));
         }

         slice_top = slice_bottom; // top of next slice
      }
   }

   return slices;
}

std::optional<SectionSlicer::Slice> SectionSlicer::Cut(IndexType shapeIdx, const WBFL::Geometry::Shape& shape, Float64 top, Float64 bottom) const
{
   const Float64 margin = m_BoundingBox.Width() / 2; // keeps the sides of the clipping box off the section
   WBFL::Geometry::Rect2d clipping_box(m_BoundingBox.Left() - margin, bottom, m_BoundingBox.Right() + margin, top);

   auto clipped_shape = shape.CreateClippedShape(clipping_box);
   if (clipped_shape == nullptr)
   {
      return std::nullopt; // the shape isn't between these elevations
   }

   const auto props = clipped_shape->GetProperties();

   Slice slice;
   slice.ShapeIdx = shapeIdx;
   slice.Shape = std::move(clipped_shape);
   slice.Area = props.GetArea();
   slice.Top = IsZero(top) ? 0 : top;
   slice.Bottom = IsZero(bottom) ? 0 : bottom;
   slice.Centroid = props.GetCentroid();
   return slice;
}
