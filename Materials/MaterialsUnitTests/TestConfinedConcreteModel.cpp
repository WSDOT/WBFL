#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestConfinedConcreteModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

			ConfinedConcreteModel model;
			auto section = std::make_shared<CircularManderSection>();
			section->SetAs(1.56*28);
			section->SetAsp(0.44);
			section->SetCover(1.5);
			section->SetDiameter(72);
			section->SetS(3);
			section->SetTransvReinforcementRuptureStrian(0.06);
			section->SetTransvReinforcemenType(TransvReinforcementType::Spiral);
			section->SetTransvYieldStrength(60);
			section->Set_db(0.75);
			model.SetSection(section);
			model.SetR(5);
			model.Set_eco(0.003);
			model.Set_fco(5);

			auto [fr, fcc, ecc] = model.ComputeConcreteProperties();
			Assert::AreEqual(0.25668951715790977, fr);
			Assert::AreEqual(6.5877194021790491, fcc);
			Assert::AreEqual(0.0077631582065371459, ecc);
			// Ec = 60000 sqrt(f'co) psi; the yield strain is -f'co/Ec
			Assert::AreEqual(-0.0011785113019775792, model.GetYieldStrain(), 1e-12);
			Assert::AreEqual(4242.640687119286, model.GetModulusOfElasticity(), 1e-6);
			Assert::IsTrue(std::make_pair(0.0, true) == model.ComputeStress(0.001));
			Assert::AreEqual(-3.2420188152745566, model.ComputeStress(-0.001).first, 1e-9);
			Assert::AreEqual(-6.413249164698223, model.ComputeStress(-0.005).first, 1e-9);
			Assert::AreEqual(-6.538419252641048, model.ComputeStress(-0.010).first, 1e-9);
			Assert::IsTrue(model.ComputeStress(-0.010).second);
			Assert::AreEqual(-6.29372800863141, model.ComputeStress(-0.015).first, 1e-9);
			Assert::AreEqual(-fcc, model.ComputeStress(-ecc).first, 1e-9); // the peak is f'cc at ecc
			auto [minStrain, maxStrain] = model.GetStrainLimits();
			Assert::AreEqual(-0.010576339136233816, minStrain);
			Assert::AreEqual(Float64_Max, maxStrain);
			Assert::IsTrue(model.ComputeStress(minStrain).second);
			Assert::IsTrue(model.ComputeStress(0.999 * minStrain).second);
			Assert::IsFalse(model.ComputeStress(1.001 * minStrain).second); // the concrete is crushed
			Assert::AreEqual(-6.29372800863141, model.ComputeStress(-0.015).first, 1e-9);
			Assert::IsFalse(model.ComputeStress(-0.015).second);
			Assert::AreEqual(-0.0077631582065371459, model.GetStrainAtPeakStress());
		}
			TEST_METHOD(HoopsAndProperties)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

			auto section = std::make_shared<CircularManderSection>();
			Assert::IsTrue(TransvReinforcementType::Spiral == section->GetTransvReinforcementType());
			section->SetAs(1.56 * 28);
			section->SetAsp(0.44);
			section->SetCover(1.5);
			section->SetDiameter(72);
			section->SetS(3);
			section->SetTransvReinforcementRuptureStrian(0.06);
			section->SetTransvReinforcemenType(TransvReinforcementType::Hoops);
			section->SetTransvYieldStrength(60);
			section->Set_db(0.75);
			Assert::IsTrue(TransvReinforcementType::Hoops == section->GetTransvReinforcementType());
			Assert::AreEqual(1.56 * 28, section->GetAs());
			Assert::AreEqual(0.44, section->GetAsp());
			Assert::AreEqual(1.5, section->GetCover());
			Assert::AreEqual(72.0, section->GetDiameter());
			Assert::AreEqual(3.0, section->GetS());
			Assert::AreEqual(0.06, section->GetTransvReinforcementRuptureStrain());
			Assert::AreEqual(60.0, section->GetTransvYieldStrength());
			Assert::AreEqual(0.75, section->Get_db());

			ConfinedConcreteModel model(_T("Confined"));
			Assert::AreEqual(_T("Confined"), model.GetName().c_str());
			model.SetSection(section);
			model.SetR(5);
			model.Set_eco(0.003);
			model.Set_fco(5);
			Assert::IsTrue(model.GetSection() == section);
			Assert::AreEqual(5.0, model.GetR());
			Assert::AreEqual(0.003, model.Get_eco());
			Assert::AreEqual(5.0, model.Get_fco(), 1e-9);

			// hoops confine less than a spiral: ke = (1 - s'/2ds)^2/(1 - pcc)
			auto [fr, fcc, ecc] = model.ComputeConcreteProperties();
			Assert::AreEqual(0.2524583712706915, fr, 1e-9);
			Assert::AreEqual(6.564231136712941, fcc, 1e-9);
			Assert::AreEqual(0.00769269341013882, ecc, 1e-12);
			Assert::AreEqual(-6.511272587258056, model.ComputeStress(-0.010).first, 1e-9);

			auto clone = model.Clone();
			Assert::AreEqual(_T("Confined"), clone->GetName().c_str());
			Assert::IsTrue(model.ComputeStress(-0.005) == clone->ComputeStress(-0.005));
		}
		TEST_METHOD(CopyAndAssignSection)
		{
			CircularManderSection section;
			section.SetDiameter(72);
			section.SetAs(10);
			CircularManderSection copy(section); // also ManderModelSection's copy constructor
			Assert::AreEqual(72.0, copy.GetDiameter());
			Assert::AreEqual(10.0, copy.GetAs());
			CircularManderSection other;
			other = section; // also ManderModelSection's assignment
			Assert::AreEqual(72.0, other.GetDiameter());
			Assert::AreEqual(10.0, other.GetAs());
		}
};
}
