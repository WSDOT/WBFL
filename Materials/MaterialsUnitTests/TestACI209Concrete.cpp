#include "pch.h"
#include <System/XProgrammingError.h>
#include "CppUnitTest.h"
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestACI209Concrete)
	{
	public:
		TEST_METHOD(SetAtCasting_IsAPrecondition)
		{
			// f'c and Ec at 28 days can't be found from their values at age zero
			ACI209Concrete concrete;
			concrete.SetTimeAtCasting(5.0);
			Assert::ExpectException<WBFL::System::XProgrammingError>([&concrete] { concrete.SetFc28(WBFL::Units::ConvertToSysUnits(4.0, WBFL::Units::Measure::KSI), 5.0); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&concrete] { concrete.SetEc28(WBFL::Units::ConvertToSysUnits(4000.0, WBFL::Units::Measure::KSI), 5.0); });
		}

		TEST_METHOD(VSRatioNotSet_IsAPrecondition)
		{
			ACI209Concrete concrete;
			concrete.SetTimeAtCasting(0.0);
			concrete.SetFc28(WBFL::Units::ConvertToSysUnits(4.0, WBFL::Units::Measure::KSI));
			Assert::ExpectException<WBFL::System::XProgrammingError>([&concrete] { concrete.GetCreepCoefficient(10, 1); });
		}

		TEST_METHOD(ModelParameters)
		{
			Float64 A, B;
			ACI209Concrete::GetModelParameters(CuringType::Moist, CementType::TypeI, &A, &B);
			Assert::AreEqual(345600.0, A, 0.1);
			Assert::AreEqual(0.85, B);

			ACI209Concrete::GetModelParameters(CuringType::Moist, CementType::TypeII, &A, &B);
			Assert::AreEqual(198720.0, A, 0.1);
			Assert::AreEqual(0.92, B);

			ACI209Concrete::GetModelParameters(CuringType::Steam, CementType::TypeI, &A, &B);
			Assert::AreEqual(86400.0, A, 0.1);
			Assert::AreEqual(0.95, B);

			ACI209Concrete::GetModelParameters(CuringType::Steam, CementType::TypeII, &A, &B);
			Assert::AreEqual(60480.0, A, 0.1);
			Assert::AreEqual(0.98, B);
		}
		TEST_METHOD(MoistCuredConcrete)
		{
			ACI209Concrete concrete;
			concrete.SetA(4.0);
			concrete.SetBeta(0.85);
			concrete.SetCuringType(CuringType::Moist);
			concrete.SetCureTime(3);
			concrete.SetAgeAtInitialLoading(1.0);
			concrete.SetTimeAtCasting(0.0);
			concrete.SetFc28(WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI));
			concrete.SetEc28(WBFL::Units::ConvertToSysUnits(4000, WBFL::Units::Measure::KSI));
			concrete.SetStrengthDensity(WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3));
			concrete.SetWeightDensity(WBFL::Units::ConvertToSysUnits(0.155, WBFL::Units::Measure::KipPerFeet3));
			concrete.SetRelativeHumidity(70);
			concrete.SetUltimateCreepCoefficient(3.5);
			concrete.SetUltimateShrinkageStrain(480e-03);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.5,WBFL::Units::Measure::Inch));

			Assert::AreEqual(1.1, concrete.GetInitialMoistCureFactor());
			Assert::AreEqual(0.80099999999999993, concrete.GetRelativeHumidityFactorCreep());
			Assert::AreEqual(0.68599999999999983, concrete.GetRelativeHumidityFactorShrinkage());
			Assert::AreEqual(0.78047409599006601, concrete.GetSizeFactorCreep());
			Assert::AreEqual(0.78845618377806803, concrete.GetSizeFactorShrinkage());

			Assert::AreEqual(40555186.953998156, concrete.GetFc(1));
			Assert::AreEqual(40557174.942530811, concrete.GetFc(10));
			Assert::AreEqual(40557316.949169643, concrete.GetFc(28));
			Assert::AreEqual(40557356.395634696, concrete.GetFc(56));
			Assert::AreEqual(40557378.584305011, concrete.GetFc(128));

			Assert::AreEqual(32057785877.040569, concrete.GetEc(1));
			Assert::AreEqual(32058571593.178314, concrete.GetEc(10));
			Assert::AreEqual(32058627717.970276, concrete.GetEc(28));
			Assert::AreEqual(32058643308.242580, concrete.GetEc(56));
			Assert::AreEqual(32058652077.780750, concrete.GetEc(128));

			Assert::AreEqual(3885792.2275200691, concrete.GetShearFr(1));
			Assert::AreEqual(3885887.4658397962, concrete.GetShearFr(10));
			Assert::AreEqual(3885894.2688448830, concrete.GetShearFr(28));
			Assert::AreEqual(3885896.1585748591, concrete.GetShearFr(56));
			Assert::AreEqual(3885897.2215491827, concrete.GetShearFr(128));

			Assert::AreEqual(3885792.2275200691, concrete.GetFlexureFr(1));
			Assert::AreEqual(3885887.4658397962, concrete.GetFlexureFr(10));
			Assert::AreEqual(3885894.2688448830, concrete.GetFlexureFr(28));
			Assert::AreEqual(3885896.1585748591, concrete.GetFlexureFr(56));
			Assert::AreEqual(3885897.2215491827, concrete.GetFlexureFr(128));

			Assert::AreEqual(0.20986180552384079, concrete.GetFreeShrinkageStrain(100));
			auto shrinkage = concrete.GetFreeShrinkageStrainDetails(100);
			ACI209ConcreteShrinkageDetails* shrinkage_details = (ACI209ConcreteShrinkageDetails*)(shrinkage.get());
			Assert::AreEqual(0.20986180552384079, shrinkage_details->esh);
			Assert::AreEqual(97., shrinkage_details->shrinkage_duration);
			Assert::IsTrue(shrinkage_details->curingType == CuringType::Moist);
			Assert::AreEqual(35.0, shrinkage_details->f);
			Assert::AreEqual(0.73484848484848486, shrinkage_details->time_factor);
			Assert::AreEqual(1.1, shrinkage_details->curing_factor);
			Assert::AreEqual(0.68599999999999983, shrinkage_details->humidity_factor);
			Assert::AreEqual(0.78845618377806803, shrinkage_details->vs_factor);

			Assert::AreEqual(0.00000000000000000, concrete.GetFreeShrinkageStrain(1));
			Assert::AreEqual(0.04759752290231440, concrete.GetFreeShrinkageStrain(10));
			Assert::AreEqual(0.11899380725578601, concrete.GetFreeShrinkageStrain(28));
			Assert::AreEqual(0.17200013957881796, concrete.GetFreeShrinkageStrain(56));
			Assert::AreEqual(0.22311338860459876, concrete.GetFreeShrinkageStrain(128));

			Assert::AreEqual(0.59525981535025330, concrete.GetCreepCoefficient(10, 1));
			auto creep = concrete.GetCreepCoefficientDetails(10, 1);
			ACI209ConcreteCreepDetails* creep_details = (ACI209ConcreteCreepDetails*)(creep.get());
			Assert::AreEqual(0.59525981535025330, creep_details->Ct);
			Assert::AreEqual(10.0, creep_details->age);
			Assert::AreEqual(1.0, creep_details->age_at_loading);
			Assert::AreEqual(40555186.953998156, creep_details->fci);
			Assert::AreEqual(0.80099999999999993, creep_details->humidity_factor);
			Assert::AreEqual(1.0, creep_details->loading_age_factor);
			Assert::AreEqual(0.27204923656013341, creep_details->time_factor);
			Assert::AreEqual(0.78047409599006601, creep_details->vs_factor);

			Assert::AreEqual(0.0000000000000000, concrete.GetCreepCoefficient(1, 1));
			Assert::AreEqual(0.59525981535025330, concrete.GetCreepCoefficient(10, 1));
			Assert::AreEqual(0.91775402914691406, concrete.GetCreepCoefficient(28, 1));
			Assert::AreEqual(1.1496757127213619, concrete.GetCreepCoefficient(56, 1));
			Assert::AreEqual(1.4146989580422951, concrete.GetCreepCoefficient(128, 1));
		}

		TEST_METHOD(SteamCuredConcrete)
		{
			ACI209Concrete concrete;
			concrete.SetA(4.0);
			concrete.SetBeta(0.85);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(3);
			concrete.SetAgeAtInitialLoading(1.0);
			concrete.SetTimeAtCasting(0.0);
			concrete.SetFc28(WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI));
			concrete.SetEc28(WBFL::Units::ConvertToSysUnits(4000, WBFL::Units::Measure::KSI));
			concrete.SetStrengthDensity(WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3));
			concrete.SetWeightDensity(WBFL::Units::ConvertToSysUnits(0.155, WBFL::Units::Measure::KipPerFeet3));
			concrete.SetRelativeHumidity(70);
			concrete.SetUltimateCreepCoefficient(3.5);
			concrete.SetUltimateShrinkageStrain(480e-03);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.5, WBFL::Units::Measure::Inch));

			Assert::AreEqual(1.0, concrete.GetInitialMoistCureFactor());
			Assert::AreEqual(0.80099999999999993, concrete.GetRelativeHumidityFactorCreep());
			Assert::AreEqual(0.68599999999999983, concrete.GetRelativeHumidityFactorShrinkage());
			Assert::AreEqual(0.78047409599006601, concrete.GetSizeFactorCreep());
			Assert::AreEqual(0.78845618377806803, concrete.GetSizeFactorShrinkage());

			Assert::AreEqual(40555186.953998156, concrete.GetFc(1));
			Assert::AreEqual(40557174.942530811, concrete.GetFc(10));
			Assert::AreEqual(40557316.949169643, concrete.GetFc(28));
			Assert::AreEqual(40557356.395634696, concrete.GetFc(56));
			Assert::AreEqual(40557378.584305011, concrete.GetFc(128));

			Assert::AreEqual(32057785877.040569, concrete.GetEc(1));
			Assert::AreEqual(32058571593.178314, concrete.GetEc(10));
			Assert::AreEqual(32058627717.970276, concrete.GetEc(28));
			Assert::AreEqual(32058643308.242580, concrete.GetEc(56));
			Assert::AreEqual(32058652077.780750, concrete.GetEc(128));

			Assert::AreEqual(3885792.2275200691, concrete.GetShearFr(1));
			Assert::AreEqual(3885887.4658397962, concrete.GetShearFr(10));
			Assert::AreEqual(3885894.2688448830, concrete.GetShearFr(28));
			Assert::AreEqual(3885896.1585748591, concrete.GetShearFr(56));
			Assert::AreEqual(3885897.2215491827, concrete.GetShearFr(128));

			Assert::AreEqual(3885792.2275200691, concrete.GetFlexureFr(1));
			Assert::AreEqual(3885887.4658397962, concrete.GetFlexureFr(10));
			Assert::AreEqual(3885894.2688448830, concrete.GetFlexureFr(28));
			Assert::AreEqual(3885896.1585748591, concrete.GetFlexureFr(56));
			Assert::AreEqual(3885897.2215491827, concrete.GetFlexureFr(128));

			Assert::AreEqual(0.16568037278197956, concrete.GetFreeShrinkageStrain(100));
			auto shrinkage = concrete.GetFreeShrinkageStrainDetails(100);
			ACI209ConcreteShrinkageDetails* shrinkage_details = (ACI209ConcreteShrinkageDetails*)(shrinkage.get());
			Assert::AreEqual(0.16568037278197956, shrinkage_details->esh);
			Assert::AreEqual(97., shrinkage_details->shrinkage_duration);
			Assert::IsTrue(shrinkage_details->curingType == CuringType::Steam);
			Assert::AreEqual(55.0, shrinkage_details->f);
			Assert::AreEqual(0.63815789473684215, shrinkage_details->time_factor);
			Assert::AreEqual(1.0, shrinkage_details->curing_factor);
			Assert::AreEqual(0.68599999999999983, shrinkage_details->humidity_factor);
			Assert::AreEqual(0.78845618377806803, shrinkage_details->vs_factor);

			Assert::AreEqual(0.0000000000000000, concrete.GetFreeShrinkageStrain(1));
			Assert::AreEqual(0.029312257505824117, concrete.GetFreeShrinkageStrain(10));
			Assert::AreEqual(0.081132141310763170, concrete.GetFreeShrinkageStrain(28));
			Assert::AreEqual(0.12740751079912441, concrete.GetFreeShrinkageStrain(56));
			Assert::AreEqual(0.18029364735725151, concrete.GetFreeShrinkageStrain(128));

			Assert::AreEqual(0.59525981535025330, concrete.GetCreepCoefficient(10, 1));
			auto creep = concrete.GetCreepCoefficientDetails(10, 1);
			ACI209ConcreteCreepDetails* creep_details = (ACI209ConcreteCreepDetails*)(creep.get());
			Assert::AreEqual(0.59525981535025330, creep_details->Ct);
			Assert::AreEqual(10.0, creep_details->age);
			Assert::AreEqual(1.0, creep_details->age_at_loading);
			Assert::AreEqual(40555186.953998156, creep_details->fci);
			Assert::AreEqual(0.80099999999999993, creep_details->humidity_factor);
			Assert::AreEqual(1.0, creep_details->loading_age_factor);
			Assert::AreEqual(0.27204923656013341, creep_details->time_factor);
			Assert::AreEqual(0.78047409599006601, creep_details->vs_factor);

			Assert::AreEqual(0.0000000000000000, concrete.GetCreepCoefficient(1, 1));
			Assert::AreEqual(0.59525981535025330, concrete.GetCreepCoefficient(10, 1));
			Assert::AreEqual(0.91775402914691406, concrete.GetCreepCoefficient(28, 1));
			Assert::AreEqual(1.1496757127213619, concrete.GetCreepCoefficient(56, 1));
			Assert::AreEqual(1.4146989580422951, concrete.GetCreepCoefficient(128, 1));
		}
			static Float64 Ksi(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::KSI); }
		static Float64 Days(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::Day); }

		static ACI209Concrete MakeConcrete()
		{
			ACI209Concrete concrete(_T("Concrete"));
			concrete.SetFc28(Ksi(6.0));
			concrete.SetStrengthDensity(WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3));
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			return concrete;
		}

		TEST_METHOD(Properties)
		{
			ACI209Concrete concrete(_T("Concrete"));
			ACI209Concrete unnamed;
			// both constructors use a = 1 day, beta = 0.95 (steam cured, Type I cement)
			Assert::AreEqual(Days(1.0), concrete.GetA());
			Assert::AreEqual(0.95, concrete.GetBeta());
			Assert::AreEqual(Days(1.0), unnamed.GetA());
			Assert::AreEqual(0.95, unnamed.GetBeta());
			Assert::AreEqual(-780E-6, concrete.GetUltimateShrinkageStrain());
			Assert::AreEqual(2.35, concrete.GetUltimateCreepCoefficient());
			Assert::IsFalse(concrete.UserEc28());

			concrete.SetEc28(Ksi(5000));
			concrete.UserEc28(true);
			Assert::IsTrue(concrete.UserEc28());
			Assert::AreEqual(Ksi(5000), concrete.GetEc28());
			concrete.SetFc28(Ksi(6.0));
			Assert::AreEqual(Ksi(5000) * sqrt(28 / (1 + 0.95 * 28)), concrete.GetEc(28.0), 1e-3); // ACI 209 Eqn 2-5
		}

		TEST_METHOD(StrengthAt28Days)
		{
			// with a = 28(1 - beta), the strength at 28 days is (f'c)28
			Float64 beta = 0.85;
			Float64 a = 28 * (1 - beta);
			ACI209Concrete concrete = MakeConcrete();
			concrete.SetA(Days(a));
			concrete.SetBeta(beta);
			Assert::AreEqual(Ksi(6.0), concrete.GetFc(28.0), 1e-6);

			// ComputeFc28 inverts GetFc
			Float64 fc7 = concrete.GetFc(7.0);
			Assert::AreEqual(7 * Ksi(6.0) / (a + beta * 7), fc7, 1e-6);
			Assert::AreEqual(Ksi(6.0), ACI209Concrete::ComputeFc28(fc7, 7.0, Days(a), beta), 1e-6);

			// ComputeParameters finds a and beta from two strengths, the second being (f'c)28 at t2
			Float64 A, B;
			ACI209Concrete::ComputeParameters(fc7, 7.0, Ksi(6.0), 28.0, &A, &B);
			Assert::AreEqual(beta, B, 1e-12);
			Assert::AreEqual(a, A, 1e-12);

			// SetFc28(fc, t) sets (f'c)28 from the strength at time t
			ACI209Concrete other = MakeConcrete();
			other.SetA(Days(a));
			other.SetBeta(beta);
			other.SetTimeAtCasting(3.0);
			other.SetFc28(fc7, 10.0); // age 7
			Assert::AreEqual(Ksi(6.0), other.GetFc28(), 1e-6);

			// ComputeEc28 and SetEc28(Ec, t) invert GetEc
			concrete.SetEc28(Ksi(5000));
			concrete.UserEc28(true);
			Float64 Ec7 = concrete.GetEc(7.0);
			Assert::AreEqual(Ksi(5000) * sqrt(7 / (a + beta * 7)), Ec7, 1e-3);
			Assert::AreEqual(Ksi(5000), ACI209Concrete::ComputeEc28(Ec7, 7.0, Days(a), beta), 1e-3);
			other.UserEc28(true);
			other.SetEc28(Ec7, 10.0);
			Assert::AreEqual(Ksi(5000), other.GetEc28(), 1e-3);

			auto clone = concrete.CreateClone();
			Assert::AreEqual(concrete.GetFc(7.0), clone->GetFc(7.0));
			Assert::AreEqual(concrete.GetEc(7.0), clone->GetEc(7.0));
		}

		TEST_METHOD(BeforeCasting)
		{
			ACI209Concrete concrete = MakeConcrete();
			concrete.SetTimeAtCasting(10.0);
			Assert::AreEqual(0.0, concrete.GetFc(5.0));
			Assert::AreEqual(0.0, concrete.GetEc(5.0));
			Assert::AreEqual(0.0, concrete.GetShearFr(5.0));
			Assert::AreEqual(0.0, concrete.GetFlexureFr(5.0));
		}

		TEST_METHOD(InitialMoistCureFactor)
		{
			// ACI 209 Table 2.5.3, interpolated
			std::vector<std::pair<Float64, Float64>> expected{
				{ 0.5, 1.2 }, { 2.0, 1.15 }, { 5.0, 1.05 }, { 10.0, 1.0 - 0.07 * 3 / 7 },
				{ 20.0, 0.93 - 0.07 * 6 / 14 }, { 50.0, 0.86 - 0.11 * 22 / 62 }, { 100.0, 0.75 } };
			ACI209Concrete concrete = MakeConcrete();
			concrete.SetCuringType(CuringType::Moist);
			for (auto [cureTime, cp] : expected)
			{
				concrete.SetCureTime(cureTime);
				Assert::AreEqual(cp, concrete.GetInitialMoistCureFactor(), 1e-12);
			}
			concrete.SetCuringType(CuringType::Steam);
			Assert::AreEqual(1.0, concrete.GetInitialMoistCureFactor());
		}

		TEST_METHOD(HumidityAndLoadingAge)
		{
			ACI209Concrete concrete = MakeConcrete();
			concrete.SetRelativeHumidity(90);
			Assert::AreEqual(3.00 - 0.030 * 90, concrete.GetRelativeHumidityFactorShrinkage(), 1e-12); // above 80%
			Assert::AreEqual(1.27 - 0.0067 * 90, concrete.GetRelativeHumidityFactorCreep(), 1e-12);

			// load age factor (2.5.1): moist cured, loaded after 7 days; steam cured, after 3 days
			concrete.SetCuringType(CuringType::Moist);
			auto creep = concrete.GetCreepCoefficientDetails(100, 14);
			Assert::AreEqual(1.25 * pow(14.0, -0.118), dynamic_cast<ACI209ConcreteCreepDetails*>(creep.get())->loading_age_factor, 1e-12);
			concrete.SetCuringType(CuringType::Steam);
			creep = concrete.GetCreepCoefficientDetails(100, 5);
			Assert::AreEqual(1.13 * pow(5.0, -0.094), dynamic_cast<ACI209ConcreteCreepDetails*>(creep.get())->loading_age_factor, 1e-12);
		}
		TEST_METHOD(Assignment)
		{
			ACI209Concrete concrete(_T("Concrete"));
			concrete.SetFc28(Ksi(6.0));
			concrete.SetBeta(0.85);
			ACI209Concrete other;
			other = concrete; // also ConcreteBase's assignment
			Assert::AreEqual(_T("Concrete"), other.GetName().c_str());
			Assert::AreEqual(Ksi(6.0), other.GetFc28());
			Assert::AreEqual(0.85, other.GetBeta());
		}
};
}
