#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestCompositeFunction)
	{
	public:
		
		TEST_METHOD(Test)
		{
			LinearFunction f1(1, 10.0);
			LinearFunction f2(-1, -10.0);
			CompositeFunction cf;
			cf.AddFunction(0, 10, f1);
			cf.AddFunction(10, 20, f2);

			Assert::AreEqual(10.0, cf.Evaluate(0));
			Assert::AreEqual(20.0, cf.Evaluate(10));
			Assert::AreEqual(-25.0, cf.Evaluate(15));

			Assert::ExpectException<XFunction>([&cf]() {cf.Evaluate(-1); });
			Assert::ExpectException<XFunction>([&cf]() {cf.Evaluate(21); });
		}

      TEST_METHOD(Functions_GetCloneClear)
      {
         CompositeFunction cf;
         cf.AddFunction(10, 20, std::make_unique<LinearFunction>(0.0, 2.0));
         cf.AddFunction(0, 10, LinearFunction(0.0, 1.0)); // sorted by xMin
         Assert::AreEqual((IndexType)2, cf.GetFunctionCount());

         Float64 xMin, xMax;
         const auto& f = cf.GetFunction(1, &xMin, &xMax);
         Assert::AreEqual(10.0, xMin);
         Assert::AreEqual(20.0, xMax);
         Assert::AreEqual(2.0, f->Evaluate(15.0));
         auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { cf.GetFunction(2, &xMin, &xMax); });
         Assert::IsTrue(WBFL::System::XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());

         auto clone = cf.Clone();
         Assert::AreEqual(1.0, clone->Evaluate(5.0));
         Assert::AreEqual(2.0, clone->Evaluate(15.0));

         cf.Clear();
         Assert::AreEqual((IndexType)0, cf.GetFunctionCount());
         Assert::AreEqual(2.0, clone->Evaluate(15.0)); // the clone is independent
      }
	};
}
