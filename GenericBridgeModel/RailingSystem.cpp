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
#include <GenericBridgeModel/RailingSystem.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::CompositeShape;
using WBFL::Geometry::Shape;

Barrier::Barrier(const Shape& shape, const Edges& edges, std::shared_ptr<const Material> material, bool isStructurallyContinuous) :
   m_Shape(shape.CreateClone()), m_Edges(edges), m_Material(std::move(material)), m_IsStructurallyContinuous(isStructurallyContinuous)
{
   PRECONDITION_NOT_NULL(m_Material);
}

const Shape& Barrier::GetShape() const
{
   return *m_Shape;
}

const Barrier::Edges& Barrier::GetEdges() const
{
   return m_Edges;
}

const std::shared_ptr<const Material>& Barrier::GetMaterial() const
{
   return m_Material;
}

bool Barrier::IsStructurallyContinuous() const
{
   return m_IsStructurallyContinuous;
}

Barrier Barrier::CreateMoved(Float64 dx, Float64 dy) const
{
   Barrier moved(*this);
   auto shape = m_Shape->CreateClone();
   shape->Offset(dx, dy);
   moved.m_Shape = std::move(shape);
   return moved;
}

//////////////////////////////////////////////////////////////////////

RailingSystem::RailingSystem(BridgeSide side, const Barrier& exterior, const std::optional<Sidewalk>& sidewalk, const std::optional<Barrier>& interior) :
   m_Side(side), m_ExteriorBarrier(exterior), m_Sidewalk(sidewalk), m_InteriorBarrier(interior)
{
   PRECONDITIONX(sidewalk || !interior, _T("an interior barrier needs a sidewalk"));
   if (!m_Sidewalk) return;

   PRECONDITION(0.0 <= m_Sidewalk->ExteriorDepth);
   PRECONDITION(0.0 <= m_Sidewalk->InteriorDepth);
   PRECONDITION(0.0 <= m_Sidewalk->Width);

   const bool isOnSidewalk = m_Sidewalk->Placement == SidewalkPlacement::BeneathBarriers;
   if (isOnSidewalk) m_ExteriorBarrier = m_ExteriorBarrier.CreateMoved(0.0, m_Sidewalk->ExteriorDepth);

   const Float64 end = GetInteriorEdge(m_ExteriorBarrier) + m_Sidewalk->Width;
   if (m_InteriorBarrier)
   {
      const Float64 toPlace = end - GetExteriorEdge(*m_InteriorBarrier);
      m_InteriorBarrier = m_InteriorBarrier->CreateMoved(m_Side == BridgeSide::Left ? toPlace : -toPlace, isOnSidewalk ? m_Sidewalk->InteriorDepth : 0.0);
   }

   // A sidewalk beneath the barriers goes from the outer toe to the inner toe, but not past the edge of the deck.
   // Between the barriers, it fills the space between their toes.
   const Float64 exteriorEdge = isOnSidewalk ?
      (std::max)(0.0, GetExteriorEdge(m_ExteriorBarrier) + m_ExteriorBarrier.GetEdges().ExteriorToe) :
      GetInteriorEdge(m_ExteriorBarrier) - m_ExteriorBarrier.GetEdges().InteriorToe;

   Float64 interiorEdge = end;
   if (m_InteriorBarrier)
   {
      interiorEdge = isOnSidewalk ?
         GetInteriorEdge(*m_InteriorBarrier) - m_InteriorBarrier->GetEdges().InteriorToe :
         end + m_InteriorBarrier->GetEdges().ExteriorToe;
   }
   PlaceSidewalk(exteriorEdge, interiorEdge);
}

void RailingSystem::PlaceSidewalk(Float64 exteriorEdge, Float64 interiorEdge)
{
   const Float64 sign = m_Side == BridgeSide::Left ? 1.0 : -1.0;
   auto shape = std::make_shared<WBFL::Geometry::Polygon>();
   shape->AddPoint(sign * exteriorEdge, 0.0);
   shape->AddPoint(sign * exteriorEdge, m_Sidewalk->ExteriorDepth);
   shape->AddPoint(sign * interiorEdge, m_Sidewalk->InteriorDepth);
   shape->AddPoint(sign * interiorEdge, 0.0);
   m_SidewalkShape = std::move(shape);
}

Float64 RailingSystem::GetInteriorEdge(const Barrier& barrier) const
{
   const auto box = barrier.GetShape().GetBoundingBox();
   return m_Side == BridgeSide::Left ? box.Right() : -box.Left();
}

Float64 RailingSystem::GetExteriorEdge(const Barrier& barrier) const
{
   const auto box = barrier.GetShape().GetBoundingBox();
   return m_Side == BridgeSide::Left ? box.Left() : -box.Right();
}

BridgeSide RailingSystem::GetSide() const
{
   return m_Side;
}

const Barrier& RailingSystem::GetExteriorBarrier() const
{
   return m_ExteriorBarrier;
}

const std::optional<RailingSystem::Sidewalk>& RailingSystem::GetSidewalk() const
{
   return m_Sidewalk;
}

const std::optional<Barrier>& RailingSystem::GetInteriorBarrier() const
{
   return m_InteriorBarrier;
}

const WBFL::Geometry::Polygon& RailingSystem::GetSidewalkShape() const
{
   PRECONDITIONX(m_SidewalkShape != nullptr, _T("there isn't a sidewalk"));
   return *m_SidewalkShape;
}

bool RailingSystem::IsStructurallyContinuous() const
{
   return m_ExteriorBarrier.IsStructurallyContinuous() ||
      (m_Sidewalk && m_Sidewalk->IsStructurallyContinuous) ||
      (m_InteriorBarrier && m_InteriorBarrier->IsStructurallyContinuous());
}

std::unique_ptr<CompositeShape> RailingSystem::CreateShape(bool structuralOnly) const
{
   auto shape = std::make_unique<CompositeShape>();
   if (!structuralOnly || m_ExteriorBarrier.IsStructurallyContinuous()) shape->AddShape(m_ExteriorBarrier.GetShape());
   if (m_Sidewalk && (!structuralOnly || m_Sidewalk->IsStructurallyContinuous)) shape->AddShape(*m_SidewalkShape);
   if (m_InteriorBarrier && (!structuralOnly || m_InteriorBarrier->IsStructurallyContinuous())) shape->AddShape(m_InteriorBarrier->GetShape());
   return shape;
}

std::unique_ptr<CompositeShape> RailingSystem::CreateShape() const
{
   return CreateShape(false);
}

std::unique_ptr<CompositeShape> RailingSystem::CreateStructuralShape() const
{
   return IsStructurallyContinuous() ? CreateShape(true) : nullptr;
}

Float64 RailingSystem::GetExteriorCurbWidth() const
{
   return GetInteriorEdge(m_ExteriorBarrier) - m_ExteriorBarrier.GetEdges().Curb;
}

Float64 RailingSystem::GetInteriorWidth(Float64 Barrier::Edges::* line) const
{
   if (m_InteriorBarrier) return GetInteriorEdge(*m_InteriorBarrier) - m_InteriorBarrier->GetEdges().*line;
   const Float64 edge = GetInteriorEdge(m_ExteriorBarrier);
   return m_Sidewalk ? edge + m_Sidewalk->Width : edge - m_ExteriorBarrier.GetEdges().*line;
}

Float64 RailingSystem::GetCurbWidth() const
{
   return GetInteriorWidth(&Barrier::Edges::Curb);
}

Float64 RailingSystem::GetOverlayToeWidth() const
{
   return GetInteriorWidth(&Barrier::Edges::InteriorToe);
}
