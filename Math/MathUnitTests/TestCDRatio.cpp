#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestCDRatio)
	{
	public:
		
		TEST_METHOD(CDRatio)
		{
			Assert::AreEqual(5.0, CDRatio::Compute(50.0, 10.0));
			Assert::AreEqual(-5.0, CDRatio::Compute(50.0, -10.0));
			Assert::AreEqual(-5.0, CDRatio::Compute(-50.0, 10.0));
		}

		TEST_METHOD(IsCDRatioLess)
		{
			Assert::IsFalse(CDRatio::IsCDRatioLess(CDRatio::Sense::Positive, 50.0, 10.0, 25.0, 10.0));
			Assert::IsTrue(CDRatio::IsCDRatioLess(CDRatio::Sense::Positive, 50.0, 10.0, 250.0, 10.0));

			Assert::IsFalse(CDRatio::IsCDRatioLess(CDRatio::Sense::Negative, 50.0, 10.0, 25.0, 10.0));
			Assert::IsTrue(CDRatio::IsCDRatioLess(CDRatio::Sense::Negative, 50.0, 10.0, 250.0, 10.0));
		}

		TEST_METHOD(MinCDRatio)
		{
			auto [cd,idx] = CDRatio::MinCDRatio(CDRatio::Sense::Positive, 50.0, 10.0, 40.0, 10.0, 30.0, 10.0, 20.0, 10.0);
			Assert::AreEqual(2.0, cd);
			Assert::AreEqual(3, idx);
		}

      TEST_METHOD(Compute_ZeroDemand_Max)
      {
         Assert::AreEqual(DBL_MAX, CDRatio::Compute(50.0, 0.0));
      }

      TEST_METHOD(IsCDRatioLess_EveryCase)
      {
         using enum CDRatio::Sense;
         // both capacities zero: the larger demand wins
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 0.0, 5.0, 0.0, 10.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 0.0, 10.0, 0.0, 5.0));
         Assert::IsTrue(CDRatio::IsCDRatioLess(Negative, 0.0, -5.0, 0.0, -10.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Negative, 0.0, -10.0, 0.0, -5.0));
         // one capacity zero: zero wins
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 0.0, 1.0, 5.0, 1.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 5.0, 1.0, 0.0, 1.0));
         // both demands zero: the smaller capacity wins
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 5.0, 0.0, 10.0, 0.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 10.0, 0.0, 5.0, 0.0));
         Assert::IsTrue(CDRatio::IsCDRatioLess(Negative, -5.0, 0.0, -10.0, 0.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Negative, -10.0, 0.0, -5.0, 0.0));
         // one demand zero: c/0 is infinite
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 5.0, 0.0, 5.0, 1.0));
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 5.0, 1.0, 5.0, 0.0));
         // negative c/d's
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 5.0, 1.0, 5.0, -1.0));  // positive vs negative
         Assert::IsTrue(CDRatio::IsCDRatioLess(Positive, 5.0, -1.0, 5.0, -2.0)); // both negative: -5 < -2.5
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 5.0, -2.0, 5.0, -1.0));
         Assert::IsFalse(CDRatio::IsCDRatioLess(Positive, 5.0, -1.0, 5.0, 1.0)); // negative vs positive
      }

      TEST_METHOD(MinCDRatio_EachCorner)
      {
         using enum CDRatio::Sense;
         auto [cd0, i0] = CDRatio::MinCDRatio(Positive, 10.0, 10.0, 20.0, 10.0, 30.0, 10.0, 40.0, 10.0);
         Assert::AreEqual(1.0, cd0); Assert::AreEqual(0, i0);
         auto [cd1, i1] = CDRatio::MinCDRatio(Positive, 20.0, 10.0, 10.0, 10.0, 30.0, 10.0, 40.0, 10.0);
         Assert::AreEqual(1.0, cd1); Assert::AreEqual(1, i1);
         auto [cd2, i2] = CDRatio::MinCDRatio(Positive, 30.0, 10.0, 40.0, 10.0, 10.0, 10.0, 20.0, 10.0);
         Assert::AreEqual(1.0, cd2); Assert::AreEqual(2, i2);
      }
	};
}
