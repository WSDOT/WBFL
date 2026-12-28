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
#include <GenericBridgeModel/PierLayout.h>
#include <algorithm>
#include <numeric>

using namespace WBFL::GenericBridge;

TransverseLayout::TransverseLayout(std::vector<Float64> spacing, IndexType refIdx, Float64 refOffset) :
   m_Spacing(std::move(spacing)), m_RefIdx(refIdx), m_RefOffset(refOffset)
{
   PRECONDITION_INDEX(m_RefIdx, GetCount());
   PRECONDITIONX(std::all_of(m_Spacing.begin(), m_Spacing.end(), [](Float64 space) { return 0.0 < space; }), _T("the spacing must be more than zero"));
}

IndexType TransverseLayout::GetCount() const
{
   return m_Spacing.size() + 1;
}

Float64 TransverseLayout::GetSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, m_Spacing.size());
   return m_Spacing[spaceIdx];
}

Float64 TransverseLayout::GetWidth() const
{
   return std::accumulate(m_Spacing.begin(), m_Spacing.end(), 0.0);
}

Float64 TransverseLayout::GetOffset(IndexType idx) const
{
   PRECONDITION_INDEX(idx, GetCount());
   const auto item = m_Spacing.begin() + idx;
   const auto reference = m_Spacing.begin() + m_RefIdx;
   return idx < m_RefIdx ? m_RefOffset - std::accumulate(item, reference, 0.0) : m_RefOffset + std::accumulate(reference, item, 0.0);
}

//////////////////////////////////////////////////////////////////////

Column::Column(bool bHasHeight, Float64 value, Float64 baseOffset) :
   m_bHasHeight(bHasHeight), m_Value(value), m_BaseOffset(baseOffset)
{
}

Column Column::FromHeight(Float64 height, Float64 baseOffset)
{
   PRECONDITION(0.0 <= height);
   return Column(true, height, baseOffset);
}

Column Column::FromBaseElevation(Float64 baseElevation, Float64 baseOffset)
{
   return Column(false, baseElevation, baseOffset);
}

Float64 Column::GetBaseOffset() const
{
   return m_BaseOffset;
}

Float64 Column::GetHeight(Float64 topElevation) const
{
   return m_bHasHeight ? m_Value : topElevation - m_Value;
}

Float64 Column::GetBaseElevation(Float64 topElevation) const
{
   return m_bHasHeight ? topElevation - m_Value : m_Value;
}

Float64 Column::GetLength(Float64 topElevation) const
{
   return hypot(GetHeight(topElevation), m_BaseOffset);
}

//////////////////////////////////////////////////////////////////////

ColumnLayout::ColumnLayout(std::vector<Column> columns, const TransverseLayout& layout, const LeftRight& overhang) :
   m_Columns(std::move(columns)), m_Layout(layout), m_Overhang(overhang)
{
   PRECONDITION(m_Columns.size() == m_Layout.GetCount());
   PRECONDITION(0.0 <= overhang.Left);
   PRECONDITION(0.0 <= overhang.Right);
}

ColumnIndexType ColumnLayout::GetCount() const
{
   return m_Columns.size();
}

const Column& ColumnLayout::GetColumn(ColumnIndexType colIdx) const
{
   PRECONDITION_INDEX(colIdx, m_Columns.size());
   return m_Columns[colIdx];
}

const TransverseLayout& ColumnLayout::GetLayout() const
{
   return m_Layout;
}

const LeftRight& ColumnLayout::GetOverhang() const
{
   return m_Overhang;
}
