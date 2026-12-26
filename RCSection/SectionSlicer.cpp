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

std::vector<SectionSlicer::Slice> SectionSlicer::RotateSection(const IGeneralSection& section, Float64 angle)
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

   std::vector<Slice> slices;
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      if (auto slice = Cut(shapeIdx, *shapes[shapeIdx], GetTop() + GetMargin(), GetBottom() - GetMargin()))
      {
         slices.emplace_back(std::move(*slice));
      }
   }

   return slices;
}

std::optional<SectionSlicer::Slice> SectionSlicer::CutAbove(const Slice& slice, Float64 Y) const
{
   return Cut(slice.ShapeIdx, *slice.Shape, GetTop() + GetMargin(), Y);
}

std::optional<SectionSlicer::Slice> SectionSlicer::CutBelow(const Slice& slice, Float64 Y) const
{
   return Cut(slice.ShapeIdx, *slice.Shape, Y, GetBottom() - GetMargin());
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
   slice.Centroid = props.GetCentroid();
   return slice;
}
