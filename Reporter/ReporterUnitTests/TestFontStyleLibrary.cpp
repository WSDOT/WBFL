#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace ReporterUnitTests
{

	TEST_CLASS(TestFontStyleLibrary)
	{
	public:
		TEST_METHOD(AddNamedStyleTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();
			Style style;
			bool result = styleLibrary->AddNamedStyle(_T("TestStyle"), style);
			Assert::IsTrue(result);
		}

		TEST_METHOD(GetDefaultStyleTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();
			const Style& style = styleLibrary->GetDefaultStyle();
			Assert::IsNotNull(&style);
		}

		TEST_METHOD(SetHeadingStyleTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();

			// All tests share this library. Put the style back, or other tests' reports depend on the order the tests run in.
			struct RestoreHeadingStyle
			{
				const Style m_Style{ FontStyleLibrary::Instance()->GetHeadingStyle(1) };
				~RestoreHeadingStyle() { FontStyleLibrary::Instance()->SetHeadingStyle(1, m_Style); }
			} restore;

			Style style;
			styleLibrary->SetHeadingStyle(1, style);
			const Style& retrievedStyle = styleLibrary->GetHeadingStyle(1);
			Assert::AreEqual(style.GetFontSize(), retrievedStyle.GetFontSize());
		}

		TEST_METHOD(GetStyleNamesTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();
			std::vector<StyleName> styleNames;
			styleLibrary->GetStyleNames(styleNames);
			Assert::IsTrue(styleNames.size() > 0);
		}

		TEST_METHOD(GetNamedStyleTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();
			const Style& defaultStyle = styleLibrary->GetDefaultStyle();
			const Style& retrievedDefaultStyle = styleLibrary->GetNamedStyle(_T("Default"));
			Assert::AreEqual(defaultStyle.GetFontSize(), retrievedDefaultStyle.GetFontSize());
		}

		TEST_METHOD(GetNamedStyle_UnknownName_Precondition)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();

			auto e = ExpectThrow<XProgrammingError>([&] { styleLibrary->GetNamedStyle(_T("NoSuchStyle")); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(GetNamedStyle_Const_UnknownName_Precondition)
		{
			const FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();

			auto e = ExpectThrow<XProgrammingError>([&] { styleLibrary->GetNamedStyle(_T("NoSuchStyle")); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(GetHeadingStyleTest)
		{
			FontStyleLibrary* styleLibrary = FontStyleLibrary::Instance();
			const Style& headingStyle = styleLibrary->GetHeadingStyle(1);
			Assert::IsNotNull(&headingStyle);
		}
	};

}
