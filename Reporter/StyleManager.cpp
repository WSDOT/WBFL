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
#include <Reporter\StyleManager.h>
#include <Reporter\ReportImages.h>

#include <WBFLSTL.h>
#include <System\Flags.h>

using namespace WBFL::Reporter;

std::_tstring StyleManager::ms_ReportTitleStyle           = _T("ReportTitle");
std::_tstring StyleManager::ms_ReportSubtitleStyle        = _T("ReportSubtitle");
std::_tstring StyleManager::ms_ChapterTitleStyle          = _T("ChapterTitle");
std::_tstring StyleManager::ms_HeadingStyle               = _T("Heading");
std::_tstring StyleManager::ms_SubheadingStyle            = _T("Subheading");
std::_tstring StyleManager::ms_TableColumnHeadingStyle    = _T("ColumnHeading");
std::_tstring StyleManager::ms_FootnoteStyle              = _T("Footnote");
std::_tstring StyleManager::ms_CopyrightStyle             = _T("Copyright");
std::array<std::_tstring, 6> StyleManager::ms_TableCellStyle = {   _T("NB-LJ"),   _T("TB-LJ"),   _T("NB-RJ"),   _T("TB-RJ"),   _T("NB-CJ"),   _T("TB-CJ")};
std::array<std::_tstring, 6> StyleManager::ms_TableStripeRowCellStyle = {_T("SR-NB-LJ"),_T("SR-TB-LJ"),_T("SR-NB-RJ"),_T("SR-TB-RJ"),_T("SR-NB-CJ"),_T("SR-TB-CJ")};


Float64 StyleManager::ms_MaxTableWidth = 7.5; // 7.5" wide tables

void StyleManager::InitStyles()
{
   // load up the style library
   bool flag;
   FontStyleLibrary* psl = FontStyleLibrary::Instance();

   // Configure the default style
   Style& default_style = psl->GetDefaultStyle();
   default_style.SetFontType(Style::SWISS);
   default_style.SetFontSize(9);

   // Report Title
   Style rpttitle;
   rpttitle.SetFontSize(16);
   rpttitle.SetIsHeading(true);
   rpttitle.SetBold( true );
   rpttitle.SetFontType(Style::SWISS);
   rpttitle.SetAlignment(Style::CENTER);
   flag = psl->AddNamedStyle(ms_ReportTitleStyle, rpttitle);
   //ATLASSERT(flag);

   // Report Subtitle
   Style rptsubtitle;
   rptsubtitle.SetFontSize(15);
   rptsubtitle.SetIsHeading(true);
   rptsubtitle.SetItalic( true );
   rptsubtitle.SetFontType(Style::SWISS);
   rptsubtitle.SetAlignment(Style::CENTER);
   flag = psl->AddNamedStyle(ms_ReportSubtitleStyle, rptsubtitle);
   //ATLASSERT(flag);

   // Chapter Titles
   Style  chaptertitle;
   chaptertitle.SetFontType(Style::SWISS);
   chaptertitle.SetFontSize(13);
   chaptertitle.SetIsHeading(true);
   chaptertitle.SetAlignment(Style::LEFT);
   chaptertitle.SetBold( true );
   chaptertitle.SetColor( Style::Blue );
   flag = psl->AddNamedStyle(ms_ChapterTitleStyle, chaptertitle);
   //ATLASSERT(flag);
   
   // Headings
   Style headings;
   headings.SetFontType(Style::SWISS);
   headings.SetFontSize(11);
   headings.SetIsHeading(true);
   headings.SetBold( true );
   flag = psl->AddNamedStyle(ms_HeadingStyle, headings);
   //ATLASSERT(flag);
   
   // SubHeadings
   Style subheadings;
   subheadings.SetFontType(Style::SWISS);
   subheadings.SetFontSize(9);
   subheadings.SetIsHeading(true);
   subheadings.SetItalic( true );
   subheadings.SetBold( true );
   flag = psl->AddNamedStyle(ms_SubheadingStyle, subheadings);
   //ATLASSERT(flag);

   for (Uint16 hLevel = 1; hLevel <= 6; hLevel++)
   {

       PRECONDITION_RANGE(hLevel, 1, 6);

       // HTML Level Headings
       Style heading;
       heading.SetFontType(Style::SWISS);
       heading.SetFontSize(12 - hLevel);
       heading.SetIsHeading(true);
       heading.SetBold(true);
       psl->SetHeadingStyle(hLevel, heading);
       //ATLASSERT(flag);
   }

   //Style  chaptertitle;
   //chaptertitle.SetFontType(Style::SWISS);
   //chaptertitle.SetFontSize(13);
   //chaptertitle.SetIsHeading(true);
   //chaptertitle.SetAlignment(Style::LEFT);
   //chaptertitle.SetBold(true);
   //chaptertitle.SetColor(Style::Blue);
   //psl->SetHeadingStyle(1, chaptertitle);


   // Table Column Headings
   Style colheadings;
   colheadings.SetFontSize(9);
   colheadings.SetFontType(Style::SWISS);
   colheadings.SetAlignment(Style::CENTER);
   colheadings.SetVerticalAlignment( Style::TOP );
   colheadings.SetBold( true );
   colheadings.SetBGColor( Style::LightSteelBlue );
   flag = psl->AddNamedStyle(ms_TableColumnHeadingStyle, colheadings);
   //ATLASSERT(flag);

   // Setup basic style
   Style cell;
   cell.SetFontType(Style::SWISS);
   cell.SetFontSize(9);

   // Style for No Border, Left Justified
   cell.SetAlignment(Style::LEFT);
   cell.SetVerticalAlignment( Style::TOP );
   cell.SetTopBorder(Style::NOBORDER);
   cell.SetBottomBorder(Style::NOBORDER);
   cell.SetLeftBorder(Style::NOBORDER);
   cell.SetRightBorder(Style::NOBORDER);
   psl->AddNamedStyle(ms_TableCellStyle[0],cell);

   // Style for Thin Border, Left Justified
   cell.SetTopBorder(Style::HAIR_THICK);
   cell.SetBottomBorder(Style::HAIR_THICK);
   cell.SetLeftBorder(Style::HAIR_THICK);
   cell.SetRightBorder(Style::HAIR_THICK);
   psl->AddNamedStyle(ms_TableCellStyle[1],cell);


   // Style for No Border, Right Justified
   cell.SetAlignment(Style::RIGHT);
   cell.SetTopBorder(Style::NOBORDER);
   cell.SetBottomBorder(Style::NOBORDER);
   cell.SetLeftBorder(Style::NOBORDER);
   cell.SetRightBorder(Style::NOBORDER);
   psl->AddNamedStyle(ms_TableCellStyle[2],cell);

   // Style for Thin Border, Right Justified
   cell.SetTopBorder(Style::HAIR_THICK);
   cell.SetBottomBorder(Style::HAIR_THICK);
   cell.SetLeftBorder(Style::HAIR_THICK);
   cell.SetRightBorder(Style::HAIR_THICK);
   psl->AddNamedStyle(ms_TableCellStyle[3],cell);

   // Style for No Border, Center Justified
   cell.SetAlignment(Style::CENTER);
   cell.SetTopBorder(Style::NOBORDER);
   cell.SetBottomBorder(Style::NOBORDER);
   cell.SetLeftBorder(Style::NOBORDER);
   cell.SetRightBorder(Style::NOBORDER);
   psl->AddNamedStyle(ms_TableCellStyle[4],cell);

   // Style for Thin Border, Right Justified
   cell.SetTopBorder(Style::HAIR_THICK);
   cell.SetBottomBorder(Style::HAIR_THICK);
   cell.SetLeftBorder(Style::HAIR_THICK);
   cell.SetRightBorder(Style::HAIR_THICK);
   psl->AddNamedStyle(ms_TableCellStyle[5],cell);

   for ( int i = 0; i < 6; i++ )
   {
      Style stripe_row_cell = psl->GetNamedStyle(ms_TableCellStyle[i]);
      stripe_row_cell.SetBGColor( Style::AliceBlue );
      psl->AddNamedStyle( ms_TableStripeRowCellStyle[i],stripe_row_cell);
   }

   // Footnote style
   Style footnote;
   footnote.SetFontType( Style::SWISS );
   footnote.SetFontSize(8);
   footnote.SetAlignment(Style::LEFT);
   flag = psl->AddNamedStyle( ms_FootnoteStyle, footnote );

   // Copyright style
   Style copyright;
   copyright.SetFontType( Style::SWISS );
   copyright.SetFontSize(8);
   copyright.SetAlignment(Style::CENTER);
   flag = psl->AddNamedStyle( ms_CopyrightStyle, copyright );
}


LPCTSTR StyleManager::GetReportTitleStyle()
{
   return ms_ReportTitleStyle.c_str();
}

LPCTSTR StyleManager::GetReportSubtitleStyle()
{
   return ms_ReportSubtitleStyle.c_str();
}

LPCTSTR StyleManager::GetChapterTitleStyle()
{
   return ms_ChapterTitleStyle.c_str();
}

LPCTSTR StyleManager::GetHeadingStyle()
{
   return ms_HeadingStyle.c_str();
}

LPCTSTR StyleManager::GetSubheadingStyle()
{
   return ms_SubheadingStyle.c_str();
}

LPCTSTR StyleManager::GetTableColumnHeadingStyle()
{
   return ms_TableColumnHeadingStyle.c_str();
}

LPCTSTR StyleManager::GetTableCellStyle(Uint32 style)
{
   // Bit 1 = Border Style
   // Bit 2 = Justification
   //
   // 0 = No Border, Left Justified
   // 1 = Thin Border, Left Justified
   // 2 = No Border, Right Justified
   // 3 = Thin Border, Right Justified
   // 4 = No Border, Center Justified
   // 5 = Thin Border, Center Justified

   Int16 index = 0;

   if ( style & CB_NONE )
   {
      index |= 0x0000;
   }
   else if ( style & CB_THIN )
   {
      index |= 0x0001;
   }
   
   if ( WBFL::System::IsAnySet(style, CJ_LEFT) )
   {
      index |= 0x0000;
   }
   else if ( WBFL::System::IsAnySet(style, CJ_RIGHT) )
   {
      index |= 0x0002;
   }
   else if ( WBFL::System::IsAnySet(style, CJ_CENTER) )
   {
      index |= 0x0004;
   }

   CHECK( 0 <= index && index <= 5 );

   return ms_TableCellStyle[index].c_str();
}

LPCTSTR StyleManager::GetTableStripeRowCellStyle(Uint32 style)
{
   // Bit 1 = Border Style
   // Bit 2 = Justification
   //
   // 0 = No Border, Left Justified
   // 1 = Thin Border, Left Justified
   // 2 = No Border, Right Justified
   // 3 = Thin Border, Right Justified
   // 4 = No Border, Center Justified
   // 5 = Thin Border, Center Justified

   Int16 index = 0;

   if ( style & CB_NONE )
   {
      index |= 0x0000;
   }
   else if ( style & CB_THIN )
   {
      index |= 0x0001;
   }
   
   if ( WBFL::System::IsAnySet(style, CJ_LEFT) )
   {
      index |= 0x0000;
   }
   else if ( WBFL::System::IsAnySet(style, CJ_RIGHT) )
   {
      index |= 0x0002;
   }
   else if ( WBFL::System::IsAnySet(style, CJ_CENTER) )
   {
      index |= 0x0004;
   }

   CHECK( 0 <= index && index <= 5 );

   return ms_TableStripeRowCellStyle[index].c_str();
}

LPCTSTR StyleManager::GetFootnoteStyle()
{
   return ms_FootnoteStyle.c_str();
}

LPCTSTR StyleManager::GetCopyrightStyle()
{
   return ms_CopyrightStyle.c_str();
}

Float64 StyleManager::GetMaxTableWidth()
{
   return ms_MaxTableWidth;
}

Heading* StyleManager::CreateHeading(Uint8 hLevel)
{
    PRECONDITION_RANGE(hLevel, 1, 6);

    Heading* pHeading = new Heading(hLevel);

    return pHeading;
}

Heading* StyleManager::CreateChapterHeading()
{
   return CreateHeading(1);
}

Heading* StyleManager::CreateHeading()
{
    return CreateHeading(1);
}

Heading* StyleManager::CreateSubHeading()
{
    return CreateHeading(2);
}

Table* StyleManager::CreateDefaultTable(ColumnIndexType numColumns, const std::_tstring& strLabel)
{
   return CreateDefaultTable(numColumns,strLabel.c_str());
}

Table* StyleManager::CreateDefaultTable(ColumnIndexType numColumns, LPCTSTR lpszLabel)
{
   Table* pTable = new Table( numColumns, 0.0/*StyleManager::GetMaxTableWidth()*/ );
   if (lstrlen(lpszLabel) > 0)
   {
      pTable->TableLabel() << lpszLabel;
   }

   StyleManager::ConfigureTable(pTable);

   return pTable;
}

Table* StyleManager::CreateTableNoHeading(ColumnIndexType numColumns, const std::_tstring& strLabel)
{
   return CreateTableNoHeading(numColumns,strLabel.c_str());
}

Table* StyleManager::CreateTableNoHeading(ColumnIndexType numColumns, LPCTSTR lpszLabel)
{
   Table* pTable = CreateDefaultTable(numColumns,lpszLabel);

   pTable->SetTableHeaderStyle( StyleManager::GetTableCellStyle(CB_NONE | CJ_LEFT) );
   pTable->SetNumberOfHeaderRows(0);

   for ( Uint16 i = 0; i < numColumns; i++ )
   {
      pTable->SetColumnStyle(i, StyleManager::GetTableCellStyle( CB_NONE | CJ_LEFT ) );
      pTable->SetStripeRowColumnStyle( i, StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_LEFT) );
   }

   return pTable;
}

Table* StyleManager::CreateLayoutTable(ColumnIndexType nColumns,const std::_tstring& strLabel)
{
   return CreateLayoutTable(nColumns,strLabel.c_str());
}

Table* StyleManager::CreateLayoutTable(ColumnIndexType nColumns,LPCTSTR lpszLabel)
{
   Table* pLayoutTable = CreateTableNoHeading(nColumns,lpszLabel);
   pLayoutTable->SetInsideBorderStyle(Style::NOBORDER);
   pLayoutTable->SetOutsideBorderStyle(Style::NOBORDER);
   pLayoutTable->EnableRowStriping(false);
   return pLayoutTable;
}

void StyleManager::ConfigureTable(Table* pTable)
{
   pTable->SetStyleName( StyleManager::GetTableCellStyle(CB_NONE | CJ_RIGHT) );
   pTable->TableLabel().SetStyleName( StyleManager::GetHeadingStyle() );
   pTable->SetTableHeaderStyle( StyleManager::GetTableColumnHeadingStyle() );
   pTable->SetOutsideBorderStyle( Style::HAIR_THICK );
   pTable->SetInsideBorderStyle( Style::NOBORDER );
   pTable->SetCellPad( 0.015625 );

   pTable->EnableRowStriping(true);

   ColumnIndexType numColumns = pTable->GetNumberOfColumns();

   for ( ColumnIndexType i = 0; i < numColumns; i++ )
   {
      pTable->SetColumnStyle( i, StyleManager::GetTableCellStyle(CB_NONE | CJ_RIGHT) );
      pTable->SetStripeRowColumnStyle( i, StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_RIGHT) );
   }
}

LPCTSTR StyleManager::GetImagePath()
{
   return ReportImages::GetImagePath();
}

void StyleManager::SetReportCoverImage(LPCTSTR strImagePath)
{
   ReportImages::SetCoverImage(strImagePath);
}

LPCTSTR StyleManager::GetReportCoverImage()
{
   return ReportImages::GetCoverImage();
}
