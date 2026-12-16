#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestBrentsRootFinder)
	{
	public:
		
		TEST_METHOD(Test)
		{
			BrentsRootFinder rf;
			Float64 x1 = rf.FindRootInRange([](Float64 x) {return sin(x); }, -0.1, 0.1, 0.001);
			Assert::IsTrue(IsEqual(x1, 0.0));

			Float64 x2 = rf.FindRootInRange([](Float64 x) {return sin(x); }, M_PI - 0.1, M_PI + 0.1, 0.001);
			Assert::IsTrue(IsEqual(x2, M_PI));

			Float64 x3 = rf.FindRootInRange([](Float64 x) {return cos(x); }, PI_OVER_2 - 0.1, PI_OVER_2 + 0.1, 0.001);
			Assert::IsTrue(IsEqual(x3, PI_OVER_2));
		}

      TEST_METHOD(Interpolates_FewIterations)
      {
         // x^3 - 2x - 5 = 0 at 2.0945514815423265 (Wallis' example). Bisection needs about 40 iterations to get
         // within 1e-12 of it; Brent's interpolation takes far fewer, so 12 is enough.
         BrentsRootFinder rf;
         rf.SetMaxIter(12);
         Float64 x = rf.FindRootInRange([](Float64 x) {return x * x * x - 2 * x - 5; }, 2.0, 3.0, 1.0e-12);
         Assert::AreEqual(2.0945514815423265, x, 1.0e-10);
      }

      TEST_METHOD(EveryKindOfStep)
      {
         // exp(x) - 10 on [0, 10] takes secant and inverse quadratic steps, rejects interpolations that would
         // go too far (bisecting instead), and ends with a minimum step (checked by simulating the algorithm)
         BrentsRootFinder rf;
         Float64 x = rf.FindRootInRange([](Float64 x) {return exp(x) - 10.0; }, 0.0, 10.0, 1.0e-10);
         Assert::AreEqual(log(10.0), x, 1.0e-9);
      }

      TEST_METHOD(FunctionObject)
      {
         BrentsRootFinder rf;
         LinearFunction line(1.0, -2.0);
         Assert::IsTrue(IsEqual(2.0, rf.FindRootInRange(line, 1.0, 3.0, 0.0001), 0.001));
      }
	};
}
