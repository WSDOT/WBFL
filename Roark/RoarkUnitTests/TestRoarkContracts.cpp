#include "pch.h"
#include "CppUnitTest.h"
#include <System/XProgrammingError.h>
#include <MathEx.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Beams;

namespace RoarkUnitTests
{
	// A beam changed with its setters gives the same results as a beam built with the final values
	static void AssertSameResults(const RoarkBeam& expected, const RoarkBeam& actual)
	{
		auto [Ra, Rb] = expected.GetReactions();
		auto [ra, rb] = actual.GetReactions();
		Assert::IsTrue(IsEqual(Ra, ra));
		Assert::IsTrue(IsEqual(Rb, rb));
		Float64 L = expected.GetL();
		for (int i = 0; i <= 10; i++)
		{
			Float64 x = i * L / 10;
			Assert::IsTrue(IsEqual(expected.ComputeShear(x).Left(), actual.ComputeShear(x).Left()));
			Assert::IsTrue(IsEqual(expected.ComputeShear(x).Right(), actual.ComputeShear(x).Right()));
			Assert::IsTrue(IsEqual(expected.ComputeMoment(x).Left(), actual.ComputeMoment(x).Left()));
			Assert::IsTrue(IsEqual(expected.ComputeMoment(x).Right(), actual.ComputeMoment(x).Right()));
			Assert::IsTrue(IsEqual(expected.ComputeRotation(x), actual.ComputeRotation(x)));
			Assert::IsTrue(IsEqual(expected.ComputeDeflection(x), actual.ComputeDeflection(x)));
		}
	}

	template <class F>
	static void ExpectPrecondition(F f)
	{
		Assert::ExpectException<WBFL::System::XProgrammingError>(f);
	}

	TEST_CLASS(TestRoarkContracts)
	{
	public:
		TEST_METHOD(PartialUniformLoad_Setters_MatchANewBeam)
		{
			PPPartialUniformLoad expected(2.0, 6.0, -10.0, 10.0, 1.0);

			PPPartialUniformLoad beam(1.0, 3.0, -5.0, 10.0, 1.0);
			beam.SetLa(2.0);
			beam.SetLb(6.0);
			beam.SetW(-10.0);
			Assert::AreEqual(2.0, beam.GetLa());
			Assert::AreEqual(6.0, beam.GetLb());
			Assert::AreEqual(-10.0, beam.GetW());
			AssertSameResults(expected, beam);

			// the load per unit length is kept when the loaded length changes
			PPPartialUniformLoad other(1.0, 3.0, -10.0, 10.0, 1.0);
			other.SetLb(6.0);
			other.SetLa(2.0);
			AssertSameResults(expected, other);
		}

		TEST_METHOD(PartialUniformLoad_ZeroLength_HasNoLoad)
		{
			PPPartialUniformLoad beam(4.0, 4.0, -10.0, 10.0, 1.0);
			Assert::AreEqual(-10.0, beam.GetW());
			auto [Ra, Rb] = beam.GetReactions();
			Assert::AreEqual(0.0, Ra);
			Assert::AreEqual(0.0, Rb);
			Assert::AreEqual(0.0, beam.ComputeDeflection(5.0));
		}

		TEST_METHOD(IntermediateLoad_SetLa_MatchesANewBeam)
		{
			PPIntermediateLoad expected(-10.0, 7.0, 10.0, 1.0);
			PPIntermediateLoad beam(-10.0, 2.0, 10.0, 1.0);
			beam.SetLa(7.0);
			Assert::AreEqual(3.0, beam.GetLb());
			AssertSameResults(expected, beam);

			// a longer beam moves the right end away from the load
			beam.SetL(12.0);
			Assert::AreEqual(5.0, beam.GetLb());
			AssertSameResults(PPIntermediateLoad(-10.0, 7.0, 12.0, 1.0), beam);
		}

		TEST_METHOD(LoadOffTheBeam_IsAPrecondition)
		{
			ExpectPrecondition([] { PPIntermediateLoad(-10.0, 11.0, 10.0, 1.0); });
			ExpectPrecondition([] { PPIntermediateLoad(-10.0, -1.0, 10.0, 1.0); });
			ExpectPrecondition([] { PPIntermediateCouple(5.0, 11.0, 10.0, 1.0); });
			ExpectPrecondition([] { PPPartialUniformLoad(-1.0, 3.0, -10.0, 10.0, 1.0); });
			ExpectPrecondition([] { PPPartialUniformLoad(5.0, 3.0, -10.0, 10.0, 1.0); });
			ExpectPrecondition([] { PPPartialUniformLoad(5.0, 11.0, -10.0, 10.0, 1.0); });

			PPIntermediateLoad load(-10.0, 2.0, 10.0, 1.0);
			ExpectPrecondition([&load] { load.SetLa(10.5); });
			PPIntermediateCouple couple(5.0, 2.0, 10.0, 1.0);
			ExpectPrecondition([&couple] { couple.SetLa(-0.5); });
			PPPartialUniformLoad partial(2.0, 6.0, -10.0, 10.0, 1.0);
			ExpectPrecondition([&partial] { partial.SetLa(7.0); }); // past the end of the load
			ExpectPrecondition([&partial] { partial.SetLb(1.0); }); // before the start of the load
			ExpectPrecondition([&partial] { partial.SetLb(11.0); });
		}

		TEST_METHOD(ShorterBeam_MustKeepItsLoads)
		{
			PPIntermediateLoad load(-10.0, 8.0, 10.0, 1.0);
			ExpectPrecondition([&load] { load.SetL(7.0); });
			PPIntermediateCouple couple(5.0, 8.0, 10.0, 1.0);
			ExpectPrecondition([&couple] { couple.SetL(7.0); });
			PPPartialUniformLoad partial(2.0, 8.0, -10.0, 10.0, 1.0);
			ExpectPrecondition([&partial] { partial.SetL(7.0); });
			BeamWithEqualOverhangsUniformLoad equal(10.0, 3.0, 1.0, 1.0);
			ExpectPrecondition([&equal] { equal.SetL(6.0); });
			BeamWithUnequalOverhangsUniformLoad unequal(10.0, 3.0, 2.0, 1.0, 1.0);
			ExpectPrecondition([&unequal] { unequal.SetL(5.0); });

			// a failed SetL leaves the beam unchanged
			Assert::AreEqual(10.0, load.GetL());
			load.SetL(8.0); // the load at the right end is still on the beam
			Assert::AreEqual(0.0, load.GetLb());
		}

		TEST_METHOD(PointOffTheBeam_IsAPrecondition)
		{
			PPIntermediateLoad load(-10.0, 2.0, 10.0, 1.0);
			PPIntermediateCouple couple(5.0, 2.0, 10.0, 1.0);
			PPPartialUniformLoad partial(2.0, 6.0, -10.0, 10.0, 1.0);
			for (const RoarkBeam* beam : std::initializer_list<const RoarkBeam*>{ &load, &couple, &partial })
			{
				ExpectPrecondition([beam] { beam->ComputeShear(-0.1); });
				ExpectPrecondition([beam] { beam->ComputeMoment(10.1); });
				ExpectPrecondition([beam] { beam->ComputeRotation(-0.1); });
				ExpectPrecondition([beam] { beam->ComputeDeflection(10.1); });
			}
		}

		TEST_METHOD(CompositeBeam_Contracts)
		{
			CompositeBeam composite(10.0, 1.0);
			ExpectPrecondition([&composite] { composite.AddBeam(std::shared_ptr<RoarkBeam>()); });
			composite.AddBeam(PPIntermediateLoad(-10.0, 2.0, 10.0, 1.0));
			ExpectPrecondition([&composite] { composite.GetBeam(1); });
			ExpectPrecondition([&composite] { composite.SetL(12.0); }); // its beams are 10 long
			ExpectPrecondition([&composite] { composite.SetEI(2.0); });
			Assert::AreEqual(10.0, composite.GetL());
			Assert::AreEqual(1.0, composite.GetEI());

			composite.RemoveAllBeams();
			composite.SetL(12.0);
			Assert::AreEqual(12.0, composite.GetL());
		}
	};
}
