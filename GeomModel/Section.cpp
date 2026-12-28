///////////////////////////////////////////////////////////////////////
// GeomModel - Geometric Modeling of shapes and sections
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

#include <GeomModel/GeomModelLib.h>
#include <GeomModel/Section.h>
#include <GeomModel/SectionComponent.h>
#include <GeomModel/Shape.h>
#include <GeomModel/ElasticProperties.h>
#include <GeomModel/MassProperties.h>
#include <algorithm>
#include <optional>

#include "Helpers.h"

using namespace WBFL::Geometry;

template <class T>
inline void ValidateIndex(IndexType idx, const T& container)
{
   PRECONDITION_INDEX(idx, container.size());
}

// create elastic props from a component
ElasticProperties make_elastic_properties(const SectionComponent& rCmp);

Section::Section(const Section& other)
{
   Copy(other);
}

Section& Section::operator=(const Section& other)
{
   if (this != &other)
   {
      Copy(other);
   }
   return *this;
}

void Section::Copy(const Section& other)
{
   m_Components = other.m_Components;
   for (auto& component : m_Components)
   {
      component.SetShape(component.GetShape().CreateClone());
   }
}

std::unique_ptr<Section> Section::CreateClone() const
{
   return std::make_unique<Section>(*this);
}

void Section::Offset(Float64 dx, Float64 dy)
{
   Offset(Size2d(dx, dy));
}

void Section::Offset(const Size2d& delta)
{
   std::for_each(std::begin(m_Components), std::end(m_Components), [&](auto& component) {component.GetShape().Offset(delta); });
}

void Section::Move(Shape::LocatorPoint lp, const Point2d& to)
{
   Offset(to - GetLocatorPoint(lp));
}

void Section::Move(const Point2d& from, const Point2d& to)
{
   Offset(to - from);
}

void Section::Rotate(Float64 cx, Float64 cy, Float64 angle)
{
   Rotate(Point2d(cx, cy), angle);
}

void Section::Rotate(const Point2d& center, Float64 angle)
{
   std::for_each(std::begin(m_Components), std::end(m_Components), [&](auto& component) {component.GetShape().Rotate(center, angle); });
}

void Section::SetHookPoint(std::shared_ptr<Point2d> hookPnt)
{
   // The hook point is the first component's; the other components move with it (they used to stay behind).
   // (Moving the hook point object afterwards moves only the first component, as with CompositeShape.)
   if (m_Components.empty()) return;
   Size2d delta = *hookPnt - *m_Components.front().GetShape().GetHookPoint();
   m_Components.front().GetShape().SetHookPoint(hookPnt);
   std::for_each(std::next(m_Components.begin()), m_Components.end(), [&delta](auto& component) {component.GetShape().Offset(delta); });
}

void Section::SetHookPoint(const Point2d& hookPnt)
{
   // moves the whole section so that the first component's hook point is at hookPnt (it used to move only the first component)
   if (m_Components.empty()) return;
   Size2d delta = hookPnt - *m_Components.front().GetShape().GetHookPoint();
   m_Components.front().GetShape().SetHookPoint(hookPnt); // moves the hook point object itself
   std::for_each(std::next(m_Components.begin()), m_Components.end(), [&delta](auto& component) {component.GetShape().Offset(delta); });
}

std::shared_ptr<Point2d> Section::GetHookPoint()
{
   return m_Components.empty() ? std::shared_ptr<Point2d>() : m_Components.front().GetShape().GetHookPoint();
}

std::shared_ptr<const Point2d> Section::GetHookPoint() const
{
   return m_Components.empty() ? std::shared_ptr<const Point2d>() : m_Components.front().GetShape().GetHookPoint();
}

Point2d Section::GetLocatorPoint(Shape::LocatorPoint lp) const
{
   // the hook point is the first component's; the others are on the bounding box of the whole section
   // (they used to be the first component's)
   if (m_Components.empty())
      return Point2d(0, 0);
   else if (lp == Shape::LocatorPoint::HookPoint)
      return *m_Components.front().GetShape().GetHookPoint();
   else
      return WBFL::Geometry::GetLocatorPoint(GetBoundingBox(false), lp);
}

void Section::SetLocatorPoint(Shape::LocatorPoint lp, const Point2d& position)
{
   Move(lp, position);
}

void Section::AddComponent(const Shape& shape, Float64 fgModE, Float64 fgDensity, Float64 bgModE, Float64 bgDensity, SectionComponent::ComponentType componentType)
{
   std::shared_ptr<Shape> clone_shape(shape.CreateClone().release());
   AddComponent(clone_shape, fgModE, fgDensity, bgModE, bgDensity, componentType);
}

void Section::AddComponent(std::shared_ptr<Shape> shape, Float64 fgModE, Float64 fgDensity, Float64 bgModE, Float64 bgDensity, SectionComponent::ComponentType componentType)
{
   m_Components.emplace_back(shape, fgModE, fgDensity, bgModE, bgDensity, componentType);
}

IndexType Section::GetComponentCount() const
{
   return m_Components.size();
}

const SectionComponent& Section::GetComponent(IndexType idx) const
{
   ValidateIndex(idx, m_Components);
   return m_Components[idx];
}

SectionComponent& Section::GetComponent(IndexType idx)
{
   ValidateIndex(idx, m_Components);
   return m_Components[idx];
}

void Section::RemoveComponent(IndexType idx)
{
   ValidateIndex(idx, m_Components);
   m_Components.erase(m_Components.begin() + idx);
}

void Section::Clear()
{
   m_Components.clear();
}

ElasticProperties Section::GetElasticProperties() const
{
   // Start with the first structural component. Adding it to empty properties would make the origin (0,0) part of the
   // section, and the distances from the centroid to the edges would be wrong for a section that is somewhere else.
   std::optional<ElasticProperties> props;
   for (const auto& component : m_Components)
   {
      if (component.GetComponentType() != SectionComponent::ComponentType::Structural)
         continue;

      if (props)
         *props += make_elastic_properties(component);
      else
         props = make_elastic_properties(component);
   }
   return props.value_or(ElasticProperties());
}

MassProperties Section::GetMassProperties() const
{
   Float64 sum = 0;
   std::for_each(std::cbegin(m_Components), std::cend(m_Components), 
      [&](const auto& component)
      {
         sum += (component.GetForegroundDensity() - component.GetBackgroundDensity()) * component.GetShape().GetProperties().GetArea(); 
      }
   );
   return MassProperties(sum);
}

Rect2d Section::GetBoundingBox(bool bExcludeNonstructuralComponents) const
{
   // Start with the first component that counts, for the same reason as in GetElasticProperties
   std::optional<Rect2d> boundingBox;
   for (const auto& component : m_Components)
   {
      if (bExcludeNonstructuralComponents && component.GetComponentType() == SectionComponent::ComponentType::Nonstructural)
         continue;

      if (boundingBox)
         boundingBox->Union(component.GetShape().GetBoundingBox());
      else
         boundingBox = component.GetShape().GetBoundingBox();
   }
   return boundingBox.value_or(Rect2d());
}

std::unique_ptr<Section> Section::CreateClippedSection(const Line2d& line,Line2d::Side side) const
{
   std::unique_ptr<Section> clipped(std::make_unique<Section>());
   std::for_each(std::cbegin(m_Components), std::cend(m_Components), 
      [&](const auto& component)
      {
         auto clipped_shape = component.GetShape().CreateClippedShape(line, side);
         if (clipped_shape) clipped->AddComponent(std::move(clipped_shape), component.GetForegroundModE(), component.GetForegroundDensity(), component.GetBackgroundModE(), component.GetBackgroundDensity(), component.GetComponentType());
      }
   );
   return clipped;
}

std::unique_ptr<Section> Section::CreateClippedSection(const Rect2d& r) const
{
   std::unique_ptr<Section> clipped(std::make_unique<Section>());
   std::for_each(std::cbegin(m_Components), std::cend(m_Components),
      [&](const auto& component)
      {
         auto clipped_shape = component.GetShape().CreateClippedShape(r);
         if (clipped_shape) clipped->AddComponent(std::move(clipped_shape), component.GetForegroundModE(), component.GetForegroundDensity(), component.GetBackgroundModE(), component.GetBackgroundDensity(), component.GetComponentType());
      }
   );
   return clipped;
}

ElasticProperties make_elastic_properties(const SectionComponent& rCmp)
{
   const Shape& rs = rCmp.GetShape();
   Float64 e = rCmp.GetForegroundModE() - rCmp.GetBackgroundModE();
   ShapeProperties gp = rs.GetProperties();

   return ElasticProperties(e * gp.GetArea(), gp.GetCentroid(), e * gp.GetIxx(), e * gp.GetIyy(), e * gp.GetIxy(), gp.GetXleft(), gp.GetYbottom(), gp.GetXright(), gp.GetYtop());
}

