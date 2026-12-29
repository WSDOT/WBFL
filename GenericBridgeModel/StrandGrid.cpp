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
#include <GenericBridgeModel/StrandGrid.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::Rect2d;

namespace
{
   constexpr Float64 RowTolerance = 1.0e-4; // strands with elevations that differ less than this are in the same row

   size_t Index(GirderEnd end)
   {
      return end == GirderEnd::Start ? 0 : 1;
   }
}

StrandGrid::StrandGrid(const std::vector<Point2d>& points)
{
   m_Points.reserve(points.size());
   for (const auto& point : points) AddPoint(point);
}

void StrandGrid::AddPoint(const Point2d& point)
{
   PRECONDITIONX(0.0 <= point.X(), _T("the grid has only the right half of the girder"));
   m_Points.push_back(point);
}

const std::vector<Point2d>& StrandGrid::GetPoints() const
{
   return m_Points;
}

StrandIndexType StrandGrid::GetMaxStrandCount(GridIndexType gridIdx) const
{
   PRECONDITION_INDEX(gridIdx, m_Points.size());
   return 0.0 < m_Points[gridIdx].X() ? 2 : 1;
}

StrandIndexType StrandGrid::GetMaxStrandCount() const
{
   StrandIndexType count = 0;
   for (GridIndexType gridIdx = 0; gridIdx < m_Points.size(); gridIdx++) count += GetMaxStrandCount(gridIdx);
   return count;
}

FilledStrandGrid::FilledStrandGrid(const StrandGrid& grid, const StrandFill& fill, const StrandAdjustment& adjustment) :
   m_Grid(grid), m_Fill(fill)
{
   const auto& points = m_Grid.GetPoints();
   PRECONDITIONX(m_Fill.size() <= points.size(), _T("strands without a grid point"));
   m_Fill.resize(points.size(), 0);

   for (GridIndexType gridIdx = 0; gridIdx < points.size(); gridIdx++)
   {
      const auto nStrands = m_Fill[gridIdx];
      PRECONDITIONX(nStrands <= 2, _T("more strands than a grid point can have")); // strands that are bundled at the center of the girder are both at X = 0
      if (nStrands == 0) continue;

      const Float64 elevation = points[gridIdx].Y();
      auto row = std::find_if(m_Rows.begin(), m_Rows.end(), [elevation](const auto& r) { return elevation <= r.Elevation + RowTolerance; });
      if (row == m_Rows.end() || elevation + RowTolerance < row->Elevation) row = m_Rows.insert(row, Row{ elevation, {} });

      const Point2d original(nStrands == 1 ? 0.0 : points[gridIdx].X(), elevation);
      const auto moved = adjustment.Move ? adjustment.Move(original, adjustment.dY) : Point2d(original.X(), original.Y() + adjustment.dY);
      if (nStrands == 2)
      {
         row->Strands.push_back(m_Strands.size());
         m_Strands.emplace_back(-moved.X() + adjustment.dX, moved.Y());
         m_GridIndex.push_back(gridIdx);
      }
      row->Strands.push_back(m_Strands.size());
      m_Strands.emplace_back(moved.X() + adjustment.dX, moved.Y());
      m_GridIndex.push_back(gridIdx);
   }
}

const StrandGrid& FilledStrandGrid::GetGrid() const
{
   return m_Grid;
}

const StrandFill& FilledStrandGrid::GetFill() const
{
   return m_Fill;
}

StrandIndexType FilledStrandGrid::GetStrandCount() const
{
   return m_Strands.size();
}

const std::vector<Point2d>& FilledStrandGrid::GetStrands() const
{
   return m_Strands;
}

GridIndexType FilledStrandGrid::GetGridIndex(StrandIndexType strandIdx) const
{
   PRECONDITION_INDEX(strandIdx, m_GridIndex.size());
   return m_GridIndex[strandIdx];
}

std::vector<StrandIndexType> FilledStrandGrid::GetStrandsAt(GridIndexType gridIdx) const
{
   PRECONDITION_INDEX(gridIdx, m_Fill.size());
   const auto [begin, end] = std::equal_range(m_GridIndex.begin(), m_GridIndex.end(), gridIdx);
   std::vector<StrandIndexType> strands;
   for (auto i = begin; i != end; i++) strands.push_back(i - m_GridIndex.begin());
   return strands;
}

Point2d FilledStrandGrid::GetCG() const
{
   if (m_Strands.empty()) return Point2d(0.0, 0.0);
   Float64 x = 0.0;
   Float64 y = 0.0;
   for (const auto& strand : m_Strands)
   {
      x += strand.X();
      y += strand.Y();
   }
   return Point2d(x / m_Strands.size(), y / m_Strands.size());
}

Rect2d FilledStrandGrid::GetBoundingBox() const
{
   PRECONDITIONX(!m_Strands.empty(), _T("there are no strands"));
   const auto [left, right] = std::minmax_element(m_Strands.begin(), m_Strands.end(), [](const auto& a, const auto& b) { return a.X() < b.X(); });
   const auto [bottom, top] = std::minmax_element(m_Strands.begin(), m_Strands.end(), [](const auto& a, const auto& b) { return a.Y() < b.Y(); });
   return Rect2d(left->X(), bottom->Y(), right->X(), top->Y());
}

const std::vector<FilledStrandGrid::Row>& FilledStrandGrid::GetRows() const
{
   return m_Rows;
}

void StrandDebonding::Debond(GridIndexType gridIdx, Float64 start, Float64 end)
{
   PRECONDITION(0.0 <= start);
   PRECONDITION(0.0 <= end);
   if (start == 0.0 && end == 0.0) m_Lengths.erase(gridIdx);
   else m_Lengths[gridIdx] = { start, end };
}

void StrandDebonding::Clear()
{
   m_Lengths.clear();
}

bool StrandDebonding::IsDebonded(GridIndexType gridIdx) const
{
   return m_Lengths.contains(gridIdx);
}

Float64 StrandDebonding::GetLength(GridIndexType gridIdx, GirderEnd end) const
{
   const auto found = m_Lengths.find(gridIdx);
   return found == m_Lengths.end() ? 0.0 : found->second[Index(end)];
}

std::vector<GridIndexType> StrandDebonding::GetGridPoints() const
{
   std::vector<GridIndexType> points;
   for (const auto& [gridIdx, lengths] : m_Lengths) points.push_back(gridIdx);
   return points;
}

std::vector<Float64> StrandDebonding::GetSections(GirderEnd end) const
{
   std::set<Float64> sections;
   for (const auto& [gridIdx, lengths] : m_Lengths)
   {
      if (0.0 < lengths[Index(end)]) sections.insert(lengths[Index(end)]);
   }
   if (end == GirderEnd::Start) return { sections.begin(), sections.end() };
   return { sections.rbegin(), sections.rend() };
}

std::vector<StrandIndexType> StrandDebonding::GetStrandsAtSection(const FilledStrandGrid& strands, GirderEnd end, Float64 length) const
{
   PRECONDITION(0.0 < length);
   std::vector<StrandIndexType> found;
   for (StrandIndexType strandIdx = 0; strandIdx < strands.GetStrandCount(); strandIdx++)
   {
      if (GetLength(strands.GetGridIndex(strandIdx), end) == length) found.push_back(strandIdx);
   }
   return found;
}

StrandIndexType StrandDebonding::GetStrandCount(const FilledStrandGrid& strands, GirderEnd end) const
{
   StrandIndexType count = 0;
   for (StrandIndexType strandIdx = 0; strandIdx < strands.GetStrandCount(); strandIdx++)
   {
      if (0.0 < GetLength(strands.GetGridIndex(strandIdx), end)) count++;
   }
   return count;
}

StrandIndexType StrandDebonding::GetStrandCountInRow(const FilledStrandGrid& strands, RowIndexType rowIdx) const
{
   PRECONDITION_INDEX(rowIdx, strands.GetRows().size());
   StrandIndexType start = 0;
   StrandIndexType end = 0;
   for (const auto strandIdx : strands.GetRows()[rowIdx].Strands)
   {
      if (0.0 < GetLength(strands.GetGridIndex(strandIdx), GirderEnd::Start)) start++;
      if (0.0 < GetLength(strands.GetGridIndex(strandIdx), GirderEnd::End)) end++;
   }
   return (std::max)(start, end);
}

std::vector<StrandIndexType> StrandDebonding::GetDebondedStrands(const FilledStrandGrid& strands, Float64 Xs, Float64 girderLength) const
{
   PRECONDITIONX(::InRange(0.0, Xs, girderLength), _T("the location isn't on the girder"));
   const bool bStart = Xs < girderLength / 2.0;
   const auto end = bStart ? GirderEnd::Start : GirderEnd::End;
   const Float64 distance = bStart ? Xs : girderLength - Xs;
   std::vector<StrandIndexType> debonded;
   for (StrandIndexType strandIdx = 0; strandIdx < strands.GetStrandCount(); strandIdx++)
   {
      const Float64 length = GetLength(strands.GetGridIndex(strandIdx), end);
      if (!::IsZero(length) && ::IsLT(distance, length)) debonded.push_back(strandIdx);
   }
   return debonded;
}

StrandDebonding::BondedLengths StrandDebonding::GetBondedLengths(GridIndexType gridIdx, Float64 Xs, Float64 girderLength) const
{
   PRECONDITIONX(0.0 <= Xs, _T("the location isn't on the girder"));
   PRECONDITIONX(Xs <= girderLength, _T("the location isn't on the girder"));
   const Float64 left = Xs - GetLength(gridIdx, GirderEnd::Start);
   const Float64 right = girderLength - GetLength(gridIdx, GirderEnd::End) - Xs;
   if (left < 0.0 || right < 0.0) return { 0.0, 0.0 };
   return { left, right };
}

bool StrandDebonding::IsExteriorStrandDebonded(const FilledStrandGrid& strands, RowIndexType rowIdx) const
{
   PRECONDITION_INDEX(rowIdx, strands.GetRows().size());
   const auto& points = strands.GetGrid().GetPoints();
   GridIndexType exterior = INVALID_INDEX;
   for (const auto strandIdx : strands.GetRows()[rowIdx].Strands)
   {
      const auto gridIdx = strands.GetGridIndex(strandIdx);
      if (exterior == INVALID_INDEX || points[exterior].X() <= points[gridIdx].X()) exterior = gridIdx;
   }
   return IsDebonded(exterior);
}

std::vector<StrandDebonding::Configuration> StrandDebonding::GetConfigurations(const FilledStrandGrid& strands, RowIndexType rowIdx) const
{
   PRECONDITION_INDEX(rowIdx, strands.GetRows().size());
   std::vector<Configuration> configurations;
   for (const auto strandIdx : strands.GetRows()[rowIdx].Strands)
   {
      const auto gridIdx = strands.GetGridIndex(strandIdx);
      const Float64 start = GetLength(gridIdx, GirderEnd::Start);
      const Float64 end = GetLength(gridIdx, GirderEnd::End);
      if (::IsZero(start) && ::IsZero(end)) continue;
      auto found = std::find_if(configurations.begin(), configurations.end(), [&](const auto& c) { return ::IsEqual(c.Start, start) && ::IsEqual(c.End, end); });
      if (found == configurations.end()) found = configurations.insert(found, Configuration{ start, end, {} });
      found->Strands.push_back(strandIdx);
   }
   return configurations;
}
