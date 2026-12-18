#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestRambergOsgoodModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
			RambergOsgoodModel model;
			model.SetModelParameters({ 800. / 28500, 115, 6.5, 28500, 270, 0.0, 0.045 });

			Assert::AreEqual(0.0085263157894736839, model.GetYieldStrain());
			Assert::AreEqual(0.045, model.GetStrainAtPeakStress()); // the strain limit
			Assert::IsTrue(std::make_pair(236.63917517435993, true) == model.ComputeStress(0.01));
			Assert::IsTrue(std::make_pair(256.70492961809856, true) == model.ComputeStress(0.02));
			Assert::IsTrue(std::make_pair(264.85773576972576, true) == model.ComputeStress(0.03));
			Assert::IsTrue(std::make_pair(270.0, true) == model.ComputeStress(0.04));
			Assert::IsTrue(std::make_pair(270.0, false) == model.ComputeStress(0.05));
			Assert::IsTrue(std::make_pair(270.0, false) == model.ComputeStress(0.06));
		}

		TEST_METHOD(Properties)
		{
			// the parameters default to zero
			RambergOsgoodParameters defaults;
			Assert::AreEqual(0.0, defaults.A);
			Assert::AreEqual(0.0, defaults.B);
			Assert::AreEqual(0.0, defaults.C);
			Assert::AreEqual(0.0, defaults.Eps);
			Assert::AreEqual(0.0, defaults.fpu);
			Assert::AreEqual(0.0, defaults.minStrain);
			Assert::AreEqual(0.0, defaults.maxStrain);

			RambergOsgoodModel model(_T("Strand"), { 0.02, 110, 6.0, 28000, 250, -0.02, 0.04 });
			Assert::AreEqual(_T("Strand"), model.GetName().c_str());
			Assert::AreEqual(0.02, model.GetModelParameters().A);
			Assert::AreEqual(0.04, model.GetModelParameters().maxStrain);
			model.SetName(_T("Other"));
			Assert::AreEqual(_T("Other"), model.GetName().c_str());

			model.SetModelParameters({ 0.03, 115, 6.5, 28500, 270, -0.01, 0.045 });
			const auto& parameters = model.GetModelParameters();
			Assert::AreEqual(0.03, parameters.A);
			Assert::AreEqual(115.0, parameters.B);
			Assert::AreEqual(6.5, parameters.C);
			Assert::AreEqual(28500.0, parameters.Eps);
			Assert::AreEqual(270.0, parameters.fpu);
			Assert::AreEqual(-0.01, parameters.minStrain);
			Assert::AreEqual(0.045, parameters.maxStrain);
			Assert::AreEqual(28500.0, model.GetModulusOfElasticity());

			// the strain limits are the model's own (they were fixed concrete values)
			Assert::IsTrue(std::make_pair(-0.01, 0.045) == model.GetStrainLimits());
			Assert::AreEqual(0.045, model.GetStrainAtPeakStress());

			auto clone = model.Clone();
			Assert::AreEqual(_T("Other"), clone->GetName().c_str());
			Assert::IsTrue(model.ComputeStress(0.02) == clone->ComputeStress(0.02));
			Assert::IsTrue(model.GetStrainLimits() == clone->GetStrainLimits());
		}
	};
}
