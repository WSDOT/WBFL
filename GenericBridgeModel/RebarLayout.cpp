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
#include <GenericBridgeModel/RebarLayout.h>
#include <MathEx.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

RebarRow::RebarRow(Float64 start, Float64 end, const Bars& bars) :
   m_Start(start), m_End(end), m_Bars(bars)
{
   PRECONDITION(start <= end);
   PRECONDITION_NOT_NULL(bars.Rebar);
   PRECONDITION(0.0 <= bars.Spacing);
}

Float64 RebarRow::GetStart() const
{
   return m_Start;
}

Float64 RebarRow::GetEnd() const
{
   return m_End;
}

Float64 RebarRow::GetLength() const
{
   return m_End - m_Start;
}

bool RebarRow::ContainsLocation(Float64 location) const
{
   return ::InRange(m_Start, location, m_End);
}

const RebarRow::Bars& RebarRow::GetBars() const
{
   return m_Bars;
}

Point2d RebarRow::GetAnchorPoint(Float64 location) const
{
   PRECONDITION(ContainsLocation(location));
   return OnGetAnchorPoint(location - m_Start);
}

Point2d RebarRow::GetBarLocation(Float64 location, IndexType barIdx) const
{
   PRECONDITION_INDEX(barIdx, m_Bars.Count);

   const auto [x, y] = GetAnchorPoint(location).GetLocation();
   const Float64 rowLength = (m_Bars.Count - 1) * m_Bars.Spacing;
   const Float64 distFromFirstBar = barIdx * m_Bars.Spacing;

   switch (m_Bars.Arrangement)
   {
   case RowArrangement::AnchorAtLeft: return Point2d(x + distFromFirstBar, y);
   case RowArrangement::HorizontallyCentered: return Point2d(x - rowLength / 2 + distFromFirstBar, y);
   case RowArrangement::AnchorAtRight: return Point2d(x - distFromFirstBar, y);
   case RowArrangement::AnchorAtTop: return Point2d(x, y - distFromFirstBar);
   case RowArrangement::VerticallyCentered: return Point2d(x, y - rowLength / 2 + distFromFirstBar);
   case RowArrangement::AnchorAtBottom: return Point2d(x, y + distFromFirstBar);
   } // coverage: every known arrangement returns above
   PRECONDITIONX(false, _T("unknown arrangement of a row of bars"));
   return Point2d(); // coverage: the line above always throws
}

//////////////////////////////////////////////////////////////////////

StraightRebarRow::StraightRebarRow(Float64 start, Float64 end, const Point2d& startAnchor, const Point2d& endAnchor, const Bars& bars) :
   RebarRow(start, end, bars), m_StartAnchor(startAnchor), m_EndAnchor(endAnchor)
{
}

Point2d StraightRebarRow::OnGetAnchorPoint(Float64 distFromStart) const
{
   const Float64 length = GetLength();
   return Point2d(::LinInterp(distFromStart, m_StartAnchor.X(), m_EndAnchor.X(), length), ::LinInterp(distFromStart, m_StartAnchor.Y(), m_EndAnchor.Y(), length));
}

std::vector<Point2d> StraightRebarRow::GetProfile() const
{
   return { Point2d(GetStart(), m_StartAnchor.Y()), Point2d(GetEnd(), m_EndAnchor.Y()) };
}

//////////////////////////////////////////////////////////////////////

void RebarLayout::AddRow(std::shared_ptr<const RebarRow> row)
{
   PRECONDITION_NOT_NULL(row);
   m_Rows.push_back(std::move(row));
}

const std::vector<std::shared_ptr<const RebarRow>>& RebarLayout::GetRows() const
{
   return m_Rows;
}

namespace
{
   void AddBars(const std::shared_ptr<const RebarRow>& row, Float64 location, RebarSection& section)
   {
      const auto& bars = row->GetBars();
      for (IndexType barIdx = 0; barIdx < bars.Count; barIdx++)
      {
         section.push_back({ row->GetBarLocation(location, barIdx), location - row->GetStart(), row->GetEnd() - location, bars.LeftHook, bars.RightHook, bars.Rebar, row });
      }
   }
}

RebarSection RebarLayout::CreateSection(Float64 location, StageIndexType stageIdx) const
{
   RebarSection section;
   for (const auto& row : m_Rows)
   {
      if (row->ContainsLocation(location) && row->GetBars().Rebar->IsInstalled(stageIdx))
         AddBars(row, location, section);
   }
   return section;
}

RebarSection RebarLayout::CreateSection(Float64 location) const
{
   RebarSection section;
   for (const auto& row : m_Rows)
   {
      if (row->ContainsLocation(location))
         AddBars(row, location, section);
   }
   return section;
}
