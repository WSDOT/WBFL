#include "pch.h"
#include "CppUnitTest.h"

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace ReporterUnitTests
{
	TEST_CLASS(StyleManagerUnitTests)
	{
	public:

		TEST_METHOD(GetReportTitleStyleTest)
		{
			LPCTSTR expectedStyle = _T("ReportTitle");
			Assert::AreEqual(expectedStyle, StyleManager::GetReportTitleStyle());
		}

		TEST_METHOD(GetReportSubtitleStyleTest)
		{
			LPCTSTR expectedStyle = _T("ReportSubtitle");
			Assert::AreEqual(expectedStyle, StyleManager::GetReportSubtitleStyle());
		}

		TEST_METHOD(GetChapterTitleStyleTest)
		{
			LPCTSTR expectedStyle = _T("ChapterTitle");
			Assert::AreEqual(expectedStyle, StyleManager::GetChapterTitleStyle());
		}

		TEST_METHOD(GetHeadingStyleTest)
		{
			LPCTSTR expectedStyle = _T("Heading");
			Assert::AreEqual(expectedStyle, StyleManager::GetHeadingStyle());
		}

		TEST_METHOD(GetSubheadingStyleTest)
		{
			LPCTSTR expectedStyle = _T("Subheading");
			Assert::AreEqual(expectedStyle, StyleManager::GetSubheadingStyle());
		}

		TEST_METHOD(GetTableColumnHeadingStyleTest)
		{
			LPCTSTR expectedStyle = _T("ColumnHeading");
			Assert::AreEqual(expectedStyle, StyleManager::GetTableColumnHeadingStyle());
		}
		TEST_METHOD(CreateHeadingDefaultTest)
		{
			std::unique_ptr<Heading> heading(StyleManager::CreateHeading()); // the caller owns what Create... returns
			Assert::AreEqual((Uint8)1, heading->GetHeadingLevel());
		}

		TEST_METHOD(CreateHeadingTest)
		{
			Uint8 hLevel = 3;
			std::unique_ptr<Heading> heading(StyleManager::CreateHeading(hLevel));
			Assert::IsNotNull(heading.get());
			Assert::AreEqual(hLevel, heading->GetHeadingLevel());
		}

		TEST_METHOD(CreateDefaultTableTest)
		{
			ColumnIndexType numColumns = 5;
			std::_tstring label = _T("Test Table");
			std::unique_ptr<Table> table(StyleManager::CreateDefaultTable(numColumns, label));
			Assert::IsNotNull(table.get());
			Assert::AreEqual(numColumns, table->GetNumberOfColumns());
		}

		TEST_METHOD(CreateTableNoHeadingTest)
		{
			ColumnIndexType numColumns = 4;
			std::_tstring label = _T("No Heading Table");
			std::unique_ptr<Table> table(StyleManager::CreateTableNoHeading(numColumns, label));
			Assert::IsNotNull(table.get());
			Assert::AreEqual(numColumns, table->GetNumberOfColumns());
		}

		TEST_METHOD(CreateLayoutTableTest)
		{
			ColumnIndexType numColumns = 6;
			std::_tstring label = _T("Layout Table");
			std::unique_ptr<Table> table(StyleManager::CreateLayoutTable(numColumns, label));
			Assert::IsNotNull(table.get());
			Assert::AreEqual(numColumns, table->GetNumberOfColumns());
		}

		TEST_METHOD(GetImagePathTest)
		{
			LPCTSTR expectedPath = StyleManager::GetImagePath();
			Assert::IsTrue(expectedPath != nullptr);
		}

		TEST_METHOD(GetReportCoverImageTest)
		{
			LPCTSTR expectedImage = StyleManager::GetReportCoverImage();
			Assert::IsTrue(expectedImage != nullptr);
		}

		TEST_METHOD(GetTableCellStyleTest)
		{
			Uint32 style = CB_NONE | CJ_RIGHT; // No Border, Right Justified
			LPCTSTR expectedStyle = _T("NB-RJ");
			Assert::AreEqual(expectedStyle, StyleManager::GetTableCellStyle(style));
		}

		TEST_METHOD(GetTableStripeRowCellStyleTest)
		{
			Uint32 style = CB_THIN | CJ_LEFT; // Thin Border, Right Justified
			LPCTSTR expectedStyle = _T("SR-TB-LJ");
			Assert::AreEqual(expectedStyle, StyleManager::GetTableStripeRowCellStyle(style));
		}

		TEST_METHOD(GetFootnoteStyleTest)
		{
			LPCTSTR expectedStyle = _T("Footnote");
			Assert::AreEqual(expectedStyle, StyleManager::GetFootnoteStyle());
		}

		TEST_METHOD(GetCopyrightStyleTest)
		{
			LPCTSTR expectedStyle = _T("Copyright");
			Assert::AreEqual(expectedStyle, StyleManager::GetCopyrightStyle());
		}

		TEST_METHOD(GetMaxTableWidthTest)
		{
			Float64 expectedWidth = 7.5;
			Assert::AreEqual(expectedWidth, StyleManager::GetMaxTableWidth());
		}

		TEST_METHOD(ConfigureTableTest)
		{
			auto pTable = std::make_unique<Table>(3, 7.5);
			StyleManager::ConfigureTable(pTable.get());
			Assert::IsTrue(pTable->GetNumberOfColumns() == 3);
		}

		TEST_METHOD(InitStylesTest)
		{
			StyleManager::InitStyles();

			// Test if styles are properly initialized
			Assert::AreEqual(_T("ReportTitle"), StyleManager::GetReportTitleStyle());
			Assert::AreEqual(_T("ReportSubtitle"), StyleManager::GetReportSubtitleStyle());
			Assert::AreEqual(_T("ChapterTitle"), StyleManager::GetChapterTitleStyle());
			Assert::AreEqual(_T("Heading"), StyleManager::GetHeadingStyle());
			Assert::AreEqual(_T("Subheading"), StyleManager::GetSubheadingStyle());

			// Test for table cell styles
			for (int i = 0; i < 6; i++)
			{
				LPCTSTR expectedStyle = StyleManager::GetTableCellStyle(i);
				Assert::IsNotNull(expectedStyle);

				LPCTSTR expectedStripeRowStyle = StyleManager::GetTableStripeRowCellStyle(i);
				Assert::IsNotNull(expectedStripeRowStyle);
			}

			// Test for footnote and copyright styles
			Assert::AreEqual(_T("Footnote"), StyleManager::GetFootnoteStyle());
			Assert::AreEqual(_T("Copyright"), StyleManager::GetCopyrightStyle());

			// Test the font type and size of default style
			FontStyleLibrary* psl = FontStyleLibrary::Instance();
			Style defaultStyle = psl->GetDefaultStyle();
			Assert::AreEqual(9, static_cast<int>(defaultStyle.GetFontSize()));
			Assert::AreEqual(static_cast<int>(Style::SWISS), static_cast<int>(defaultStyle.GetFontType()));

			// Test the alignment and other properties of chapter titles
			Style chapterTitleStyle = psl->GetNamedStyle(StyleManager::GetChapterTitleStyle());
			Assert::AreEqual(13, static_cast<int>(chapterTitleStyle.GetFontSize()));
			Assert::IsTrue(chapterTitleStyle.GetBold());
			Assert::AreEqual(static_cast<int>(Style::LEFT), static_cast<int>(chapterTitleStyle.GetAlignment()));
			Assert::AreEqual(static_cast<int>(Style::Blue), static_cast<int>(chapterTitleStyle.GetColor()));
		}



	};
}
