#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

// Tests for the effective prestress (Fpe) accessors of StabilityProblemImp

namespace StabilityUnitTests
{
   TEST_CLASS(TestStabilityProblemFpe)
   {
   public:
      TEST_METHOD(GetFpe_ReturnsValues)
      {
         WBFL::Stability::StabilityProblemImp problem;
         problem.AddFpe(_T("Straight"), 0.0, 100.0, 1.0, 2.0);
         problem.AddFpe(_T("Straight"), 10.0, 200.0, 3.0, 4.0);
         problem.SetFpe(_T("Straight"), 0, 0.0, 120.0, 1.0, 2.0);

         Float64 X, Fpe, Xps, Yps;
         problem.GetFpe(_T("Straight"), 0, &X, &Fpe, &Xps, &Yps);
         Assert::AreEqual(120.0, Fpe);

         problem.GetFpe(_T("Straight"), 5.0, &Fpe, &Xps, &Yps); // interpolated
         Assert::AreEqual(160.0, Fpe, 1.0e-9);
         Assert::AreEqual(2.0, Xps, 1.0e-9);
         Assert::AreEqual(3.0, Yps, 1.0e-9);

         problem.GetFpe(_T("Straight"), -1.0, &Fpe, &Xps, &Yps); // before the first point
         Assert::AreEqual(120.0, Fpe);
         problem.GetFpe(_T("Straight"), 11.0, &Fpe, &Xps, &Yps); // after the last point
         Assert::AreEqual(200.0, Fpe);
      }

      TEST_METHOD(Fpe_UnknownName_Precondition)
      {
         WBFL::Stability::StabilityProblemImp problem;
         problem.AddFpe(_T("Straight"), 0.0, 100.0, 0.0, 0.0);

         Float64 X, Fpe, Xps, Yps;
         auto e1 = ExpectThrow<XProgrammingError>([&] { problem.GetFpe(_T("Harped"), 0, &X, &Fpe, &Xps, &Yps); });
         Assert::IsTrue(e1.GetReasonCode() == XProgrammingError::Reason::NotFound);
         auto e2 = ExpectThrow<XProgrammingError>([&] { problem.GetFpe(_T("Harped"), 0.0, &Fpe, &Xps, &Yps); });
         Assert::IsTrue(e2.GetReasonCode() == XProgrammingError::Reason::NotFound);
         auto e3 = ExpectThrow<XProgrammingError>([&] { problem.SetFpe(_T("Harped"), 0, 0.0, 1.0, 0.0, 0.0); });
         Assert::IsTrue(e3.GetReasonCode() == XProgrammingError::Reason::NotFound);
      }

      TEST_METHOD(GetFpe_IndexPastEnd_Precondition)
      {
         WBFL::Stability::StabilityProblemImp problem;
         problem.AddFpe(_T("Straight"), 0.0, 100.0, 0.0, 0.0);

         Float64 X, Fpe, Xps, Yps;
         auto e = ExpectThrow<XProgrammingError>([&] { problem.GetFpe(_T("Straight"), 1, &X, &Fpe, &Xps, &Yps); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }

      TEST_METHOD(SetFpe_IndexPastEnd_Precondition)
      {
         WBFL::Stability::StabilityProblemImp problem;
         problem.AddFpe(_T("Straight"), 0.0, 100.0, 0.0, 0.0);

         auto e = ExpectThrow<XProgrammingError>([&] { problem.SetFpe(_T("Straight"), 1, 0.0, 200.0, 0.0, 0.0); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }
   };
}
