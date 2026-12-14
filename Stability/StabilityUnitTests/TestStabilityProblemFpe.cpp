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
      TEST_METHOD(GetFpe_UnknownName_ReturnsFalse)
      {
         WBFL::Stability::StabilityProblemImp problem;
         problem.AddFpe(_T("Straight"), 0.0, 100.0, 0.0, 0.0);

         Float64 X, Fpe, Xps, Yps;
         Assert::IsFalse(problem.GetFpe(_T("Harped"), 0, &X, &Fpe, &Xps, &Yps));
         Assert::IsTrue(problem.GetFpe(_T("Straight"), 0, &X, &Fpe, &Xps, &Yps));
         Assert::AreEqual(100.0, Fpe);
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
