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

#include <Reporter\ReporterExp.h>
#include <Reporter\OutputParagraphVisitor.h>

namespace WBFL::Reporter
{

class REPORTERCLASS PageLayout;
class REPORTERCLASS HtmlHelper;

/// Visitor to generate HTML from a paragraph.
///
/// This class visits a paragraph, generates HTML and sends it to the ostream defined in the constructor.
class REPORTERCLASS HtmlParagraphVisitor : public OutputParagraphVisitor
{
public:
   /// Constructor
   HtmlParagraphVisitor(std::_tostream* pMyOstream, ///< output stream to receive the html code
                           const PageLayout*   pPageLayout, ///< page layout information
                           const HtmlHelper&   myHelper, ///< helper object for generating HTML code
                           Uint32 logPixelsX,///< horizontal screen resolution in pixels per inch
                           Uint32 logPixelsY///< vertical screen resolution in pixels per inch
   );


   /// visit a paragraph and generate Html
   virtual void VisitParagraph(Paragraph* pParagraph) override;

   /// visit a heading and generate Html
   virtual void VisitHeading(Heading* pHeading) override;

   /// Returns the last anchor number
   Uint32 GetLastAnchor()            {return m_CurrAnchor;}

   /// Sets the last anchor number
   void SetLastAnchor(Uint32 anchor) {m_CurrAnchor=anchor;}


private:
   // Page layout for this paragraph. This is typically passed in from the 
   // chapter that owns the paragraph
   const PageLayout* m_pPageLayout;
   const HtmlHelper& m_Helper;
   Uint32 m_CurrAnchor;

   Uint32 m_LogPixelsX;
   Uint32 m_LogPixelsY;


   HtmlParagraphVisitor() = delete;
   HtmlParagraphVisitor(const HtmlParagraphVisitor&) = delete;
   HtmlParagraphVisitor& operator=(const HtmlParagraphVisitor&) = delete;

   // generate html for heading or paragraph
   virtual void GenerateHtmlHelper(Paragraph* pPara, const std::_tstring& tag);

   Uint32 GetNextAnchor() 
   {
      return m_CurrAnchor++;
   }
};

} // namespace WBFL::Reporter

