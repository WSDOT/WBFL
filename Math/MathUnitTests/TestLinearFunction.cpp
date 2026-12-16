#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestLinearFunction)
	{
	public:
		
		TEST_METHOD(Test)
		{
			LinearFunction fn(0.5, 10.0);
			Assert::AreEqual(0.5, fn.GetSlope());
			Assert::AreEqual(10.0, fn.GetYIntercept());
			Assert::AreEqual(10.0, fn.Evaluate(0.0));
			Assert::AreEqual(15.0, fn.Evaluate(10));
		}

      TEST_METHOD(SettersCopyAndClone)
      {
         LinearFunction fn;
         Assert::AreEqual(0.0, fn.Evaluate(5.0));
         fn.SetSlope(2.0);
         fn.SetYIntercept(1.0);
         Assert::AreEqual(11.0, fn.Evaluate(5.0));

         LinearFunction copy;
         copy = fn;
         Assert::AreEqual(11.0, copy.Evaluate(5.0));
         Assert::AreEqual(11.0, fn.Clone()->Evaluate(5.0));
      }
	};
}
