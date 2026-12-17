#include "pch.h"
#include "CppUnitTest.h"
#include "NumericalTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Beams;

namespace RoarkUnitTests
{
	TEST_CLASS(TestPPIntermediateCouple)
	{
	public:
		
		TEST_METHOD(Test)
		{
			// Don't run this test with the concentrated moment anywhere but the ends of the girder.
			// The numerical integration routine can't handle the discontinuity in the moment diagram
			// caused by the concentrated load.
			// Test_Numerical(PPIntermediateCouple(10,5,10,1));
			Test_Numerical(PPIntermediateCouple(10, 0, 10, 1));
			Test_Numerical(PPIntermediateCouple(10, 10, 10, 1));
		}
			TEST_METHOD(Consistency)
		{
			Test_Consistency(PPIntermediateCouple(5, 3, 10, 2), 0, { 0, 10 }, { 3 });
			Test_Consistency(PPIntermediateCouple(5, 0, 10, 2), 0, { 0, 10 }, { 0 });
			Test_Consistency(PPIntermediateCouple(-5, 10, 10, 2), 0, { 0, 10 }, { 10 });
		}

		TEST_METHOD(Values)
		{
			// a counterclockwise couple: the moment steps down by Mo at the couple
			PPIntermediateCouple beam(5, 3, 10, 1);
			auto [Ra, Rb] = beam.GetReactions();
			Assert::AreEqual(0.5, Ra);
			Assert::AreEqual(-0.5, Rb);
			Assert::IsTrue(WBFL::System::SectionValue(0.0, 0.5) == beam.ComputeShear(0));
			Assert::IsTrue(WBFL::System::SectionValue(0.5, 0.0) == beam.ComputeShear(10));
			Assert::IsTrue(WBFL::System::SectionValue(1.5, -3.5) == beam.ComputeMoment(3));
			Assert::IsTrue(WBFL::System::SectionValue(0.0, -5.0) == PPIntermediateCouple(5, 0, 10, 1).ComputeMoment(0));
			Assert::IsTrue(WBFL::System::SectionValue(5.0, 0.0) == PPIntermediateCouple(5, 10, 10, 1).ComputeMoment(10));
			// y = Mo*x^3/(6L) + (Mo*L/3 + Mo*a^2/(2L) - Mo*a)*x at x = a
			Assert::AreEqual(5 * 27. / 60 + (50. / 3 + 45. / 20 - 15) * 3, beam.ComputeDeflection(3), 1e-12);
		}

		TEST_METHOD(Properties)
		{
			PPIntermediateCouple beam(5, 3, 10, 1);
			Assert::AreEqual(3.0, beam.GetLa());
			Assert::AreEqual(5.0, beam.GetMo());
			beam.SetLa(4);
			beam.SetMo(-2);
			beam.SetL(12);
			Assert::AreEqual(4.0, beam.GetLa());
			Assert::AreEqual(-2.0, beam.GetMo());
			PPIntermediateCouple expected(-2, 4, 12, 1);
			Assert::AreEqual(expected.ComputeDeflection(5), beam.ComputeDeflection(5));
			Assert::IsTrue(expected.ComputeMoment(4) == beam.ComputeMoment(4));
		}
};
}
