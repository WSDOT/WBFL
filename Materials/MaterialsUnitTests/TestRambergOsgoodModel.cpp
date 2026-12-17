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
			model.SetModelParameters(800./28500, 115, 6.5, 28500, 270, 0.0, 0.045);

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
			RambergOsgoodModel model(_T("Strand"));
			Assert::AreEqual(_T("Strand"), model.GetName().c_str());
			model.SetName(_T("Other"));
			Assert::AreEqual(_T("Other"), model.GetName().c_str());

			model.SetModelParameters(0.03, 115, 6.5, 28500, 270, -0.01, 0.045);
			Float64 A, B, C, Eps, fpu, minStrain, maxStrain;
			model.GetModelParameters(&A, &B, &C, &Eps, &fpu, &minStrain, &maxStrain);
			Assert::AreEqual(0.03, A);
			Assert::AreEqual(115.0, B);
			Assert::AreEqual(6.5, C);
			Assert::AreEqual(28500.0, Eps);
			Assert::AreEqual(270.0, fpu);
			Assert::AreEqual(-0.01, minStrain);
			Assert::AreEqual(0.045, maxStrain);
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
