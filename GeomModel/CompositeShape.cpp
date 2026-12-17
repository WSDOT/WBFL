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
#include <GeomModel/CompositeShape.h>
#include <MathEx.h>
#include <algorithm>

#include "Helpers.h"

using namespace WBFL::Geometry;

template <class T>
inline void ValidateIndex(IndexType idx, const T& container)
{
   PRECONDITION_INDEX(idx, container.size());
}

CompositeShape::CompositeShape() :
   Shape()
{
}

CompositeShape::CompositeShape(const CompositeShape& rOther) :
   Shape(rOther)
{
   Copy(rOther);
}

CompositeShape::~CompositeShape()
{
}

CompositeShape& CompositeShape::operator= (const CompositeShape& rOther)
{
   if (this != &rOther)
   {
      __super::operator=(rOther);
      Clear();
      Copy(rOther);
   }

   return *this;
}

void CompositeShape::Offset(const Size2d& delta)
{
   std::ranges::for_each(m_Shapes, [&](auto& shape) {shape.first->Offset(delta); });
   SetDirtyFlag();
}

void CompositeShape::Rotate(const Point2d& center, Float64 angle)
{
   std::ranges::for_each(m_Shapes, [&](auto& shape) {shape.first->Rotate(center,angle); });
   SetDirtyFlag();
}

void CompositeShape::Offset(Float64 dx, Float64 dy)
{
   Offset(Size2d(dx, dy));
}

void CompositeShape::Move(LocatorPoint lp, const Point2d& to)
{
   Move(GetLocatorPoint(lp),to);
}

void CompositeShape::Move(const Point2d& from, const Point2d& to)
{
   Offset(to - from);
}

void CompositeShape::Rotate(Float64 cx, Float64 cy, Float64 angle)
{
   Rotate(Point2d(cx, cy), angle);
}

void CompositeShape::SetHookPoint(std::shared_ptr<Point2d> hookPnt)
{
   // The hook point is the first shape's; the other shapes move with it. (Moving the hook point object
   // afterwards moves only the first shape, as it always has.)
   if (m_Shapes.empty()) return;
   Size2d delta = *hookPnt - *m_Shapes.front().first->GetHookPoint();
   m_Shapes.front().first->SetHookPoint(hookPnt);
   std::for_each(std::next(m_Shapes.begin()), m_Shapes.end(), [&delta](auto& shape) {shape.first->Offset(delta); });
   SetDirtyFlag();
}

void CompositeShape::SetHookPoint(const Point2d& hookPnt)
{
   // moves the whole composite so that the first shape's hook point is at hookPnt (it used to move only the first shape)
   if (m_Shapes.empty()) return;
   Size2d delta = hookPnt - *m_Shapes.front().first->GetHookPoint();
   m_Shapes.front().first->SetHookPoint(hookPnt); // moves the hook point object itself
   std::for_each(std::next(m_Shapes.begin()), m_Shapes.end(), [&delta](auto& shape) {shape.first->Offset(delta); });
   SetDirtyFlag();
}

std::shared_ptr<Point2d> CompositeShape::GetHookPoint()
{
   return (0 < m_Shapes.size() ? m_Shapes.front().first->GetHookPoint() : std::shared_ptr<Point2d>());
}

std::shared_ptr<const Point2d> CompositeShape::GetHookPoint() const
{
   return (0 < m_Shapes.size() ? m_Shapes.front().first->GetHookPoint() : std::shared_ptr<Point2d>());
}

Point2d CompositeShape::GetLocatorPoint(LocatorPoint point) const
{
   // the hook point is the first shape's; the others are on the bounding box of the whole composite, as with
   // the COM CompositeShape (they used to be the first shape's)
   if (m_Shapes.empty())
      return Point2d(0, 0);
   else if (point == LocatorPoint::HookPoint)
      return *m_Shapes.front().first->GetHookPoint();
   else
      return WBFL::Geometry::GetLocatorPoint(GetBoundingBox(), point);
}

void CompositeShape::SetLocatorPoint(LocatorPoint lp, const Point2d& position)
{
   Move(lp, position);
}

Float64 CompositeShape::GetFurthestDistance(const Line2d& line, Line2d::Side side) const
{
   Float64 fd = -Float64_Max;
   for (const auto& pair : m_Shapes)
   {
      fd = Max(fd, pair.first->GetFurthestDistance(line, side));
   }
   return fd;
}

std::pair<Point2d,Float64> CompositeShape::GetFurthestPoint(const Line2d& line, Line2d::Side side) const
{
   Point2d fp;
   Float64 fd = -Float64_Max;
   for (const auto& pair : m_Shapes)
   {
      auto [p,dist] = pair.first->GetFurthestPoint(line, side);
      if (fd < dist)
      {
         fp = p;
         fd = dist;
      }
   }

   return std::make_pair(fp, fd);
}

bool CompositeShape::PointInShape(const Point2d& p) const
{
   // a point in a void isn't in the composite (as in the COM CompositeShape); otherwise it must be in a solid
   bool bInSolid = false;
   for (const auto& [shape,type] : m_Shapes)
   {
      if (type == ShapeType::Void)
      {
         if (shape->PointInShape(p)) return false;
      }
      else if (!bInSolid)
      {
         bInSolid = shape->PointInShape(p);
      }
   }

   return bInSolid;
}

Float64 CompositeShape::GetPerimeter() const
{
   if (0 < m_Shapes.size())
      return m_Shapes.front().first->GetPerimeter();
   else
      return 0;
}

ShapeProperties CompositeShape::GetProperties() const
{
   return GetShapeProperties();
}

Rect2d CompositeShape::GetBoundingBox() const
{
   const auto& props = GetShapeProperties();
   const auto& cg = props.GetCentroid();
   return Rect2d(cg.X() - props.GetXleft(), cg.Y() - props.GetYbottom(), props.GetXright() + cg.X(), props.GetYtop() + cg.Y());
}

std::vector<Point2d> CompositeShape::GetPolyPoints() const
{
   if (m_Shapes.size() == 0)
      return std::vector<Point2d>();
   else
      return m_Shapes.front().first->GetPolyPoints();
}

void CompositeShape::Reflect(const Line2d& line)
{
   std::ranges::for_each(m_Shapes, [&line](auto& pair) {pair.first->Reflect(line); });
   SetDirtyFlag();
}

std::unique_ptr<Shape> CompositeShape::CreateReflectedShape(const Line2d& line) const
{
   auto clone = CreateClone();
   clone->Reflect(line);
   return clone;
}

std::unique_ptr<Shape> CompositeShape::CreateClone() const
{
   return std::make_unique<CompositeShape>(*this);
}

using ClippedPieces = std::vector<std::pair<std::unique_ptr<Shape>, CompositeShape::ShapeType>>;

// Makes the clipped composite from the pieces left after clipping, in their order, except that the first solid
// piece goes first: a composite's first shape must be solid, and the clip may have removed the solid that came
// before a void. Returns nullptr when no solid piece is left.
static std::unique_ptr<Shape> MakeClippedComposite(ClippedPieces& pieces)
{
   auto first_solid = std::find_if(pieces.begin(), pieces.end(), [](const auto& piece) { return piece.second == CompositeShape::ShapeType::Solid; });
   if (first_solid == pieces.end())
      return nullptr;

   std::rotate(pieces.begin(), first_solid, std::next(first_solid));
   auto clipped = std::make_unique<CompositeShape>();
   for (auto& [shape, type] : pieces)
   {
      clipped->AddShape(std::move(shape), type);
   }
   return clipped;
}

std::unique_ptr<Shape> CompositeShape::CreateClippedShape(const Line2d& line, Line2d::Side side) const
{
   ClippedPieces pieces;
   for(const auto& [shape,type] : m_Shapes)
   {
      std::unique_ptr<Shape> clipped_piece = shape->CreateClippedShape(line, side);
      if (clipped_piece) pieces.emplace_back(std::move(clipped_piece), type);
   }

   return MakeClippedComposite(pieces);
}

std::unique_ptr<Shape> CompositeShape::CreateClippedShape(const Rect2d& r) const
{
   ClippedPieces pieces;
   for (const auto& [shape,type] : m_Shapes)
   {
      std::unique_ptr<Shape> clipped_piece = shape->CreateClippedShape(r);
      if (clipped_piece) pieces.emplace_back(std::move(clipped_piece), type);
   }

   return MakeClippedComposite(pieces);
}

std::shared_ptr<Shape> CompositeShape::AddShape(const Shape& shape,CompositeShape::ShapeType shapeType)
{
   std::shared_ptr<Shape> clone = std::move(shape.CreateClone());
   AddShape(clone, shapeType);
   return clone;
}

void CompositeShape::AddShape(std::shared_ptr<Shape> shape, CompositeShape::ShapeType shapeType)
{
   PRECONDITION((!m_Shapes.empty() || shapeType == ShapeType::Solid)); // the first shape must be solid

   m_Shapes.emplace_back(shape, shapeType);
   SetDirtyFlag();
}

void CompositeShape::RemoveShape(IndexType idx)
{
   ValidateIndex(idx, m_Shapes);
   m_Shapes.erase(m_Shapes.begin() + idx);
   SetDirtyFlag();
}

void CompositeShape::Clear()
{
   m_Shapes.clear();
   SetDirtyFlag();
}

std::shared_ptr<Shape> CompositeShape::GetShape(IndexType idx)
{
   ValidateIndex(idx, m_Shapes);
   return m_Shapes[idx].first;
}

std::shared_ptr<const Shape> CompositeShape::GetShape(IndexType idx) const
{
   ValidateIndex(idx, m_Shapes);
   return m_Shapes[idx].first;
}

CompositeShape::ShapeType CompositeShape::GetShapeType(IndexType idx) const
{
   ValidateIndex(idx, m_Shapes);
   return m_Shapes[idx].second;
}

bool CompositeShape::IsSolid(IndexType idx) const
{
   return GetShapeType(idx) == ShapeType::Solid;
}

bool CompositeShape::IsVoid(IndexType idx) const
{
   return GetShapeType(idx) == ShapeType::Void;
}

IndexType CompositeShape::GetShapeCount() const
{
   return m_Shapes.size();
}

void CompositeShape::SetDirtyFlag(bool bFlag)
{
   m_bIsDirty = bFlag;
}

bool CompositeShape::GetDirtyFlag() const
{
   return m_bIsDirty;
}

const ShapeProperties& CompositeShape::GetShapeProperties() const
{
   if (!m_bIsDirty) return m_Properties;

   ShapeProperties props;
   if (0 < m_Shapes.size())
   {
      props = m_Shapes.front().first->GetProperties();
      auto iter = m_Shapes.begin() + 1;
      auto end = m_Shapes.end();
      for(; iter != end; iter++)
      {
         const auto& [shape,type](*iter);
         const ShapeProperties& p = shape->GetProperties();
         if (type == ShapeType::Solid)
            props += p; // shape is a solid
         else
            props -= p; // shape is a void
      }
   }
   m_Properties = props;

   m_bIsDirty = false;
   return m_Properties;
}

void CompositeShape::Copy(const CompositeShape& other)
{
   m_bIsDirty = other.m_bIsDirty;
   m_Properties = other.m_Properties;

   for (const auto& [shape,type] : other.m_Shapes)
   {
      m_Shapes.emplace_back(shape->CreateClone(), type);
   }
}
