#include "pch.h"
#include "CppUnitTest.h"
#include <System/XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestUnconfinedConcreteModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
			UnconfinedConcreteModel model;

			model.SetFc(89631844.81);
			Assert::IsTrue(IsEqual(model.GetFc(), 89631844.810000));

			Assert::IsTrue(model.ComputeStress(0.00764) == std::make_pair(0.00, true));
			Assert::IsTrue(model.ComputeStress(-0.00764) == std::make_pair(-78333650.161053866, false)); // false: strain is not within strain limits
			Assert::IsTrue(model.ComputeStress(-0.00245) == std::make_pair(-86277115.080388337, true)); // true: strain is within strain limits
		}
			TEST_METHOD(Properties)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

			UnconfinedConcreteModel model(_T("Concrete"), 4.0);
			Assert::AreEqual(_T("Concrete"), model.GetName().c_str());
			Assert::AreEqual(4.0, model.GetFc(), 1e-9);
			Float64 Ec = 40.0 * sqrt(4000.0) + 1000.0; // ksi
			Assert::AreEqual(Ec, model.GetModulusOfElasticity(), 1e-6);
			Assert::AreEqual(4.0 / Ec, model.GetYieldStrain(), 1e-12);
			Float64 n = 0.8 + 4.0 / 2.5;
			Float64 ec = (4.0 / Ec) * (n / (n - 1));
			Assert::AreEqual(-ec, model.GetStrainAtPeakStress(), 1e-12);
			Assert::AreEqual(-4.0, model.ComputeStress(-ec).first, 1e-9); // the peak is f'c
			Assert::IsTrue(std::make_pair(-0.003, 1.0) == model.GetStrainLimits());
			Assert::ExpectException<WBFL::System::XProgrammingError>([&model] { model.SetFc(-1.0); });

			auto clone = model.Clone();
			Assert::IsTrue(model.ComputeStress(-0.001) == clone->ComputeStress(-0.001));
		}

		TEST_METHOD(LowStrength)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

			// k = 0.67 + f'c/9 is less than 1 below 2.97 ksi; past the peak strain it is taken as 1
			UnconfinedConcreteModel model(_T("Weak"), 2.0);
			Float64 Ec = 40.0 * sqrt(2000.0) + 1000.0;
			Float64 n = 0.8 + 2.0 / 2.5;
			Float64 ec = 2.0 * n / (Ec * (n - 1));
			Float64 e = 1.5 * ec;
			Float64 expected = -2.0 * n * (e / ec) / ((n - 1) + pow(e / ec, n * 1.0));
			Assert::AreEqual(expected, model.ComputeStress(-e).first, 1e-9);
		}
};
}
