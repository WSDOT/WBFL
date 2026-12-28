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
#include <GenericBridgeModel/GirderSection.h>
#include <GeomModel/Primitives3d.h>
#include <MathEx.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

GirderSection::GirderSection(std::shared_ptr<Shape> shape) :
   m_Shape(std::move(shape))
{
   PRECONDITION_NOT_NULL(m_Shape);
}

GirderSection::GirderSection(const GirderSection& other) :
   m_Shape(other.m_Shape->CreateClone()), m_Rotation(other.m_Rotation)
{
}

GirderSection& GirderSection::operator=(const GirderSection& other)
{
   if (this != &other)
   {
      m_Shape = other.m_Shape->CreateClone();
      m_Rotation = other.m_Rotation;
   }
   return *this;
}

const Shape& GirderSection::GetShape() const
{
   return *m_Shape;
}

Shape& GirderSection::ModifyShape()
{
   return *m_Shape;
}

std::unique_ptr<Shape> GirderSection::CreateSolidShape() const
{
   return m_Shape->CreateClone();
}

IndexType GirderSection::GetVoidCount() const
{
   return 0;
}

std::unique_ptr<Shape> GirderSection::CreateVoidShape(IndexType voidIdx) const
{
   PRECONDITION_INDEX(voidIdx, GetVoidCount());
   return nullptr; // coverage: there are no voids, so the index is always refused
} // coverage: there are no voids, so the index is always refused

void GirderSection::Offset(Float64 dx, Float64 dy)
{
   m_Shape->Offset(dx, dy);
}

void GirderSection::Move(Shape::LocatorPoint point, const Point2d& to)
{
   const auto from = m_Shape->GetLocatorPoint(point);
   Offset(to.X() - from.X(), to.Y() - from.Y());
}

void GirderSection::Rotate(const Point2d& center, Float64 angle)
{
   m_Shape->Rotate(center, angle);
   m_Rotation += angle;
}

Point2d GirderSection::GetTopCenter(Float64 height) const
{
   const Point2d bottomCenter(*std::as_const(*m_Shape).GetHookPoint());
   Point2d topCenter(bottomCenter.X(), bottomCenter.Y() + height);
   topCenter.Rotate(bottomCenter, m_Rotation);
   return topCenter;
}

Point2d GirderSection::GetWorkPoint() const
{
   // The locator points are on the bounding box. When the girder is rotated, its top center isn't the top of the girder.
   return IsZero(m_Rotation) ? m_Shape->GetLocatorPoint(Shape::LocatorPoint::TopCenter) : GetTopCenter(GetNominalHeight());
}

Float64 GirderSection::GetOverallHeight() const
{
   return GetNominalHeight();
}

Float64 GirderSection::GetMinWebThickness() const
{
   return GetWebThickness(0);
}

Float64 GirderSection::GetShearWidth() const
{
   Float64 width = 0;
   const auto nWebs = GetWebCount();
   for (WebIndexType webIdx = 0; webIdx < nWebs; webIdx++)
      width += GetWebThickness(webIdx);
   return width;
}

Plane3d GirderSection::GetWebPlane(WebIndexType webIdx) const
{
   const auto x = GetWebLocation(webIdx);
   return Plane3d(Point3d(x, 0, 0), Point3d(x, 100, 0), Point3d(x, 0, 100));
}

Float64 GirderSection::GetEffectiveWebThickness() const
{
   return GetMinWebThickness();
}

MatingSurfaceIndexType GirderSection::GetMatingSurfaceCount() const
{
   return GetTopFlangeCount();
}

Float64 GirderSection::GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool /*girderOnly*/) const
{
   return GetTopFlangeLocation(surfaceIdx);
}

Float64 GirderSection::GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool /*girderOnly*/) const
{
   return GetTopFlangeWidth(surfaceIdx);
}

std::vector<Point2d> GirderSection::GetMatingSurfaceProfile(MatingSurfaceIndexType surfaceIdx, bool /*girderOnly*/) const
{
   PRECONDITION_INDEX(surfaceIdx, GetMatingSurfaceCount());
   return {};
}

bool GirderSection::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   return false;
}
