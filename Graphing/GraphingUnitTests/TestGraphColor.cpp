#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;

namespace GraphingUnitTests
{
	TEST_CLASS(TestGraphColor)
	{
	public:
		
		TEST_METHOD(Test)
		{
			GraphColor gc;

			gc.SetHueRange(200, 300);
			gc.SetSaturationRange(0.1, 0.9);
			gc.SetLightnessRange(0.2, 0.8);

			Assert::AreEqual((COLORREF)6703420, gc.GetColor(0));
			Assert::AreEqual((COLORREF)7618111, gc.GetColor(1));
			Assert::AreEqual((COLORREF)13597005, gc.GetColor(10));
			Assert::AreEqual((COLORREF)6442043, gc.GetColor(100));
		}

		TEST_METHOD(RangeWithDecimals)
		{
			// 100*0.29 is a little less than 29
			GraphColor gc;
			gc.SetLightnessRange(0.29, 0.3);
			gc.SetHueRange(0.5, 1.0);
			for (IndexType i = 0; i < 100; i++) gc.GetColor(i);

			// the numbers repeat, including when the index is large
			Assert::AreEqual(gc.GetColor(7), gc.GetColor(7 + 10 * (IndexType)233280));
		}
	};
}
