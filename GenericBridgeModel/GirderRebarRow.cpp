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
#include <GenericBridgeModel/GirderRebarRow.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

GirderRebarRow::GirderRebarRow(const GirderSegment& segment, Float64 start, Float64 end, Face face, Float64 distance, const Bars& bars) :
   RebarRow(start, end, bars), m_Segment(&segment), m_Face(face), m_Distance(distance)
{
}

Point2d GirderRebarRow::OnGetAnchorPoint(Float64 distFromStart) const
{
   if (m_Face == Face::Top) return Point2d(0.0, -m_Distance);
   const auto section = m_Segment->CreateGirderSection(GetStart() + distFromStart, SectionBias::Right);
   return Point2d(0.0, m_Distance - section->GetShape().GetBoundingBox().Height());
}

GirderRebarRow::Face GirderRebarRow::GetFace() const
{
   return m_Face;
}

std::vector<Point2d> GirderRebarRow::GetProfile() const
{
   constexpr int nParts = 20; // the depth, precamber, and flange can be parabolas
   std::vector<Point2d> points;
   for (int i = 0; i <= nParts; i++)
   {
      const Float64 distFromStart = GetLength() * i / nParts;
      const Float64 Xs = GetStart() + distFromStart;
      points.emplace_back(Xs, OnGetAnchorPoint(distFromStart).Y() + m_Segment->GetTopElevation(Xs));
   }
   return points;
}
