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
#include <Reporter\HtmlParagraphVisitor.h>
#include <Reporter\PageLayout.h>
#include <Reporter\HtmlHelper.h>
#include <Reporter\HtmlContentVisitor.h>
#include <Reporter\Style.h>
#include "Reporter\Heading.h"

using namespace WBFL::Reporter;

HtmlParagraphVisitor::HtmlParagraphVisitor(std::_tostream* pMyOstream, 
                                                 const PageLayout*   MypPageLayout,
                                                 const HtmlHelper&   rmyHelper,
                                                 Uint32 logPixelsX,
                                                 Uint32 logPixelsY):
   OutputParagraphVisitor( pMyOstream ),
   m_Helper(rmyHelper),
   m_CurrAnchor(HtmlHelper::ParaStart),
   m_LogPixelsX(logPixelsX),
   m_LogPixelsY(logPixelsY)
{
   CHECK(MypPageLayout);
   m_pPageLayout = MypPageLayout;
}


void HtmlParagraphVisitor::GenerateHtmlHelper(Paragraph* pPara, const std::_tstring& tag)
{
   // get the paragraph's style name
   StyleName style = pPara->GetStyleName();
   // get corresponding element name for style name
   std::_tstring el_name = m_Helper.GetElementName(style);

   // create a hypertext anchor for this chapter - to be placed in toc
   LPCTSTR name = pPara->GetName();
   if (name!=0)
   {
      HtmlHelper::WriteAnchor(*m_pOstream, GetNextAnchor(), name);
   }

   // bullets - need to pull style from library. The list contains the paragraph, a paragraph can't contain a list
   const Style& rstyle = m_Helper.GetStyleLibrary().GetNamedStyle(style);
   const bool bBullet = (rstyle.GetBullet() != Style::NOBULLET); // a dash is a round bullet too, HTML doesn't have it
   if (bBullet)
   {
      *m_pOstream << _T("<UL><LI>")<<std::endl;
   }

   // Default styles use the <tag> style
   if (style == _T("Default"))
      *m_pOstream << _T("<") << tag << _T(">");
   else
   {
      *m_pOstream << _T("<") << tag << _T(" CLASS = ") << el_name << _T(">");
   }

   // background color
   Style::FontColor bg_color = rstyle.GetBGColor();
   if (Style::Default != bg_color)
   {
      *m_pOstream << _T("<SPAN STYLE=\"background-color: ") << Style::GetColorCode(bg_color) << _T("\">");
   }


   // borders dont work for html
   // TODO:could try table later if paragraph borders are really needed

   // create a report content visitor
   HtmlContentVisitor my_visitor(m_pOstream, m_pPageLayout, m_Helper, m_LogPixelsX, m_LogPixelsY);

   // iterate over all report content 
   Paragraph::ConstParagraphContentIterator pci;
   for (pci=pPara->ConstBegin(); pci!=pPara->ConstEnd(); pci++)
   {
      (*pci)->Accept( my_visitor );
   }
   my_visitor.EndAllFormats();

   if (Style::Default != bg_color)
   {
      *m_pOstream << _T("</SPAN>");
   }


   // send end tag
   *m_pOstream << _T("</") << tag << _T(">") << std::endl;

   // close out bullet if needed
   if (bBullet)
   {
      *m_pOstream << _T("</LI></UL>")<<std::endl;
   }
}


void HtmlParagraphVisitor::VisitHeading(Heading* pHeading)
{
    std::_tostringstream os;
    os << "h" << pHeading->GetHeadingLevel();
    GenerateHtmlHelper(pHeading, os.str());
}


void HtmlParagraphVisitor::VisitParagraph(Paragraph* pPara)
{
    std::_tostringstream os;
    os << "p";
    GenerateHtmlHelper(pPara, os.str());
}


