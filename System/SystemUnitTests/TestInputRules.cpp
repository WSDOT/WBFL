#include "pch.h"
#include "CppUnitTest.h"
#include <System/InputRules.h>
#include <limits>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   TEST_CLASS(TestInputRules)
   {
   public:
      TEST_METHOD(RequirePositive_RefusesZeroAndLess)
      {
         Assert::AreEqual(_T(""), Message(RequirePositive, 0.001));
         Assert::AreEqual(_T("The width must be greater than zero."), Message(RequirePositive, 0.0));
         Assert::AreEqual(_T("The width must be greater than zero."), Message(RequirePositive, -1.0));
      }

      TEST_METHOD(RequireZeroOrMore_RefusesLessThanZero)
      {
         Assert::AreEqual(_T(""), Message(RequireZeroOrMore, 0.0));
         Assert::AreEqual(_T("The width can't be less than zero."), Message(RequireZeroOrMore, -0.001));
      }

      TEST_METHOD(RequireNumber_AcceptsEveryFiniteNumber)
      {
         Assert::AreEqual(_T(""), Message(RequireNumber, -1.0e30));
      }

      TEST_METHOD(ValuesThatArentFinite_BreakEveryRule)
      {
         for (auto value : { std::numeric_limits<Float64>::quiet_NaN(), std::numeric_limits<Float64>::infinity() })
         {
            Assert::AreEqual(_T("The width must be greater than zero."), Message(RequirePositive, value));
            Assert::AreEqual(_T("The width can't be less than zero."), Message(RequireZeroOrMore, value));
            Assert::AreEqual(_T("The width must be a number."), Message(RequireNumber, value));
         }
      }

      TEST_METHOD(Problem_HasTheRuleAndTheContext)
      {
         ValidationReport report;
         RequirePositive(report, -2.0, _T("Test.Width"), _T("The width"), { {_T("span"), 3} });
         const auto& entry = report.GetEntries().front();
         Assert::IsTrue(entry.Severity == ValidationSeverity::Error);
         Assert::AreEqual(_T("Test.Width"), entry.Rule.c_str());
         Assert::AreEqual(_T("span"), entry.Context.front().Name.c_str());
      }

   private:
      using Rule = decltype(&RequirePositive);

      static const TCHAR* Message(Rule rule, Float64 value)
      {
         static std::_tstring message;
         ValidationReport report;
         rule(report, value, _T("Test.Width"), _T("The width"), {});
         message = report.GetEntries().empty() ? _T("") : report.GetEntries().front().Message;
         return message.c_str();
      }
   };
}
