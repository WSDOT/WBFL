#include "pch.h"
#include "CppUnitTest.h"
#include "Reporter\Paragraph.h"

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace ReporterUnitTests
{
	TEST_CLASS(ParagraphUnitTests)
	{
	public:

		TEST_METHOD(InsertContentOperatorTest)
		{
			std::_tostringstream osp;
			osp << "Paragraph 1";
			auto paragraph = Paragraph(osp.str());
			paragraph << TextColor(Style::Bisque);
			auto it = paragraph.Begin();
			Assert::IsTrue(it != paragraph.End());

		}

		TEST_METHOD(InsertContentMethodTest)
		{
			std::_tostringstream osp;
			osp << "Paragraph 1";
			auto paragraph = Paragraph(osp.str());
			paragraph << Integer();
			auto rc = new Integer(5, 5);
			paragraph.InsertContent(1, rc);
			auto it = paragraph.Begin();
			Assert::IsTrue(it != paragraph.End());
		}

		TEST_METHOD(SetNameTest)
		{
			std::_tostringstream osp;
			osp << "Paragraph 1";
			Paragraph paragraph;
			paragraph.SetName(osp.str().c_str());

			Assert::IsTrue(osp.str() == paragraph.GetName());
		}

		TEST_METHOD(IsEmptyTest)
		{
			std::_tostringstream osp;
			osp << "Paragraph 1";
			Paragraph paragraph(osp.str());
			paragraph << TextColor(Style::Azure);

			// Check if the newly created paragraph is not empty
			Assert::IsFalse(paragraph.IsEmpty());

			// Check if an empty paragraph is indeed empty
			Paragraph emptyParagraph;
			Assert::IsTrue(emptyParagraph.IsEmpty());
		}

		TEST_METHOD(CloneParagraphTest)
		{
			std::_tostringstream osp;
			osp << "Paragraph 1";
			Paragraph paragraph(osp.str());
			Integer rc1(1, 1);
			Integer rc2(5, 5);
			Integer rc3(10, 10);
			paragraph << rc1;
			paragraph << rc2;
			paragraph << rc3;

			std::unique_ptr<Paragraph> clonedParagraph(paragraph.CreateClone()); // the caller owns the clone

			// Check if the cloned paragraph has the same name as the original one
			Assert::AreEqual(paragraph.GetName(), clonedParagraph->GetName());

			auto originalIter = paragraph.ConstBegin();
			auto clonedIter = clonedParagraph->ConstBegin();

			// Check if the cloned paragraph has the same content as the original one
			while (originalIter != paragraph.ConstEnd() && clonedIter != clonedParagraph->ConstEnd())
			{
				auto originalIntContent = std::dynamic_pointer_cast<Integer>(*originalIter);
				auto clonedIntContent = std::dynamic_pointer_cast<Integer>(*clonedIter);

				Assert::AreEqual(originalIntContent->GetValue(), clonedIntContent->GetValue());
				Assert::AreEqual(originalIntContent->GetWidth(), clonedIntContent->GetWidth());
				++originalIter;
				++clonedIter;
			}

		}

		class MockParagraphVisitor : public ParagraphVisitor {
		public:
			bool visited = false;

			void VisitParagraph(Paragraph* paragraph) override {
				visited = true;
			}

			void VisitHeading(Heading* heading) override {
				visited = true;
			}
		};

		TEST_METHOD(AcceptTest)
		{
			std::_tostringstream osp;
			osp << "Test Paragraph";
			Paragraph paragraph(osp.str());
			MockParagraphVisitor mockVisitor;
			paragraph.Accept(mockVisitor);

			// Check if the visitor was invoked by the Accept method
			Assert::IsTrue(mockVisitor.visited);
		}

	};

}
	
