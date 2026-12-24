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

#pragma once

#include <ostream>
#include <strstream>
#include <Reporter\ReporterExp.h>
#include <Reporter\OutputRcVisitor.h>
#include <Reporter\PageLayout.h>

class rptHtmlHelper;
class rptHtmlParagraphVisitor;

/// Generates HTML code from report content
///
/// This class generates HTML from all of the different types of report content and sends the HTML to the ostream defined in the constructor.
class REPORTERCLASS rptHtmlRcVisitor : public rptOutputRcVisitor
{
public:
   /// Constructor
   rptHtmlRcVisitor(std::_tostream* pMyOstream, ///< output stream to receive the HTML code
                   const rptPageLayout* pPageLayout, ///< page layout information
                   const rptHtmlHelper&   rmyHelper,///< helper object for generating HTML code
                   Uint32 logPixelsX, ///< horizontal screen resolution in pixels per inch
                   Uint32 logPixelsY ///< vertical screen resolution in pixels per inch
   );


   /// Visit a Table
   void VisitRcTable(rptRcTable*);

   /// Visit a String
   void VisitRcString(rptRcString*);

   /// Visit a Literal String
   void VisitRcStringLiteral(rptRcStringLiteral*);

   /// Visit an Int
   void VisitRcInt(rptRcInt*);
   
   /// Visit an Unsigned
   void VisitRcUnsigned(rptRcUnsigned*);

   /// Visit a flow modifier
   void VisitRcFlowModifier(rptRcFlowModifier*);
   
   /// Visit a Font Modifier
   void VisitRcFontModifier(rptRcFontModifier*);
   
   /// Visit a color modifier
   void VisitRcColor(rptRcColor*);

   /// Visit a background color modifier
   void VisitRcBgColor(rptRcBgColor*);
   
   /// Visit a Date and Time string
   void VisitRcDateTime(rptRcDateTime*);

   /// Visit a hypertarget
   void VisitRcHyperTarget(rptRcHyperTarget*);
   
   /// Visit an image
   void VisitRcImage(rptRcImage*);

   /// Visit an equation
   void VisitRcEquation(rptRcEquation*);

   /// Visit a symbol
   void VisitRcSymbol(rptRcSymbol*);

   /// Visit a scalar
   void VisitRcScalar(rptRcScalar*);

   /// Visit a percentage
   void VisitRcPercentage(rptRcPercentage*);

   /// Visit a unit tag
   void VisitRcUnitTag(rptRcUnitTag*);

   /// Visit a unit value
   void VisitRcUnitValue(rptRcUnitValue*);

   /// Visit a section value
   void VisitRcSectionValue(rptRcSectionValue*);

   /// Visit a section scalar
   void VisitRcSectionScalar(rptRcSectionScalar*);

   /// Visit a station
   void VisitRcStation(rptRcStation* pRC);

   /// Visit a composite report content object
   void VisitRcComposite(rptRcComposite*);

   /// Ends the font modifiers and colors that are still on. Call it after the last content of a paragraph.
   void EndAllFormats();

private:
   /// A font modifier or color that is on, which is an HTML element that must be closed
   struct Format
   {
      std::_tstring name; ///< the CSS property, CSS style or element that identifies the format
      std::_tstring startTag;
      std::_tstring endTag;
   };
   std::vector<Format> m_Formats; ///< in the order they started

   void StartFormat(const Format& format);

   /// Ends the last format with this name that is on. Does nothing if there isn't one.
   void EndFormat(const std::_tstring& name);

   void SetFormat(bool bOn, const std::_tstring& name, const std::_tstring& startTag, const std::_tstring& endTag);

   /// Starts a color, which ends the color before it
   void ReplaceFormat(const std::_tstring& property, const std::_tstring& value);

   const rptPageLayout* m_pPageLayout;
   const rptHtmlHelper& m_Helper;

   Uint32 m_LogPixelsX;
   Uint32 m_LogPixelsY;

   rptHtmlRcVisitor() = delete;
   rptHtmlRcVisitor(const rptHtmlRcVisitor&) = delete;
   rptHtmlRcVisitor& operator=(const rptHtmlRcVisitor&) = delete;

   Uint32 ToPixels(Float64 inches) const;

   /// Writes the HTML of the content, in a hyperlink if the content is one
   void Write(const rptReportContent* pContent, const std::_tstring& html);

   void WriteTableStart(rptRcTable& table);
   void WriteTableCaption(rptRcTable& table);
   void WriteTableRow(rptRcTable& table, RowIndexType row, bool bHeading);
   void WriteTableCell(rptRcTable& table, RowIndexType row, ColumnIndexType col, bool bHeading, rptHtmlParagraphVisitor& visitor);
};

// INLINE METHODS
//

// EXTERNAL REFERENCES
//

