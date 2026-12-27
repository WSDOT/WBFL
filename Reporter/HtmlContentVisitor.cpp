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
#include <Reporter\HtmlContentVisitor.h>
#include <Reporter\HtmlParagraphVisitor.h>
#include <Reporter\Style.h>
#include <Reporter\Integer.h>
#include <Reporter\UnsignedInteger.h>
#include <Reporter\Text.h>
#include <Reporter\TextLiteral.h>
#include <Reporter\FontToggle.h>
#include <Reporter\FlowControl.h>
#include <Reporter\TextColor.h>
#include <Reporter\BackgroundColor.h>
#include <Reporter\Paragraph.h>
#include <Reporter\Table.h>
#include <Reporter\DateTime.h>
#include <System\DateTime.h>
#include <Reporter\LinkTarget.h>
#include <Reporter\Image.h>
#include <Reporter\Equation.h>
#include <Reporter\Symbol.h>
#include <Reporter\Scalar.h>
#include <Reporter\Percentage.h>
#include <Reporter\UnitTag.h>
#include <Reporter\UnitValue.h>
#include <Reporter\SectionUnitValue.h>
#include <Reporter\SectionScalar.h>
#include <Reporter\Station.h>
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <Reporter\Composite.h>
#include <Reporter\HtmlHelper.h>

// Private include files
#include "HtmlUnitTagFormat.h"
#include "HtmlBrowser.h"

#include <System\Checks.h>

#include <algorithm>
#include <iterator>
#include <sstream>

#pragma comment(lib, "crypt32.lib")

using namespace WBFL::Reporter;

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

   Uint16 BorderToPixels(Style::BorderStyle style)
   {
      switch (style)
      {
      case Style::NOBORDER:     return 0;
      case Style::HAIR_THICK:   return 1;
      case Style::SINGLE_THICK: return 2;
      case Style::DOUBLE_THICK: return 6;
      case Style::DOUBLE_LINE:  return 8;
      case Style::DASHED:       return 2;
      case Style::DOTTED:       return 1;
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

   LPCTSTR HorizontalAlignment(Style::AlignmentType align)
   {
      switch (align)
      {
      case Style::RIGHT:  return _T("RIGHT");
      case Style::LEFT:   return _T("LEFT");
      case Style::CENTER: return _T("CENTER");
      default:                 return _T("JUSTIFY");
      } // coverage: not reached: every path above returns
   }

   LPCTSTR VerticalAlignment(Style::VerticalAlignmentType align)
   {
      switch (align)
      {
      case Style::BASELINE: return _T("BASELINE");
      case Style::TOP:      return _T("TOP");
      case Style::MIDDLE:   return _T("MIDDLE");
      case Style::BOTTOM:   return _T("BOTTOM");
      default:                   return _T(""); // coverage: only if a caller has a bad value
      } // coverage: not reached: every path above returns
   }

   LPCTSTR ImageAlignment(Image::Align align)
   {
      switch (align)
      {
      case Image::Baseline:    return _T("baseline");
      case Image::Middle:      return _T("middle");
      case Image::Subscript:   return _T("sub");
      case Image::Superscript: return _T("super");
      case Image::TextTop:     return _T("text-top");
      case Image::TextBottom:  return _T("text-bottom");
      case Image::Top:         return _T("top");
      default:                      return _T("bottom");
      } // coverage: not reached: every path above returns
   }

   LPCTSTR ImageFloat(Image::Float flt)
   {
      switch (flt)
      {
      case Image::Left:  return _T("left");
      case Image::Right: return _T("right");
      default:                return _T("none");
      } // coverage: not reached: every path above returns
   }

   // CSS of the font modifiers that are a style; subscript and superscript are elements
   LPCTSTR FontModifierStyle(Style::FontModifier modifier)
   {
      switch (modifier)
      {
      case Style::BOLD:        return _T("font-weight: bold;");
      case Style::ITALIC:      return _T("font-style: italic;");
      case Style::UNDERLINE:   return _T("text-decoration: underline;");
      case Style::OVERLINE:    return _T("text-decoration: overline;");
      case Style::LINETHROUGH: return _T("text-decoration: line-through;");
      default:
         CHECKX(0,_T("Bad FontModifier")); // coverage: only if a caller has a bad value
         return _T(""); // coverage: only if a caller has a bad value
      } // coverage: not reached: every path above returns
   }
}

HtmlContentVisitor::HtmlContentVisitor(std::_tostream* pMyOstream, const PageLayout* MypPageLayout, const HtmlHelper& rmyHelper, Uint32 logPixelsX, Uint32 logPixelsY) :
   OutputContentVisitor(pMyOstream),
   m_pPageLayout(MypPageLayout),
   m_Helper(rmyHelper),
   m_LogPixelsX(logPixelsX),
   m_LogPixelsY(logPixelsY)
{
   PRECONDITION_NOT_NULL(MypPageLayout);
}

void HtmlContentVisitor::VisitText(Text* pString)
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

void HtmlContentVisitor::VisitTextLiteral(TextLiteral* pString)
{
   Write(pString, TextOrSpace(pString->GetString(), pString->NoWrap()));
}

void HtmlContentVisitor::VisitTable(Table* pTable)
{
   const auto align = pTable->GetAlignment();
   const bool bAlign = (align == Style::CENTER || align == Style::RIGHT);
   if (bAlign)
   {
      *m_pOstream << _T("<DIV STYLE=\"text-align: ") << (align == Style::RIGHT ? _T("right") : _T("center")) << _T("\">") << std::endl;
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

void HtmlContentVisitor::WriteTableStart(Table& table)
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

void HtmlContentVisitor::WriteTableCaption(Table& table)
{
   Paragraph& label = table.TableLabel();
   if (label.IsEmpty())
      return;

   // Caption paragraphs are simple, and the browser can add behavior to them, so a paragraph visitor isn't used
   m_Helper.GetBrowser().WriteCaptionStart(*m_pOstream, m_Helper.GetElementName(label.GetStyleName()));

   HtmlContentVisitor visitor(m_pOstream, m_pPageLayout, m_Helper, m_LogPixelsX, m_LogPixelsY);
   for (auto i = label.ConstBegin(); i != label.ConstEnd(); i++)
   {
      (*i)->Accept(visitor);
   }
   visitor.EndAllFormats();

   m_Helper.GetBrowser().WriteCaptionEnd(*m_pOstream);
}

void HtmlContentVisitor::WriteTableRow(Table& table, RowIndexType row, bool bHeading)
{
   *m_pOstream << _T("<TR>");

   HtmlParagraphVisitor visitor(m_pOstream, m_pPageLayout, m_Helper, m_LogPixelsX, m_LogPixelsY);
   const ColumnIndexType nColumns = table.GetNumberOfColumns();
   for (ColumnIndexType col = 0; col < nColumns; col++)
   {
      WriteTableCell(table, row, col, bHeading, visitor);
   }

   *m_pOstream << _T("</TR>") <<std::endl;
}

void HtmlContentVisitor::WriteTableCell(Table& table, RowIndexType row, ColumnIndexType col, bool bHeading, HtmlParagraphVisitor& visitor)
{
   RowIndexType rowSpan;
   ColumnIndexType colSpan;
   table.GetCellSpans(row, col, &rowSpan, &colSpan);
   if (rowSpan == SKIP_CELL || colSpan == SKIP_CELL)
      return; // covered by the span of another cell

   TableCellParagraph& cell = table(row, col);
   const Style& style = m_Helper.GetStyleLibrary().GetNamedStyle(cell.GetStyleName());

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
   if (fill != Style::Default)
   {
      *m_pOstream << _T(" BGCOLOR=\"") << Style::GetColorCode(fill) << _T("\"");
   }
   else if (bHeading || table.IsStripedRow(row))
   {
      *m_pOstream << _T(" BGCOLOR=\"") << Style::GetColorCode(style.GetBGColor()) << _T("\"");
   }
   *m_pOstream << _T(">");

   cell.Accept(visitor);

   *m_pOstream << (bHeading ? _T("</TH>") : _T("</TD>")) << std::endl;
}

void HtmlContentVisitor::VisitFlowControl(FlowControl* pMyFlow)
{
   const Uint16 nt = pMyFlow->GetRepeatCount();
   for (Uint16 i = 0; i < nt; i++)
   {
      switch (pMyFlow->GetModifierType())
      {
      case FlowControl::NEW_LINE:
         *m_pOstream << _T("<BR/>") << std::endl;
         break;

      case FlowControl::NEW_PAGE:
         *m_pOstream << _T("<DIV STYLE=\"page-break-after: always\"><BR></DIV>") << std::endl;
         break;

      case FlowControl::TAB:
         // TODO: figure out how to implement tabs
         //       It appears that tabs of this sort will not work. Could possibly
         //       add levels of indenting to tables.
         break;

      default:
         CHECKX(0,_T("Bad FlowModifier type")); // coverage: only if a caller has a bad value
      } // coverage: the compiler puts nothing that runs here
   }
}

void HtmlContentVisitor::VisitFontToggle(FontToggle* pModifier)
{
   const auto modifier = pModifier->GetFontModifier();
   const bool bOn = (pModifier->GetState() == FontToggle::ON);
   if (modifier == Style::SUBSCRIPT)
   {
      SetFormat(bOn, _T("SUB"), _T("<SUB>"), _T("</SUB>"));
   }
   else if (modifier == Style::SUPERSCRIPT)
   {
      SetFormat(bOn, _T("SUP"), _T("<SUP>"), _T("</SUP>"));
   }
   else
   {
      const std::_tstring style = FontModifierStyle(modifier);
      SetFormat(bOn, style, _T("<SPAN STYLE=\"") + style + _T("\">"), _T("</SPAN>"));
   }
}

void HtmlContentVisitor::VisitTextColor(TextColor* pColor)
{
   const auto color = pColor->GetFontColor();
   if (color != Style::Default)
   {
      ReplaceFormat(_T("color"), Style::GetColorCode(color));
   }
}

void HtmlContentVisitor::VisitBackgroundColor(BackgroundColor* pColor)
{
   const auto color = pColor->GetColor();
   if (color != Style::Default)
   {
      ReplaceFormat(_T("background-color"), Style::GetColorCode(color));
   }
}

void HtmlContentVisitor::VisitLinkTarget(LinkTarget* pTarget)
{
   *m_pOstream << _T("<A NAME=\"") << pTarget->GetTargetName() << _T("\"></A>");
}

namespace
{
   /// Returns the text that puts an image into the HTML instead of the path of a file. Edge and the IE control show it.
   std::_tstring GetDataUri(const std::vector<std::byte>& data, const std::_tstring& mediaType)
   {
      DWORD length = 0;
      const auto* pData = reinterpret_cast<const BYTE*>(data.data());
      const auto size = static_cast<DWORD>(data.size());
      BOOL bDone = ::CryptBinaryToString(pData, size, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &length);
      CHECK(bDone);
      std::_tstring text(length, _T('\0'));
      bDone = ::CryptBinaryToString(pData, size, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, text.data(), &length);
      CHECK(bDone);
      text.resize(length); // without the null character
      return _T("data:") + mediaType + _T(";base64,") + text;
   }

   /// Returns the image of a file as text for the HTML, or the file's name if the file can't be read or isn't a known type
   std::_tstring EmbedFile(const std::_tstring& fileName)
   {
      const std::filesystem::path path(fileName);
      const auto extension = path.extension().wstring();
      auto is = [&](const wchar_t* type) { return _wcsicmp(extension.c_str(), type) == 0; };
      const TCHAR* mediaType = is(L".png") ? _T("image/png") : is(L".gif") ? _T("image/gif") : (is(L".jpg") || is(L".jpeg")) ? _T("image/jpeg") : is(L".bmp") ? _T("image/bmp") : is(L".svg") ? _T("image/svg+xml") : nullptr;
      if (mediaType == nullptr)
         return fileName;

      std::ifstream file(path, std::ios::binary);
      const std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      if (bytes.empty())
         return fileName;

      const auto* pBytes = reinterpret_cast<const std::byte*>(bytes.data());
      return GetDataUri(std::vector<std::byte>(pBytes, pBytes + bytes.size()), mediaType);
   }
}

void HtmlContentVisitor::VisitImage(Image* pImage)
{
   std::_tstring source;
   if (const auto* pData = pImage->GetData())
   {
      source = GetDataUri(*pData, pImage->GetMediaType());
   }
   else
   {
      source = pImage->GetFileName();
      if (source.empty())
         return;

      CHECKX(::GetFileAttributes(source.c_str()) != INVALID_FILE_ATTRIBUTES, _T("The image file doesn't exist"));
      if (m_Helper.GetImageFiles() == HtmlHelper::ImageFiles::Embedded)
         source = EmbedFile(source);
   }

   *m_pOstream << _T("<img ")
               << _T("style=\"vertical-align:") << ImageAlignment(pImage->GetImageAlignment())
               << _T("; float:") << ImageFloat(pImage->GetImageFloat()) << _T("\" ")
               << _T("src=\"") << source << _T("\"");
   if (!pImage->GetPictureDescription().empty())
   {
      *m_pOstream << _T(" alt=\"") << pImage->GetPictureDescription() << _T("\"");
   }
   *m_pOstream << _T("/>") << std::endl;
}

void HtmlContentVisitor::VisitEquation(Equation* pEqn)
{
   m_Helper.GetBrowser().WriteEquation(*m_pOstream, *pEqn, *this);
}

void HtmlContentVisitor::VisitSymbol(Symbol* pSymbol)
{
   const auto symbol = pSymbol->GetSymbolType();
   if (symbol == Symbol::NBSP)
   {
      *m_pOstream << _T("&nbsp;");
   }
   else if (symbol != Symbol::NONE)
   {
      // the letter that is the symbol in the Symbol font
      *m_pOstream << _T("<SPAN STYLE=\"font-family: Symbol\">") << (TCHAR)GetRomanForGreek(symbol) << _T("</SPAN>");
   }
}

void HtmlContentVisitor::VisitDateTime(DateTime* pDateTime)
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

void HtmlContentVisitor::VisitInteger(Integer* pInt)
{
   Write(pInt, NoWrap(IntegerText(pInt->GetValue(), pInt->GetWidth())));
}

void HtmlContentVisitor::VisitUnsignedInteger(UnsignedInteger* pUs)
{
   Write(pUs, IntegerText(pUs->GetValue(), pUs->GetWidth()));
}

void HtmlContentVisitor::VisitScalar(Scalar* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void HtmlContentVisitor::VisitPercentage(Percentage* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void HtmlContentVisitor::VisitUnitTag(UnitTag* pRC)
{
   Write(pRC, HtmlUnitTagFormat::Format(pRC->AsString()));
}

void HtmlContentVisitor::VisitUnitValue(UnitValue* pRC)
{
   const std::_tstring str = HtmlUnitTagFormat::Format(pRC->AsString());
   Write(pRC, pRC->GetValue() < 0 ? NoWrap(str) : str); // a line can break after a minus sign
}

void HtmlContentVisitor::VisitSectionUnitValue(SectionUnitValue* pRC)
{
   std::_tstring str = NoWrap(HtmlUnitTagFormat::Format(pRC->AsString(0)));
   if (pRC->IsDualValued())
   {
      str += _T("<BR>") + NoWrap(HtmlUnitTagFormat::Format(pRC->AsString(1)));
   }
   Write(pRC, str);
}

void HtmlContentVisitor::VisitSectionScalar(SectionScalar* pRC)
{
   std::_tstring str = NoWrap(pRC->AsString(0));
   if (pRC->IsDualValued())
   {
      str += _T("<BR>") + NoWrap(pRC->AsString(1));
   }
   Write(pRC, str);
}

void HtmlContentVisitor::VisitStation(Station* pRC)
{
   Write(pRC, NoWrap(pRC->AsString()));
}

void HtmlContentVisitor::VisitComposite(Composite* pRC)
{
   for (auto i = pRC->Begin(); i != pRC->End(); i++)
   {
      (*i)->Accept(*this);
   }
}

void HtmlContentVisitor::EndAllFormats()
{
   for (auto i = m_Formats.crbegin(); i != m_Formats.crend(); i++)
   {
      *m_pOstream << i->endTag;
   }
   m_Formats.clear();
}

void HtmlContentVisitor::StartFormat(const Format& format)
{
   *m_pOstream << format.startTag;
   m_Formats.push_back(format);
}

void HtmlContentVisitor::EndFormat(const std::_tstring& name)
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

void HtmlContentVisitor::SetFormat(bool bOn, const std::_tstring& name, const std::_tstring& startTag, const std::_tstring& endTag)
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

void HtmlContentVisitor::ReplaceFormat(const std::_tstring& property, const std::_tstring& value)
{
   EndFormat(property);
   StartFormat({ property, _T("<SPAN STYLE=\"") + property + _T(": ") + value + _T("\">"), _T("</SPAN>") });
}

Uint32 HtmlContentVisitor::ToPixels(Float64 inches) const
{
   return (Uint32)(inches*m_LogPixelsX);
}

void HtmlContentVisitor::Write(const ReportContent* pContent, const std::_tstring& html)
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
