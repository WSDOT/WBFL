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
#include "HtmlBrowser.h"
#include <Reporter\RcEquation.h>
#include <Reporter\RcImage.h>
#include <Reporter\RcVisitor.h>

std::_tstring rptHtmlBrowser::GetTableBorder(rptRiStyle::BorderStyle /*style*/, Uint16 pixels) const
{
   return _T("BORDER=") + std::to_wstring(pixels);
}

void rptHtmlBrowser::WriteCaptionStart(std::_tostream& os, const std::_tstring& elementName) const
{
   os << _T("<CAPTION>") << std::endl;
   os << _T("<P class = \"") << elementName << _T("\">") << std::endl;
}

void rptHtmlBrowser::WriteCaptionEnd(std::_tostream& os) const
{
   os << _T("</P>") << std::endl;
   os << _T("</CAPTION>") << std::endl;
}

void rptHtmlBrowser::WriteEquation(std::_tostream& /*os*/, const rptRcEquation& equation, rptRcVisitor& visitor) const
{
   const bool bInLine = (equation.GetMathDisplay() == rptRcEquation::DisplayType::InLine);
   rptRcImage image(equation.GetFileName(), bInLine ? rptRcImage::Middle : rptRcImage::Baseline);
   visitor.VisitRcImage(&image);
}

namespace
{
   /// Edge can select a table with a click on its caption, and MathJax shows LaTeX
   class EdgeBrowser : public rptHtmlBrowser
   {
   public:
      std::_tstring GetTableBorder(rptRiStyle::BorderStyle style, Uint16 pixels) const override
      {
         return style == rptRiStyle::NOBORDER ? std::_tstring(_T("CLASS = \"no-border\"")) : rptHtmlBrowser::GetTableBorder(style, pixels);
      }

      void WriteCaptionStart(std::_tostream& os, const std::_tstring& elementName) const override
      {
         os << _T("<CAPTION onclick = \"TableCaptionFunction(this)\">") << std::endl;
         os << _T("<P class = \"") << elementName << _T(" tablecaptiontooltip\">") << std::endl;
      }

      void WriteCaptionEnd(std::_tostream& os) const override
      {
         os << _T("<SPAN class = \"tablecaptiontooltiptext\">Click to Select Table</SPAN>");
         rptHtmlBrowser::WriteCaptionEnd(os);
      }

      void WriteEquation(std::_tostream& os, const rptRcEquation& equation, rptRcVisitor& /*visitor*/) const override
      {
         // a less than sign would start an HTML element. MathJax reads the text, where it is a less than sign again
         std::_tstring latex;
         for (const auto c : equation.GetLaTeX())
         {
            if (c == _T('<'))
               latex += _T("&lt;");
            else
               latex += c;
         }

         if (equation.GetMathDisplay() == rptRcEquation::DisplayType::InLine)
         {
            os << _T("\\({\\displaystyle ") << latex << _T("}\\)") << std::endl;
         }
         else
         {
            os << _T("$$\\displaystyle ") << latex << _T("$$") << std::endl;
         }
      }

      void WriteHeadScripts(std::_tostream& os) const override;
      void WriteBodyScripts(std::_tostream& os) const override;
   };

   void EdgeBrowser::WriteHeadScripts(std::_tostream& os) const
   {
      // MathJax 4 (the version the Doxygen documentation uses), from jsDelivr. It renders the LaTeX of rptRcEquation.
      // Display equations (rptRcEquation::DisplayType::Block) are left justified, like the equation images of the IE
      // browser; MathJax centers them by default. The configuration must come before the script that loads MathJax.
      os << _T("<script type=\"text/javascript\">") << std::endl;
      os << _T("window.MathJax = { chtml: { displayAlign: \"left\", displayIndent: \"0\" } };") << std::endl;
      os << _T("</script>") << std::endl;
      os << _T("<script type=\"text/javascript\" id=\"MathJax-script\" async=\"async\" src=\"https://cdn.jsdelivr.net/npm/mathjax@4/tex-chtml.js\"></script>") << std::endl;
      // Compact display equations. MathJax puts 1em above and below each one, and the report puts a line break
      // (rptNewLine) after each one, which the IE browser needs because there the equation is an image in the line of
      // text. Here the equation is a block, which already ends the line, so that break only adds an empty line.
      // !important: MathJax adds its own style sheet after this one.
      os << _T("<style type=\"text/css\">") << std::endl;
      os << _T("   mjx-container[display=\"true\"] { margin: 0.25em 0 !important; }") << std::endl;
      os << _T("   mjx-container[display=\"true\"] + br { display: none; }") << std::endl;
      os << _T("</style>") << std::endl;
   }

   void EdgeBrowser::WriteBodyScripts(std::_tostream& os) const
   {
      // table caption script
      os << _T("<script>") << std::endl;
      os << _T("   function TableCaptionFunction(x) {") << std::endl;
      os << _T("   var table = x.parentElement;") << std::endl;
      os << _T("   var range = document.createRange();") << std::endl;
      os << _T("   range.selectNodeContents(table);") << std::endl;
      os << _T("   var sel = window.getSelection();") << std::endl;
      os << _T("   sel.removeAllRanges();") << std::endl;
      os << _T("   sel.addRange(range);") << std::endl;

      //
      // Code below could change this to copy the selected item directly. Seems like Select is less obtrusive
      //   os << _T("   document.execCommand(\"copy\");") << std::endl;
      //   os << _T("   alert(\"Table copied to clipboard. You can now past into Word or Excel\");") << std::endl;
      os << _T("}") << std::endl;
      os << _T("</script>") << std::endl;

   }
}

const rptHtmlBrowser& rptHtmlBrowser::Get(rptHtmlHelper::BrowserType type)
{
   static const rptHtmlBrowser ie;
   static const EdgeBrowser edge;
   if (type == rptHtmlHelper::BrowserType::Edge)
      return edge;
   return ie;
}
