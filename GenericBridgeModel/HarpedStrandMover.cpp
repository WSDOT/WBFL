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
#include <GenericBridgeModel/HarpedStrandMover.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

void HarpedStrandMover::AddRegion(std::shared_ptr<const WBFL::Geometry::Shape> shape, Float64 run)
{
   PRECONDITION_NOT_NULL(shape);
   m_Regions.push_back({ std::move(shape), run });
}

const HarpedStrandMover::Region* HarpedStrandMover::FindRegion(const Point2d& point) const
{
   const auto found = std::find_if(m_Regions.begin(), m_Regions.end(), [&](const auto& region) { return region.Shape->PointInShape(point); });
   return found == m_Regions.end() ? nullptr : &*found;
}

std::vector<std::shared_ptr<const WBFL::Geometry::Shape>> HarpedStrandMover::GetRegionShapes() const
{
   std::vector<std::shared_ptr<const WBFL::Geometry::Shape>> shapes;
   for (const auto& region : m_Regions) shapes.push_back(region.Shape);
   return shapes;
}

bool HarpedStrandMover::Contains(const Point2d& point) const
{
   return FindRegion(point) != nullptr;
}

Point2d HarpedStrandMover::Move(const Point2d& strand, Float64 dY) const
{
   const auto* region = FindRegion(strand);
   return Point2d(strand.X() + (region ? region->Run * dY : 0.0), strand.Y() + dY);
}

bool HarpedStrandMover::CanMove(const Point2d& strand, Float64 dY, const Range& limits) const
{
   const Float64 y = strand.Y() + dY;
   return Contains(strand) && ::IsLE(limits.Bottom, y) && ::IsLE(y, limits.Top);
}

StrandAdjustment HarpedStrandMover::CreateAdjustment(Float64 dY) const
{
   StrandAdjustment adjustment;
   adjustment.dY = dY;
   adjustment.Move = [mover = *this](const Point2d& strand, Float64 dy) { return mover.Move(strand, dy); };
   return adjustment;
}

std::optional<HarpedStrandMover::Range> HarpedStrandMover::GetAdjustmentRange(const FilledStrandGrid& strands, const Range& limits)
{
   PRECONDITION(limits.Bottom <= limits.Top);
   if (strands.GetStrandCount() == 0) return std::nullopt;
   const auto box = strands.GetBoundingBox();
   return Range{ limits.Bottom - box.Bottom(), limits.Top - box.Top() };
}
