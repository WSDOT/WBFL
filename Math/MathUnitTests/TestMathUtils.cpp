#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
   TEST_CLASS(TestMathUtils)
   {
   public:

      TEST_METHOD(GenerateParabola_VertexAtMidpoint)
      {
         auto p = GenerateParabola(0.0, 2.0, 1.0); // y = -x^2 + 2x
         Assert::AreEqual(0.0, p.Evaluate(0.0));
         Assert::AreEqual(1.0, p.Evaluate(1.0));
         Assert::AreEqual(0.0, p.Evaluate(2.0));

         p = GenerateParabola(0.0, 2.0, 1.0, 0.5); // shifted up by dy
         Assert::AreEqual(0.5, p.Evaluate(0.0));
         Assert::AreEqual(1.5, p.Evaluate(1.0));

         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([] { GenerateParabola(2.0, 0.0, 1.0); }); // Sx must be less than Ex
      }

      TEST_METHOD(GenerateParabola1_SlopeAtLeftEnd)
      {
         auto p = GenerateParabola1(0.0, 0.0, 2.0, 4.0, 0.0); // y = x^2
         Assert::AreEqual(0.0, p.Evaluate(0.0));
         Assert::AreEqual(4.0, p.Evaluate(2.0));
         Assert::AreEqual(1.0, p.Evaluate(1.0));

         p = GenerateParabola1(0.0, 0.0, 1.0, 1.0, 2.0); // y = -x^2 + 2x
         Assert::AreEqual(1.0, p.Evaluate(1.0));
         Assert::AreEqual(0.75, p.Evaluate(0.5));
      }

      TEST_METHOD(GenerateParabola2_SlopeAtRightEnd)
      {
         auto p = GenerateParabola2(0.0, 4.0, 2.0, 0.0, 0.0); // y = (x - 2)^2
         Assert::AreEqual(4.0, p.Evaluate(0.0));
         Assert::AreEqual(0.0, p.Evaluate(2.0));
         Assert::AreEqual(1.0, p.Evaluate(1.0));
      }

      TEST_METHOD(GenerateReverseParabolas_MeetAtTheInflection)
      {
         PolynomialFunction left, right;
         GenerateReverseParabolas(0.0, 0.0, 1.0, 2.0, 2.0, &left, &right);
         Assert::AreEqual(0.0, left.Evaluate(0.0));
         Assert::AreEqual(1.0, left.Evaluate(1.0));
         Assert::AreEqual(1.0, right.Evaluate(1.0));
         Assert::AreEqual(2.0, right.Evaluate(2.0));
      }

      TEST_METHOD(ZeroFunction_IsZeroEverywhere)
      {
         ZeroFunction zero;
         Assert::AreEqual(0.0, zero.Evaluate(-3.0));
         Assert::AreEqual(0.0, zero.Clone()->Evaluate(100.0));
      }
   };
}
