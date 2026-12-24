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
#include <Reporter\OutputContentVisitor.h>
#include <Reporter\PageLayout.h>

namespace WBFL::Reporter
{

class HtmlHelper;
class HtmlParagraphVisitor;

/// Generates HTML code from report content
///
/// This class generates HTML from all of the different types of report content and sends the HTML to the ostream defined in the constructor.
class REPORTERCLASS HtmlContentVisitor : public OutputContentVisitor
{
public:
   /// Constructor
   HtmlContentVisitor(std::_tostream* pMyOstream, ///< output stream to receive the HTML code
                   const PageLayout* pPageLayout, ///< page layout information
                   const HtmlHelper&   rmyHelper,///< helper object for generating HTML code
                   Uint32 logPixelsX, ///< horizontal screen resolution in pixels per inch
                   Uint32 logPixelsY ///< vertical screen resolution in pixels per inch
   );


   /// Visit a Table
   void VisitTable(Table*);

   /// Visit a String
   void VisitText(Text*);

   /// Visit a Literal String
   void VisitTextLiteral(TextLiteral*);

   /// Visit an Int
   void VisitInteger(Integer*);
   
   /// Visit an Unsigned
   void VisitUnsignedInteger(UnsignedInteger*);

   /// Visit a flow modifier
   void VisitFlowControl(FlowControl*);
   
   /// Visit a Font Modifier
   void VisitFontToggle(FontToggle*);
   
   /// Visit a color modifier
   void VisitTextColor(TextColor*);

   /// Visit a background color modifier
   void VisitBackgroundColor(BackgroundColor*);
   
   /// Visit a Date and Time string
   void VisitDateTime(DateTime*);

   /// Visit a hypertarget
   void VisitLinkTarget(LinkTarget*);
   
   /// Visit an image
   void VisitImage(Image*);

   /// Visit an equation
   void VisitEquation(Equation*);

   /// Visit a symbol
   void VisitSymbol(Symbol*);

   /// Visit a scalar
   void VisitScalar(Scalar*);

   /// Visit a percentage
   void VisitPercentage(Percentage*);

   /// Visit a unit tag
   void VisitUnitTag(UnitTag*);

   /// Visit a unit value
   void VisitUnitValue(UnitValue*);

   /// Visit a section value
   void VisitSectionUnitValue(SectionUnitValue*);

   /// Visit a section scalar
   void VisitSectionScalar(SectionScalar*);

   /// Visit a station
   void VisitStation(Station* pRC);

   /// Visit a composite report content object
   void VisitComposite(Composite*);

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

   const PageLayout* m_pPageLayout;
   const HtmlHelper& m_Helper;

   Uint32 m_LogPixelsX;
   Uint32 m_LogPixelsY;

   HtmlContentVisitor() = delete;
   HtmlContentVisitor(const HtmlContentVisitor&) = delete;
   HtmlContentVisitor& operator=(const HtmlContentVisitor&) = delete;

   Uint32 ToPixels(Float64 inches) const;

   /// Writes the HTML of the content, in a hyperlink if the content is one
   void Write(const ReportContent* pContent, const std::_tstring& html);

   void WriteTableStart(Table& table);
   void WriteTableCaption(Table& table);
   void WriteTableRow(Table& table, RowIndexType row, bool bHeading);
   void WriteTableCell(Table& table, RowIndexType row, ColumnIndexType col, bool bHeading, HtmlParagraphVisitor& visitor);
};

// INLINE METHODS
//

// EXTERNAL REFERENCES
//

} // namespace WBFL::Reporter

