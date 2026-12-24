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
#include <Reporter\HtmlRcVisitor.h>
#include <Reporter\HtmlParagraphVisitor.h>
#include <Reporter\RiStyle.h>
#include <Reporter\RcInt.h>
#include <Reporter\RcUnsigned.h>
#include <Reporter\RcString.h>
#include <Reporter\RcStringLiteral.h>
#include <Reporter\RcFontModifier.h>
#include <Reporter\RcFlowModifier.h>
#include <Reporter\RcColor.h>
#include <Reporter\RcBgColor.h>
#include <Reporter\Paragraph.h>
#include <Reporter\RcTable.h>
#include <Reporter\RcDateTime.h>
#include <System\DateTime.h>
#include <Reporter\RcHyperTarget.h>
#include <Reporter\RcImage.h>
#include <Reporter\RcEquation.h>
#include <Reporter\RcSymbol.h>
#include <Reporter\RcScalar.h>
#include <Reporter\RcPercentage.h>
#include <Reporter\RcUnitTag.h>
#include <Reporter\RcUnitValue.h>
#include <Reporter\RcSectionValue.h>
#include <Reporter\RcSectionScalar.h>
#include <Reporter\RcStation.h>
#include <Reporter\RcComposite.h>
#include <Reporter\HtmlHelper.h>

// Private include files
#include "HtmlUnitTagFormat.h"
#include "HtmlBrowser.h"

#include <System\Checks.h>

#include <algorithm>
#include <iterator>
#include <sstream>

namespace
{
   std::_tstring NoWrap(const std::_tstring& str)
   {
      return _T("<span style=\"white-space: nowrap\">") + str + _T("</span>");
   }

   // Text of a string, which is a non-breaking space if it is empty
   std::_tstring TextOrSpace(const std::_tstring& str, bool bNoWrap)
   {
      if (str.empty()) return _T("&nbsp;");
      return bNoWrap ? NoWrap(str) : str;
   }

   void ReplaceAll(std::_tstring& str, TCHAR c, LPCTSTR replacement)
   {
      std::_tstring::size_type pos;
      while ((pos = str.find(c)) != std::_tstring::npos)
      {
         str.replace(pos, 1, replacement);
      }
   }

   Uint16 BorderToPixels(rptRiStyle::BorderStyle style)
   {
      switch (style)
      {
      case rptRiStyle::NOBORDER:     return 0;
      case rptRiStyle::HAIR_THICK:   return 1;
      case rptRiStyle::SINGLE_THICK: return 2;
      case rptRiStyle::DOUBLE_THICK: return 6;
      case rptRiStyle::DOUBLE_LINE:  return 8;
      case rptRiStyle::DASHED:       return 2;
      case rptRiStyle::DOTTED:       return 1;
      default:
         CHECKX(0,_T("Bad BorderStyle")); // coverage: only if a caller has a bad value
         return 1; // coverage: only if a caller has a bad value
      } // coverage: not reached: every path above returns
   }

   // Text of an integer with leading zeros up to the width
   template <class T> std::_tstring IntegerText(T value, int width = 0)
   {
      std::_tostringstream os;
      os.width(width);
      os.fill(_T('0'));
      os << std::internal << value; // a minus sign is before the zeros
      return os.str();
   }

   LPCTSTR HorizontalAlignment(rptRiStyle::AlignmentType align)
   {
      switch (align)
      {
      case rptRiStyle::RIGHT:  return _T("RIGHT");
      case rptRiStyle::LEFT:   return _T("LEFT");
      case rptRiStyle::CENTER: return _T("CENTER");
      default:                 return _T("JUSTIFY");
      } // coverage: not reached: every path above returns
   }

   LPCTSTR VerticalAlignment(rptRiStyle::VerticalAlignmentType align)
   {
      switch (align)
      {
      case rptRiStyle::BASELINE: return _T("BASELINE");
      case rptRiStyle::TOP:      return _T("TOP");
      case rptRiStyle::MIDDLE:   return _T("MIDDLE");
      case rptRiStyle::BOTTOM:   return _T("BOTTOM");
      default:                   return _T(""); // coverage: only if a caller has a bad value
      } // coverage: not reached: every path above returns
   }

   LPCTSTR ImageAlignment(rptRcImage::Align align)
   {
      switch (align)
      {
      case rptRcImage::Baseline:    return _T("baseline");
      case rptRcImage::Middle:      return _T("middle");
      case rptRcImage::Subscript:   return _T("sub");
      case rptRcImage::Superscript: return _T("super");
      case rptRcImage::TextTop:     return _T("text-top");
      case rptRcImage::TextBottom:  return _T("text-bottom");
      case rptRcImage::Top:         return _T("top");
      default:                      return _T("bottom");
      } // coverage: not reached: every path above returns
   }

   LPCTSTR ImageFloat(rptRcImage::Float flt)
   {
      switch (flt)
      {
      case rptRcImage::Left:  return _T("left");
      case rptRcImage::Right: return _T("right");
      default:                return _T("none");
      } // coverage: not reached: every path above returns
   }

   // CSS of the font modifiers that are a style; subscript and superscript are elements
   LPCTSTR FontModifierStyle(rptRiStyle::FontModifier modifier)
   {
      switch (modifier)
      {
      case rptRiStyle::BOLD:        return _T("font-weight: bold;");
      case rptRiStyle::ITALIC:      return _T("font-style: italic;");
      case rptRiStyle::UNDERLINE:   return _T("text-decoration: underline;");
      case rptRiStyle::OVERLINE:    return _T("text-decoration: overline;");
      case rptRiStyle::LINETHROUGH: return _T("text-decoration: line-through;");
      default:
         CHECKX(0,_T("Bad FontModifier")); // coverage: only if a caller has a bad value
         return _T(""); // coverage: only if a caller has a bad value
      } // coverage: not reached: every path above returns
   }
}

rptHtmlRcVisitor::rptHtmlRcVisitor(std::_tostream* pMyOstream, const rptPageLayout* MypPageLayout, const rptHtmlHelper& rmyHelper, Uint32 logPixelsX, Uint32 logPixelsY) :
   rptOutputRcVisitor(pMyOstream),
   m_pPageLayout(MypPageLayout),
   m_Helper(rmyHelper),
   m_LogPixelsX(logPixelsX),
   m_LogPixelsY(logPixelsY)
{
   PRECONDITION_NOT_NULL(MypPageLayout);
}

void rptHtmlRcVisitor::VisitRcString(rptRcString* pString)
{
   // "strings that look like <this>" would report as
   // "strings that look like " if we don't replace < and > with their HTML equivalent
   std::_tstring str = pString->GetString();
   ReplaceAll(str, _T('<'), _T("&lt;"));
   ReplaceAll(str, _T('>'), _T("&gt;"));
   ReplaceAll(str, _T('\x2014'), _T("&mdash;"));
   ReplaceAll(str, _T('\x2013'), _T("&ndash;"));
   Write(pString, TextOrSpace(str, pString->NoWrap()));
}

void rptHtmlRcVisitor::VisitRcStringLiteral(rptRcStringLiteral* pString)
{
   Write(pString, TextOrSpace(pString->GetString(), pString->NoWrap()));
}

void rptHtmlRcVisitor::VisitRcTable(rptRcTable* pTable)
{
   const auto align = pTable->GetAlignment();
   const bool bAlign = (align == rptRiStyle::CENTER || align == rptRiStyle::RIGHT);
   if (bAlign)
   {
      *m_pOstream << _T("<DIV STYLE=\"text-align: ") << (align == rptRiStyle::RIGHT ? _T("right") : _T("center")) << _T("\">") << std::endl;
   }

   WriteTableStart(*pTable);
   WriteTableCaption(*pTable);

   const RowIndexType nRows = pTable->GetNumberOfRows();
   const RowIndexType nHeaderRows = pTable->GetNumberOfHeaderRows();
   for (RowIndexType row = 0; row < nRows; row++)
   {
      if (row == 0 && 0 < nHeaderRows)
      {
         *m_pOstream << _T("<THEAD>")<<std::endl;
      }

      if (row == nHeaderRows)
      {
         // first row of body
         if (0 < nHeaderRows)
         {
            *m_pOstream << _T("</THEAD>")<<std::endl;
         }
         *m_pOstream << _T("<TBODY>")<<std::endl;
      }

      WriteTableRow(*pTable, row, row < nHeaderRows);
   }

   if (0 < nRows)
   {
      *m_pOstream << (nHeaderRows < nRows ? _T("</TBODY>") : _T("</THEAD>"))<<std::endl; // the header can be the whole table
   }
   *m_pOstream << _T("</TABLE>")<<std::endl;

   if (bAlign)
   {
      *m_pOstream << _T("</DIV>")<<std::endl;
   }
}

void rptHtmlRcVisitor::WriteTableStart(rptRcTable& table)
{
   // no control over horizontal style or border under header
   const auto outsideBorder = table.GetOutsideBorderStyle();
   *m_pOstream << _T("<TABLE ") << m_Helper.GetBrowser().GetTableBorder(outsideBorder, BorderToPixels(outsideBorder))
               << _T(" RULES=ALL CELLSPACING=") << BorderToPixels(table.GetInsideBorderStyle())
               << _T(" CELLPADDING=") << ToPixels(table.GetCellPad());

   const Uint32 width = ToPixels(table.GetTableWidth());
   if (0 < width)
   {
      *m_pOstream << _T(" WIDTH=\"") << width << _T("\"");
   }

   *m_pOstream << _T(">") << std::endl;
}

void rptHtmlRcVisitor::WriteTableCaption(rptRcTable& table)
{
   rptParagraph& label = table.TableLabel();
   if (label.IsEmpty())
      return;

   // Caption paragraphs are simple, and the browser can add behavior to them, so a paragraph visitor isn't used
   m_Helper.GetBrowser().WriteCaptionStart(*m_pOstream, m_Helper.GetElementName(label.GetStyleName()));

   rptHtmlRcVisitor visitor(m_pOstream, m_pPageLayout, m_Helper, m_LogPixelsX, m_LogPixelsY);
   for (auto i = label.ConstBegin(); i != label.ConstEnd(); i++)
   {
      (*i)->Accept(visitor);
   }
   visitor.EndAllFormats();

   m_Helper.GetBrowser().WriteCaptionEnd(*m_pOstream);
}

void rptHtmlRcVisitor::WriteTableRow(rptRcTable& table, RowIndexType row, bool bHeading)
{
   *m_pOstream << _T("<TR>");

   rptHtmlParagraphVisitor visitor(m_pOstream, m_pPageLayout, m_Helper, m_LogPixelsX, m_LogPixelsY);
   const ColumnIndexType nColumns = table.GetNumberOfColumns();
   for (ColumnIndexType col = 0; col < nColumns; col++)
   {
      WriteTableCell(table, row, col, bHeading, visitor);
   }

   *m_pOstream << _T("</TR>") <<std::endl;
}

void rptHtmlRcVisitor::WriteTableCell(rptRcTable& table, RowIndexType row, ColumnIndexType col, bool bHeading, rptHtmlParagraphVisitor& visitor)
{
   RowIndexType rowSpan;
   ColumnIndexType colSpan;
   table.GetCellSpans(row, col, &rowSpan, &colSpan);
   if (rowSpan == SKIP_CELL || colSpan == SKIP_CELL)
      return; // covered by the span of another cell

   rptTableCellParagraph& cell = table(row, col);
   const rptRiStyle& style = m_Helper.GetStyleLibrary().GetNamedStyle(cell.GetStyleName());

   *m_pOstream << (bHeading ? _T("<TH ") : _T("<TD ")) << _T("ALIGN=") << HorizontalAlignment(style.GetAlignment()) << _T(" VALIGN=") << VerticalAlignment(style.GetVerticalAlignment());

   if (rowSpan == 1 && colSpan == 1)
   {
      const Uint32 width = ToPixels(table.GetColumnWidth(col));
      if (0 < width)
      {
         *m_pOstream << _T(" WIDTH=\"") << width << _T("\"");
      }
   }
   else
   {
      // the width isn't written if there is a span
      *m_pOstream << _T(" ROWSPAN=") << rowSpan << _T(" COLSPAN=") << colSpan;
   }

   // the background color of the cell overrules the color of headings and stripes
   const auto fill = cell.GetFillBackGroundColor();
   if (fill != rptRiStyle::Default)
   {
      *m_pOstream << _T(" BGCOLOR=\"") << rptRiStyle::GetColorCode(fill) << _T("\"");
   }
   else if (bHeading || table.IsStripedRow(row))
   {
      *m_pOstream << _T(" BGCOLOR=\"") << rptRiStyle::GetColorCode(style.GetBGColor()) << _T("\"");
   }
   *m_pOstream << _T(">");

   cell.Accept(visitor);

   *m_pOstream << (bHeading ? _T("</TH>") : _T("</TD>")) << std::endl;
}

void rptHtmlRcVisitor::VisitRcFlowModifier(rptRcFlowModifier* pMyFlow)
{
   const Uint16 nt = pMyFlow->GetRepeatCount();
   for (Uint16 i = 0; i < nt; i++)
   {
      switch (pMyFlow->GetModifierType())
      {
      case rptRcFlowModifier::NEW_LINE:
         *m_pOstream << _T("<BR/>") << std::endl;
         break;

      case rptRcFlowModifier::NEW_PAGE:
         *m_pOstream << _T("<DIV STYLE=\"page-break-after: always\"><BR></DIV>") << std::endl;
         break;

      case rptRcFlowModifier::TAB:
         // TODO: figure out how to implement tabs
         //       It appears that tabs of this sort will not work. Could possibly
         //       add levels of indenting to tables.
         break;

      default:
         CHECKX(0,_T("Bad FlowModifier type")); // coverage: only if a caller has a bad value
      } // coverage: the compiler puts nothing that runs here
   }
}

void rptHtmlRcVisitor::VisitRcFontModifier(rptRcFontModifier* pModifier)
{
   const auto modifier = pModifier->GetFontModifier();
   const bool bOn = (pModifier->GetState() == rptRcFontModifier::ON);
   if (modifier == rptRiStyle::SUBSCRIPT)
   {
      SetFormat(bOn, _T("SUB"), _T("<SUB>"), _T("</SUB>"));
   }
   else if (modifier == rptRiStyle::SUPERSCRIPT)
   {
      SetFormat(bOn, _T("SUP"), _T("<SUP>"), _T("</SUP>"));
   }
   else
   {
      const std::_tstring style = FontModifierStyle(modifier);
      SetFormat(bOn, style, _T("<SPAN STYLE=\"") + style + _T("\">"), _T("</SPAN>"));
   }
}

void rptHtmlRcVisitor::VisitRcColor(rptRcColor* pColor)
{
   const auto color = pColor->GetFontColor();
   if (color != rptRiStyle::Default)
   {
      ReplaceFormat(_T("color"), rptRiStyle::GetColorCode(color));
   }
}

void rptHtmlRcVisitor::VisitRcBgColor(rptRcBgColor* pColor)
{
   const auto color = pColor->GetColor();
   if (color != rptRiStyle::Default)
   {
      ReplaceFormat(_T("background-color"), rptRiStyle::GetColorCode(color));
   }
}

void rptHtmlRcVisitor::VisitRcHyperTarget(rptRcHyperTarget* pTarget)
{
   *m_pOstream << _T("<A NAME=\"") << pTarget->GetTargetName() << _T("\"></A>");
}

void rptHtmlRcVisitor::VisitRcImage(rptRcImage* pImage)
{
   const std::_tstring& file_name = pImage->GetFileName();
   if (file_name.empty())
      return;

   CHECKX(::GetFileAttributes(file_name.c_str()) != INVALID_FILE_ATTRIBUTES, _T("The image file doesn't exist"));

   *m_pOstream << _T("<img ")
               << _T("style=\"vertical-align:") << ImageAlignment(pImage->GetImageAlignment())
               << _T("; float:") << ImageFloat(pImage->GetImageFloat()) << _T("\" ")
               << _T("src=\"") << file_name << _T("\"");
   if (!pImage->GetPictureDescription().empty())
   {
      *m_pOstream << _T(" alt=\"") << pImage->GetPictureDescription() << _T("\"");
   }
   *m_pOstream << _T("/>") << std::endl;
}

void rptHtmlRcVisitor::VisitRcEquation(rptRcEquation* pEqn)
{
   m_Helper.GetBrowser().WriteEquation(*m_pOstream, *pEqn, *this);
}

void rptHtmlRcVisitor::VisitRcSymbol(rptRcSymbol* pSymbol)
{
   const auto symbol = pSymbol->GetSymbolType();
   if (symbol == rptRcSymbol::NBSP)
   {
      *m_pOstream << _T("&nbsp;");
   }
   else if (symbol != rptRcSymbol::NONE)
   {
      // the letter that is the symbol in the Symbol font
      *m_pOstream << _T("<SPAN STYLE=\"font-family: Symbol\">") << (TCHAR)GetRomanForGreek(symbol) << _T("</SPAN>");
   }
}

void rptHtmlRcVisitor::VisitRcDateTime(rptRcDateTime* pDateTime)
{
   std::_tstring str;
   if (pDateTime->IsPrintDateEnabled())
   {
      str += WBFL::System::FormatDate(WBFL::System::GetLocalDate(pDateTime->GetTime()));
   }

   if (pDateTime->IsPrintDateEnabled() && pDateTime->IsPrintTimeEnabled())
   {
      str += _T(" ");
   }

   if (pDateTime->IsPrintTimeEnabled())
   {
      str += WBFL::System::FormatTime(pDateTime->GetTime());
   }
   Write(pDateTime, str);
}

void rptHtmlRcVisitor::VisitRcInt(rptRcInt* pInt)
{
   Write(pInt, NoWrap(IntegerText(pInt->GetValue(), pInt->GetWidth())));
}

void rptHtmlRcVisitor::VisitRcUnsigned(rptRcUnsigned* pUs)
{
   Write(pUs, IntegerText(pUs->GetValue(), pUs->GetWidth()));
}

void rptHtmlRcVisitor::VisitRcScalar(rptRcScalar* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void rptHtmlRcVisitor::VisitRcPercentage(rptRcPercentage* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void rptHtmlRcVisitor::VisitRcUnitTag(rptRcUnitTag* pRC)
{
   Write(pRC, rptHtmlUnitTagFormat::Format(pRC->AsString()));
}

void rptHtmlRcVisitor::VisitRcUnitValue(rptRcUnitValue* pRC)
{
   const std::_tstring str = rptHtmlUnitTagFormat::Format(pRC->AsString());
   Write(pRC, pRC->GetValue() < 0 ? NoWrap(str) : str); // a line can break after a minus sign
}

void rptHtmlRcVisitor::VisitRcSectionValue(rptRcSectionValue* pRC)
{
   std::_tstring str = NoWrap(rptHtmlUnitTagFormat::Format(pRC->AsString(0)));
   if (pRC->IsDualValued())
   {
      str += _T("<BR>") + NoWrap(rptHtmlUnitTagFormat::Format(pRC->AsString(1)));
   }
   Write(pRC, str);
}

void rptHtmlRcVisitor::VisitRcSectionScalar(rptRcSectionScalar* pRC)
{
   std::_tstring str = NoWrap(pRC->AsString(0));
   if (pRC->IsDualValued())
   {
      str += _T("<BR>") + NoWrap(pRC->AsString(1));
   }
   Write(pRC, str);
}

void rptHtmlRcVisitor::VisitRcStation(rptRcStation* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void rptHtmlRcVisitor::VisitRcComposite(rptRcComposite* pRC)
{
   for (auto i = pRC->Begin(); i != pRC->End(); i++)
   {
      (*i)->Accept(*this);
   }
}

void rptHtmlRcVisitor::EndAllFormats()
{
   for (auto i = m_Formats.crbegin(); i != m_Formats.crend(); i++)
   {
      *m_pOstream << i->endTag;
   }
   m_Formats.clear();
}

void rptHtmlRcVisitor::StartFormat(const Format& format)
{
   *m_pOstream << format.startTag;
   m_Formats.push_back(format);
}

void rptHtmlRcVisitor::EndFormat(const std::_tstring& name)
{
   const auto found = std::find_if(m_Formats.rbegin(), m_Formats.rend(), [&name](const Format& format) { return format.name == name; });
   if (found == m_Formats.rend())
      return; // it isn't on

   // HTML elements must be nested, so the formats that started later end too, and start again
   const auto position = std::prev(found.base());
   const std::vector<Format> later(std::next(position), m_Formats.end());
   for (auto i = later.crbegin(); i != later.crend(); i++)
   {
      *m_pOstream << i->endTag;
   }
   *m_pOstream << position->endTag;
   m_Formats.erase(position, m_Formats.end());

   for (const auto& format : later)
   {
      StartFormat(format);
   }
}

void rptHtmlRcVisitor::SetFormat(bool bOn, const std::_tstring& name, const std::_tstring& startTag, const std::_tstring& endTag)
{
   if (bOn)
   {
      StartFormat({ name, startTag, endTag });
   }
   else
   {
      EndFormat(name);
   }
}

void rptHtmlRcVisitor::ReplaceFormat(const std::_tstring& property, const std::_tstring& value)
{
   EndFormat(property);
   StartFormat({ property, _T("<SPAN STYLE=\"") + property + _T(": ") + value + _T("\">"), _T("</SPAN>") });
}

Uint32 rptHtmlRcVisitor::ToPixels(Float64 inches) const
{
   return (Uint32)(inches*m_LogPixelsX);
}

void rptHtmlRcVisitor::Write(const rptReportContent* pContent, const std::_tstring& html)
{
   if (pContent->IsHyperLink())
   {
      *m_pOstream << _T("<A href=\"#") << pContent->GetHyperTarget() << _T("\">") << html << _T("</A>");
   }
   else
   {
      *m_pOstream << html;
   }
}
