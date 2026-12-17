#include "pch.h"
#include "CppUnitTest.h"
#include <MathEx.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestUHPCModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
         UHPCModel model;

         Float64 fc = 151684660.45; // 22 ksi
         Float64 ft_cr = 8273708.7518; // 1.2 ksi
         Float64 ft_loc = ft_cr;
         Float64 et_loc = 0.0045;

         model.SetFc(fc);
         Assert::IsTrue(IsEqual(model.GetFc(), fc));

         model.SetFtcr(ft_cr);
         Assert::IsTrue(IsEqual(model.GetFtcr(), ft_cr));

         model.SetFtloc(ft_loc);
         Assert::IsTrue(IsEqual(model.GetFtloc(), ft_loc));

         model.Set_etloc(et_loc);
         Assert::IsTrue(IsEqual(model.Get_etloc(), et_loc));

         Assert::IsTrue(IsEqual(model.GetAlpha(), 0.85));
         Assert::IsTrue(IsEqual(model.GetGamma(), 1.0));
         Assert::IsTrue(IsEqual(model.GetK1(), 1.0));
         Assert::IsTrue(IsEqual(model.GetModulusOfElasticity(), 47803365821.695671));

         // compute stresses for tension strains

         // elastic region
         auto stress = model.ComputeStress(0.00005);
         Assert::IsTrue(IsEqual(stress.first, 2390168.2910847836) && stress.second == true);

         // plastic region
         stress = model.ComputeStress(0.0010);
         Assert::IsTrue(IsEqual(stress.first, model.GetGamma() * ft_cr) && stress.second == true);

         // after crack localization
         stress = model.ComputeStress(0.0050);
         Assert::IsTrue(IsEqual(stress.first, 0.0) && stress.second == true);

         // compute stresses for compression strains

         // elastic region
         stress = model.ComputeStress(-0.001);
         Assert::IsTrue(IsEqual(stress.first, -47803365.821695670) && stress.second == true);

         // plastic region
         stress = model.ComputeStress(-0.003);
         Assert::IsTrue(IsEqual(stress.first, -0.85 * fc) && stress.second == true); // stress plateau at alpha*f'c

         // after crushing
         stress = model.ComputeStress(-0.004);
         Assert::IsTrue(IsEqual(stress.first, -0.85 * fc) && stress.second == false); // -0.0035 is crushing strain
      }
			TEST_METHOD(Properties)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

			UHPCModel model(_T("UHPC"));
			Assert::AreEqual(_T("UHPC"), model.GetName().c_str());
			model.SetFc(22.0);
			model.SetK1(0.9);
			model.SetAlpha(0.8);
			model.SetGamma(0.85);
			model.SetCompressiveStrainLimit(-0.004);
			model.SetFtcr(1.2);
			model.SetFtloc(1.5); // ft,loc >= 1.2 ft,cr: strain hardening
			model.Set_etloc(0.005);
			Assert::AreEqual(0.9, model.GetK1());
			Assert::AreEqual(0.8, model.GetAlpha());
			Assert::AreEqual(0.85, model.GetGamma());
			Assert::AreEqual(-0.004, model.GetCompressiveStrainLimit());

			Float64 Ec = 2500 * 0.9 * pow(22.0, 0.33);
			Assert::AreEqual(Ec, model.GetModulusOfElasticity(), 1e-6);
			Float64 ecp = 0.8 * 22.0 / Ec;
			Assert::AreEqual(-ecp, model.GetYieldStrain(), 1e-12);
			Assert::AreEqual(-ecp, model.GetStrainAtPeakStress(), 1e-12);
			auto [minStrain, maxStrain] = model.GetStrainLimits();
			Assert::AreEqual(Min(-ecp, -0.004), minStrain, 1e-12);
			Assert::AreEqual(0.85 * 0.005, maxStrain, 1e-12);

			// strain hardening: from gamma*ft,cr at cracking to gamma*ft,loc at gamma*et,loc
			Float64 etcr = 0.85 * 1.2 / Ec;
			Float64 e = (etcr + 0.85 * 0.005) / 2;
			Assert::AreEqual(0.85 * (1.2 + 1.5) / 2, model.ComputeStress(e).first, 1e-9);
			Assert::AreEqual(0.85 * 1.5, model.ComputeStress(0.85 * 0.005).first, 1e-9);

			auto clone = model.Clone();
			Assert::IsTrue(model.ComputeStress(e) == clone->ComputeStress(e));
		}
};
}
