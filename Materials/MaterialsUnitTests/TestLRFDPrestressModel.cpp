#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestLRFDPrestressModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
			LRFDPrestressModel model;
			Assert::AreEqual(1861584469.1559000, model.GetFpu());
			Assert::AreEqual(196500582855.34500, model.GetEps());
			Assert::IsTrue(StrandType::LowRelaxation == model.GetStrandType());
			auto [minStrain, maxStrain] = model.GetStrainLimits();
			Assert::AreEqual(-10.0, minStrain);
			Assert::AreEqual(0.035, maxStrain);
			Assert::AreEqual(0.9 * 270.0/28500.0, model.GetYieldStrain());
			Assert::AreEqual(196500582855.34500, model.GetModulusOfElasticity());
			Assert::IsTrue(std::make_pair(1470651730.6331611, true) == model.ComputeStress(0.001));
			Assert::IsTrue(std::make_pair(1820433654.5745590, true) == model.ComputeStress(0.035));
			Assert::IsTrue(std::make_pair(1638194332.8571920, true) == model.ComputeStress(0.004));
			Assert::IsTrue(std::make_pair(-1470651730.6331611, true) == model.ComputeStress(-0.001));
			Assert::IsTrue(std::make_pair(-1861428142.9583502, true) == model.ComputeStress(-10.0));
			Assert::IsTrue(std::make_pair(-1861506294.3344188, true) == model.ComputeStress(-20.0));
			Assert::AreEqual(maxStrain, model.GetStrainAtPeakStress());
		}
			TEST_METHOD(Properties)
		{
			LRFDPrestressModel model(_T("Strand"));
			Assert::AreEqual(_T("Strand"), model.GetName().c_str());
			model.SetFpu(250.0);
			model.SetEps(28000.0);
			model.SetStrandType(StrandType::StressRelieved);
			model.SetStrainLimits(-0.01, 0.03);
			Assert::AreEqual(250.0, model.GetFpu());
			Assert::AreEqual(28000.0, model.GetEps());
			Assert::IsTrue(StrandType::StressRelieved == model.GetStrandType());
			Assert::IsTrue(std::make_pair(-0.01, 0.03) == model.GetStrainLimits());
			Assert::AreEqual(0.03, model.GetStrainAtPeakStress());
			Assert::AreEqual(0.85 * 250.0 / 28000.0, model.GetYieldStrain());
			// fps = fpu(1 - k c/d), k = 0.38 for stress relieved strand, c/d = 0.003/(0.003 + strain)
			Assert::AreEqual(250.0 * (1 - 0.38 * 0.003 / 0.013), model.ComputeStress(0.01).first, 1e-12);
			Assert::IsFalse(model.ComputeStress(0.031).second);

			auto clone = model.Clone();
			Assert::IsTrue(model.ComputeStress(0.01) == clone->ComputeStress(0.01));
			Assert::AreEqual(model.GetYieldStrain(), clone->GetYieldStrain());
		}
};
}
