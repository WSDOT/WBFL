#include "pch.h"
#include "CppUnitTest.h"
#include <System/XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestPSPowerFormulaModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
         PSPowerFormulaModel model;

         auto result = model.ComputeStress(0.00764);
         Assert::IsTrue(IsEqual(result.first, 1446556950.5987, 0.0001) && result.second == true);

         result = model.ComputeStress(-0.00764);
         Assert::IsTrue(IsEqual(result.first, -1446556950.5987, 0.0001) && result.second == true);

         result = model.ComputeStress(0.1);
         Assert::IsTrue(IsEqual(result.first, 1861584469.1559, 0.0001) && result.second == false); // exceeds tension strain

         result = model.ComputeStress(-0.1);
         Assert::IsTrue(IsEqual(result.first, -1861584469.1559, 0.0001) && result.second == true); // assumes compression strain is infinite

         result = model.ComputeStress(0.035);
         Assert::IsTrue(IsEqual(result.first, 1861584469.1559, 0.0001) && result.second == true);
      }
			static Float64 Ksi(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::KSI); }

		TEST_METHOD(GradesAndTypes)
		{
			PSPowerFormulaModel model(_T("Strand"));
			Assert::AreEqual(_T("Strand"), model.GetName().c_str());
			Assert::IsTrue(StrandGrade::Grade270 == model.GetStrandGrade());
			Assert::IsTrue(StrandType::LowRelaxation == model.GetStrandType());

			// Grade 250: linear to 0.0076, then the PCI formula; stress relieved strand uses the same formula
			model.SetStrandGrade(StrandGrade::Grade250);
			Assert::IsTrue(StrandGrade::Grade250 == model.GetStrandGrade());
			Assert::AreEqual(Ksi(0.005 * 28500), model.ComputeStress(0.005).first, 1e-3);
			Assert::AreEqual(Ksi(250 - 0.04 / (0.01 - 0.00640239520958)), model.ComputeStress(0.01).first, 1e-3);
			model.SetStrandType(StrandType::StressRelieved);
			Assert::IsTrue(StrandType::StressRelieved == model.GetStrandType());
			Assert::AreEqual(Ksi(250 - 0.04 / (0.01 - 0.00640239520958)), model.ComputeStress(0.01).first, 1e-3);
			Assert::AreEqual(0.9 * 250 / 28500, model.GetYieldStrain());

			// Grade 270 stress relieved: Collins and Mitchell
			model.SetStrandGrade(StrandGrade::Grade270);
			Assert::AreEqual(Ksi(0.01 * (885. + 27645. / pow((1 + pow(118 * 0.01, 6)), 1. / 6))), model.ComputeStress(0.01).first, 1e-3);
			Assert::AreEqual(Ksi(270.0), model.ComputeStress(0.05).first, 1e-3);

			// Grade 300: one formula for both types
			model.SetStrandGrade(StrandGrade::Grade300);
			Float64 f300 = Ksi(0.01 * (263. + 33811. / pow((1 + pow(120.4 * 0.01, 5.347)), 1. / 5.347)));
			Assert::AreEqual(f300, model.ComputeStress(0.01).first, 1e-3);
			model.SetStrandType(StrandType::LowRelaxation);
			Assert::AreEqual(f300, model.ComputeStress(0.01).first, 1e-3);
			Assert::AreEqual(-f300, model.ComputeStress(-0.01).first, 1e-3);
			Assert::AreEqual(Ksi(300.0), model.ComputeStress(0.1).first, 1e-3);
			Assert::AreEqual(0.9 * 300 / 28500, model.GetYieldStrain());
		}

		TEST_METHOD(Properties)
		{
			PSPowerFormulaModel model;
			Assert::AreEqual(Ksi(28500), model.GetModulusOfElasticity(), 1e-3);
			Assert::AreEqual(1.0, model.GetScalingFactor());
			Float64 f = model.ComputeStress(0.01).first;
			model.SetScalingFactor(0.5);
			Assert::AreEqual(0.5, model.GetScalingFactor());
			Assert::AreEqual(0.5 * f, model.ComputeStress(0.01).first, 1e-6);
			Assert::ExpectException<WBFL::System::XProgrammingError>([&model] { model.SetScalingFactor(-0.1); });

			model.SetStrainLimits(-0.02, 0.04);
			Assert::IsTrue(std::make_pair(-0.02, 0.04) == model.GetStrainLimits());
			Assert::AreEqual(0.04, model.GetStrainAtPeakStress());
			Assert::IsTrue(model.ComputeStress(0.04).second);
			Assert::IsFalse(model.ComputeStress(0.041).second);

			auto clone = model.Clone();
			Assert::IsTrue(model.ComputeStress(0.01) == clone->ComputeStress(0.01));
			Assert::IsTrue(model.GetStrainLimits() == clone->GetStrainLimits());
		}
};
}
