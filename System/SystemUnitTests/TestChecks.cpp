#include "pch.h"
#include "CppUnitTest.h"
#include <System\Logger.h>
#include <limits>
#include <memory>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

// Note: in a Debug build run under the debugger ("Debug Tests"), every failed precondition breaks into
// the debugger before it throws (see devdocs "Error Handling"). Continue to let the test go on.

namespace
{
   // Runs f, which must fail a precondition, and returns the exception
   template <class F>
   XProgrammingError ExpectPrecondition(F&& f)
   {
      try
      {
         f();
      }
      catch (const XProgrammingError& e)
      {
         return e;
      }
      Assert::Fail(_T("The precondition didn't fail"));
      return XProgrammingError();
   }

   void GetItem(const std::vector<int>& items, size_t idx)
   {
      PRECONDITION(idx < items.size());
   }

   void UseIndex(IndexType index, IndexType count)
   {
      PRECONDITION_INDEX(index, count);
   }

   void UseSignedIndex(int index, size_t count)
   {
      PRECONDITION_INDEX(index, count);
   }

   void UseValue(Float64 value, Float64 lo, Float64 hi)
   {
      PRECONDITION_RANGE(value, lo, hi);
   }

   int g_Evaluations = 0;
   int Count(int value) { g_Evaluations++; return value; }
}

namespace SystemUnitTests
{
	TEST_CLASS(TestChecks)
	{
	public:

		TEST_METHOD(Precondition_Passes)
		{
			std::vector<int> items{ 1, 2, 3 };
			GetItem(items, 0);
			GetItem(items, 2);
		}

		TEST_METHOD(Precondition_CapturesConditionValuesAndFunction)
		{
			std::vector<int> items{ 1, 2, 3, 4, 5 };
			auto e = ExpectPrecondition([&] { GetItem(items, 7); });
			Assert::IsTrue(XProgrammingError::Reason::General == e.GetReasonCode());
			Assert::AreEqual(_T("idx < items.size()"), e.GetCondition().c_str());
			Assert::AreEqual(_T("7 < 5"), e.GetValues().c_str());
			Assert::IsTrue(e.GetFunction().find(_T("GetItem")) != std::_tstring::npos);
			Assert::IsTrue(e.GetFile().find(_T("TestChecks.cpp")) != std::_tstring::npos);
			Assert::IsTrue(0 < e.GetLine());
			Assert::IsTrue(e.GetErrorMessage().find(_T("idx < items.size() failed: 7 < 5")) != std::_tstring::npos);
		}

		TEST_METHOD(Precondition_AllComparisonOperators)
		{
			int a = 2, b = 3;
			Assert::AreEqual(_T("2 == 3"), ExpectPrecondition([&] { PRECONDITION(a == b); }).GetValues().c_str());
			Assert::AreEqual(_T("2 != 2"), ExpectPrecondition([&] { PRECONDITION(a != a); }).GetValues().c_str());
			Assert::AreEqual(_T("3 < 2"), ExpectPrecondition([&] { PRECONDITION(b < a); }).GetValues().c_str());
			Assert::AreEqual(_T("2 > 3"), ExpectPrecondition([&] { PRECONDITION(a > b); }).GetValues().c_str());
			Assert::AreEqual(_T("3 <= 2"), ExpectPrecondition([&] { PRECONDITION(b <= a); }).GetValues().c_str());
			Assert::AreEqual(_T("2 >= 3"), ExpectPrecondition([&] { PRECONDITION(a >= b); }).GetValues().c_str());
			Assert::AreEqual(_T("2 & 1"), ExpectPrecondition([&] { PRECONDITION(a & 1); }).GetValues().c_str());
			PRECONDITION(a == 2);
			PRECONDITION(a != b);
			PRECONDITION(a < b);
			PRECONDITION(b > a);
			PRECONDITION(a <= a);
			PRECONDITION(a >= a);
			PRECONDITION(b & 1);
			PRECONDITION(a | 0);
			PRECONDITION(a ^ b);
		}

		TEST_METHOD(Precondition_ArithmeticIsEvaluatedFirst)
		{
			int a = 2, b = 3;
			PRECONDITION(a + b == 5);
			Assert::AreEqual(_T("6 < 5"), ExpectPrecondition([&] { PRECONDITION(a * b < 5); }).GetValues().c_str());
		}

		TEST_METHOD(Precondition_UnaryConditions)
		{
			bool flag = false;
			auto e = ExpectPrecondition([&] { PRECONDITION(flag); });
			Assert::AreEqual(_T("flag"), e.GetCondition().c_str());
			Assert::AreEqual(_T(""), e.GetValues().c_str()); // "false" adds nothing

			e = ExpectPrecondition([&] { PRECONDITION(!flag == false); });
			Assert::AreEqual(_T("true == false"), e.GetValues().c_str());

			int* p = nullptr;
			e = ExpectPrecondition([&] { PRECONDITION(p); });
			Assert::AreEqual(_T("nullptr"), e.GetValues().c_str());

			int i = 0;
			p = &i;
			PRECONDITION(p);
			PRECONDITION(!flag);
		}

		TEST_METHOD(Precondition_PointerComparedWithZeroOrNull)
		{
			int i = 0;
			int* p = &i;
			int* q = nullptr;
			PRECONDITION(p != 0);
			PRECONDITION(p != NULL);
			PRECONDITION(p != nullptr);
			PRECONDITION(q == 0);
			PRECONDITION(0 == q);
			PRECONDITION(0 != p);
			ExpectPrecondition([&] { PRECONDITION(q != 0); });
			ExpectPrecondition([&] { PRECONDITION(p == NULL); });

			auto sp = std::make_shared<int>(1);
			PRECONDITION(sp != nullptr);
			PRECONDITION(sp);
		}

		TEST_METHOD(Precondition_CompoundInExtraParentheses)
		{
			int* p = nullptr;
			// short-circuiting is kept: *p isn't evaluated
			auto e = ExpectPrecondition([&] { PRECONDITION((p != nullptr && *p == 1)); });
			Assert::AreEqual(_T("(p != nullptr && *p == 1)"), e.GetCondition().c_str());
			Assert::AreEqual(_T(""), e.GetValues().c_str());

			int a = 1;
			PRECONDITION((a == 0 || a == 1));
		}

		TEST_METHOD(Precondition_Ternary)
		{
			int start = 1, end = 5;
			PRECONDITION(0 <= end ? start <= end : true);
			end = 0;
			ExpectPrecondition([&] { PRECONDITION(0 <= end ? start <= end : true); });
		}

		TEST_METHOD(Precondition_OperandsEvaluatedOnce)
		{
			g_Evaluations = 0;
			PRECONDITION(Count(1) < Count(2));
			Assert::AreEqual(2, g_Evaluations);

			g_Evaluations = 0;
			ExpectPrecondition([] { PRECONDITION(Count(3) < Count(2)); });
			Assert::AreEqual(2, g_Evaluations);

			g_Evaluations = 0;
			PRECONDITION_INDEX(Count(1), Count(2));
			PRECONDITION_RANGE(Count(1), Count(0), Count(2));
			PRECONDITION_NOT_NULL(Count(1));
			PRECONDITION_FOUND(Count(1), Count(4));
			Assert::AreEqual(2 + 3 + 1 + 1, g_Evaluations); // the key isn't evaluated when the item is found
		}

		TEST_METHOD(Precondition_SignedUnsignedComparison)
		{
			// compares as written; the values are the caller's
			int i = -1;
			unsigned int u = 1;
			auto e = ExpectPrecondition([&] { PRECONDITION(i < u); }); // -1 converts to a large unsigned value, as in plain C++
			Assert::AreEqual(_T("-1 < 1"), e.GetValues().c_str());
		}

		TEST_METHOD(Precondition_FloatingPointValues)
		{
			Float64 x = 0.1, y = 0.3;
			auto e = ExpectPrecondition([&] { PRECONDITION(y < x); });
			Assert::AreEqual(_T("0.3 < 0.1"), e.GetValues().c_str());
		}

		TEST_METHOD(PreconditionX_UsesItsText)
		{
			auto e = ExpectPrecondition([] { PRECONDITIONX(false, _T("Libraries must have unique id names")); });
			Assert::IsTrue(XProgrammingError::Reason::General == e.GetReasonCode());
			Assert::AreEqual(_T("Libraries must have unique id names"), e.GetCondition().c_str());
			PRECONDITIONX(true, _T("not thrown"));
		}

		TEST_METHOD(PreconditionIndex_Boundaries)
		{
			UseIndex(0, 5);
			UseIndex(4, 5);

			auto e = ExpectPrecondition([] { UseIndex(5, 5); });
			Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
			Assert::AreEqual(_T("index 5 is out of range 0..4"), e.GetValues().c_str());
			Assert::AreEqual(_T("0 <= index < count"), e.GetCondition().c_str());
			Assert::AreEqual(_T("5"), e.FindContextValue(_T("index"))->c_str());
			Assert::AreEqual(_T("5"), e.FindContextValue(_T("count"))->c_str());
			Assert::IsTrue(e.GetFunction().find(_T("UseIndex")) != std::_tstring::npos);

			e = ExpectPrecondition([] { UseIndex(0, 0); });
			Assert::AreEqual(_T("index 0, but the collection is empty"), e.GetValues().c_str());

			e = ExpectPrecondition([] { UseIndex(INVALID_INDEX, 5); });
			Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
		}

		TEST_METHOD(PreconditionIndex_NegativeSignedIndex)
		{
			UseSignedIndex(0, 1);
			auto e = ExpectPrecondition([] { UseSignedIndex(-1, 5); }); // a plain -1 < 5u would pass
			Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
			Assert::AreEqual(_T("-1"), e.FindContextValue(_T("index"))->c_str());
		}

		TEST_METHOD(PreconditionRange_Boundaries)
		{
			UseValue(0.0, 0.0, 1.0);
			UseValue(0.5, 0.0, 1.0);
			UseValue(1.0, 0.0, 1.0);

			auto e = ExpectPrecondition([] { UseValue(-0.001, 0.0, 1.0); });
			Assert::IsTrue(XProgrammingError::Reason::OutOfRange == e.GetReasonCode());
			Assert::AreEqual(_T("value -0.001 is outside the range 0..1"), e.GetValues().c_str());
			Assert::AreEqual(_T("lo <= value <= hi"), e.GetCondition().c_str());
			Assert::AreEqual(_T("-0.001"), e.FindContextValue(_T("value"))->c_str());
			Assert::AreEqual(_T("0"), e.FindContextValue(_T("min"))->c_str());
			Assert::AreEqual(_T("1"), e.FindContextValue(_T("max"))->c_str());

			ExpectPrecondition([] { UseValue(1.001, 0.0, 1.0); });
			ExpectPrecondition([] { UseValue(std::numeric_limits<Float64>::quiet_NaN(), 0.0, 1.0); });
		}

		TEST_METHOD(PreconditionRange_Integers)
		{
			int heading = 6;
			PRECONDITION_RANGE(heading, 1, 6);
			heading = 7;
			auto e = ExpectPrecondition([&] { PRECONDITION_RANGE(heading, 1, 6); });
			Assert::AreEqual(_T("value 7 is outside the range 1..6"), e.GetValues().c_str());

			size_t index = 0;
			PRECONDITION_RANGE(index, 0, 3); // signed bounds, unsigned value
			int negative = -1;
			ExpectPrecondition([&] { PRECONDITION_RANGE(negative, 0, size_t(3)); }); // a plain comparison would convert -1 to a large unsigned value
		}

		TEST_METHOD(PreconditionNotNull)
		{
			int i = 0;
			int* p = &i;
			PRECONDITION_NOT_NULL(p);
			auto up = std::make_unique<int>(1);
			PRECONDITION_NOT_NULL(up);

			int* q = nullptr;
			auto e = ExpectPrecondition([&] { PRECONDITION_NOT_NULL(q); });
			Assert::IsTrue(XProgrammingError::Reason::NullArgument == e.GetReasonCode());
			Assert::AreEqual(_T("q != nullptr"), e.GetCondition().c_str());
			Assert::AreEqual(_T("q"), e.FindContextValue(_T("argument"))->c_str());

			std::unique_ptr<int> empty;
			e = ExpectPrecondition([&] { PRECONDITION_NOT_NULL(empty); });
			Assert::IsTrue(XProgrammingError::Reason::NullArgument == e.GetReasonCode());
		}

		TEST_METHOD(PreconditionFound)
		{
			std::_tstring name(_T("Girder A"));
			const int* found = nullptr;
			auto e = ExpectPrecondition([&] { PRECONDITION_FOUND(found, name); });
			Assert::IsTrue(XProgrammingError::Reason::NotFound == e.GetReasonCode());
			Assert::AreEqual(_T("Girder A"), e.FindContextValue(_T("key"))->c_str());
			Assert::AreEqual(_T("name = Girder A wasn't found"), e.GetValues().c_str());

			int i = 0;
			found = &i;
			PRECONDITION_FOUND(found, name);
		}

		TEST_METHOD(Precondition_IsAStatement)
		{
			// the macros are single statements, so they work in an unbraced if/else
			int a = 1;
			if (a == 1)
				PRECONDITION(a == 1);
			else
				PRECONDITION_INDEX(a, 2);
		}

		TEST_METHOD(PreconditionDialog_OffByDefault)
		{
			Assert::IsFalse(WBFL::Debug::Checks::IsPreconditionDialogEnabled());
			WBFL::Debug::Checks::EnablePreconditionDialog(true);
			Assert::IsTrue(WBFL::Debug::Checks::IsPreconditionDialogEnabled());
			WBFL::Debug::Checks::EnablePreconditionDialog(false);
			Assert::IsFalse(WBFL::Debug::Checks::IsPreconditionDialogEnabled());
		}

		TEST_METHOD(Check_LogsAndDoesNotThrow)
		{
			std::ostringstream log;
			auto* old = WBFL::System::Logger::SetOutput(&log);
			auto oldVerbosity = WBFL::System::Logger::Verbosity();
			WBFL::System::Logger::Verbosity(WBFL::System::Logger::Severity::Debug);

			CHECK(1 == 2); // doesn't throw in any build

			WBFL::System::Logger::Verbosity(oldVerbosity);
			WBFL::System::Logger::SetOutput(old);

#if defined _DEBUG
			Assert::IsTrue(log.str().find("[Check] 1 == 2 failed") != std::string::npos);
#else
			Assert::IsTrue(log.str().empty()); // CHECK is compiled out of Release builds
#endif
		}

		TEST_METHOD(DebuggerBreak_OffInTheseTests)
		{
			using WBFL::Debug::Checks;
			Assert::IsFalse(Checks::IsDebuggerBreakEnabled()); // see pch.cpp
		}

#if defined _DEBUG
		TEST_METHOD(PreconditionDialog_ReportsThroughTheRuntime)
		{
			// send the C++ runtime's report to a function instead of a dialog
			using WBFL::Debug::Checks;
			static std::wstring report;
			report.clear();
			auto hook = [](int, wchar_t* message, int* result) -> int { report = message; *result = 0; return TRUE; };
			_CrtSetReportHookW2(_CRT_RPTHOOK_INSTALL, hook);
			Checks::EnablePreconditionDialog(true);
			ExpectPrecondition([] { PRECONDITION(1 == 2); });
			Checks::EnablePreconditionDialog(false);
			_CrtSetReportHookW2(_CRT_RPTHOOK_REMOVE, hook);
			Assert::IsTrue(report.find(L"[Precondition]") != std::wstring::npos);
			Assert::IsTrue(report.find(L"1 == 2") != std::wstring::npos);
		}
#endif

		// std::max and std::min return a reference to one of their arguments. If that is a temporary, it only lives until the end
		// of the expression, so the macros must use their arguments in the expression that evaluates them.
		// Perishable says when it is used too late: its value is out of every range once it is destroyed.
		struct Perishable
		{
			explicit Perishable(int v) : Value(v) {}
			~Perishable() { Value = -999; }
			volatile int Value; // volatile, so the compiler can't leave out the last assignment
			operator int() const { return Value; }
		};
		static const Perishable& SameObject(const Perishable& p) { return p; }

		TEST_METHOD(ReferencesToTemporaries_AreUsedWhileTheyLive)
		{
			PRECONDITION_INDEX(1, SameObject(Perishable(2)));
			PRECONDITION_INDEX(SameObject(Perishable(1)), 2);
			PRECONDITION_RANGE(SameObject(Perishable(1)), 0, 2);
			PRECONDITION_RANGE(1, 0, SameObject(Perishable(2)));

			ExpectPrecondition([] { PRECONDITION_RANGE(1, SameObject(Perishable(2)), 3); });
			auto e = ExpectPrecondition([] { PRECONDITION_INDEX(2, SameObject(Perishable(2))); });
			Assert::IsTrue(WBFL::System::XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
		}
	};
}
