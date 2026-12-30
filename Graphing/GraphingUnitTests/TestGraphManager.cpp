#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <tuple>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GraphingUnitTests
{
	namespace // each test file has its own TestGB; at namespace scope the two would break the one-definition rule
	{
	class TestGB : public GraphBuilder
	{
	public:
		GraphBuilder::GraphBuilder;

		virtual int InitializeGraphController(CWnd* pParent, UINT nID) override { return 0; };
		virtual void DrawGraph(CWnd* pGraphWnd, CDC* pDC) override { };
		virtual std::unique_ptr<GraphBuilder> Clone() const override { return std::make_unique<TestGB>(*this); }
	};
	}

	TEST_CLASS(TestGraphManager)
	{
	public:
		
		TEST_METHOD(Test)
		{
			GraphManager mgr;
			mgr.SortByName(false);

			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Gamma"))));
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Beta"))));
			Assert::AreEqual((IndexType)3, mgr.GetGraphBuilderCount());

			Assert::IsFalse(mgr.AddGraphBuilder(TestGB(_T("Alpha")))); // one named Alpha is already being managed
			Assert::AreEqual((IndexType)3, mgr.GetGraphBuilderCount());

			std::vector<std::_tstring> unsorted{_T("Alpha"), _T("Gamma"), _T("Beta")};
			Assert::IsTrue(unsorted == mgr.GetGraphNames());

			mgr.SortByName(true);
			std::vector<std::_tstring> sorted{_T("Alpha"), _T("Beta"), _T("Gamma")};
			Assert::IsTrue(sorted == mgr.GetGraphNames());

			Assert::IsNull(mgr.RemoveGraphBuilder(_T("Junk")).get());
			Assert::AreEqual((IndexType)3, mgr.GetGraphBuilderCount());
			Assert::IsNotNull(mgr.RemoveGraphBuilder(_T("Alpha")).get());
			Assert::AreEqual((IndexType)2, mgr.GetGraphBuilderCount());

			mgr.ClearAll();
			Assert::AreEqual((IndexType)0, mgr.GetGraphBuilderCount());
		}

		TEST_METHOD(GetGraphBuilder_IndexPastEnd_Precondition)
		{
			GraphManager mgr;
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));

			auto e = ExpectThrow<XProgrammingError>([&] { mgr.GetGraphBuilder((IndexType)1); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
		}

		TEST_METHOD(GetGraphBuilder_UnknownName_Precondition)
		{
			GraphManager mgr;
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));

			auto e = ExpectThrow<XProgrammingError>([&] { mgr.GetGraphBuilder(_T("Junk")); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(GetMenuBitmap_UnknownName_Precondition)
		{
			GraphManager mgr;
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));

			auto e = ExpectThrow<XProgrammingError>([&] { mgr.GetMenuBitmap(_T("Junk")); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(RemoveGraphBuilder_IndexPastEnd_Precondition)
		{
			GraphManager mgr;
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));

			auto e = ExpectThrow<XProgrammingError>([&] { mgr.RemoveGraphBuilder((IndexType)1); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
			Assert::AreEqual((IndexType)1, mgr.GetGraphBuilderCount());
		}

		TEST_METHOD(GetAndRemove)
		{
			GraphManager mgr;
			Assert::IsTrue(mgr.SortByName());
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Beta"))));
			Assert::IsTrue(mgr.AddGraphBuilder(TestGB(_T("Alpha"))));
			Assert::AreEqual(_T("Alpha"), mgr.GetGraphBuilder((IndexType)0).GetName().c_str());
			Assert::AreEqual(_T("Beta"), mgr.GetGraphBuilder(_T("Beta")).GetName().c_str());
			Assert::IsNull(mgr.GetMenuBitmap(_T("Beta")));

			auto builder = mgr.RemoveGraphBuilder((IndexType)0);
			Assert::AreEqual(_T("Alpha"), builder->GetName().c_str());
			Assert::AreEqual((IndexType)1, mgr.GetGraphBuilderCount());

			auto e = ExpectThrow<XProgrammingError>([&] { std::ignore = mgr.AddGraphBuilder(std::unique_ptr<GraphBuilder>()); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NullArgument);
		}
	};
}
