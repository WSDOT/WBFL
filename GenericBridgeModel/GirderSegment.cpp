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

#include <GenericBridgeModel/GenericBridgeModelLib.h>
#include <GenericBridgeModel/GirderSegment.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::Section;
using WBFL::Geometry::SectionComponent;
using WBFL::Geometry::Shape;

GirderSegment::GirderSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material) :
   m_Layout(layout), m_Section(section.CreateClone()), m_Material(std::move(material))
{
   PRECONDITIONX(0.0 < GetLength(), _T("the segment must have a length"));
   PRECONDITION_NOT_NULL(m_Material);
}

const SegmentLayout& GirderSegment::GetLayout() const
{
   return m_Layout;
}

Float64 GirderSegment::GetLength() const
{
   return m_Layout.Length - m_Layout.StartOffset - m_Layout.EndOffset;
}

const std::shared_ptr<const Material>& GirderSegment::GetMaterial() const
{
   return m_Material;
}

const GirderSection& GirderSegment::GetBaseSection() const
{
   return *m_Section;
}

std::unique_ptr<GirderSection> GirderSegment::CreateGirderSection(Float64 Xs, SectionBias bias) const
{
   return OnCreateGirderSection(Xs, bias);
}

Section GirderSegment::CreateSection(StageIndexType stageIdx, Float64 Xs, SectionBias bias) const
{
   return CreateSection(stageIdx, Xs, *CreateGirderSection(Xs, bias));
}

Section GirderSegment::CreateSection(StageIndexType stageIdx, Float64, const GirderSection& girderSection) const
{
   Section section;
   section.AddComponent(girderSection.GetShape(), m_Material->GetE(stageIdx), m_Material->GetDensity(stageIdx), 0.0, 0.0, SectionComponent::ComponentType::Structural);
   return section;
}

std::vector<Float64> GirderSegment::GetChangePoints() const
{
   return {};
}

std::vector<Float64> GirderSegment::GetPointsWithEnds() const
{
   const Float64 length = GetLength();
   auto points = GetChangePoints();
   std::erase_if(points, [length](Float64 x) { return IsLE(x, 0.0) || IsLE(length, x); });
   points.push_back(0.0);
   points.push_back(length);
   std::sort(points.begin(), points.end());
   return points;
}

GirderSegment::VolumeAndSurfaceArea GirderSegment::GetVolumeAndSurfaceArea(Float64 ductArea) const
{
   PRECONDITION(0.0 <= ductArea);
   const auto points = GetPointsWithEnds();
   VolumeAndSurfaceArea result{ -ductArea * GetLength(), -2 * ductArea };
   for (IndexType i = 1; i < points.size(); i++)
   {
      const Float64 partLength = points[i] - points[i - 1];
      if (IsZero(partLength)) continue; // two changes at the same location

      const auto start = CreateGirderSection(points[i - 1], SectionBias::Right);
      const auto end = CreateGirderSection(points[i], SectionBias::Left);
      const Float64 startArea = start->GetShape().GetProperties().GetArea();
      const Float64 endArea = end->GetShape().GetProperties().GetArea();
      result.Volume += partLength * (startArea + endArea) / 2;
      result.SurfaceArea += partLength * (start->GetShape().GetPerimeter() + end->GetShape().GetPerimeter()) / 2;
      if (i == 1) result.SurfaceArea += startArea;
      if (i == points.size() - 1) result.SurfaceArea += endArea;
   }
   return result;
}

Float64 GirderSegment::GetVoidLength() const
{
   return GetLength();
}

Float64 GirderSegment::GetVoidSurfaceArea() const
{
   Float64 perimeter = 0.0;
   for (IndexType i = 0; i < m_Section->GetVoidCount(); i++) perimeter += m_Section->CreateVoidShape(i)->GetPerimeter();
   return perimeter * GetVoidLength();
}

Float64 GirderSegment::GetProfileDepth(Float64) const
{
   return m_Section->GetShape().GetBoundingBox().Height();
}

Float64 GirderSegment::GetTopRise(Float64) const
{
   return 0.0;
}

Float64 GirderSegment::GetTopElevation(Float64 Xs) const
{
   return GetTopRise(Xs) + GetPrecamber(Xs);
}

std::unique_ptr<WBFL::Geometry::Polygon> GirderSegment::CreateProfile() const
{
   const Float64 length = GetLength();
   auto points = GetPointsWithEnds();
   if (!IsZero(m_Precamber) || !IsZero(GetTopRise(length / 2)))
   {
      // the top is a parabola
      for (int i = 1; i < 20; i++) points.push_back(length * i / 20);
      std::sort(points.begin(), points.end());
   }

   std::vector<Point2d> top, outline;
   for (const Float64 x : points)
   {
      const Float64 y = GetTopElevation(x);
      top.emplace_back(x, y);
      outline.emplace_back(x, y - GetProfileDepth(x));
   }
   outline.insert(outline.end(), top.rbegin(), top.rend());

   auto profile = std::make_unique<WBFL::Geometry::Polygon>();
   profile->AddPoints(outline);
   return profile;
}

void GirderSegment::SetPrecamber(Float64 precamber)
{
   m_Precamber = precamber;
}

Float64 GirderSegment::GetPrecamber() const
{
   return m_Precamber;
}

Float64 GirderSegment::GetPrecamber(Float64 Xs) const
{
   return GetPrecamber(Xs, GetLength(), m_Precamber);
}

Float64 GirderSegment::GetPrecamber(Float64 Xs, Float64 length, Float64 precamber)
{
   PRECONDITION(0.0 < length);
   const Float64 fraction = Xs / length;
   return 4 * precamber * fraction * (1 - fraction);
}

void GirderSegment::SetHaunchDepthFunction(std::shared_ptr<const HaunchDepthFunction> function)
{
   m_HaunchDepthFunction = std::move(function);
}

Float64 GirderSegment::GetHaunchDepth(Float64 Xs) const
{
   return m_HaunchDepthFunction ? m_HaunchDepthFunction->GetHaunchDepth(Xs) : 0.0;
}

void GirderSegment::SetFillet(Float64 size, FilletShape shape)
{
   PRECONDITION(0.0 <= size);
   m_Fillet = size;
   m_FilletShape = shape;
}

Float64 GirderSegment::GetFillet() const
{
   return m_Fillet;
}

FilletShape GirderSegment::GetFilletShape() const
{
   return m_FilletShape;
}

void GirderSegment::SetOrientation(Float64 orientation)
{
   m_Orientation = orientation;
}

Float64 GirderSegment::GetOrientation() const
{
   return m_Orientation;
}

//////////////////////////////////////////////////////////////////////

PrismaticSegment::PrismaticSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material) :
   GirderSegment(layout, section, std::move(material))
{
}

std::unique_ptr<GirderSection> PrismaticSegment::OnCreateGirderSection(Float64, SectionBias) const
{
   auto section = GetBaseSection().CreateClone();
   section->Move(Shape::LocatorPoint::TopCenter, Point2d(0, 0));
   return section;
}
