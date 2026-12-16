#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;
using WBFL::System::ExpectThrow;

namespace
{
   const auto noRoot = [](Float64 x) { return x * x + 1.0; };  // never crosses zero
   const auto linear = [](Float64 x) { return x - 0.3; };        // root at 0.3
   const auto undefined = [](Float64 x) -> Float64 { THROW_FUNCTION(Undefined, {{_T("x"), x}}); };

   // checks the reason and that the range is in the context
   void CheckRangeFailure(const XRootFinder& e, XRootFinder::Reason reason)
   {
      Assert::IsTrue(reason == e.GetReasonCode());
      Assert::IsNotNull(e.FindContextValue(_T("a")));
      Assert::IsNotNull(e.FindContextValue(_T("b")));
   }

   // FindRootInRange of a finder whose function can't be evaluated: RootNotPresent, with the XFunction as the cause
   void CheckRootNotPresent(const RootFinder& finder)
   {
      auto e = ExpectThrow<XRootFinder>([&] { finder.FindRootInRange(std::function<Float64(Float64)>(undefined), 0.0, 1.0, 1.0e-9); });
      CheckRangeFailure(e, XRootFinder::Reason::RootNotPresent);
      Assert::IsTrue(e.GetCause() != nullptr);
      Assert::ExpectException<XFunction>([&] { std::rethrow_exception(e.GetCause()); });
   }
}

namespace MathUnitTests
{
   TEST_CLASS(TestXRootFinder)
   {
   public:
      TEST_METHOD(GetReasonText_EveryReason)
      {
         Assert::AreEqual(std::_tstring(_T("The function can't be evaluated in the range, so there is no root there")), XRootFinder(XRootFinder::Reason::RootNotPresent, _T("f.cpp"), 1).GetReasonText());
         Assert::AreEqual(std::_tstring(_T("The range doesn't bracket a root")), XRootFinder(XRootFinder::Reason::BracketFailed, _T("f.cpp"), 1).GetReasonText());
         Assert::AreEqual(std::_tstring(_T("No root was found in the maximum number of iterations")), XRootFinder(XRootFinder::Reason::MaxIterExceeded, _T("f.cpp"), 1).GetReasonText());
      }

      TEST_METHOD(GetReasonText_UnknownReason_ReasonNumber)
      {
         Assert::AreEqual(std::_tstring(_T("reason 99")), XRootFinder(static_cast<XRootFinder::Reason>(99), _T("f.cpp"), 1).GetReasonText());
      }

      TEST_METHOD(Bisection_NoSignChange_BracketFailed)
      {
         BisectionRootFinder finder;
         auto e = ExpectThrow<XRootFinder>([&] { finder.FindRootInRange(std::function<Float64(Float64)>(noRoot), 0.0, 1.0, 1.0e-9); });
         CheckRangeFailure(e, XRootFinder::Reason::BracketFailed);
         Assert::AreEqual(std::_tstring(_T("0")), *e.FindContextValue(_T("a")));
         Assert::AreEqual(std::_tstring(_T("1")), *e.FindContextValue(_T("b")));
      }

      TEST_METHOD(Brents_NoSignChange_BracketFailed)
      {
         BrentsRootFinder finder;
         auto e = ExpectThrow<XRootFinder>([&] { finder.FindRootInRange(std::function<Float64(Float64)>(noRoot), 0.0, 1.0, 1.0e-9); });
         CheckRangeFailure(e, XRootFinder::Reason::BracketFailed);
      }

      TEST_METHOD(Bisection_FunctionUndefined_RootNotPresentWithCause)
      {
         CheckRootNotPresent(BisectionRootFinder());
      }

      TEST_METHOD(Brents_FunctionUndefined_RootNotPresentWithCause)
      {
         CheckRootNotPresent(BrentsRootFinder());
      }

      TEST_METHOD(Bisection_NoIterations_MaxIterExceeded)
      {
         BisectionRootFinder finder;
         finder.SetMaxIter(0);
         auto e = ExpectThrow<XRootFinder>([&] { finder.FindRootInRange(std::function<Float64(Float64)>(linear), 0.0, 1.0, 1.0e-9); });
         CheckRangeFailure(e, XRootFinder::Reason::MaxIterExceeded);
      }

      TEST_METHOD(Brents_NoIterations_MaxIterExceeded)
      {
         BrentsRootFinder finder;
         finder.SetMaxIter(0);
         auto e = ExpectThrow<XRootFinder>([&] { finder.FindRootInRange(std::function<Float64(Float64)>(linear), 0.0, 1.0, 1.0e-9); });
         CheckRangeFailure(e, XRootFinder::Reason::MaxIterExceeded);
      }

      TEST_METHOD(FindRoot_NoRoot_BracketFailedWithLastRange)
      {
         BrentsRootFinder finder;
         auto e = ExpectThrow<XRootFinder>([&] { finder.FindRoot(std::function<Float64(Float64)>(noRoot), 0.0, 1.0e-9); });
         Assert::IsTrue(XRootFinder::Reason::BracketFailed == e.GetReasonCode());
         Assert::IsNotNull(e.FindContextValue(_T("x0")));
         Assert::IsNotNull(e.FindContextValue(_T("x1")));
      }
   };
}
