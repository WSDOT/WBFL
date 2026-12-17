#include "pch.h"
#include "CppUnitTest.h"
#include "NumericalTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Beams;

namespace RoarkUnitTests
{
	TEST_CLASS(TestCompositeBeam)
	{
	public:
		
		TEST_METHOD(Test)
		{
			CompositeBeam beam(100,1000);
			Assert::AreEqual((IndexType)0, beam.GetBeamCount());

			PPPartialUniformLoad beam1(0, 100, 10, 100, 1000);
			beam.AddBeam(beam1);
			Assert::AreEqual((IndexType)1, beam.GetBeamCount());
			beam.AddBeam(beam1);
			Assert::AreEqual((IndexType)2, beam.GetBeamCount());

			Assert::AreEqual(2 * beam1.ComputeShear(25.0).Left(), beam.ComputeShear(25.0).Left());
			Assert::AreEqual(2 * beam1.ComputeMoment(25.0).Left(), beam.ComputeMoment(25.0).Left());
			Assert::AreEqual(2 * beam1.ComputeRotation(25.0), beam.ComputeRotation(25.0));
			Assert::AreEqual(2 * beam1.ComputeDeflection(25.0), beam.ComputeDeflection(25.0));

			Assert::IsNotNull(beam.GetBeam(0).get());
			Assert::IsNotNull(beam.GetBeam(1).get());

			auto clone = beam.CreateClone();
			Assert::IsNotNull(clone.get());

			Assert::AreEqual(beam.GetReactions().first, clone->GetReactions().first);
			Assert::AreEqual(beam.GetReactions().second, clone->GetReactions().second);

			Assert::AreEqual(beam.GetMoments().first, clone->GetMoments().first);
			Assert::AreEqual(beam.GetMoments().second, clone->GetMoments().second);

			Assert::AreEqual(beam.GetRotations().first, clone->GetRotations().first);
			Assert::AreEqual(beam.GetRotations().second, clone->GetRotations().second);

			Assert::AreEqual(beam.GetDeflections().first, clone->GetDeflections().first);
			Assert::AreEqual(beam.GetDeflections().second, clone->GetDeflections().second);

			beam.RemoveAllBeams();
			Assert::AreEqual((IndexType)0, beam.GetBeamCount());
		}
			TEST_METHOD(Consistency)
		{
			CompositeBeam beam(10, 2);
			beam.AddBeam(PPIntermediateLoad(-10, 3, 10, 2));
			beam.AddBeam(PPPartialUniformLoad(2, 6, -10, 10, 2));
			beam.AddBeam(PPIntermediateCouple(5, 7, 10, 2));
			Test_Consistency(beam, -10 - 40, { 0, 10 }, { 2, 3, 6, 7 });
		}

		TEST_METHOD(CopyAndProperties)
		{
			CompositeBeam empty;
			Assert::AreEqual(1.0, empty.GetL());
			Assert::AreEqual(1.0, empty.GetEI());
			Assert::AreEqual((IndexType)0, empty.GetBeamCount());

			CompositeBeam beam(10, 2);
			beam.AddBeam(PPIntermediateLoad(-10, 3, 10, 2));
			beam.SetL(10); // its beams have this length and stiffness
			beam.SetEI(2);

			CompositeBeam copy(beam);
			Assert::AreEqual((IndexType)1, copy.GetBeamCount());
			Assert::AreEqual(beam.ComputeDeflection(5), copy.ComputeDeflection(5));

			empty = beam;
			Assert::AreEqual(10.0, empty.GetL());
			Assert::AreEqual(2.0, empty.GetEI());
			Assert::AreEqual(beam.ComputeDeflection(5), empty.ComputeDeflection(5));
		}
};
}
