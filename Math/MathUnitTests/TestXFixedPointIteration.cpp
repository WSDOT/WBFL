#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;
using WBFL::System::ExpectThrow;

namespace MathUnitTests
{
   TEST_CLASS(TestXFixedPointIteration)
   {
   public:
      TEST_METHOD(Throw_MaxIterExceeded_KeepsLastAsValueAndContext)
      {
         auto e = ExpectThrow<XFixedPointIteration>([] { THROW_FIXEDPOINTITERATION(MaxIterExceeded, 999.999); });
         Assert::IsTrue(XFixedPointIteration::Reason::MaxIterExceeded == e.GetReasonCode());
         Assert::AreEqual(999.999, e.GetLast());
         Assert::AreEqual(std::_tstring(_T("999.999")), *e.FindContextValue(_T("last")));
      }

      TEST_METHOD(GetErrorMessage_MaxIterExceeded_HasReasonText)
      {
         auto e = ExpectThrow<XFixedPointIteration>([] { THROW_FIXEDPOINTITERATION(MaxIterExceeded, 1.0); });
         Assert::AreEqual(std::_tstring(_T("The iteration didn't converge in the maximum number of iterations")), e.GetReasonText());
         Assert::IsTrue(e.GetErrorMessage().find(e.GetReasonText()) != std::_tstring::npos);
      }

      TEST_METHOD(GetReasonText_UnknownReason_ReasonNumber)
      {
         Assert::AreEqual(std::_tstring(_T("reason 99")), XFixedPointIteration(static_cast<XFixedPointIteration::Reason>(99), 0.0, _T("f.cpp"), 1).GetReasonText());
      }

      TEST_METHOD(Solve_NoConvergence_LastIsTheLastIterate)
      {
         // x -> 2x + 1 diverges: from 0 the iterates are 1, 3, 7; with 3 iterations the last is 7
         FixedPointIteration fpi;
         auto e = ExpectThrow<XFixedPointIteration>([&] { fpi.Solve(std::function<Float64(Float64)>([](Float64 x) { return 2 * x + 1; }), 0.0, 1.0e-9, 3); });
         Assert::AreEqual(7.0, e.GetLast());
      }
   };
}
