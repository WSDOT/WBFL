#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;
using WBFL::System::ExpectThrow;

namespace MathUnitTests
{
   TEST_CLASS(TestXFunction)
   {
   public:
      TEST_METHOD(Throw_Undefined_KeepsReasonAndContext)
      {
         auto e = ExpectThrow<XFunction>([] { THROW_FUNCTION(Undefined, {{_T("x"), 2.5}}); });
         Assert::IsTrue(XFunction::Reason::Undefined == e.GetReasonCode());
         Assert::AreEqual(0, (int)e.GetReason());
         const auto* x = e.FindContextValue(_T("x"));
         Assert::IsNotNull(x);
         Assert::AreEqual(std::_tstring(_T("2.5")), *x);
      }

      TEST_METHOD(GetErrorMessage_Undefined_HasReasonText)
      {
         auto e = ExpectThrow<XFunction>([] { THROW_FUNCTION(Undefined); });
         Assert::AreEqual(std::_tstring(_T("The function isn't defined at the evaluation point")), e.GetReasonText());
         Assert::IsTrue(e.GetErrorMessage().find(e.GetReasonText()) != std::_tstring::npos);
      }

      TEST_METHOD(GetReasonText_UnknownReason_ReasonNumber)
      {
         Assert::AreEqual(std::_tstring(_T("reason 99")), XFunction(static_cast<XFunction::Reason>(99), _T("f.cpp"), 1).GetReasonText());
      }

      TEST_METHOD(PolynomialFunction_NoCoefficients_Undefined)
      {
         PolynomialFunction f;
         auto e = ExpectThrow<XFunction>([&] { f.Evaluate(2.0); });
         Assert::IsTrue(XFunction::Reason::Undefined == e.GetReasonCode());
         Assert::AreEqual(std::_tstring(_T("2")), *e.FindContextValue(_T("x")));
      }

      TEST_METHOD(CompositeFunction_OutsideSegments_UndefinedAtX)
      {
         CompositeFunction cf;
         cf.AddFunction(0, 10, LinearFunction(1, 0));
         auto e = ExpectThrow<XFunction>([&] { cf.Evaluate(11.0); });
         Assert::AreEqual(std::_tstring(_T("11")), *e.FindContextValue(_T("x")));
      }

      TEST_METHOD(GenerateLineFunc2dFromPoints_VerticalLine_Undefined)
      {
         auto e = ExpectThrow<XFunction>([] { GenerateLineFunc2dFromPoints(1.0, 0.0, 1.0, 5.0); });
         Assert::IsTrue(XFunction::Reason::Undefined == e.GetReasonCode());
         Assert::AreEqual(std::_tstring(_T("1")), *e.FindContextValue(_T("X1")));
         Assert::AreEqual(std::_tstring(_T("1")), *e.FindContextValue(_T("X2")));
      }

      TEST_METHOD(GenerateLineFunc2dFromPoints_TwoPoints_Line)
      {
         auto f = GenerateLineFunc2dFromPoints(0.0, 1.0, 2.0, 5.0);
         Assert::AreEqual(3.0, f.Evaluate(1.0), 1.0e-12);
      }
   };
}
