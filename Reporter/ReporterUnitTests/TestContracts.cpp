#include "pch.h"
#include "CppUnitTest.h"

#include <Reporter/Table.h>
#include <Reporter/Text.h>
#include <Reporter/UnitTagT.h>
#include <Reporter/UnitValueT.h>
#include <Reporter/SectionUnitValueT.h>
#include <Reporter/PageLayout.h>
#include <Reporter/HtmlHelper.h>
#include <System/ExpectThrow.h>

#include <sstream>

using namespace WBFL::Reporter;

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
      class CopyableChapter : public Chapter
      {
      public:
         using Chapter::Chapter;
         CopyableChapter(const CopyableChapter& other) : Chapter(other) {}
      };

      static std::wstring Html(Paragraph* para)
      {
         Report report(_T("Test"));
         auto* chapter = new Chapter;
         report << chapter;
         *chapter << para;
         HtmlHelper helper(HtmlHelper::BrowserType::Edge);
         std::wostringstream styles, os;
         helper.VisitFontLibrary(styles);
         HtmlChapterVisitor visitor(&os, helper, 96, 96);
         chapter->Accept(visitor);
         return os.str();
      }

   public:
      TEST_METHOD(TableColumnIndex)
      {
         ExpectPrecondition([] { Table table(0, 1.0); });

         Table table(2, 1.0);
         const auto& ctable = table;
         const std::vector<Float64> reals{ 1.0 };
         const std::vector<Int64> ints{ 1 };
         const std::vector<std::_tstring> strings{ _T("a") };
         const std::vector<WBFL::System::SectionValue> sections{ WBFL::System::SectionValue(1.0, 1.0) };
         LengthUnitValue length(&WBFL::Units::Measure::Feet);
         LengthSectionValue sectionValue(&WBFL::Units::Measure::Feet);
         Integer integer;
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
         Table table(1, 1.0);
         table(1, 0) << _T("a");
         const auto& ctable = table;
         Assert::IsFalse(ctable(1, 0).IsEmpty());
         ExpectPrecondition([&] { ctable(2, 0); });
      }

      TEST_METHOD(StripedRows)
      {
         Table table(1, 1.0);
         ExpectPrecondition([&] { table.SetNumberOfStripedRows(0); });
      }

      TEST_METHOD(RowColumnSpanMakesItsRows)
      {
         Table table(3, 1.0);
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
         auto* para = new Paragraph;
         auto* table = new Table(1, 0.0); // the cells inherit the style of the paragraph that contains the table
         (*table)(0, 0) << _T("Cell");
         table->TableLabel() << _T("Label");
         *para << table;

         Paragraph* copy = para->CreateClone();
         auto html = Html(para); // para is deleted with its report
         Assert::AreEqual(html, Html(copy));
      }

      TEST_METHOD(InsertContent)
      {
         auto text = [](Paragraph& para)
         {
            std::_tstring str;
            for (auto i = para.Begin(); i != para.End(); i++) str += dynamic_cast<Text&>(**i).GetString();
            return str;
         };
         Paragraph para;
         para.InsertContent(0, new Text(_T("b")));
         para.InsertContent(0, new Text(_T("a")));
         para.InsertContent(2, new Text(_T("d")));
         para.InsertContent(2, new Text(_T("c")));
         Assert::AreEqual(std::_tstring(_T("abcd")), text(para));
         ExpectPrecondition([&] { para.InsertContent(5, new Text(_T("e"))); });
         ExpectPrecondition([&] { para.InsertContent(0, nullptr); });
         Assert::AreEqual(std::_tstring(_T("abcd")), text(para));
      }

      TEST_METHOD(InsertChapterAt)
      {
         Report report;
         ExpectPrecondition([&] { report.InsertChapterAt(1, new Chapter); });
         report.InsertChapterAt(0, new Chapter(_T("b")));
         report.InsertChapterAt(0, new Chapter(_T("a")));
         report.InsertChapterAt(2, new Chapter(_T("c")));
         ExpectPrecondition([&] { report.InsertChapterAt(4, new Chapter); });
         std::_tstring names;
         for (auto i = report.Begin(); i != report.End(); i++) names += (*i)->GetName();
         Assert::AreEqual(std::_tstring(_T("abc")), names);
      }

      TEST_METHOD(NullPointers)
      {
         Report report;
         Chapter chapter;
         Paragraph para;
         ExpectPrecondition([&] { report << (Chapter*)nullptr; });
         ExpectPrecondition([&] { report.InsertChapterAt(0, nullptr); });
         ExpectPrecondition([&] { chapter << (Paragraph*)nullptr; });
         ExpectPrecondition([&] { para << (ReportContent*)nullptr; });
      }

      TEST_METHOD(MissingUnit)
      {
         LengthUnitValue value;
         LengthSectionValue section((const WBFL::Units::Length*)nullptr);
         LengthUnitTag tag((const WBFL::Units::Length*)nullptr);
         ExpectPrecondition([&] { value.GetValue(true); });
         ExpectPrecondition([&] { value.GetUnitTag(); });
         ExpectPrecondition([&] { section.GetUnitTag(); });
         ExpectPrecondition([&] { tag.AsString(); });
      }

      TEST_METHOD(MissingParent)
      {
         Paragraph para;
         ExpectPrecondition([&] { para.GetStyleName(); });
         Chapter chapter;
         ExpectPrecondition([&] { chapter.GetPageLayout(); });
         Text str(_T("a"));
         ExpectPrecondition([&] { str.GetHyperTarget(); });
      }
   };
}
