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
#include <Reporter\HtmlHelper.h>
#include <Reporter\PageLayout.h>
#include <Reporter\Report.h>
#include <Reporter\Paragraph.h>
#include <Reporter\RiStyle.h>
#include <Reporter\FontStyleLibrary.h>
#include "HtmlBrowser.h"
#include <ostream>
#include <vector>


// a mapping list for fonts for html
// Note: This list is dependent of the order of the enum FontType in 
//       ReportingUtils.h - If you touch one, you bust the other
static LPCTSTR  HtmlFontList[] = { _T("Times"),      // - default (pot luck)
                                        _T("Times"),      // - typically times new roman
                                        _T("Arial"),      // - arial
                                        _T("Courier New"),    // - fixed pitch - courier
                                        _T("Symbol")};    // - symbol font (not portable)



rptHtmlHelper::rptHtmlHelper(BrowserType type, const rptFontStyleLibrary& styles):
   m_BrowserType(type),
   m_Styles(styles)
{
}

const rptHtmlBrowser& rptHtmlHelper::GetBrowser() const
{
   return rptHtmlBrowser::Get(m_BrowserType);
}

std::_tstring rptHtmlHelper::GetStyleString(const rptRiStyle& MyStyle)
{
   std::_tostringstream ms;

   Uint16 fs = MyStyle.GetFontSize();

   ms << "font-size: "<<fs<<"pt; ";

   // alignment
   rptRiStyle::AlignmentType my_align = MyStyle.GetAlignment();
   switch (my_align)
   {
   case rptRiStyle::LEFT:
        ms << "text-align: left; ";
        break;
   case rptRiStyle::RIGHT:
        ms << "text-align: right; ";
      break;
   case rptRiStyle::CENTER:
        ms << "text-align: center; ";
      break;
   case rptRiStyle::FULL:
        ms << "text-align: left; ";  // full not supported
      break;
   } // coverage: the compiler puts nothing that runs here

   // weight
   if (MyStyle.GetBold())
      ms << "font-weight: bold; ";
   else
      ms << "font-weight: normal; ";

   // italics
   if (MyStyle.GetItalic())
      ms << "font-style: italic; ";
   else
      ms << "font-style: normal; ";

   // underline
   if (MyStyle.GetUnderlined())
      ms << "text-decoration: underline; ";

   // overline
   if (MyStyle.GetOverlined())
      ms << "text-decoration: overline; ";

   // line-through
   if (MyStyle.GetLineThrough())
      ms << "text-decoration: line-through; ";

   // color
   rptRiStyle::FontColor mc = MyStyle.GetColor();
   if (rptRiStyle::Default != mc)
   {
      ms << "color: " << rptRiStyle::GetColorCode(mc) << "; ";
   }

   // background color
   // NOTE: This code causes grief when changing background color on the fly. Take out of class, and use an inline <span>
//   mc = MyStyle.GetBGColor();
//   ms << "background-color: " << rptRiStyle::GetColorCode(mc) << "; ";

   // Make margin space above if style is a heading
   if (MyStyle.IsHeading())
   {
      Uint16 marg = fs/3;
      ms << "margin-top: +" << marg <<"pt; white-space: nowrap; "; // don't allow headings to wrap
   }

   // family is last in list because of a 'feature' in IE
   ms << "font-family: " << HtmlFontList[MyStyle.GetFontType()] << "; ";

   return std::_tstring(ms.str());
}

std::_tstring rptHtmlHelper::GetPageLayoutString(const rptPageLayout& MyLayout)
{
   std::_tostringstream ms;
   ms<< "margin-left: "<< MyLayout.GetLeftMargin() <<"in; "
     << "margin-right: "<< MyLayout.GetRightMargin() <<"in;";

// top margin is of little use for screen documents
//   << "margin-top: "<< MyLayout.GetTopMargin() <<"in;";

   return std::_tstring(ms.str());
}

void rptHtmlHelper::VisitFontLibrary(std::_tostream& os)
{
   // different stream for each media type
   std::_tostringstream osPrint, osScreen, osBoth;

   auto write_rule = [&](const rptStyleName& name, const std::_tstring& selector, const rptRiStyle& style)
   {
      const std::_tstring comment = _T("/* ") + name + _T(" */\n   ");
      const std::_tstring rule = comment + selector + _T(" {") + GetStyleString(style) + _T(" }\n");
      const std::_tstring hide = comment + selector + _T(" {display: none;} \n");
      switch (style.GetMediaType())
      {
      case rptRiStyle::Print:
         osPrint << rule;
         osScreen << hide;
         break;

      case rptRiStyle::Screen:
         osScreen << rule;
         osPrint << hide;
         break;

      default:
         osBoth << rule;
      }
   };

   m_StyleElementMap.clear();
   std::vector<rptStyleName> names;
   m_Styles.GetStyleNames(names);
   for (IndexType i = 0; i < names.size(); i++)
   {
      const std::_tstring element = _T("S") + std::to_wstring(i);
      m_StyleElementMap.emplace(names[i], element);
      if (i == 0)
      {
         WriteBodyStyle(os); // the first one is the default style
      }
      else
      {
         write_rule(names[i], _T("P.") + element, m_Styles.GetNamedStyle(names[i]));
      }
   }

   for (IndexType level = 1; level <= 6; level++)
   {
      write_rule(_T(""), _T("h") + std::to_wstring(level), m_Styles.GetHeadingStyle(level));
   }

   os << std::endl;

   // We have styles for each media type. Now write to file with start-end info
   os << _T("<style media=\"print\">") << std::endl;
   os << _T("   ") << _T("THEAD {display: table-header-group;}") << std::endl;
   os << _T("   ") << _T("TFOOT {display: table-footer-group;}") << std::endl;
   os << std::endl;
   // tooltips don't show for print
   os << _T("   ") << _T("/* Tooltip container - do nothing for print */") << std::endl;
   os << _T("   ") << _T("P.tableCaptionToolTip{ text-decoration-line:none; }") << std::endl;
   os << _T("   ") << _T("P.tableCaptionToolTip .tableCaptionToolTiptext{ visibility: hidden; }") << std::endl;
   os << _T("   ") << _T("P.tableCaptionToolTip:hover .tableCaptionToolTiptext{ visibility: hidden; }") << std::endl;
   os << osPrint.str() << std::endl;
   os << _T("</style>") << std::endl;
   os << std::endl;

   os << _T("<style media=\"screen\">") << std::endl;
   os << osScreen.str() << std::endl;
   os << _T("</style>") << std::endl;
   os << std::endl;

   os << _T("<style>") << std::endl;
   os << osBoth.str() << std::endl;
   os << _T("</style>") << std::endl;
   os << std::endl;
}

void rptHtmlHelper::WriteBodyStyle(std::_tostream& os) const
{
   os << std::endl;
   os << _T("<style>") << std::endl;
   os << _T("   ") << _T("body") << _T(" {  background: white; }") << std::endl;
   os << _T("   ") << _T("P") << _T(" { margin: 0pt 0pt 0pt 0pt; ") << GetStyleString(m_Styles.GetDefaultStyle()) << _T(" }") << std::endl;
   // Tooltip for table caption copy tool
   os << _T("   ") << "/* Tooltip container - only active on screen */" << std::endl;
   os << _T("   ") << "P.tableCaptionToolTip{ text-decoration-line: underline; text-decoration-style: dotted;}" << std::endl;
   os << _T("   ") << "/* Table Caption ToolTip text */" << std::endl;
   os << _T("   ") << "P.tableCaptionToolTip .tableCaptionToolTiptext{ visibility: hidden; width:auto; background-color: rgb(78, 78, 78); color: #fff; text-align: center; padding: 5px 0; border-radius: 6px; position: absolute; z-index: 1; }" << std::endl;
   os << _T("   ") << "/* Show the ToolTip text when you mouse over the table caption container */" << std::endl;
   os << _T("   ") << "P.tableCaptionToolTip:hover .tableCaptionToolTiptext{visibility: visible;}" << std::endl;
   os << _T("</style>") << std::endl;
}

void rptHtmlHelper::WriteAnchor(std::_tostream& os, Uint32 id, const std::_tstring& name)
{
   std::_tstring title;
   for (const auto c : name)
   {
      if (c == _T('"'))
         title += _T("&quot;"); // a quotation mark would end the title
      else
         title += c;
   }
   os << _T("<A ID=\"_") << id << _T("\" TITLE=\"") << title << _T("\" NAME=\"_") << id << _T("\"></A>");
}

void rptHtmlHelper::WriteFile(std::ostream& file, const std::_tstring& html)
{
   const int length = static_cast<int>(html.length());
   std::string utf8(::WideCharToMultiByte(CP_UTF8, 0, html.c_str(), length, nullptr, 0, nullptr, nullptr), '\0');
   ::WideCharToMultiByte(CP_UTF8, 0, html.c_str(), length, utf8.data(), static_cast<int>(utf8.length()), nullptr, nullptr);
   file << "\xEF\xBB\xBF" << utf8; // the byte order mark is first
}

std::_tstring rptHtmlHelper::GetElementName(const rptStyleName& rstyleName) const
{
   auto found = m_StyleElementMap.find(rstyleName);
   if (found == m_StyleElementMap.end())
   {
      CHECKX(0, _T("Failed to find library entry")); // coverage: only if a caller has a bad value
      return _T("BODY"); // coverage: only if a caller has a bad value
   }
   return found->second;
}
