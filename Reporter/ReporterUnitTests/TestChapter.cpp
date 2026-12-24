#include "pch.h"
#include "CppUnitTest.h"

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace ReporterUnitTests
{
	TEST_CLASS(ChapterUnitTests)
	{
	public:

		TEST_METHOD(InsertParagraphTest)
		{
			//Use a parameterized constructor

			Chapter chapter(_T("Test Report"), StyleManager::GetHeadingStyle(), PageLayout());
			auto paragraph = std::make_shared<Paragraph>();


			chapter << *paragraph;
			auto it = chapter.Begin();
			Assert::IsTrue(it != chapter.End());
		}

		TEST_METHOD(GetEjectPageBreakBeforeTest)
		{
			Chapter chapter(_T("TestChapter"));
			Assert::IsFalse(chapter.GetEjectPageBreakBefore());
		}

		TEST_METHOD(SetEjectPageBreakBeforeTest)
		{
			Chapter chapter(_T("TestChapter"));
			chapter.SetEjectPageBreakBefore(true);
			Assert::IsTrue(chapter.GetEjectPageBreakBefore());
		}

		TEST_METHOD(GetNameTest)
		{
			Chapter chapter(_T("TestChapter"));
			Assert::AreEqual(_T("TestChapter"), chapter.GetName());
		}

		TEST_METHOD(SetNameTest)
		{
			Chapter chapter(_T("TestChapter"));
			chapter.SetName(_T("NewTestChapter"));
			Assert::AreEqual(_T("NewTestChapter"), chapter.GetName());
		}

		TEST_METHOD(AcceptTest)
		{
			class MockChapterVisitor : public ChapterVisitor
			{
			public:
				bool visited = false;

				void VisitChapter(Chapter* chapter) override
				{
					visited = true;
				}
			};

			MockChapterVisitor mockVisitor;
			Chapter chapter(_T("TestChapter"));
			chapter.Accept(mockVisitor);
			Assert::IsTrue(mockVisitor.visited);
		}

		TEST_METHOD(VisitTest)
		{
			class MockChapterVisitor : public ChapterVisitor
			{
			public:
				bool visited = false;

				void VisitChapter(Chapter* chapter) override
				{
					visited = true;
				}
			};

			Chapter chapter(_T("TestChapter"));
			MockChapterVisitor mockVisitor;
			chapter.Accept(mockVisitor);
			Assert::IsTrue(mockVisitor.visited);
		}


	};
}

