#include "pch.h"
#include "CppUnitTest.h"
#include <MathEx.h>
#include <functional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestSimpleConcrete)
	{
	public:
		
		TEST_METHOD(Test)
		{
			SimpleConcrete concrete(_T("Test"), 10, 0.150, 0.155, 4000.0, 0.760, 0.800);
			Assert::AreEqual(_T("Test"), concrete.GetName().c_str());
			Assert::AreEqual(10.0, concrete.GetFc());
			Assert::AreEqual(0.150, concrete.GetDensity());
			Assert::AreEqual(0.155, concrete.GetDensityForWeight());
			Assert::AreEqual(4000.0, concrete.GetE());
			Assert::AreEqual(0.760, concrete.GetShearFr());
			Assert::AreEqual(0.800, concrete.GetFlexureFr());
			Assert::IsTrue(ConcreteType::Normal == concrete.GetType());

			SimpleConcrete same(_T("Test"), 10, 0.150, 0.155, 4000.0, 0.760, 0.800);
			SimpleConcrete different(_T("Test"), 20, 0.150, 0.155, 4000.0, 0.760, 0.800);
			Assert::IsTrue(concrete == same);
			Assert::IsFalse(concrete != same);
			Assert::IsTrue(concrete != different);
			Assert::IsFalse(concrete == different);

		}
			TEST_METHOD(DefaultAndSetters)
		{
			SimpleConcrete concrete;
			Assert::AreEqual(_T("Unknown"), concrete.GetName().c_str());
			Assert::AreEqual(0.0, concrete.GetFc());
			Assert::AreEqual(1.0, concrete.GetLambda());
			Assert::AreEqual(0.85, concrete.GetCompressionResponseReductionFactor());
			Assert::AreEqual(1.0, concrete.GetFiberOrientationReductionFactor());
			Assert::IsFalse(concrete.HasAggSplittingStrength());
			// the defaults are the same for both constructors
			SimpleConcrete named(_T("Unknown"), 0, 0, 0, 0, 0, 0);
			Assert::IsTrue(concrete == named);

			concrete.SetName(_T("Concrete"));
			concrete.SetType(ConcreteType::UHPC);
			concrete.SetFc(22);
			concrete.SetDensity(0.155);
			concrete.SetDensityForWeight(0.16);
			concrete.SetShearFr(0.7);
			concrete.SetFlexureFr(0.8);
			concrete.SetE(6000);
			concrete.SetMaxAggregateSize(0.75);
			concrete.SetFiberLength(0.5);
			concrete.SetLambda(0.9);
			concrete.HasAggSplittingStrength(true);
			concrete.SetAggSplittingStrength(0.6);
			concrete.SetFirstCrackingStrength(1.1);
			concrete.SetPostCrackingTensileStrength(1.2);
			concrete.SetAutogenousShrinkage(0.0004);
			concrete.SetCompressionResponseReductionFactor(0.8);
			concrete.SetElasticTensileStrainLimit(0.0002);
			concrete.SetInitialEffectiveCrackingStrength(1.3);
			concrete.SetDesignEffectiveCrackingStrength(1.4);
			concrete.SetCrackLocalizationStrength(1.5);
			concrete.SetCrackLocalizationStrain(0.005);
			concrete.SetFiberOrientationReductionFactor(0.85);

			Assert::AreEqual(_T("Concrete"), concrete.GetName().c_str());
			Assert::IsTrue(ConcreteType::UHPC == concrete.GetType());
			Assert::AreEqual(22.0, concrete.GetFc());
			Assert::AreEqual(0.155, concrete.GetDensity());
			Assert::AreEqual(0.16, concrete.GetDensityForWeight());
			Assert::AreEqual(0.7, concrete.GetShearFr());
			Assert::AreEqual(0.8, concrete.GetFlexureFr());
			Assert::AreEqual(6000.0, concrete.GetE());
			Assert::AreEqual(0.75, concrete.GetMaxAggregateSize());
			Assert::AreEqual(0.5, concrete.GetFiberLength());
			Assert::AreEqual(0.9, concrete.GetLambda());
			Assert::IsTrue(concrete.HasAggSplittingStrength());
			Assert::AreEqual(0.6, concrete.GetAggSplittingStrength());
			Assert::AreEqual(1.1, concrete.GetFirstCrackingStrength());
			Assert::AreEqual(1.2, concrete.GetPostCrackingTensileStrength());
			Assert::AreEqual(0.0004, concrete.GetAutogenousShrinkage());
			Assert::AreEqual(0.8, concrete.GetCompressionResponseReductionFactor());
			Assert::AreEqual(0.0002, concrete.GetElasticTensileStrainLimit());
			Assert::AreEqual(1.3, concrete.GetInitialEffectiveCrackingStrength());
			Assert::AreEqual(1.4, concrete.GetDesignEffectiveCrackingStrength());
			Assert::AreEqual(1.5, concrete.GetCrackLocalizationStrength());
			Assert::AreEqual(0.005, concrete.GetCrackLocalizationStrain());
			Assert::AreEqual(0.85, concrete.GetFiberOrientationReductionFactor());

			auto clone = concrete.CreateClone();
			Assert::IsTrue(concrete == *clone);
		}

		TEST_METHOD(CompressiveStrainLimit)
		{
			SimpleConcrete concrete(_T("UHPC"), 22, 0.155, 0.155, 6000, 0, 0);
			// GS 1.4.2.4.2: e_cp = -alpha_u f'c/Ec, and the limit is the lesser of e_cp and -0.0035
			Float64 ecp = -0.85 * 22 / 6000;
			Assert::AreEqual(ecp, concrete.GetElasticCompressiveStrainLimit());
			bool bIsExperimental = true;
			Assert::AreEqual(Min(ecp, -0.0035), concrete.GetCompressiveStrainLimit(&bIsExperimental));
			Assert::IsFalse(bIsExperimental);

			concrete.SetCompressiveStrainLimit(-0.004);
			Assert::AreEqual(-0.004, concrete.GetCompressiveStrainLimit(&bIsExperimental));
			Assert::IsTrue(bIsExperimental);
			Assert::AreEqual(-0.004, concrete.GetCompressiveStrainLimit());
		}

		TEST_METHOD(Equality)
		{
			SimpleConcrete concrete(_T("Concrete"), 22, 0.155, 0.16, 6000, 0.7, 0.8);
			// each property, changed alone, makes the concretes different
			std::vector<std::function<void(SimpleConcrete&)>> changes{
				[](SimpleConcrete& c) { c.SetName(_T("Other")); },
				[](SimpleConcrete& c) { c.SetFc(20); },
				[](SimpleConcrete& c) { c.SetDensity(0.15); },
				[](SimpleConcrete& c) { c.SetDensityForWeight(0.15); },
				[](SimpleConcrete& c) { c.SetShearFr(0.6); },
				[](SimpleConcrete& c) { c.SetFlexureFr(0.6); },
				[](SimpleConcrete& c) { c.SetE(5000); },
				[](SimpleConcrete& c) { c.SetMaxAggregateSize(1.0); },
				[](SimpleConcrete& c) { c.SetFiberLength(0.5); },
				[](SimpleConcrete& c) { c.SetType(ConcreteType::SandLightweight); },
				[](SimpleConcrete& c) { c.SetAggSplittingStrength(0.5); },
				[](SimpleConcrete& c) { c.HasAggSplittingStrength(true); },
				[](SimpleConcrete& c) { c.SetLambda(0.75); },
				[](SimpleConcrete& c) { c.SetFirstCrackingStrength(1.0); },
				[](SimpleConcrete& c) { c.SetPostCrackingTensileStrength(1.0); },
				[](SimpleConcrete& c) { c.SetAutogenousShrinkage(0.0004); },
				[](SimpleConcrete& c) { c.SetCompressionResponseReductionFactor(0.8); },
				[](SimpleConcrete& c) { c.SetCompressiveStrainLimit(-0.004); },
				[](SimpleConcrete& c) { c.SetElasticTensileStrainLimit(0.0002); },
				[](SimpleConcrete& c) { c.SetInitialEffectiveCrackingStrength(1.0); },
				[](SimpleConcrete& c) { c.SetDesignEffectiveCrackingStrength(1.0); },
				[](SimpleConcrete& c) { c.SetCrackLocalizationStrength(1.0); },
				[](SimpleConcrete& c) { c.SetCrackLocalizationStrain(0.005); },
				[](SimpleConcrete& c) { c.SetFiberOrientationReductionFactor(0.9); },
			};
			for (auto& change : changes)
			{
				SimpleConcrete other(concrete);
				Assert::IsTrue(concrete == other);
				change(other);
				Assert::IsTrue(concrete != other);
			}

			// an experimental strain limit is compared only when both have one
			SimpleConcrete a(concrete), b(concrete);
			a.SetCompressiveStrainLimit(-0.004);
			b.SetCompressiveStrainLimit(-0.005);
			Assert::IsTrue(a != b);
		}
		TEST_METHOD(Assignment)
		{
			SimpleConcrete concrete(_T("Concrete"), 22, 0.155, 0.16, 6000, 0.7, 0.8);
			SimpleConcrete other;
			other = concrete;
			Assert::IsTrue(concrete == other);
		}
};
}
