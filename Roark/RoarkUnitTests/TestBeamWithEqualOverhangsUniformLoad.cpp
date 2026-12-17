#include "pch.h"
#include "CppUnitTest.h"
#include "NumericalTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Beams;

namespace RoarkUnitTests
{
	TEST_CLASS(TestBeamWithEqualOverhangsUniformLoad)
	{
	public:
		
		TEST_METHOD(Test)
		{
         BeamWithEqualOverhangsUniformLoad beam1(100, 15, 5, 1);
         Float64 t = 5;
         Assert::AreEqual(62.5, beam1.ComputeMoment(t).Right());
         Assert::AreEqual(25.0, beam1.ComputeShear(t).Right());
         Assert::AreEqual(-500000., beam1.ComputeDeflection(t));
         Assert::AreEqual(49062.5, beam1.ComputeRotation(t));
         t = 15;
         Assert::AreEqual(562.5, beam1.ComputeMoment(t).Right());
         Assert::AreEqual(-175.0, beam1.ComputeShear(t).Right());
         Assert::AreEqual(0., beam1.ComputeDeflection(t));
         Assert::AreEqual(51770.833333, beam1.ComputeRotation(t),0.00001);
         t = 30;
         Assert::AreEqual(-1500., beam1.ComputeMoment(t).Right());
         Assert::AreEqual(-100., beam1.ComputeShear(t).Right());
         Assert::AreEqual(751953.125, beam1.ComputeDeflection(t),0.00001);
         Assert::AreEqual(43333.333333, beam1.ComputeRotation(t),0.00001);
         t = 50;
         Assert::AreEqual(-2500., beam1.ComputeMoment(t).Right());
         Assert::AreEqual(0.0, beam1.ComputeShear(t).Right());
         Assert::AreEqual(1.21862e6, beam1.ComputeDeflection(t), 0.1e6);
         Assert::AreEqual(0., beam1.ComputeRotation(t), 0.00001);
         t = 85;
         Assert::AreEqual(562.5, beam1.ComputeMoment(t).Right());
         Assert::AreEqual(175., beam1.ComputeShear(t).Left());
         Assert::AreEqual(-75., beam1.ComputeShear(t).Right());
         Assert::AreEqual(0., beam1.ComputeDeflection(t), 0.00001);
         Assert::AreEqual(-51770.833333, beam1.ComputeRotation(t), 0.00001);
         t = 99;
         Assert::AreEqual(2.5, beam1.ComputeMoment(t).Right());
         Assert::AreEqual(-5., beam1.ComputeShear(t).Right());
         Assert::AreEqual(-695963.333333, beam1.ComputeDeflection(t), 0.00001);
         Assert::AreEqual(-48959.166667, beam1.ComputeRotation(t), 0.00001);
      }
			TEST_METHOD(Consistency)
		{
			Test_Consistency(BeamWithEqualOverhangsUniformLoad(100, 15, 5, 3), 5 * 100, { 15, 85 }, { 15, 85 });
			Test_Consistency(BeamWithEqualOverhangsUniformLoad(100, 0, -2, 3), -2 * 100, { 0, 100 }, {});
		}

		TEST_METHOD(MatchesUnequalOverhangs)
		{
			BeamWithEqualOverhangsUniformLoad equal(100, 15, 5, 3);
			BeamWithUnequalOverhangsUniformLoad unequal(100, 15, 15, 5, 3);
			Assert::IsTrue(equal.GetReactions() == unequal.GetReactions());
			Assert::AreEqual(unequal.GetRotations().first, equal.GetRotations().first, 1e-9);
			Assert::AreEqual(unequal.GetRotations().second, equal.GetRotations().second, 1e-9);
			for (int i = 0; i <= 100; i++)
			{
				Float64 x = i;
				Assert::AreEqual(unequal.ComputeShear(x).Left(), equal.ComputeShear(x).Left(), 1e-9);
				Assert::AreEqual(unequal.ComputeShear(x).Right(), equal.ComputeShear(x).Right(), 1e-9);
				Assert::AreEqual(unequal.ComputeMoment(x).Left(), equal.ComputeMoment(x).Left(), 1e-9);
				Assert::AreEqual(unequal.ComputeRotation(x), equal.ComputeRotation(x), 1e-6);
				Assert::AreEqual(unequal.ComputeDeflection(x), equal.ComputeDeflection(x), 1e-6);
			}
		}

		TEST_METHOD(Properties)
		{
			BeamWithEqualOverhangsUniformLoad beam(100, 15, 5, 3);
			Assert::AreEqual(15.0, beam.GetOverhang());
			Assert::AreEqual(5.0, beam.GetW());

			beam.SetL(120);
			beam.SetEI(4);
			Assert::AreEqual(120.0, beam.GetL());
			Assert::AreEqual(4.0, beam.GetEI());
			BeamWithEqualOverhangsUniformLoad expected(120, 15, 5, 4);
			Assert::AreEqual(expected.ComputeDeflection(60), beam.ComputeDeflection(60));
		}
};
}
