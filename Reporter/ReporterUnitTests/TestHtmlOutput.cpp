#include "pch.h"
#include "CppUnitTest.h"

#include <Reporter/ReportingUtils.h>
#include <Reporter/RcFontModifier.h>
#include <Reporter/RcFlowModifier.h>
#include <Reporter/RcColor.h>
#include <Reporter/RcBgColor.h>
#include <Reporter/RcString.h>
#include <Reporter/RcStringLiteral.h>
#include <Reporter/RcInt.h>
#include <Reporter/RcUnsigned.h>
#include <Reporter/RcScalar.h>
#include <Reporter/RcPercentage.h>
#include <Reporter/RcUnitTagT.h>
#include <Reporter/RcUnitValueT.h>
#include <Reporter/RcSectionValueT.h>
#include <Reporter/RcSectionScalar.h>
#include <Reporter/FormattedLengthUnitValue.h>
#include <Reporter/RcStation.h>
#include <Reporter/RcComposite.h>
#include <Reporter/RcSymbol.h>
#include <Reporter/RcImage.h>
#include <Reporter/RcEquation.h>
#include <Reporter/RcHyperTarget.h>
#include <Reporter/RcDateTime.h>
#include <Reporter/RcTable.h>
#include <Reporter/CDRatio.h>
#include <Reporter/PageLayout.h>
#include <Reporter/HtmlHelper.h>
#include <Units/Convert.h>
#include <Units/Measure.h>
#include <Units/StationFormat.h>
#include <System/DateTime.h>

#include <filesystem>
#include <fstream>
#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::Units::ConvertToSysUnits;
using WBFL::System::SectionValue;
using WBFL::Units::Measure;

namespace ReporterUnitTests
{
   /// These tests compare the HTML of every kind of report content, for both browsers, with the files in the
   /// ExpectedHtml folder. A change of the HTML is a change of every report, so it must be intended.
   ///
   /// To accept a change, run the tests with the environment variable WBFL_RECORD_HTML=1, which writes the files
   /// (and fails the tests, so that it can't be left on), and look at the differences in the files.
   TEST_CLASS(TestHtmlOutput)
   {
      using Browser = rptHtmlHelper::BrowserType;
      static constexpr Uint32 DPI = 96;

      static std::filesystem::path Folder() { return std::filesystem::path(_T(__FILE__)).parent_path() / _T("ExpectedHtml"); }

      static void ReplaceAll(std::wstring& str, const std::wstring& from, const std::wstring& to)
      {
         for (auto pos = str.find(from); pos != std::wstring::npos; pos = str.find(from, pos + to.length())) str.replace(pos, from.length(), to);
      }

      // Style names in place of the element names S1, S2, ... The numbers depend on the styles other tests have added.
      static std::wstring NameStyles(const std::wstring& html)
      {
         std::vector<rptStyleName> names;
         rptFontStyleLibrary::Instance()->GetStyleNames(names);
         std::wstring str;
         std::wregex element(L"\\bS(\\d+)\\b");
         auto last = html.cbegin();
         for (std::wsregex_iterator i(html.cbegin(), html.cend(), element), end; i != end; i++)
         {
            auto index = std::stoul((*i)[1].str());
            str.append(last, (*i)[0].first);
            str += index < names.size() ? L"[" + names[index] + L"]" : (*i)[0].str();
            last = (*i)[0].second;
         }
         str.append(last, html.cend());
         return str;
      }

      static std::string ToUtf8(const std::wstring& str)
      {
         std::string utf8(::WideCharToMultiByte(CP_UTF8, 0, str.c_str(), (int)str.length(), nullptr, 0, nullptr, nullptr), '\0');
         ::WideCharToMultiByte(CP_UTF8, 0, str.c_str(), (int)str.length(), utf8.data(), (int)utf8.length(), nullptr, nullptr);
         return utf8;
      }

      static bool IsRecording()
      {
         TCHAR record[2];
         return ::GetEnvironmentVariable(_T("WBFL_RECORD_HTML"), record, 2) == 1 && record[0] == _T('1');
      }

      static void FailIfRecording()
      {
         if (IsRecording()) Assert::Fail(L"The HTML is recorded. Clear WBFL_RECORD_HTML and run the tests again.");
      }

      // Fails with the first line that is different
      static void AreSame(const std::string& expected, const std::string& actual, const std::string& name)
      {
         std::istringstream e(expected), a(actual);
         std::string el, al;
         for (int line = 1; ; line++)
         {
            bool be = (bool)std::getline(e, el), ba = (bool)std::getline(a, al);
            if (!be && !ba) break;
            if (be != ba || el != al)
            {
               std::string msg = name + " line " + std::to_string(line) + "\nexpected: " + (be ? el : "<end>") + "\nactual:   " + (ba ? al : "<end>");
               Assert::Fail(std::wstring(msg.begin(), msg.end()).c_str());
            }
         }
         Assert::IsTrue(expected == actual, L"The ends are different");
      }

      // Every element is closed, in the opposite order of the start tags, and tags are complete
      static void IsBalanced(const std::wstring& html, const std::wstring& name)
      {
         static const std::set<std::wstring> empty{ L"BR", L"IMG", L"META", L"LINK", L"HR" };
         std::vector<std::wstring> open;
         for (auto pos = html.find(L'<'); pos != std::wstring::npos; pos = html.find(L'<', pos))
         {
            const auto end = html.find(L'>', pos), next = html.find(L'<', pos + 1);
            const std::wstring tag = html.substr(pos, end == std::wstring::npos ? end : end - pos + 1);
            const std::wstring where = name + L": " + tag;
            Assert::IsTrue(end != std::wstring::npos && end < next, (where + L" isn't complete").c_str());
            Assert::IsTrue(std::count(tag.begin(), tag.end(), L'"') % 2 == 0, (where + L" has a quotation mark too many").c_str());
            pos = end;

            const bool bEnd = tag[1] == L'/';
            std::wstring element = tag.substr(bEnd ? 2 : 1, tag.find_first_of(L" />", bEnd ? 2 : 1) - (bEnd ? 2 : 1));
            for (auto& c : element) c = (wchar_t)towupper(c);
            if (element[0] == L'!' || empty.contains(element)) continue;

            if (bEnd)
            {
               Assert::IsTrue(!open.empty() && open.back() == element, (where + L" doesn't close the last element").c_str());
               open.pop_back();
            }
            else
            {
               open.push_back(element);
               if (element == L"SCRIPT" || element == L"STYLE") pos = html.find(L"</", pos); // < has another meaning in the code
            }
         }
         Assert::IsTrue(open.empty(), (name + L": " + (open.empty() ? L"" : open.back()) + L" isn't closed").c_str());
      }

      // Most HTML is the same for both browsers and has one file, <name>.html. Only HTML that is different has a
      // file for each browser, <name>.IE.html and <name>.Edge.html.
      static void Compare(const std::wstring& name, const std::map<Browser, std::wstring>& html)
      {
         for (const auto& [browser, text] : html) IsBalanced(text, name);
         auto ie = ToUtf8(NameStyles(html.at(Browser::IE))), edge = ToUtf8(NameStyles(html.at(Browser::Edge)));
         auto file = Folder() / (name + L".html"), ieFile = Folder() / (name + L".IE.html"), edgeFile = Folder() / (name + L".Edge.html");

         if (IsRecording())
         {
            std::filesystem::create_directories(Folder());
            for (const auto& f : { file, ieFile, edgeFile }) std::filesystem::remove(f);
            if (ie == edge)
            {
               std::ofstream(file, std::ios::binary) << ie;
            }
            else
            {
               std::ofstream(ieFile, std::ios::binary) << ie;
               std::ofstream(edgeFile, std::ios::binary) << edge;
            }
            return;
         }

         const bool bShared = std::filesystem::exists(file);
         CompareFile(bShared ? file : ieFile, ie, "IE");
         CompareFile(bShared ? file : edgeFile, edge, "Edge");
      }

      static void CompareFile(const std::filesystem::path& file, const std::string& actual, const std::string& browser)
      {
         std::ifstream in(file, std::ios::binary);
         Assert::IsTrue(in.is_open(), (L"Missing " + file.wstring()).c_str());
         std::string expected((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
         expected.erase(std::remove(expected.begin(), expected.end(), '\r'), expected.end()); // git may write CRLF
         AreSame(expected, actual, file.filename().string() + " for " + browser);
      }

      // The HTML of one chapter whose paragraphs are added by fill
      static void Check(const std::wstring& name, const std::function<void(rptChapter&)>& fill, const std::function<void(std::wstring&)>& normalize = [](std::wstring&) {})
      {
         std::map<Browser, std::wstring> htmls;
         for (auto browser : { Browser::IE, Browser::Edge })
         {
            rptReport report(_T("Test")); // the report has the page layout that the chapter uses
            auto* chapter = new rptChapter;
            report << chapter;
            fill(*chapter);

            rptHtmlHelper helper(browser);
            std::wostringstream styles;
            helper.VisitFontLibrary(styles);

            std::wostringstream os;
            rptHtmlChapterVisitor visitor(&os, helper, DPI, DPI);
            chapter->Accept(visitor);
            auto html = os.str();
            normalize(html);
            htmls[browser] = html;

            // the contents that are cloned, and cloned again, are reported like the original
            rptReport copyReport(_T("Test"));
            auto* copy = new rptChapter;
            copyReport << copy;
            copy->SetName(chapter->GetName());
            copy->SetEjectPageBreakBefore(chapter->GetEjectPageBreakBefore());
            for (auto i = chapter->ConstBegin(); i != chapter->ConstEnd(); i++)
            {
               std::unique_ptr<rptParagraph> clone((*i)->CreateClone());
               clone->ClearParent();
               *copy << *clone;
            }
            std::wostringstream copyStream;
            rptHtmlChapterVisitor copyVisitor(&copyStream, helper, DPI, DPI);
            copy->Accept(copyVisitor);
            AreSame(ToUtf8(os.str()), ToUtf8(copyStream.str()), "Clone");
         }
         Compare(name, htmls);
         FailIfRecording();
      }

      static rptParagraph& AddParagraph(rptChapter& chapter)
      {
         auto* para = new rptParagraph;
         chapter << para;
         return *para;
      }

      // An image has to exist: a missing file is a CHECK in the Debug configuration
      struct ImageFile
      {
         ImageFile() { std::ofstream(FileName) << "x"; }
         ~ImageFile() { std::error_code ec; std::filesystem::remove(FileName, ec); }
         static constexpr LPCTSTR FileName = _T("TestHtmlOutput.png");
      };

   public:
      TEST_CLASS_INITIALIZE(InitStyles)
      {
         std::vector<rptStyleName> names;
         rptFontStyleLibrary::Instance()->GetStyleNames(names);
         if (std::find(names.begin(), names.end(), rptStyleManager::GetReportTitleStyle()) == names.end())
            rptStyleManager::InitStyles();
      }

      TEST_METHOD(Text)
      {
         Check(L"Text", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << _T("Plain text") << rptNewLine;
            para << _T("a < b > c & d \"quoted\" <b>not bold</b>") << rptNewLine;
            para << _T("em \x2014 dash, en \x2013 dash, degree \x00B0") << rptNewLine;
            para << _T("") << rptNewLine; // reported as a non-breaking space
            para << rptRcString(_T("No wrapping"), true) << rptNewLine;
            para << rptRcStringLiteral(_T("<b>bold</b>")) << rptRcStringLiteral(_T("")) << rptRcStringLiteral(_T("<i>x</i>"), true) << rptNewLine;
         });
      }

      TEST_METHOD(FontModifiers)
      {
         Check(L"FontModifiers", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << Bold(_T("bold")) << Italic(_T("italic")) << Underline(_T("underline")) << Overline(_T("overline")) << LineThrough(_T("line through"));
            para << Sub2(_T("f"), _T("c")) << Super2(_T("x"), _T("2")) << rptNewLine;
            para << color(Red) << _T("red") << color(Black) << color(Default) << rptNewLine;
            para << new rptRcBgColor(rptRiStyle::Yellow) << _T("on yellow") << new rptRcBgColor(rptRiStyle::Default) << rptNewLine;
            para << RPT_PASS << RPT_FAIL << RPT_NA << rptNewLine;

            // formats that overlap instead of being nested, a format that isn't on, and formats that stay on
            para << bold(ON) << _T("bold ") << color(Red) << _T("bold red ") << bold(OFF) << _T("red ") << color(Blue) << _T("blue") << italic(OFF) << rptNewLine;
            para << subscript(ON) << color(Green) << _T("green subscript") << subscript(OFF) << _T("green") << underline(ON) << _T("green underline");
            AddParagraph(chapter) << _T("Plain text");
         });
      }

      TEST_METHOD(FlowModifiers)
      {
         Check(L"FlowModifiers", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << _T("a") << new rptRcFlowModifier(rptRcFlowModifier::NEW_LINE, 2) << _T("b") << rptTab << _T("c") << rptNewPage << _T("d");
         });
      }

      TEST_METHOD(Numbers)
      {
         Check(L"Numbers", [](rptChapter& chapter)
         {
            using Format = WBFL::System::NumericFormatTool::Format;
            auto& para = AddParagraph(chapter);
            para << Int32(-12) << Int64(123456789012) << Uint32(12) << 1.5 << rptNewLine;
            para << new rptRcInt(7, 3) << _T(" ") << new rptRcInt(-7, 4) << rptNewLine;
            auto* us = new rptRcUnsigned(7);
            us->SetWidth(3);
            para << us << rptNewLine;

            rptRcScalar scalar;
            scalar.SetFormat(Format::Fixed);
            scalar.SetPrecision(3);
            scalar.SetTolerance(0.001);
            for (auto v : { 1.23456, -1.23456, 0.0005, 1234567.0 }) para << scalar.SetValue(v) << rptNewLine;

            rptRcPercentage percent;
            percent.SetFormat(Format::Fixed);
            percent.SetPrecision(1);
            para << percent.SetValue(0.4567) << rptNewLine;

            rptRcSectionScalar section;
            section.SetFormat(Format::Fixed);
            section.SetPrecision(2);
            para << section.SetValue(SectionValue(1.5, 1.5)) << rptNewLine << section.SetValue(SectionValue(1.5, -2.5)) << rptNewLine;
         });
      }

      TEST_METHOD(UnitValues)
      {
         Check(L"UnitValues", [](rptChapter& chapter)
         {
            using Format = WBFL::System::NumericFormatTool::Format;
            auto& para = AddParagraph(chapter);
            para << rptLength2UnitTag(&Measure::Inch2) << _T(" ") << rptStressUnitTag(&Measure::KSI) << _T(" ") << rptPerLengthUnitTag(&Measure::PerMillimeter) << rptNewLine;

            for (bool bTag : { true, false })
            {
               rptLengthUnitValue length(&Measure::Feet, 0.0, bTag);
               length.SetFormat(Format::Fixed);
               length.SetPrecision(2);
               para << length.SetValue(ConvertToSysUnits(10.0, Measure::Feet)) << rptNewLine;
               para << length.SetValue(ConvertToSysUnits(-10.0, Measure::Feet)) << rptNewLine;

               rptLength2UnitValue area(&Measure::Inch2, 0.0, bTag);
               area.SetFormat(Format::Fixed);
               area.SetPrecision(1);
               para << area.SetValue(ConvertToSysUnits(-5.0, Measure::Inch2)) << rptNewLine;

               rptForceSectionValue shear(&Measure::Kip, 0.0, bTag);
               shear.SetFormat(Format::Fixed);
               shear.SetPrecision(1);
               para << shear.SetValue(SectionValue(ConvertToSysUnits(3.0, Measure::Kip), ConvertToSysUnits(3.0, Measure::Kip))) << rptNewLine;
               para << shear.SetValue(SectionValue(ConvertToSysUnits(3.0, Measure::Kip), ConvertToSysUnits(-4.0, Measure::Kip))) << rptNewLine;
            }
         });
      }

      TEST_METHOD(FractionalLengths)
      {
         Check(L"FractionalLengths", [](rptChapter& chapter)
         {
            using Length = rptFormattedLengthUnitValue;
            auto& para = AddParagraph(chapter);
            for (bool bFractionOnly : { false, true })
            {
               for (auto rounding : { Length::RoundOff, Length::RoundUp, Length::RoundDown })
               {
                  Length length(&Measure::Inch, 0.0, true, true, 8, bFractionOnly, rounding);
                  for (auto v : { 0.0, 0.3, 2.25, 2.3, 2.99, 14.7, -2.3 }) para << length.SetValue(ConvertToSysUnits(v, Measure::Inch)) << _T(" | ");
                  para << rptNewLine;
               }
            }
            Length si(&Measure::Millimeter, 0.0, true, false, 8, false, Length::RoundOff);
            si.SetFormat(WBFL::System::NumericFormatTool::Format::Fixed);
            si.SetPrecision(1);
            para << si.SetValue(0.0123) << rptNewLine;
         });
      }

      TEST_METHOD(Stations)
      {
         Check(L"Stations", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << rptRcStation(ConvertToSysUnits(12345.678, Measure::Feet), &WBFL::Units::StationFormats::US) << rptNewLine;
            para << rptRcStation(-1234.5, &WBFL::Units::StationFormats::SI) << rptNewLine;
         });
      }

      TEST_METHOD(Symbols)
      {
         Check(L"Symbols", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (int i = rptRcSymbol::NONE; i <= rptRcSymbol::NBSP; i++)
               para << (Int32)i << _T(" ") << new rptRcSymbol((rptRcSymbol::SymbolType)i) << rptNewLine;
         });
      }

      TEST_METHOD(Images)
      {
         ImageFile image;
         Check(L"Images", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (int align = rptRcImage::Baseline; align <= rptRcImage::Bottom; align++)
               para << rptRcImage(ImageFile::FileName, (rptRcImage::Align)align);
            for (auto flt : { rptRcImage::Left, rptRcImage::Right, rptRcImage::None })
               para << rptRcImage(ImageFile::FileName, rptRcImage::Middle, flt);
            rptRcImage described(ImageFile::FileName);
            described.SetPictureDescription(_T("A picture"));
            para << described;
         });
      }

      TEST_METHOD(Equations)
      {
         ImageFile image;
         Check(L"Equations", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << rptRcEquation(ImageFile::FileName, _T("\\frac{a}{b}")) << rptNewLine;
            para << rptRcEquation(ImageFile::FileName, _T("x < y"), rptRcEquation::DisplayType::Block) << rptNewLine;
         });
      }

      TEST_METHOD(HyperLinks)
      {
         Check(L"HyperLinks", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            para << rptRcHyperTarget(_T("Target")) << rptNewLine;

            rptRcString str(_T("link"));
            rptRcStringLiteral literal(_T("link"));
            rptRcInt i(1);
            rptRcUnsigned u(2);
            rptRcScalar scalar(3.0);
            rptRcPercentage percent(0.04);
            rptRcSectionScalar section(SectionValue(5.0, 5.0));
            rptRcStation station(6.0, &WBFL::Units::StationFormats::SI);
            rptLengthUnitTag tag(&Measure::Feet);
            rptLengthUnitValue value(&Measure::Feet);
            rptLengthSectionValue sectionValue(&Measure::Feet);
            for (rptReportContent* content : std::initializer_list<rptReportContent*>{ &str, &literal, &i, &u, &scalar, &percent, &section, &station, &tag, &value, &sectionValue })
            {
               content->SetHyperLink(_T("Target"));
               para << *content << rptNewLine;
            }
         });
      }

      TEST_METHOD(DateAndTime)
      {
         // the content is the time when it was created: everything is reported in the same minute, or done again
         auto now = std::chrono::system_clock::now();
         auto date = WBFL::System::FormatDate(WBFL::System::GetLocalDate(now));
         Check(L"DateAndTime", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (bool bDate : { true, false })
            {
               for (bool bTime : { true, false })
               {
                  rptRcDateTime dt;
                  dt.EnablePrintDate(bDate);
                  dt.EnablePrintTime(bTime);
                  para << _T("|") << dt << _T("|") << rptNewLine;
               }
            }
         }, [&](std::wstring& html)
         {
            ReplaceAll(html, date, L"[date]");
            html = std::regex_replace(html, std::wregex(L"\\d{1,2}:\\d{2}:\\d{2}( [AaPp][Mm])?"), L"[time]");
         });
      }

      TEST_METHOD(ParagraphsAndHeadings)
      {
         Check(L"ParagraphsAndHeadings", [](rptChapter& chapter)
         {
            chapter.SetName(_T("Chapter name"));
            chapter.SetEjectPageBreakBefore(true);
            for (auto style : { rptStyleManager::GetReportTitleStyle(), rptStyleManager::GetReportSubtitleStyle(), rptStyleManager::GetFootnoteStyle(), rptStyleManager::GetCopyrightStyle() })
            {
               auto* para = new rptParagraph(style);
               *para << _T("Styled");
               chapter << para;
            }
            for (Uint8 level = 1; level <= 6; level++)
            {
               auto* heading = rptStyleManager::CreateHeading(level);
               heading->SetName(_T("Heading name"));
               *heading << _T("Heading ") << level;
               chapter << heading;
            }
            auto* named = new rptParagraph;
            named->SetName(_T("Paragraph \"name\""));
            *named << _T("Named");
            chapter << named;
         });
      }

      static void FillTable(rptRcTable& table, RowIndexType nRows)
      {
         for (RowIndexType row = 0; row < nRows; row++)
         {
            for (ColumnIndexType col = 0; col < table.GetNumberOfColumns(); col++)
               table(row, col) << (Int32)row << _T(",") << (Int32)col;
         }
      }

      TEST_METHOD(Tables)
      {
         Check(L"Tables", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);

            auto* standard = rptStyleManager::CreateDefaultTable(3, _T("Label"));
            FillTable(*standard, 4);
            para << standard << rptNewLine;

            auto* noHeading = rptStyleManager::CreateTableNoHeading(2);
            FillTable(*noHeading, 3);
            para << noHeading << rptNewLine;

            auto* layout = rptStyleManager::CreateLayoutTable(2, _T("Layout"));
            FillTable(*layout, 2);
            para << layout << rptNewLine;

            auto* twoHeaderRows = rptStyleManager::CreateDefaultTable(3);
            twoHeaderRows->SetNumberOfHeaderRows(2);
            twoHeaderRows->SetRowSpan(0, 0, 2);
            twoHeaderRows->SetColumnSpan(0, 1, 2);
            (*twoHeaderRows)(0, 0) << _T("A");
            (*twoHeaderRows)(0, 1) << _T("B");
            (*twoHeaderRows)(1, 1) << _T("B1");
            (*twoHeaderRows)(1, 2) << _T("B2");
            for (RowIndexType row = 2; row < 5; row++)
               for (ColumnIndexType col = 0; col < 3; col++) (*twoHeaderRows)(row, col) << (Int32)row;
            para << twoHeaderRows << rptNewLine;
         });
      }

      TEST_METHOD(TableColumns)
      {
         Check(L"TableColumns", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);

            // more columns than at first, then fewer
            for (RowIndexType nHeaderRows : { 1, 2 })
            {
               for (ColumnIndexType nColumns : { 4, 1 })
               {
                  auto* table = rptStyleManager::CreateDefaultTable(2);
                  table->SetNumberOfHeaderRows(nHeaderRows);
                  table->SetColumnWidth(1, 0.5);
                  table->SetColumnStyle(1, rptStyleManager::GetTableCellStyle(CB_NONE | CJ_LEFT));
                  table->SetStripeRowColumnStyle(1, rptStyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_LEFT));
                  FillTable(*table, 5);
                  table->SetNumberOfColumns(nColumns);
                  for (RowIndexType row = 0; row < 6; row++)
                     (*table)(row, nColumns - 1) << _T(" last");
                  para << table << rptNewLine;
               }
            }

            // columns filled with values
            auto* table = rptStyleManager::CreateDefaultTable(5);
            for (ColumnIndexType col = 0; col < 5; col++) (*table)(0, col) << _T("Heading");
            rptLengthUnitValue length(&Measure::Feet);
            rptLengthSectionValue section(&Measure::Feet);
            rptRcInt integer;
            table->FillColumn(0, length, { 0.3048, -0.6096, 0.9144 });
            table->FillColumn(1, section, { SectionValue(0.3048, 0.6096), SectionValue(0.3048, 0.3048), SectionValue(0.0, -0.3048) });
            table->FillColumn(2, integer, { 1, -2, 3 });
            table->FillColumn(3, std::vector<std::_tstring>{ _T("a"), _T("<b>"), _T("") });
            table->ClearColumnStyle(4);
            for (RowIndexType row = 1; row < 5; row++) (*table)(row, 4) << _T("no style");
            para << table << rptNewLine;

            // no header rows after the table has some
            auto* noHeader = rptStyleManager::CreateDefaultTable(2);
            noHeader->SetNumberOfHeaderRows(0);
            noHeader->SetColumnStyle(1, rptStyleManager::GetTableCellStyle(CB_THIN | CJ_CENTER));
            noHeader->EnableRowStriping(false);
            FillTable(*noHeader, 3);
            para << noHeader << rptNewLine;

            // spans
            auto* spans = rptStyleManager::CreateDefaultTable(4);
            FillTable(*spans, 5);
            spans->SetRowColumnSpan(1, 0, 2, 2);
            spans->SetColumnSpan(3, 1, 3);
            spans->SetRowSpan(1, 3, 2);
            spans->SetRowSpan(4, 0, 3); // past the last row
            para << spans;

            // a table that is only a header, and one without rows
            auto* onlyHeader = rptStyleManager::CreateDefaultTable(2);
            (*onlyHeader)(0, 0) << _T("Heading");
            para << onlyHeader << new rptRcTable(2, 0.0);
         });
      }

      TEST_METHOD(Colors)
      {
         Check(L"Colors", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (int i = rptRiStyle::Default + 1; i <= rptRiStyle::Black; i++)
               para << new rptRcColor((rptRiStyle::FontColor)i) << (Int32)i << rptNewLine;
         });
      }

      TEST_METHOD(CapacityDemandRatios)
      {
         Check(L"CapacityDemandRatios", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            rptCDRatio cdr;
            para << cdr << rptNewLine;
            for (bool bPassed : { true, false })
            {
               for (auto v : { (Float64)CDR_INF, (Float64)CDR_NA, (Float64)CDR_SKIP, (Float64)CDR_LARGE, 1.0, 0.999, 1.234 })
                  para << cdr.SetValue(v, bPassed) << _T(" | ");
               para << rptNewLine;
               for (auto [c, d] : std::initializer_list<std::pair<Float64, Float64>>{ {1., 0.}, {1., -1.}, {0., 1.}, {0., 0.}, {20., 1.}, {1., 1.}, {3., 2.} })
                  para << cdr.SetValue(c, d, bPassed) << _T(" | ");
               para << rptNewLine;
            }
         });
      }

      TEST_METHOD(UnitTagText)
      {
         class Tag : public rptRcUnitTag
         {
         public:
            Tag(const std::_tstring& tag) : m_Tag(tag) {}
            const std::_tstring& AsString() const override { return m_Tag; }
            rptReportContent* CreateClone() const override { return new Tag(m_Tag); }
         private:
            std::_tstring m_Tag;
         };
         Check(L"UnitTagText", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (auto tag : { _T("a^2/b^3 c"), _T("a^b_c"), _T("a_b^c"), _T("a_b c"), _T("a_b/c"), _T("a_b") })
               para << Tag(tag) << rptNewLine;
         });
      }

      TEST_METHOD(TableOptions)
      {
         Check(L"TableOptions", [](rptChapter& chapter)
         {
            auto& para = AddParagraph(chapter);
            for (auto align : { rptRiStyle::LEFT, rptRiStyle::RIGHT, rptRiStyle::CENTER })
            {
               auto* table = new rptRcTable(2, 5.0);
               table->SetAlignment(align);
               table->SetCellPad(0.05);
               table->EnableRowStriping(true);
               table->SetNumberOfStripedRows(2);
               for (Uint32 style = 0; style < 2; style++)
               {
                  table->SetColumnStyle(style, rptStyleManager::GetTableCellStyle(style));
                  table->SetStripeRowColumnStyle(style, rptStyleManager::GetTableStripeRowCellStyle(style));
               }
               table->SetColumnWidth(1, 1.5);
               FillTable(*table, 6);
               (*table)(1, 1).SetFillBackGroundColor(rptRiStyle::Yellow);
               para << table;
            }
            for (int style = rptRiStyle::NOBORDER; style <= rptRiStyle::DOTTED; style++)
            {
               auto* table = new rptRcTable(1, 0.0);
               table->SetOutsideBorderStyle((rptRiStyle::BorderStyle)style);
               table->SetInsideBorderStyle((rptRiStyle::BorderStyle)style);
               FillTable(*table, 2);
               para << table;
            }

            // a table in a cell of a table
            auto* outer = rptStyleManager::CreateLayoutTable(1);
            auto* inner = rptStyleManager::CreateDefaultTable(1, _T("Inner"));
            FillTable(*inner, 2);
            (*outer)(0, 0) << inner;
            para << outer;
         });
      }

      TEST_METHOD(OtherStyleLibrary)
      {
         rptRiStyle style;
         style.SetFontSize(33);
         rptFontStyleLibrary library;
         library.AddNamedStyle(_T("OnlyInThisLibrary"), style);

         rptReport report(_T("Report"));
         auto* para = new rptParagraph(_T("OnlyInThisLibrary"));
         *para << _T("Text");
         auto* chapter = new rptChapter;
         *chapter << para;
         report << chapter;

         std::wostringstream os;
         rptHtmlReportVisitor visitor(&os, DPI, DPI, Browser::Edge, library);
         report.Accept(visitor);
         Assert::IsTrue(os.str().find(L"P.S1 {font-size: 33pt;") != std::wstring::npos);
         Assert::IsTrue(os.str().find(L"<p CLASS = S1>") != std::wstring::npos);
         Assert::IsTrue(os.str().find(L"P.S2") == std::wstring::npos); // no style of the default library
      }

      TEST_METHOD(WholeReport)
      {
         for (bool bNumbers : { false, true })
         {
            std::map<Browser, std::wstring> htmls;
            for (auto browser : { Browser::IE, Browser::Edge })
            {
               rptReport report(bNumbers ? _T("") : _T("Report name")); // the title is the date if there is no name
               report.EnableHeadingNumbers(bNumbers);
               for (int i = 0; i < 2; i++)
               {
                  auto* chapter = new rptChapter(_T("Chapter"));
                  auto* para = new rptParagraph;
                  para->SetName(_T("Paragraph"));
                  *para << _T("Text");
                  *chapter << para;
                  report << chapter;
               }

               std::wostringstream os;
               rptHtmlReportVisitor visitor(&os, DPI, DPI, browser);
               report.Accept(visitor);
               auto html = std::regex_replace(os.str(), std::wregex(L"(WSDOT Engineering Reporter on )[^\"]*"), L"$1[date]");
               html = std::regex_replace(html, std::wregex(L"/\\* TestStyle \\*/\\n[^\\n]*\\n"), L""); // added by TestFontStyleLibrary
               htmls[browser] = html;
            }
            Compare(bNumbers ? L"ReportWithHeadingNumbers" : L"Report", htmls);
         }
         FailIfRecording();
      }
   };
}
