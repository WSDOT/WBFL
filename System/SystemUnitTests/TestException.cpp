#include "pch.h"
#include "CppUnitTest.h"
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace
{
   // An exception class built on XBaseT, as a library would build one
   enum class XTestReason { First, Second };
   class XTest : public XBaseT<XTest, XTestReason>
   {
   public:
      using Reason = XTestReason;
      using XBaseT::XBaseT;
      std::_tstring GetReasonText() const override
      {
         return GetReasonCode() == Reason::First ? _T("the first reason") : _T("the second reason");
      }
   };

   // A class built on XBaseT that derives from another such class (as EAF::XUnwind and PGS::XUnwind will)
   enum class XTestDerivedReason { Alpha, Beta, Gamma };
   class XTestDerived : public XBaseT<XTestDerived, XTestDerivedReason, XTest>
   {
   public:
      using Reason = XTestDerivedReason;
      using XBaseT::XBaseT;
   };

   enum class Color { Red = 3, Green = 7 };
   struct NotStreamable {};
}

namespace SystemUnitTests
{
	TEST_CLASS(TestException)
	{
	public:

		TEST_METHOD(XProgrammingError_DefaultReasonIsGeneral)
		{
			XProgrammingError e;
			Assert::AreEqual((Int32)0, e.GetReason());
			Assert::IsTrue(XProgrammingError::Reason::General == e.GetReasonCode());
		}

		TEST_METHOD(Rethrow_KeepsDynamicType)
		{
			// a handler that catches XBase and rethrows with "throw;" keeps the exception's type and data
			try
			{
				try
				{
					throw XProgrammingError(XProgrammingError::Reason::IndexOutOfRange, _T("i < n"), _T("7 < 5"), _T("Func"), _T("file.cpp"), 10);
				}
				catch (const XBase&)
				{
					throw;
				}
			}
			catch (const XProgrammingError& ex)
			{
				Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == ex.GetReasonCode());
				Assert::AreEqual(_T("i < n"), ex.GetCondition().c_str());
				Assert::AreEqual(_T("7 < 5"), ex.GetValues().c_str());
				Assert::AreEqual(_T("Func"), ex.GetFunction().c_str());
				Assert::AreEqual(_T("file.cpp"), ex.GetFile().c_str());
				Assert::AreEqual((Uint32)10, ex.GetLine());
				return;
			}
			Assert::Fail(_T("the rethrown exception wasn't caught as XProgrammingError"));
		}

		TEST_METHOD(XBase_IsCaughtAsStdException)
		{
			try
			{
				throw XTest(XTest::Reason::Second, _T("file.cpp"), 20);
			}
			catch (const std::exception& e)
			{
				Assert::IsNotNull(dynamic_cast<const XTest*>(&e));
				std::string what(e.what());
				Assert::IsTrue(what.find("the second reason") != std::string::npos);
				Assert::IsTrue(what.find("file.cpp(20)") != std::string::npos);
				return;
			}
			Assert::Fail(_T("not caught as std::exception"));
		}

		TEST_METHOD(What_IsUtf8)
		{
			XTest e(XTest::Reason::First, _T("file.cpp"), 1, { {_T("angle"), std::_tstring(_T("45\u00B0"))} });
			std::string what(e.what());
			Assert::IsTrue(what.find("angle = 45\xC2\xB0") != std::string::npos); // U+00B0 is C2 B0 in UTF-8
		}

		TEST_METHOD(What_IsCachedAndUpdatedWhenContextChanges)
		{
			XTest e(XTest::Reason::First, _T("file.cpp"), 1);
			const char* first = e.what();
			Assert::AreEqual(first, e.what()); // same text, built once
			Assert::IsTrue(std::string(first).find("member") == std::string::npos);
			e.AddContext(_T("member"), 12);
			Assert::IsTrue(std::string(e.what()).find("member = 12") != std::string::npos);
		}

		TEST_METHOD(GetErrorMessage_ReasonContextAndLocation)
		{
			XTest e(XTest::Reason::First, _T("file.cpp"), 42, { {_T("member"), 5}, {_T("joint"), 9} });
			auto msg = e.GetErrorMessage();
			Assert::IsTrue(msg.find(_T("the first reason")) != std::_tstring::npos);
			Assert::IsTrue(msg.find(_T("member = 5")) != std::_tstring::npos);
			Assert::IsTrue(msg.find(_T("joint = 9")) != std::_tstring::npos);
			Assert::IsTrue(msg.find(_T("file.cpp(42)")) != std::_tstring::npos);
		}

		TEST_METHOD(ContextFields_InOrderAndFindable)
		{
			XTest e(XTest::Reason::First, _T("file.cpp"), 1, { {_T("a"), 1}, {_T("b"), 2.5} });
			e.AddContext(_T("c"), std::_tstring(_T("text")));
			const auto& context = e.GetContext();
			Assert::AreEqual((size_t)3, context.size());
			Assert::AreEqual(_T("a"), context[0].Name.c_str());
			Assert::AreEqual(_T("1"), context[0].Value.c_str());
			Assert::AreEqual(_T("2.5"), context[1].Value.c_str());
			Assert::AreEqual(_T("text"), e.FindContextValue(_T("c"))->c_str());
			Assert::IsNull(e.FindContextValue(_T("missing")));
		}

		TEST_METHOD(Cause_KeptAndInMessage)
		{
			try
			{
				try
				{
					throw XTest(XTest::Reason::First, _T("inner.cpp"), 1);
				}
				catch (const XTest&)
				{
					throw XTestDerived(XTestDerived::Reason::Beta, _T("outer.cpp"), 2, {}, std::current_exception());
				}
			}
			catch (const XTestDerived& e)
			{
				Assert::IsTrue((bool)e.GetCause());
				auto msg = e.GetErrorMessage();
				Assert::IsTrue(msg.find(_T("Caused by: ")) != std::_tstring::npos);
				Assert::IsTrue(msg.find(_T("the first reason")) != std::_tstring::npos);
				Assert::IsTrue(msg.find(_T("inner.cpp(1)")) != std::_tstring::npos);

				try
				{
					std::rethrow_exception(e.GetCause());
				}
				catch (const XTest& inner)
				{
					Assert::IsTrue(XTest::Reason::First == inner.GetReasonCode());
				}
				return;
			}
			Assert::Fail(_T("not caught"));
		}

		TEST_METHOD(XBaseT_BaseParameter)
		{
			// a class built on another XBaseT class is caught as its base, and keeps its own reason
			try
			{
				throw XTestDerived(XTestDerived::Reason::Gamma, _T("file.cpp"), 3);
			}
			catch (const XTest& e)
			{
				Assert::IsNotNull(dynamic_cast<const XTestDerived*>(&e));
				Assert::AreEqual((Int32)2, e.GetReason()); // virtual: the most-derived class's reason
				Assert::IsTrue(XTestDerived::Reason::Gamma == static_cast<const XTestDerived&>(e).GetReasonCode());
				Assert::IsTrue(e.GetErrorMessage().find(_T("reason 2")) != std::_tstring::npos); // default reason text
				return;
			}
			Assert::Fail(_T("not caught as the base class"));
		}

		TEST_METHOD(WbflThrow_RecordsFileLineAndContext)
		{
			Uint32 line = 0;
			try
			{
				line = __LINE__; WBFL_THROW(XTest, Second, { {_T("id"), 4} });
			}
			catch (const XTest& e)
			{
				Assert::IsTrue(XTest::Reason::Second == e.GetReasonCode());
				Assert::AreEqual(line, e.GetLine());
				Assert::IsTrue(e.GetFile().find(_T("TestException.cpp")) != std::_tstring::npos);
				Assert::AreEqual(_T("4"), e.FindContextValue(_T("id"))->c_str());
			}

			try
			{
				WBFL_THROW(XTest, First); // no context
			}
			catch (const XTest& e)
			{
				Assert::IsTrue(e.GetContext().empty());
			}
		}

		TEST_METHOD(DescribeException_AllKinds)
		{
			Assert::AreEqual(_T("(no exception)"), XBase::DescribeException(nullptr).c_str());

			auto std_ex = std::make_exception_ptr(std::runtime_error("bad thing"));
			auto msg = XBase::DescribeException(std_ex);
			Assert::IsTrue(msg.find(_T("runtime_error")) != std::_tstring::npos);
			Assert::IsTrue(msg.find(_T("bad thing")) != std::_tstring::npos);

			auto wbfl_ex = std::make_exception_ptr(XTest(XTest::Reason::Second, _T("file.cpp"), 1));
			Assert::IsTrue(XBase::DescribeException(wbfl_ex).find(_T("the second reason")) != std::_tstring::npos);

			auto other = std::make_exception_ptr(42);
			Assert::AreEqual(_T("unknown exception"), XBase::DescribeException(other).c_str());
		}

		TEST_METHOD(ToContextString_Types)
		{
			Assert::AreEqual(_T("true"), ToContextString(true).c_str());
			Assert::AreEqual(_T("false"), ToContextString(false).c_str());
			Assert::AreEqual(_T("nullptr"), ToContextString(nullptr).c_str());
			Assert::AreEqual(_T("-7"), ToContextString(-7).c_str());
			Assert::AreEqual(_T("18446744073709551615"), ToContextString(Uint64_Max).c_str());
			Assert::AreEqual(_T("0.1"), ToContextString(0.1).c_str()); // shortest text that reads back the same
			Assert::AreEqual(_T("7"), ToContextString(Color::Green).c_str());
			Assert::AreEqual(_T("x"), ToContextString(_T('x')).c_str());
			Assert::AreEqual(_T("text"), ToContextString(_T("text")).c_str());
			Assert::AreEqual(_T("text"), ToContextString(std::_tstring(_T("text"))).c_str());
			const int* p = nullptr;
			Assert::AreEqual(_T("nullptr"), ToContextString(p).c_str());
			int i = 0;
			Assert::IsTrue(ToContextString(&i).find(_T("0x")) == 0);
			Assert::AreEqual(_T("{?}"), ToContextString(NotStreamable{}).c_str());
		}

		TEST_METHOD(XStructuredLoad_ReasonsAndDetail)
		{
			XStructuredLoad e(XStructuredLoad::Reason::MissingProperty, _T("file.cpp"), 1);
			e.SetExtendedMessage(_T("loader state"));
			Assert::IsTrue(e.GetErrorMessage().find(_T("A required property is missing")) != std::_tstring::npos);
			Assert::AreEqual(_T("loader state"), e.FindContextValue(_T("detail"))->c_str());

			// the reasons' numbers are fixed: the COM storage wrappers map them
			Assert::AreEqual((Int32)0, XStructuredLoad(XStructuredLoad::Reason::InvalidFileFormat, _T(""), 0).GetReason());
			Assert::AreEqual((Int32)7, XStructuredLoad(XStructuredLoad::Reason::Unspecified, _T(""), 0).GetReason());
			Assert::IsTrue(XStructuredLoad(XStructuredLoad::Reason::BadValue, _T(""), 0).GetErrorMessage().find(_T("value is not valid")) != std::_tstring::npos);
		}

		TEST_METHOD(XStructuredLoad_LocationOfOtherLoaderIsEmpty)
		{
			Assert::IsTrue(XStructuredLoad::LocationOf(42).empty());
			const IStructuredLoad* pLoad = nullptr;
			Assert::IsTrue(XStructuredLoad::LocationOf(pLoad).empty());
		}

		TEST_METHOD(XStructuredSave_Reasons)
		{
			XStructuredSave e(XStructuredSave::Reason::BadWrite, _T("file.cpp"), 1);
			Assert::IsTrue(XStructuredSave::Reason::BadWrite == e.GetReasonCode());
			Assert::IsTrue(e.GetErrorMessage().find(_T("error occurred writing")) != std::_tstring::npos);
		}

		TEST_METHOD(XBase_DefaultMessage)
		{
			class XPlain : public XBase
			{
			public:
				using XBase::XBase;
				using XBase::SetContext;
				Int32 GetReason() const noexcept override { return 42; }
			};
			XPlain e(_T("Test.cpp"), 7);
			e.SetContext({ { _T("girder"), _T("A") } });
			e.SetCause(std::make_exception_ptr(std::runtime_error("disk full")));
			auto message = e.GetErrorMessage();
			for (LPCTSTR text : { _T("number 42"), _T("Test.cpp at line 7"), _T("girder = A"), _T("Caused by: "), _T("disk full") })
				Assert::IsTrue(message.find(text) != std::_tstring::npos, text);
		}

		TEST_METHOD(MessageCantBeBuilt)
		{
			class XBad : public XBase
			{
			public:
				Int32 GetReason() const noexcept override { return 1; }
				std::_tstring GetErrorMessage() const override { throw std::bad_alloc(); } // conformance: the test needs a message that fails for lack of memory
			};
			class XEmpty : public XBad
			{
			public:
				std::_tstring GetErrorMessage() const override { return {}; }
			};
			class NoText : public std::exception
			{
			public:
				const char* what() const noexcept override { return nullptr; }
			};
			Assert::AreEqual("WBFL exception (the message could not be built)", XBad().what());
			Assert::AreEqual("WBFL exception", XEmpty().what());
			Assert::AreEqual(_T("WBFL exception (the message could not be built)"), XBase::DescribeException(std::make_exception_ptr(XBad())).c_str());
			Assert::IsTrue(XBase::DescribeException(std::make_exception_ptr(NoText())).find(_T("(no message)")) != std::_tstring::npos);
		}

		TEST_METHOD(ReasonTexts)
		{
			// every reason has a text of its own
			auto check = [](auto first, auto last, auto text)
			{
				std::set<std::_tstring> texts;
				int n = 0;
				for (int i = (int)first; i <= (int)last; i++, n++) texts.insert(text(static_cast<decltype(first)>(i)));
				Assert::AreEqual((size_t)n, texts.size());
				Assert::IsFalse(texts.contains(_T("")));
			};
			using L = XStructuredLoad::Reason; using S = XStructuredSave::Reason; using P = XProgrammingError::Reason;
			check(L::InvalidFileFormat, (L)((int)L::BadValue + 1), [](L reason) { return XStructuredLoad(reason, _T(""), 0).GetReasonText(); }); // the last one is unknown
			check(P::General, (P)((int)P::NotFound + 1), [](P reason) { return XProgrammingError(reason, _T(""), _T(""), _T(""), _T(""), 0).GetReasonText(); });
			std::set<std::_tstring> saves;
			for (S reason : { S::BadWrite, S::CantInitializeTheParser, S::Unspecified, (S)99 }) saves.insert(XStructuredSave(reason, _T(""), 0).GetReasonText());
			Assert::AreEqual((size_t)4, saves.size());

			XStructuredSave save(S::BadWrite, _T(""), 0), copy(save), other;
			other = copy;
			Assert::IsTrue(other.GetReasonCode() == S::BadWrite);
			XStructuredLoad load;
			load = XStructuredLoad(L::EndOfFile, _T(""), 0);
			Assert::IsTrue(load.GetReasonCode() == L::EndOfFile);
		}

      TEST_METHOD(Exceptions_AreNumberedInTheOrderTheyAreMade_AndACopyKeepsItsNumber)
      {
         const auto before = XBase::GetLastSequence();
         const XProgrammingError first;
         const XProgrammingError second(XProgrammingError::Reason::General, _T("a < b"), _T(""), _T("f"), _T("f.cpp"), 1);
         const XProgrammingError copy(second);

         // other tests don't run at the same time, so the numbers follow each other
         Assert::IsTrue(before < first.GetSequence());
         Assert::IsTrue(first.GetSequence() < second.GetSequence());
         Assert::IsTrue(second.GetSequence() == copy.GetSequence());
         Assert::IsTrue(second.GetSequence() == XBase::GetLastSequence());
         Assert::AreEqual((Uint32)::GetCurrentThreadId(), copy.GetThreadId());
      }
	};
}
