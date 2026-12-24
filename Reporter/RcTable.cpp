///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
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

#include <Reporter\ReporterLib.h>
#include <Reporter\RcTable.h>
#include <Reporter\RcString.h>
#include <Reporter\RcUnitValue.h>
#include <Reporter\RcSectionValue.h>
#include <xutility>
#include <MathEx.h>
#include <System\Checks.h>

rptRcTable::rptRcTable(ColumnIndexType NumColumns, Float64 InitWidth)
{
   PRECONDITION(0 < NumColumns);

   m_NumColumns = NumColumns;
   m_pColumnStyles = std::make_unique<rptStyleHolder[]>(NumColumns);
   m_pStripeRowColumnStyles = std::make_unique<rptStyleHolder[]>(NumColumns);
   m_ColumnWidths.assign(NumColumns, InitWidth / NumColumns);
   m_TableData.resize(NumColumns);
   for (ColumnIndexType i = 0; i < NumColumns; i++)
   {
      m_pColumnStyles[i].SetParent(this);
      m_pStripeRowColumnStyles[i].SetParent(this);

      // the parent of the header row is the table itself
      m_TableData[i].emplace_back();
      m_TableData[i].back().SetParent(this);
   }

   m_Label.SetParent(this);
}

rptRcTable::rptRcTable(const rptRcTable& rOther) :
rptReportContent(rOther)
{
   MakeCopy(rOther);
}

rptRcTable& rptRcTable::operator= (const rptRcTable& rOther)
{
   if( this != &rOther )
   {
      rptReportContent::operator=(rOther);
      MakeCopy(rOther);
   }

   return *this;
}

rptTableCellParagraph& rptRcTable::operator()( RowIndexType RowNo, ColumnIndexType ColNo)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   GrowColumn(ColNo, RowNo + 1); // rows that don't exist yet are placeholders

   return m_TableData[ColNo][RowNo];
}

const rptTableCellParagraph& rptRcTable::operator()(RowIndexType RowNo, ColumnIndexType ColNo) const
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   // We can't grow the table because this is a const method
   PRECONDITION_INDEX(RowNo, m_TableData[ColNo].size());

   return m_TableData[ColNo][RowNo];
}

rptReportContent* rptRcTable::CreateClone() const 
{ 
   return new rptRcTable(*this); 
}

void rptRcTable::Accept( rptRcVisitor& MyVisitor )
{
   MyVisitor.VisitRcTable(this);
}

RowIndexType rptRcTable::GetNumberOfRows()
{
   // return the length of the longest column
   RowIndexType NumRows = 0;
   for (ColumnIndexType i = 0; i<m_NumColumns; i++)
   {
      // The compiler can't tell if there parameters are unsigned ints or
      // unsigned shorts.  We have to tell it specifically so it can
      // use the template method.
      NumRows = Max( NumRows, (RowIndexType)m_TableData[i].size() );
   }

   return NumRows;
}

void rptRcTable::SetColumnWidth(ColumnIndexType ColNo, Float64 MyWidth)
{
   PRECONDITION(0 < MyWidth);
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   // set new width
   m_ColumnWidths[ColNo] = MyWidth;
}

Float64 rptRcTable::GetTableWidth() const
{
   CHECK(m_NumColumns>0);

   Float64 tmp =0.;
   for (ColumnIndexType i = 0; i<m_NumColumns; i++)
   {
      tmp += GetColumnWidth(i);
   }

   return  tmp;
}

Float64 rptRcTable::GetColumnWidth(ColumnIndexType ColNo) const
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   return  m_ColumnWidths[ColNo];
}

void rptRcTable::SetCellPad(Float64 MyCellPad)
{
   PRECONDITION(0 <= MyCellPad);
   m_CellPad = MyCellPad;
}

Float64 rptRcTable::GetCellPad() const
{
   return m_CellPad;
}

void rptRcTable::SetAlignment(rptRiStyle::AlignmentType Align)
{
   m_Alignment = Align;
}

rptRiStyle::AlignmentType rptRcTable::GetAlignment()
{
   return m_Alignment;
}

void rptRcTable::SetColumnStyle(ColumnIndexType ColNo, const rptStyleName& MyStyleName)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   // set the style for the style holder
   m_pColumnStyles[ColNo].SetStyleName(MyStyleName);

   if ( m_NumberOfHeaderRows == 0 )
   {
      m_TableData[ColNo][0].SetStyleName(MyStyleName);
   }
}

void rptRcTable::SetStripeRowColumnStyle(ColumnIndexType ColNo, const rptStyleName& MyStyleName)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   // set the style for the style holder
   m_pStripeRowColumnStyles[ColNo].SetStyleName(MyStyleName);
}

void rptRcTable::ClearColumnStyle(ColumnIndexType ColNo)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   // clear the style for the style holder
   m_pColumnStyles[ColNo].ClearStyle();
   m_pStripeRowColumnStyles[ColNo].ClearStyle();
}

template <class F>
void rptRcTable::AppendCells(ColumnIndexType col, IndexType nValues, F&& AddContent)
{
   PRECONDITION_INDEX(col, m_NumColumns);
   for (IndexType i = 0; i < nValues; i++)
   {
      m_TableData[col].emplace_back();
      rptParagraph& cell = m_TableData[col].back();
      cell.SetParent(GetStyleHolder(m_TableData[col].size() - 1, col));
      AddContent(cell, i);
   }
}

void rptRcTable::FillColumn(ColumnIndexType ColNo, rptRcUnitValue& ProtoReal, const std::vector<Float64>& vValues)
{
   AppendCells(ColNo, vValues.size(), [&](rptParagraph& cell, IndexType i) { cell << ProtoReal.SetValue(vValues[i]); });
}

void rptRcTable::FillColumn(ColumnIndexType colNo, rptRcSectionValue& rPrototype, const std::vector<WBFL::System::SectionValue>& vValues)
{
   AppendCells(colNo, vValues.size(), [&](rptParagraph& cell, IndexType i) { cell << rPrototype.SetValue(vValues[i]); });
}

void rptRcTable::FillColumn(ColumnIndexType ColNo, rptRcInt& ProtoInt, const std::vector<Int64>& vValues)
{
   AppendCells(ColNo, vValues.size(), [&](rptParagraph& cell, IndexType i) { cell << ProtoInt.Sv(vValues[i]); });
}

void rptRcTable::FillColumn(ColumnIndexType ColNo, const std::vector<std::_tstring>& vValues)
{
   AppendCells(ColNo, vValues.size(), [&](rptParagraph& cell, IndexType i) { cell << vValues[i]; });
}

void rptRcTable::SetInsideBorderStyle(rptRiStyle::BorderStyle MyStyle)
{
   CHECK(MyStyle!=rptRiStyle::BRDRSIZE);

   m_InsideBorderStyle = MyStyle;
}

rptRiStyle::BorderStyle rptRcTable::GetInsideBorderStyle() const
{
   return m_InsideBorderStyle;
}

void rptRcTable::SetOutsideBorderStyle(rptRiStyle::BorderStyle MyStyle)
{
   CHECK(MyStyle!=rptRiStyle::BRDRSIZE);

   m_OutsideBorderStyle = MyStyle;
}

rptRiStyle::BorderStyle rptRcTable::GetOutsideBorderStyle() const
{
   return m_OutsideBorderStyle;
}

void rptRcTable::SetHeaderBottomBorderStyle(rptRiStyle::BorderStyle MyStyle)
{
   CHECK(MyStyle!=rptRiStyle::BRDRSIZE);

   m_HeaderBottomBorderStyle = MyStyle;
}

rptRiStyle::BorderStyle rptRcTable::GetHeaderBottomBorderStyle() const
{
   return m_HeaderBottomBorderStyle;
}

void rptRcTable::SetTableHeaderStyle( const rptStyleName& MyStyleName)
{
   // loop over columns and set style of header paragraphs

   for (ColumnIndexType i = 0; i<m_NumColumns; i++)
   {
      CHECK(m_TableData[i].size());

      // set for header row paragraphs only
      for (RowIndexType j = 0; j < m_NumberOfHeaderRows; j++ )
      {
         if ( (RowIndexType)m_TableData[i].size() <= j )
         {
            m_TableData[i].emplace_back(/*rptTableCellParagraph()*/);
         }

         m_TableData[i][j].SetStyleName(MyStyleName);
      }
   }
}

void rptRcTable::SetColumnSpan(RowIndexType RowNo, ColumnIndexType ColNo, ColumnIndexType span, bool bSkipSpannedCells)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);
   const ColumnIndexType endCol = ColNo + (span == SKIP_CELL ? 1 : Max(span, (ColumnIndexType)1));
   PRECONDITION(endCol <= m_NumColumns);

   for (ColumnIndexType c = ColNo; c < endCol; c++)
   {
      GrowColumn(c, RowNo + 1);
   }

   m_TableData[ColNo][RowNo].m_ColSpan = span;

   if (bSkipSpannedCells)
   {
      for (ColumnIndexType c = ColNo + 1; c < endCol; c++)
      {
         CHECK(m_TableData[c][RowNo].m_ColSpan != SKIP_CELL); // if this fires, the current cell is already skipped... you have overlapping spanning regions
         m_TableData[c][RowNo].m_ColSpan = SKIP_CELL;
      }
   }
}

void rptRcTable::SetRowSpan(RowIndexType RowNo, ColumnIndexType ColNo, RowIndexType span,bool bSkipSpannedCells)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);
   const RowIndexType endRow = RowNo + (span == SKIP_CELL ? 1 : Max(span, (RowIndexType)1));
   GrowColumn(ColNo, endRow);

   m_TableData[ColNo][RowNo].m_RowSpan = span;

   if (bSkipSpannedCells)
   {
      for (RowIndexType r = RowNo + 1; r < endRow; r++)
      {
         m_TableData[ColNo][r].m_RowSpan = SKIP_CELL;
      }
   }
}

void rptRcTable::SetRowColumnSpan(RowIndexType RowNo, ColumnIndexType ColNo, RowIndexType rowSpan, ColumnIndexType colSpan, bool bSkipSpannedCells)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);
   const ColumnIndexType endCol = ColNo + (colSpan == SKIP_CELL ? 1 : Max(colSpan, (ColumnIndexType)1));
   PRECONDITION(endCol <= m_NumColumns);

   const bool bSkip = bSkipSpannedCells && colSpan != SKIP_CELL;
   const RowIndexType endRow = RowNo + (bSkip && rowSpan != SKIP_CELL ? Max(rowSpan, (RowIndexType)1) : 1);
   for (ColumnIndexType c = ColNo; c < endCol; c++)
   {
      GrowColumn(c, endRow);
   }

   m_TableData[ColNo][RowNo].m_RowSpan = rowSpan;
   m_TableData[ColNo][RowNo].m_ColSpan = colSpan;

   if (bSkip)
   {
      for (ColumnIndexType c = ColNo + 1; c < endCol; c++)
      {
         m_TableData[c][RowNo].m_ColSpan = SKIP_CELL; // skip remaining cells on the primary row in this skip range
      }

      // for all the remaining rows, skip the entire column span
      for (RowIndexType r = RowNo + 1; r < endRow; r++)
      {
         for (ColumnIndexType c = ColNo; c < endCol; c++)
         {
            m_TableData[c][r].m_RowSpan = SKIP_CELL;
            m_TableData[c][r].m_ColSpan = SKIP_CELL;
         }
      }
   }
}

void rptRcTable::GetCellSpans(RowIndexType RowNo, ColumnIndexType ColNo, RowIndexType* pRowSpan, ColumnIndexType* pColSpan)
{
   PRECONDITION_INDEX(ColNo, m_NumColumns);

   GrowColumn(ColNo, RowNo + 1);

   rptTableCellParagraph& rpara = m_TableData[ColNo][RowNo];
   *pRowSpan = rpara.m_RowSpan;
   *pColSpan = rpara.m_ColSpan;
}

void rptRcTable::SetNumberOfHeaderRows(RowIndexType nrows)
{
   if ( nrows == 0 )
   {
      // we are losing the header rows
      for (ColumnIndexType col = 0; col < m_NumColumns; col++ )
      {
         GrowColumn(col, m_NumberOfHeaderRows);
         for (RowIndexType row = 0; row < m_NumberOfHeaderRows; row++ )
         {
            m_TableData[col][row].SetStyleName( m_pColumnStyles[col].GetStyleName() );
         }
      }

      m_NumberOfHeaderRows = nrows;
   }
   else
   {
      m_NumberOfHeaderRows = nrows;
      SetTableHeaderStyle(m_TableData[0][0].GetStyleName());
   }
}

RowIndexType rptRcTable::GetNumberOfHeaderRows() const
{
   return m_NumberOfHeaderRows;
}

void rptRcTable::EnableRowStriping(bool bEnable)
{
   m_bStripeRows = bEnable;
}

bool rptRcTable::EnableRowStriping() const
{
   return m_bStripeRows;
}

void rptRcTable::SetNumberOfStripedRows(RowIndexType nrows)
{
   PRECONDITION(0 < nrows);
   m_NumberOfStripedRows = nrows;
}

RowIndexType rptRcTable::GetNumberOfStripedRows()
{
   return m_NumberOfStripedRows;
}

void rptRcTable::GrowColumn(ColumnIndexType col, RowIndexType nRows)
{
   for (RowIndexType row = m_TableData[col].size(); row < nRows; row++)
   {
      m_TableData[col].emplace_back();
      m_TableData[col].back().SetParent(GetStyleHolder(row, col));
   }
}

bool rptRcTable::IsStripedRow(RowIndexType row) const
{
   RowIndexType stripeGroup = (row-m_NumberOfHeaderRows)/m_NumberOfStripedRows;
   return m_bStripeRows && (stripeGroup % 2 != 0);
}

void rptRcTable::MakeCopy(const rptRcTable& rOther)
{
   m_NumColumns                 = rOther.m_NumColumns;
   m_Label                      = rOther.m_Label;
   m_Label.ClearParent(); // the copy points to the parent of the original
   m_Label.SetParent(this);
   m_ColumnWidths               = rOther.m_ColumnWidths;
   m_OutsideBorderStyle         = rOther.m_OutsideBorderStyle;
   m_InsideBorderStyle          = rOther.m_InsideBorderStyle;
   m_HeaderBottomBorderStyle    = rOther.m_HeaderBottomBorderStyle;
   m_CellPad                    = rOther.m_CellPad;
   m_Alignment                  = rOther.m_Alignment;
   m_NumberOfHeaderRows         = rOther.m_NumberOfHeaderRows;
   m_NumberOfStripedRows        = rOther.m_NumberOfStripedRows;
   m_bStripeRows                = rOther.m_bStripeRows;

   // stl copy will copy table data, but style chain of responsibility
   // will still point to table being copied - need to rebuild chain.
   m_TableData                  = rOther.m_TableData;

   CopyColumnStyles(rOther.m_pColumnStyles, rOther.m_pStripeRowColumnStyles, m_NumColumns, m_NumColumns);
   ResetCellParents();
}

rptStyleHolder* rptRcTable::GetStyleHolder(RowIndexType row, ColumnIndexType col) const
{
   return &(IsStripedRow(row) ? m_pStripeRowColumnStyles : m_pColumnStyles)[col];
}

void rptRcTable::CopyColumnStyles(const StyleHolders& columnStyles, const StyleHolders& stripeStyles, ColumnIndexType nOldColumns, ColumnIndexType nColumns)
{
   auto copy = [&](const StyleHolders& from)
   {
      auto to = std::make_unique<rptStyleHolder[]>(nColumns);
      for (ColumnIndexType i = 0; i < nColumns; i++)
      {
         to[i] = from[i < nOldColumns ? i : nOldColumns - 1];
         to[i].ClearParent();
         to[i].SetParent(this);
      }
      return to;
   };

   // both copies are made before the holders are replaced: they can be the holders of this table
   auto newColumnStyles = copy(columnStyles);
   auto newStripeStyles = copy(stripeStyles);
   m_pColumnStyles = std::move(newColumnStyles);
   m_pStripeRowColumnStyles = std::move(newStripeStyles);
}

void rptRcTable::ResetCellParents()
{
   for (ColumnIndexType col = 0; col < m_NumColumns; col++)
   {
      for (RowIndexType row = 0; row < m_TableData[col].size(); row++)
      {
         auto& cell = m_TableData[col][row];
         cell.ClearParent();
         if (row == 0)
            cell.SetParent(this);
         else
            cell.SetParent(GetStyleHolder(row, col));
      }
   }
}

void rptRcTable::SetNumberOfColumns(ColumnIndexType nColumns)
{
   PRECONDITION(0 < nColumns);

   const ColumnIndexType nOldColumns = m_NumColumns;
   const RowIndexType nRows = GetNumberOfRows();

   CopyColumnStyles(m_pColumnStyles, m_pStripeRowColumnStyles, nOldColumns, nColumns);
   m_ColumnWidths.resize(nColumns, m_ColumnWidths.back());
   m_TableData.resize(nColumns);
   m_NumColumns = nColumns;
   ResetCellParents();

   // add default data to all new columns
   for (ColumnIndexType col = nOldColumns; col < nColumns; col++)
   {
      for (RowIndexType row = 0; row < m_NumberOfHeaderRows; row++)
      {
         m_TableData[col].emplace_back();
         m_TableData[col].back().SetStyleName(m_TableData[0][row].GetStyleName());
      }
      GrowColumn(col, nRows);
   }
}
