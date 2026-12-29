#include "pch.h"
#include "CppUnitTest.h"
#include <Materials/SpallingConcreteModel.h>
#include <System/Checks.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestSpallingConcreteModel)
	{
	public:
		// f'co = 5 ksi, eco = 0.002, esp = 0.005: Ec = 60 sqrt(5000) = 4242.641 ksi, r = 4242.641/(4242.641 - 5/0.002) = 2.434603
		TEST_METHOD(Stress)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);
			const SpallingConcreteModel model(_T("Cover"), 5.0, 0.002, 0.005);
			Assert::AreEqual(4242.640687119286, model.GetModulusOfElasticity(), 1e-6);
			Assert::AreEqual(-5.0 / 4242.640687119286, model.GetYieldStrain(), 1e-12);
			Assert::AreEqual(5.0, model.Get_fco());
			Assert::AreEqual(0.002, model.Get_eco());
			Assert::AreEqual(0.005, model.Get_esp());
			Assert::AreEqual(-0.002, model.GetStrainAtPeakStress());

			auto check = [&](Float64 stress, Float64 strain)
			{
				Assert::AreEqual(stress, model.ComputeStress(strain).first, 1e-9);
				Assert::IsTrue(model.ComputeStress(strain).second); // spalling isn't a limit
			};
			check(0.0, 0.001);
			check(0.0, 0.0);
			check(-3.758083228800, -0.001);
			check(-5.0, -0.002);
			check(-4.433892660459, -0.003);
			check(-3.558965056576, -0.004);
			check(-3.558965056576 / 2, -0.0045); // halfway down the straight line
			check(0.0, -0.005);
			check(0.0, -0.02);
			Assert::IsTrue(std::pair(-Float64_Max, Float64_Max) == model.GetStrainLimits());

			const auto clone = model.Clone();
			Assert::AreEqual(_T("Cover"), clone->GetName().c_str());
			Assert::IsTrue(model.ComputeStress(-0.003) == clone->ComputeStress(-0.003));
		}

		TEST_METHOD(StrainRanges)
		{
			const auto ranges = SpallingConcreteModel(_T("Cover"), 30.0e6, 0.002, 0.005).GetStrainRanges();
			Assert::AreEqual(std::size_t(4), ranges.size());
			Assert::AreEqual(-Float64_Max, ranges.front().Min);
			Assert::AreEqual(Float64_Max, ranges.back().Max);
			for (std::size_t i = 1; i < ranges.size(); i++) Assert::AreEqual(ranges[i - 1].Max, ranges[i].Min);
			Assert::AreEqual(-0.005, ranges[1].Min);
			Assert::AreEqual(-0.004, ranges[1].Max);
			Assert::IsTrue(StressVariation::None == ranges[0].Variation && StressVariation::Linear == ranges[1].Variation && StressVariation::Nonlinear == ranges[2].Variation && StressVariation::None == ranges[3].Variation);
		}

		TEST_METHOD(BadProperties)
		{
			auto check = [](Float64 fco, Float64 eco, Float64 esp) { WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([=] { SpallingConcreteModel model(_T("Cover"), fco, eco, esp); }); };
			check(0.0, 0.002, 0.005);
			check(30.0e6, 0.0, 0.005);
			check(30.0e6, 0.002, 0.004); // twice eco
			check(30.0e6, 0.0005, 0.005); // steeper than Ec
		}
	};
}
