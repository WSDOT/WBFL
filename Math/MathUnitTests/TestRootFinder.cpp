#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestRootFinder)
	{
	public:
		
		TEST_METHOD(Test)
		{
			// RootFinder is an abstract class. Use BisectionRootFinder as an implementation
			BisectionRootFinder rf;
			Float64 x1 = rf.FindRoot([](Float64 x) {return sin(x); }, 3*PI_OVER_2 + 0.1, 0.001);
			Assert::IsTrue(IsEqual(x1, TWO_PI, 0.001));
		}

      TEST_METHOD(FindRoot_FunctionObject)
      {
         BisectionRootFinder rf;
         LinearFunction line(1.0, -2.0);
         Assert::AreEqual(2.0, rf.FindRoot(line, 1.5, 1.0e-6), 1.0e-6);
      }

      // FindRoot brackets the root by starting at [x, 1.6x] and expanding the end with the smaller value
      // by 1.6 times the width. Each of these roots is exactly at a point the bracketing evaluates.
      TEST_METHOD(FindRoot_RootAtStart)
      {
         BisectionRootFinder rf;
         Assert::AreEqual(1.0, rf.FindRoot([](Float64 x) {return x - 1.0; }, 1.0, 1.0e-6));
      }

      TEST_METHOD(FindRoot_RootAtSecondPoint)
      {
         BisectionRootFinder rf;
         Assert::AreEqual(0.8, rf.FindRoot([](Float64 x) {return x - 0.8; }, 0.5, 1.0e-6), 1.0e-12);
      }

      TEST_METHOD(FindRoot_RootFoundExpandingLeft)
      {
         // [1, 1.6]: |f(1)| < |f(1.6)|, so the left end moves to 1 - 1.6*0.6 = 0.04
         BisectionRootFinder rf;
         Assert::AreEqual(0.04, rf.FindRoot([](Float64 x) {return x - 0.04; }, 1.0, 1.0e-6), 1.0e-6);
      }

      TEST_METHOD(FindRoot_RootFoundExpandingRight)
      {
         // [1, 1.6]: |f(1.6)| < |f(1)|, so the right end moves to 1.6 + 1.6*0.6 = 2.56
         BisectionRootFinder rf;
         Assert::AreEqual(2.56, rf.FindRoot([](Float64 x) {return x - 2.56; }, 1.0, 1.0e-6), 1.0e-6);
      }
	};
}
