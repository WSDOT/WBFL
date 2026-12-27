#include "pch.h"
#include "CppUnitTest.h"

#include <Reporter/Reporter.h>
#include <Reporter/CDRatio.h>
#include <Reporter/HtmlHelper.h>
#include <Reporter/PageLayout.h>
#include <Units/Convert.h>
#include <Units/Measure.h>
#include <Units/StationFormat.h>

#include <memory>
#include <sstream>

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::Units::Measure;
using WBFL::System::SectionValue;

namespace ReporterUnitTests
{
   /// Properties, assignment and styles that the recorded HTML doesn't cover
   TEST_CLASS(TestProperties)
   {
      static IndexType CountContents(Paragraph& para) { return std::distance(para.Begin(), para.End()); }

      static std::wstring Html(Report& report, const FontStyleLibrary& library = *FontStyleLibrary::Instance())
      {
         std::wostringstream os;
         HtmlReportVisitor visitor(&os, 96, 96, HtmlHelper::BrowserType::Edge, library);
         report.Accept(visitor);
         return os.str();
      }

      static void Contains(const std::wstring& html, const std::wstring& text) { Assert::IsTrue(html.find(text) != std::wstring::npos, text.c_str()); }

   public:
      TEST_METHOD(NumberFormat)
      {
         using Format = WBFL::System::NumericFormatTool::Format;
         auto check = [](auto& content)
         {
            Assert::IsTrue(content.GetFormat() == Format::Automatic);
            Assert::AreEqual(0, (int)content.GetPrecision());
            Assert::AreEqual(0, (int)content.GetWidth());
            content.SetFormat(Format::Fixed);
            content.SetPrecision(2);
            content.SetWidth(9);

            auto copy(content);
            Assert::IsTrue(copy.GetFormat() == Format::Fixed);
            Assert::AreEqual(2, (int)copy.GetPrecision());
            Assert::AreEqual(9, (int)copy.GetWidth());

            copy.SetPrecision(3);
            content = copy;
            Assert::AreEqual(3, (int)content.GetPrecision());
         };
         Scalar scalar(1.5);
         check(scalar);
         Assert::AreEqual(_T("    1.500"), scalar.AsString().c_str());
         Percentage percent;
         check(percent);
         SectionScalar section;
         check(section);
         LengthUnitValue length(WBFL::Units::ConvertToSysUnits(1.5, Measure::Feet), &Measure::Feet);
         check(length);
         Assert::AreEqual(_T("    1.500 ft"), length.AsString().c_str());
         LengthSectionValue sectionValue(SectionValue(1.0, 2.0), &Measure::Meter);
         check(sectionValue);
         Assert::AreEqual(_T("    2.000 m"), sectionValue.AsString(1).c_str());
      }

      TEST_METHOD(UnitValues)
      {
         LengthUnitValue length(1.0, &Measure::Meter, 0.1, false);
         Assert::IsFalse(length.ShowUnitTag());
         length.ShowUnitTag(true);
         Assert::IsTrue(length.ShowUnitTag());
         Assert::AreEqual(0.1, length.GetZeroTolerance());
         length.SetZeroTolerance(2.0);
         Assert::AreEqual(0.0, length.GetValue());
         length.SetZeroTolerance(0.0);
         length.SetUnitOfMeasure(&Measure::Millimeter);
         Assert::AreEqual(1000.0, length.GetValue(true), 1e-9);

         LengthSectionValue section(SectionValue(1.0, 2.0), &Measure::Millimeter, 0.0, false);
         Assert::IsFalse(section.ShowUnitTag());
         section.ShowUnitTag(true);
         Assert::IsTrue(section.ShowUnitTag());
         Assert::AreEqual(2000.0, section.GetValue(true).Right(), 1e-9);

         Scalar scalar;
         scalar.SetTolerance(0.5);
         Assert::AreEqual(0.5, scalar.GetTolerance());
         Assert::AreEqual(2.0, SectionScalar(SectionValue(1.0, 2.0)).GetValue().Right());

         // 11.99" rounds to a foot
         FormattedLengthUnitValue feet(WBFL::Units::ConvertToSysUnits(11.99, Measure::Inch), &Measure::Inch, 0.0, true, true, 8, true, FormattedLengthUnitValue::RoundOff);
         Assert::AreEqual(_T("1'-0\""), feet.AsString().c_str());
      }

      TEST_METHOD(FractionRounding)
      {
         using Length = FormattedLengthUnitValue;
         auto text = [](Float64 inches, Length::Rounding rounding, Uint16 denominator = 8)
         {
            return Length(WBFL::Units::ConvertToSysUnits(inches, Measure::Inch), &Measure::Inch, 0.0, true, true, denominator, true, rounding).AsString();
         };

         struct { Float64 inches; LPCTSTR nearest; LPCTSTR up; LPCTSTR down; } lengths[]
         {
            { 0.0,         _T("0\""),               _T("0\""),               _T("0\"") },
            { 2.25,        _T("2^1_/_4^\""),        _T("2^1_/_4^\""),        _T("2^1_/_4^\"") },       // exactly on a fraction
            { 2.26,        _T("2^1_/_4^\""),        _T("2^3_/_8^\""),        _T("2^1_/_4^\"") },       // just above
            { 2.24,        _T("2^1_/_4^\""),        _T("2^1_/_4^\""),        _T("2^1_/_8^\"") },       // just below
            { 2.32,        _T("2^3_/_8^\""),        _T("2^3_/_8^\""),        _T("2^1_/_4^\"") },
            { 2.9999999,   _T("3\""),               _T("3\""),               _T("3\"") },              // 3" with a numerical error
            { 3.0000001,   _T("3\""),               _T("3\""),               _T("3\"") },
            { 2.95,        _T("3\""),               _T("3\""),               _T("2^7_/_8^\"") },       // next inch
            { 11.9,        _T("11^7_/_8^\""),       _T("1'-0\""),            _T("11^7_/_8^\"") },      // next foot
            { 23.99,       _T("2'-0\""),            _T("2'-0\""),            _T("1'-11^7_/_8^\"") },
            { 0.01,        _T("0\""),               _T("^1_/_8^\""),         _T("0\"") },
            { -2.26,       _T("-2^1_/_4^\""),       _T("-2^3_/_8^\""),       _T("-2^1_/_4^\"") },      // the size is rounded
            { -0.01,       _T("0\""),               _T("-^1_/_8^\""),        _T("0\"") },
         };
         for (const auto& length : lengths)
         {
            Assert::AreEqual(length.nearest, text(length.inches, Length::RoundOff).c_str());
            Assert::AreEqual(length.up, text(length.inches, Length::RoundUp).c_str());
            Assert::AreEqual(length.down, text(length.inches, Length::RoundDown).c_str());
         }

         // other fractions
         Assert::AreEqual(_T("2^5_/_16^\""), text(2.26, Length::RoundUp, 16).c_str());
         Assert::AreEqual(_T("2^1_/_2^\""), text(2.26, Length::RoundUp, 4).c_str());
         Assert::AreEqual(_T("3\""), text(2.26, Length::RoundUp, 1).c_str());
         Assert::AreEqual(_T("2\""), text(2.96, Length::RoundDown, 1).c_str());

         // every 1/1000 of an inch: up is the smallest eighth that isn't less, down the largest that isn't more
         for (int i = 0; i <= 13000; i++)
         {
            const Float64 inches = i / 1000.0;
            const Float64 up = std::ceil(i / 125.0) / 8, down = std::floor(i / 125.0) / 8;
            Assert::AreEqual(text(up, Length::RoundOff), text(inches, Length::RoundUp));
            Assert::AreEqual(text(down, Length::RoundOff), text(inches, Length::RoundDown));
         }
      }

      TEST_METHOD(SimpleContents)
      {
         Integer i(1, _T("Target"));
         Assert::AreEqual(_T("Target"), i.GetHyperTarget().c_str());
         i.SetWidth(4);
         i.SetValue(3);
         std::unique_ptr<Integer> i2(i.Sv(5));
         Assert::AreEqual((Int64)3, i.GetValue());
         Assert::AreEqual((Int64)5, i2->GetValue());
         Assert::AreEqual(4, i2->GetWidth());

         UnsignedInteger u(1, _T("Target"));
         u.SetValue(3);
         u.SetWidth(4);
         std::unique_ptr<UnsignedInteger> u2(u.Sv(5));
         Assert::AreEqual((Uint64)3, u.GetValue());
         Assert::AreEqual((Uint64)5, u2->GetValue());
         Assert::AreEqual(4, u2->GetWidth());

         TextColor fontColor(Style::Red);
         fontColor.SetFontColor(Style::Blue);
         Assert::IsTrue(fontColor.GetFontColor() == Style::Blue);
         BackgroundColor backColor(Style::Red);
         backColor.SetColor(Style::Blue);
         Assert::IsTrue(backColor.GetColor() == Style::Blue);

         FontToggle modifier(Style::BOLD, FontToggle::ON);
         modifier.SetFontModifier(Style::ITALIC);
         modifier.SetState(FontToggle::OFF);
         Assert::IsTrue(modifier.GetFontModifier() == Style::ITALIC && modifier.GetState() == FontToggle::OFF);

         WBFL::Reporter::Station station(100.0, &WBFL::Units::StationFormats::SI);
         station.SetStation(WBFL::Units::ConvertToSysUnits(200.0, Measure::Feet));
         Assert::AreEqual(60.96, station.GetStation(false), 1e-9);
         Assert::AreEqual(60.96, station.GetStation(true), 1e-9);
         Assert::AreEqual(200.0, WBFL::Reporter::Station(60.96, &WBFL::Units::StationFormats::US).GetStation(true), 1e-9);

         std::shared_ptr<ReportContent>& lineBreak = LineBreakFactory::GetLineBreak();
         Assert::IsNotNull(dynamic_cast<FlowControl*>(lineBreak.get()));
      }

      template <class T> static void CheckString()
      {
         Assert::AreEqual(_T("a"), T(std::_tstring(_T("a"))).GetString().c_str());
         Assert::AreEqual(_T("b"), T(_T("a"), _T("b")).GetHyperTarget().c_str());
         Assert::AreEqual(_T("b"), T(std::_tstring(_T("a")), std::_tstring(_T("b"))).GetHyperTarget().c_str());
         T str(_T("a"));
         str.NoWrap(true);
         str.SetValue(_T("c"));
         Assert::AreEqual(_T("c"), str.GetString().c_str());
         Assert::IsTrue(str.NoWrap());
      }

      TEST_METHOD(Strings)
      {
         CheckString<Text>();
         CheckString<TextLiteral>();
      }

      TEST_METHOD(ImagesAndEquations)
      {
         Image image;
         Assert::AreEqual(_T("Unspecified"), image.GetFileName().c_str());
         image.SetFileName(_T("a.png"));
         image.SetImageAlignment(Image::Top);
         image.SetImageFloat(Image::Left);
         Image image2;
         image2 = image;
         Assert::AreEqual(_T("a.png"), image2.GetFileName().c_str());
         Assert::IsTrue(image2.GetImageAlignment() == Image::Top && image2.GetImageFloat() == Image::Left);

         // an image in memory
         Image memory({ std::byte(1), std::byte(2) }, _T("image/png"), Image::Middle, Image::Right);
         const Image copy = memory; // stays as it is when the original changes
         Assert::AreEqual(size_t(2), memory.GetData()->size());
         Assert::AreEqual(_T("image/png"), memory.GetMediaType().c_str());
         Assert::IsTrue(memory.GetFileName().empty());
         memory.SetFileName(_T("a.png"));
         Assert::IsNull(memory.GetData());
         Assert::IsTrue(memory.GetMediaType().empty());
         Assert::AreEqual(size_t(2), copy.GetData()->size());
         Assert::IsTrue(copy.GetImageAlignment() == Image::Middle && copy.GetImageFloat() == Image::Right);

         Equation equation;
         equation.SetFileName(_T("a.png"));
         equation.SetLaTeX(_T("x"));
         equation.SetMathDisplay(Equation::DisplayType::Block);
         Equation equation2;
         equation2 = equation;
         Assert::AreEqual(_T("x"), equation2.GetLaTeX().c_str());
         Assert::IsTrue(equation2.GetMathDisplay() == Equation::DisplayType::Block);
      }

      TEST_METHOD(ParagraphOperators)
      {
         Paragraph para;
         para << std::_tstring(_T("a")) << (Int8)'b' << (Int16)1 << (Uint8)2 << (Uint16)3 << (Uint64)4 << 1.5f;
         para << std::make_unique<Text>(_T("unique"));
         Assert::AreEqual((IndexType)8, CountContents(para));

         auto html = [](const Paragraph& p)
         {
            Report report(_T("Report"));
            auto chapter = std::make_unique<Chapter>();
            *chapter << std::unique_ptr<Paragraph>(p.CreateClone());
            report << std::move(chapter);
            return Html(report);
         };
         Contains(html(para), L"ab<span style=\"white-space: nowrap\">1</span>234<span style=\"white-space: nowrap\">1.5</span>unique");
      }

      TEST_METHOD(Composites)
      {
         Composite composite(2, new Text(_T("a")), new Text(_T("b")));
         auto c = std::shared_ptr<ReportContent>(new Text(_T("c")));
         composite.AddContent(c);
         Assert::AreEqual((size_t)3, composite.Count());
         Composite other;
         Assert::IsTrue(other.Empty());
         other = composite;
         composite.ClearContents();
         Assert::IsTrue(composite.Empty());
         Assert::AreEqual((size_t)3, other.Count());
      }

      TEST_METHOD(TableProperties)
      {
         Table table(2, 4.0);
         table(0, 0).SetStyleName(StyleManager::GetFootnoteStyle());
         table.SetHeaderBottomBorderStyle(Style::SINGLE_THICK);
         table.SetNumberOfStripedRows(3);
         table.TableLabel() << _T("Label");
         table(4, 1) << _T("a");

         Table copy(1, 1.0);
         copy = table;
         Assert::AreEqual((ColumnIndexType)2, copy.GetNumberOfColumns());
         Assert::AreEqual((RowIndexType)5, copy.GetNumberOfRows());
         Assert::AreEqual((RowIndexType)3, copy.GetNumberOfStripedRows());
         Assert::AreEqual(4.0, copy.GetTableWidth());
         Assert::IsTrue(copy.GetHeaderBottomBorderStyle() == Style::SINGLE_THICK);
         Assert::IsTrue(copy.EnableRowStriping());
         Assert::IsFalse(copy.TableLabel().IsEmpty());
         Assert::IsTrue(copy.TableCaption().IsEmpty());

         // the column styles are those of the copy
         table.SetColumnStyle(1, StyleManager::GetReportTitleStyle());
         copy.SetColumnStyle(1, StyleManager::GetFootnoteStyle());
         Assert::AreEqual(StyleManager::GetFootnoteStyle(), copy(1, 1).GetStyleName().c_str());
         Assert::AreEqual(StyleManager::GetReportTitleStyle(), table(1, 1).GetStyleName().c_str());

         // the column that is shorter than the header
         Table header(1, 1.0);
         header(0, 0).SetStyleName(StyleManager::GetFootnoteStyle());
         header.SetNumberOfHeaderRows(3);
         Assert::AreEqual((RowIndexType)3, header.GetNumberOfRows());
         header.SetColumnStyle(0, StyleManager::GetReportTitleStyle());
         header.SetNumberOfHeaderRows(0);
         Assert::AreEqual(StyleManager::GetReportTitleStyle(), header(2, 0).GetStyleName().c_str());
      }

      TEST_METHOD(ItemsAndLayouts)
      {
         Paragraph para(_T("Style"));
         Assert::IsTrue(para.IsStyleLocal());
         para.ClearStyle();
         Assert::IsFalse(para.IsStyleLocal());
         Assert::AreEqual(_T("Style"), StyleHolder(_T("Style")).GetStyleName().c_str());

         PageLayout layout;
         layout.SetPageOrientation(PageLayout::poLandscape);
         layout.SetPageSize(11.0, 8.5);
         layout.SetTopMargin(1.0);
         layout.SetBottomMargin(2.0);
         layout.SetLeftMargin(3.0);
         layout.SetRightMargin(4.0);
         layout.SetHeaderStyleName(_T("Header"));
         layout.SetFooterStyleName(_T("Footer"));
         PageLayout copy;
         copy = layout;
         Assert::IsTrue(copy.GetPageOrientation() == PageLayout::poLandscape);
         Assert::AreEqual(11.0, copy.GetPageHeight());
         Assert::AreEqual(8.5, copy.GetPageWidth());
         Assert::AreEqual(_T("margin-left: 3in; margin-right: 4in;"), HtmlHelper::GetPageLayoutString(copy).c_str());

         class Item : public LayoutItem {};
         Item item, other;
         item.SetPageLayout(layout);
         other = item;
         item.SetPageLayout(PageLayout());
         Assert::AreEqual(3.0, other.GetPageLayout()->GetLeftMargin());
         Item copied(other);
         Assert::AreEqual(3.0, copied.GetPageLayout()->GetLeftMargin());
      }

      TEST_METHOD(Styles)
      {
         Style style(Style::SWISS, 20, false, false, true, true, true, Style::Red, Style::FULL, Style::BASELINE, true);
         Assert::IsFalse(style.IsBorder());
         style.SetTopBorder(Style::HAIR_THICK);
         style.SetBottomBorder(Style::SINGLE_THICK);
         style.SetLeftBorder(Style::DOUBLE_LINE);
         style.SetRightBorder(Style::DASHED);
         Assert::IsTrue(style.IsBorder());
         Assert::IsTrue(style.GetTopBorder() == Style::HAIR_THICK && style.GetBottomBorder() == Style::SINGLE_THICK);
         Assert::IsTrue(style.GetLeftBorder() == Style::DOUBLE_LINE && style.GetRightBorder() == Style::DASHED);

         FontStyleLibrary library;
         library.AddNamedStyle(_T("A"), style);
         Style bullet;
         bullet.SetBullet(Style::ROUND);
         bullet.SetMediaType(Style::Print);
         bullet.SetVerticalAlignment(Style::BOTTOM);
         library.AddNamedStyle(_T("B"), bullet);
         bullet.SetBullet(Style::DASH);
         bullet.SetMediaType(Style::Screen);
         library.AddNamedStyle(_T("C"), bullet);

         Report report(_T("Report"));
         auto* chapter = new Chapter;
         report << chapter;
         for (auto name : { _T("A"), _T("B"), _T("C") })
         {
            auto* para = new Paragraph(name);
            auto* table = new Table(1, 0.0);
            (*table)(0, 0) << _T("Cell");
            *para << table;
            *chapter << para;
         }
         auto html = Html(report, library);
         Contains(html, L"P.S1 {font-size: 20pt; text-align: left; font-weight: normal; font-style: normal; text-decoration: underline; text-decoration: overline; text-decoration: line-through; color: #ff0000; margin-top: +6pt; white-space: nowrap; font-family: Arial;  }");
         Contains(html, L"P.S2 {display: none;} ");
         Contains(html, L"P.S3 {display: none;} ");
         Contains(html, L"<UL><LI>");
         Contains(html, L"</p>\n</LI></UL>"); // the paragraph is in the list
         Contains(html, L"ALIGN=JUSTIFY VALIGN=BASELINE");
         Contains(html, L"VALIGN=BOTTOM");
         Assert::IsTrue(HtmlHelper(HtmlHelper::BrowserType::Edge).GetBrowserType() == HtmlHelper::BrowserType::Edge);
      }

      TEST_METHOD(StyleManager)
      {
         std::unique_ptr<Heading> chapter(StyleManager::CreateChapterHeading()), heading(StyleManager::CreateHeading()), subheading(StyleManager::CreateSubHeading());
         Assert::AreEqual(1, (int)chapter->GetHeadingLevel());
         Assert::AreEqual(1, (int)heading->GetHeadingLevel());
         Assert::AreEqual(2, (int)subheading->GetHeadingLevel());

         const std::_tstring old = StyleManager::GetReportCoverImage();
         StyleManager::SetReportCoverImage(_T("c:\\cover.gif"));
         Assert::AreEqual(_T("C:\\COVER.GIF"), StyleManager::GetReportCoverImage());
         StyleManager::SetReportCoverImage(old.c_str());
      }

      TEST_METHOD(ChapterCopy)
      {
         Chapter chapter(_T("Name"));
         chapter << new Paragraph << new Paragraph;
         chapter.SetEjectPageBreakBefore(false);
         struct CopyableChapter : public Chapter { CopyableChapter(const Chapter& other) : Chapter(other) {} }; // the copy constructor is protected
         CopyableChapter copy(chapter);
         Assert::AreEqual(_T("Name"), copy.GetName());
         Assert::IsFalse(copy.GetEjectPageBreakBefore());
         Assert::AreEqual((std::ptrdiff_t)2, std::distance(copy.ConstBegin(), copy.ConstEnd()));
         Assert::IsTrue(*copy.ConstBegin() != *chapter.ConstBegin()); // the copy has its own paragraphs
      }

      TEST_METHOD(ParagraphComparison)
      {
         // containers of paragraphs need these operators; the order has no meaning
         Assert::IsTrue(Paragraph() < Paragraph());
         Assert::IsTrue(Paragraph() == Paragraph());
      }

      TEST_METHOD(CenteredStripeStyle)
      {
         Assert::AreNotEqual(std::_tstring(StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_LEFT)), std::_tstring(StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_CENTER)));
         Assert::AreNotEqual(std::_tstring(StyleManager::GetTableCellStyle(CB_NONE | CJ_CENTER)), std::_tstring(StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_CENTER)));
      }

      TEST_METHOD(ImageWithoutFile)
      {
         Report report(_T("Report"));
         auto* chapter = new Chapter;
         auto* para = new Paragraph;
         *para << Image(_T(""));
         *chapter << para;
         report << chapter;
         Assert::IsTrue(Html(report).find(L"<img") == std::wstring::npos);
      }

      TEST_METHOD(TableOfContents)
      {
         Report report(_T("Report"));
         for (auto name : { _T("One"), _T(""), _T("Three") })
         {
            auto* chapter = new Chapter(name);
            for (auto paraName : { _T("P1"), _T(""), _T("P3") })
            {
               auto* para = new Paragraph;
               para->SetName(paraName);
               *chapter << para;
            }
            report << chapter;
         }
         auto toc = HtmlReportVisitor::GenerateTOC(&report);
         Assert::AreEqual((size_t)2, toc.size()); // chapters without a name aren't in it
         Assert::AreEqual(_T("Three"), toc[1].m_TocItem.m_Title.c_str());
         Assert::AreEqual((Uint32)1, toc[1].m_TocItem.m_ID);
         Assert::AreEqual((size_t)2, toc[1].m_ParagraphTOCItems.size());
         Assert::AreEqual(_T("P1"), toc[1].m_ParagraphTOCItems[0].m_Title.c_str());
      }
   };
}
