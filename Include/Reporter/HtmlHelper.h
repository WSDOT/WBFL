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

#include <map>
#include <ostream>
#include <Reporter\ReporterExp.h>
#include <Reporter\FontStyleLibrary.h>

namespace WBFL::Reporter
{

class Style;
class PageLayout;
class Report;
class HtmlBrowser;

/// This class contains helper functions to aid the htmlVisitor classses in getting their job done.
class REPORTERCLASS HtmlHelper
{
public:
   /// enum for chapters and paragraph anchor starting values. for toc generation
   /// 1000 chapters - should be a realistic limitation
   enum {ChapterStart=0, ParaStart=1000};

   enum class BrowserType
   {
      IE, // based on IWebBrowser2 control (Internet Explorer)
      Edge// based on WebView2 (Edge)
   };

   /// Where the HTML has the images that are files. Images in memory are always in the HTML.
   enum class ImageFiles
   {
      Linked,  ///< The HTML has the path of the file. For a report that is shown on this computer.
      Embedded ///< The HTML has the image. For a report that is saved, or sent to someone.
   };

   explicit HtmlHelper(
      BrowserType type, ///< the browser that will show the HTML
      const FontStyleLibrary& styles = *FontStyleLibrary::Instance(), ///< the styles of the report. The library must exist longer than this object
      ImageFiles imageFiles = ImageFiles::Linked ///< where the images are
   );

   /// Get stylistic information to put into HTML style block.
   static std::_tstring GetStyleString(const Style& MyStyle);

   /// Get page layout information to put into HTML style block.
   static std::_tstring GetPageLayoutString(const PageLayout& MyLayout);

   /// Visit font library. Write library style information to the ostream, and set
   /// up style name - html element name mapping.
   void VisitFontLibrary(std::_tostream& os);

   /// Get html element name for a given style name (e.g., H1,H2...)
   /// string is returned empty if no name exists
   std::_tstring GetElementName(const StyleName& rstyleName) const;

   /// Writes the anchor that the table of contents uses to go to a chapter or a paragraph
   static void WriteAnchor(std::_tostream& os, Uint32 id, const std::_tstring& name);

   /// Writes the HTML of a report to a file. The encoding is UTF-8 with a byte order mark, which tells every browser
   /// what the encoding is, so all characters can be used. (A wide file stream stops at the first character that
   /// isn't in its code page.)
   static void WriteFile(std::ostream& file, const std::_tstring& html);

   BrowserType GetBrowserType() const { return m_BrowserType; }

   ImageFiles GetImageFiles() const { return m_ImageFiles; }

   /// Returns the writer of the HTML that is different for each browser
   const HtmlBrowser& GetBrowser() const;

   /// Returns the styles of the report
   const FontStyleLibrary& GetStyleLibrary() const { return m_Styles; }

private:
   void WriteBodyStyle(std::_tostream& os) const;

   BrowserType m_BrowserType;
   const FontStyleLibrary& m_Styles;
   ImageFiles m_ImageFiles;

   // element name of each style
   std::map<StyleName, std::_tstring> m_StyleElementMap;
};

} // namespace WBFL::Reporter
