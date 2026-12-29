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
#include <GenericBridgeModel/SectionJoints.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

namespace
{
   constexpr IndexType TopLeft = 0;

   IndexType GetTopRight(const std::vector<Point2d>& points)
   {
      const bool closed = points.back() == points.front();
      return points.size() - (closed ? 2 : 1);
   }

   bool HasCorners(const SectionJoints::Joint& joint)
   {
      return joint == nullptr || 4 <= joint->GetPolyPoints().size();
   }

   SectionJoints::Joint CreateLowered(const WBFL::Geometry::Polygon& joint, Float64 depth)
   {
      const auto points = joint.GetPolyPoints();
      auto lowered = std::make_shared<WBFL::Geometry::Polygon>();
      for (IndexType i = 0; i < points.size(); i++)
      {
         const bool top = i == TopLeft || GetTopRight(points) <= i; // and the point that closes the polygon, if there is one
         lowered->AddPoint(points[i].X(), points[i].Y() - (top ? depth : 0.0));
      }
      return lowered;
   }
}

SectionJoints::SectionJoints(Joint left, Joint right) :
   m_Left(std::move(left)), m_Right(std::move(right))
{
   PRECONDITION(HasCorners(m_Left));
   PRECONDITION(HasCorners(m_Right));
}

const SectionJoints::Joint& SectionJoints::GetLeft() const
{
   return m_Left;
}

const SectionJoints::Joint& SectionJoints::GetRight() const
{
   return m_Right;
}

std::optional<Point2d> SectionJoints::GetLeftEdge() const
{
   if (m_Left == nullptr) return std::nullopt;
   return m_Left->GetPolyPoints()[TopLeft];
}

std::optional<Point2d> SectionJoints::GetRightEdge() const
{
   if (m_Right == nullptr) return std::nullopt;
   const auto points = m_Right->GetPolyPoints();
   return points[GetTopRight(points)];
}

void SectionJoints::Offset(Float64 dx, Float64 dy)
{
   for (auto* joint : { &m_Left, &m_Right })
   {
      if (*joint == nullptr) continue;
      auto moved = std::make_shared<WBFL::Geometry::Polygon>(**joint);
      moved->Offset(dx, dy);
      *joint = std::move(moved);
   }
}

void SectionJoints::Rotate(const Point2d& center, Float64 angle)
{
   for (auto* joint : { &m_Left, &m_Right })
   {
      if (*joint == nullptr) continue;
      auto rotated = std::make_shared<WBFL::Geometry::Polygon>(**joint);
      rotated->Rotate(center, angle);
      *joint = std::move(rotated);
   }
}

void SectionJoints::LowerTop(Float64 depth)
{
   for (auto* joint : { &m_Left, &m_Right })
      if (*joint) *joint = CreateLowered(**joint, depth);
}
