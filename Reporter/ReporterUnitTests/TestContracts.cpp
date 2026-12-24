#include "pch.h"
#include "CppUnitTest.h"

#include <Reporter/RcTable.h>
#include <Reporter/RcString.h>
#include <Reporter/RcUnitTagT.h>
#include <Reporter/RcUnitValueT.h>
#include <Reporter/RcSectionValueT.h>
#include <Reporter/PageLayout.h>
#include <Reporter/HtmlHelper.h>
#include <System/ExpectThrow.h>

#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace ReporterUnitTests
{
   /// Wrong arguments, and copies of tables, paragraphs and chapters
   TEST_CLASS(TestContracts)
   {
      template <class F> static void ExpectPrecondition(F&& f) { ExpectThrow<XProgrammingError>(std::forward<F>(f)); }

      // a chapter can only be copied by a derived class
      class CopyableChapter : public rptChapter
      {
      public:
         using rptChapter::rptChapter;
         CopyableChapter(const CopyableChapter& other) : rptChapter(other) {}
      };

      static std::wstring Html(rptParagraph* para)
      {
         rptReport report(_T("Test"));
         auto* chapter = new rptChapter;
         report << chapter;
         *chapter << para;
         rptHtmlHelper helper(rptHtmlHelper::BrowserType::Edge);
         std::wostringstream styles, os;
         helper.VisitFontLibrary(styles);
         rptHtmlChapterVisitor visitor(&os, helper, 96, 96);
         chapter->Accept(visitor);
         return os.str();
      }

   public:
      TEST_METHOD(TableColumnIndex)
      {
         ExpectPrecondition([] { rptRcTable table(0, 1.0); });

         rptRcTable table(2, 1.0);
         const auto& ctable = table;
         const std::vector<Float64> reals{ 1.0 };
         const std::vector<Int64> ints{ 1 };
         const std::vector<std::_tstring> strings{ _T("a") };
         const std::vector<WBFL::System::SectionValue> sections{ WBFL::System::SectionValue(1.0, 1.0) };
         rptLengthUnitValue length(&WBFL::Units::Measure::Feet);
         rptLengthSectionValue sectionValue(&WBFL::Units::Measure::Feet);
         rptRcInt integer;
         RowIndexType rowSpan;
         ColumnIndexType colSpan;
         ExpectPrecondition([&] { table(0, 2); });
         ExpectPrecondition([&] { ctable(0, 2); });
         ExpectPrecondition([&] { table.SetColumnWidth(2, 1.0); });
         ExpectPrecondition([&] { table.SetColumnWidth(0, 0.0); });
         ExpectPrecondition([&] { table.GetColumnWidth(2); });
         ExpectPrecondition([&] { table.SetColumnStyle(2, _T("Default")); });
         ExpectPrecondition([&] { table.SetStripeRowColumnStyle(2, _T("Default")); });
         ExpectPrecondition([&] { table.ClearColumnStyle(2); });
         ExpectPrecondition([&] { table.FillColumn(2, length, reals); });
         ExpectPrecondition([&] { table.FillColumn(2, sectionValue, sections); });
         ExpectPrecondition([&] { table.FillColumn(2, integer, ints); });
         ExpectPrecondition([&] { table.FillColumn(2, strings); });
         ExpectPrecondition([&] { table.SetRowSpan(0, 2, 1); });
         ExpectPrecondition([&] { table.SetColumnSpan(0, 2, 1); });
         ExpectPrecondition([&] { table.SetColumnSpan(0, 1, 2); });
         ExpectPrecondition([&] { table.SetRowColumnSpan(0, 2, 1, 1); });
         ExpectPrecondition([&] { table.SetRowColumnSpan(0, 1, 1, 2); });
         ExpectPrecondition([&] { table.GetCellSpans(0, 2, &rowSpan, &colSpan); });
         ExpectPrecondition([&] { table.SetNumberOfColumns(0); });
         ExpectPrecondition([&] { table.SetCellPad(-1.0); });
      }

      TEST_METHOD(ConstTableRow)
      {
         rptRcTable table(1, 1.0);
         table(1, 0) << _T("a");
         const auto& ctable = table;
         Assert::IsFalse(ctable(1, 0).IsEmpty());
         ExpectPrecondition([&] { ctable(2, 0); });
      }

      TEST_METHOD(StripedRows)
      {
         rptRcTable table(1, 1.0);
         ExpectPrecondition([&] { table.SetNumberOfStripedRows(0); });
      }

      TEST_METHOD(RowColumnSpanMakesItsRows)
      {
         rptRcTable table(3, 1.0);
         table(3, 2) << _T("longer column");
         table.SetRowColumnSpan(1, 0, 3, 3); // the rows of the first two columns don't exist
         Assert::AreEqual((RowIndexType)4, table.GetNumberOfRows());

         RowIndexType rowSpan;
         ColumnIndexType colSpan;
         table.GetCellSpans(1, 0, &rowSpan, &colSpan);
         Assert::AreEqual((RowIndexType)3, rowSpan);
         Assert::AreEqual((ColumnIndexType)3, colSpan);
         for (RowIndexType row = 1; row < 4; row++)
         {
            for (ColumnIndexType col = 0; col < 3; col++)
            {
               if (row == 1 && col == 0) continue;
               table.GetCellSpans(row, col, &rowSpan, &colSpan);
               Assert::AreEqual((ColumnIndexType)SKIP_CELL, colSpan);
            }
         }
      }

      TEST_METHOD(CopiedChapter)
      {
         CopyableChapter chapter;
         chapter.SetEjectPageBreakBefore(true);
         CopyableChapter copy(chapter);
         Assert::IsNull(copy.GetName());
         Assert::IsTrue(copy.GetEjectPageBreakBefore());

         chapter.SetName(_T("Name"));
         CopyableChapter named(chapter);
         Assert::AreEqual(_T("Name"), named.GetName());
      }

      TEST_METHOD(CopiedParagraphWithTable)
      {
         auto* para = new rptParagraph;
         auto* table = new rptRcTable(1, 0.0); // the cells inherit the style of the paragraph that contains the table
         (*table)(0, 0) << _T("Cell");
         table->TableLabel() << _T("Label");
         *para << table;

         rptParagraph* copy = para->CreateClone();
         auto html = Html(para); // para is deleted with its report
         Assert::AreEqual(html, Html(copy));
      }

      TEST_METHOD(InsertContent)
      {
         auto text = [](rptParagraph& para)
         {
            std::_tstring str;
            for (auto i = para.Begin(); i != para.End(); i++) str += dynamic_cast<rptRcString&>(**i).GetString();
            return str;
         };
         rptParagraph para;
         para.InsertContent(0, new rptRcString(_T("b")));
         para.InsertContent(0, new rptRcString(_T("a")));
         para.InsertContent(2, new rptRcString(_T("d")));
         para.InsertContent(2, new rptRcString(_T("c")));
         Assert::AreEqual(std::_tstring(_T("abcd")), text(para));
         ExpectPrecondition([&] { para.InsertContent(5, new rptRcString(_T("e"))); });
         ExpectPrecondition([&] { para.InsertContent(0, nullptr); });
         Assert::AreEqual(std::_tstring(_T("abcd")), text(para));
      }

      TEST_METHOD(InsertChapterAt)
      {
         rptReport report;
         ExpectPrecondition([&] { report.InsertChapterAt(1, new rptChapter); });
         report.InsertChapterAt(0, new rptChapter(_T("b")));
         report.InsertChapterAt(0, new rptChapter(_T("a")));
         report.InsertChapterAt(2, new rptChapter(_T("c")));
         ExpectPrecondition([&] { report.InsertChapterAt(4, new rptChapter); });
         std::_tstring names;
         for (auto i = report.Begin(); i != report.End(); i++) names += (*i)->GetName();
         Assert::AreEqual(std::_tstring(_T("abc")), names);
      }

      TEST_METHOD(NullPointers)
      {
         rptReport report;
         rptChapter chapter;
         rptParagraph para;
         ExpectPrecondition([&] { report << (rptChapter*)nullptr; });
         ExpectPrecondition([&] { report.InsertChapterAt(0, nullptr); });
         ExpectPrecondition([&] { chapter << (rptParagraph*)nullptr; });
         ExpectPrecondition([&] { para << (rptReportContent*)nullptr; });
      }

      TEST_METHOD(MissingUnit)
      {
         rptLengthUnitValue value;
         rptLengthSectionValue section((const WBFL::Units::Length*)nullptr);
         rptLengthUnitTag tag((const WBFL::Units::Length*)nullptr);
         ExpectPrecondition([&] { value.GetValue(true); });
         ExpectPrecondition([&] { value.GetUnitTag(); });
         ExpectPrecondition([&] { section.GetUnitTag(); });
         ExpectPrecondition([&] { tag.AsString(); });
      }

      TEST_METHOD(MissingParent)
      {
         rptParagraph para;
         ExpectPrecondition([&] { para.GetStyleName(); });
         rptChapter chapter;
         ExpectPrecondition([&] { chapter.GetPageLayout(); });
         rptRcString str(_T("a"));
         ExpectPrecondition([&] { str.GetHyperTarget(); });
      }
   };
}
