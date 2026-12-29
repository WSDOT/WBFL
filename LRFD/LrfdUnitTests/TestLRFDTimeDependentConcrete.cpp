#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;
using namespace WBFL::Materials;

namespace LrfdUnitTests
{
	TEST_CLASS(TestLRFDTimeDependentConcrete)
	{
	public:
		
		TEST_METHOD(ModelParameters)
		{
			Float64 A, B;
			LRFDTimeDependentConcrete::GetModelParameters(CuringType::Moist, CementType::TypeI, &A, &B);
			Assert::AreEqual(345600.0, A, 0.1);
			Assert::AreEqual(0.85, B);

			LRFDTimeDependentConcrete::GetModelParameters(CuringType::Moist, CementType::TypeII, &A, &B);
			Assert::AreEqual(198720.0, A, 0.1);
			Assert::AreEqual(0.92, B);

			LRFDTimeDependentConcrete::GetModelParameters(CuringType::Steam, CementType::TypeI, &A, &B);
			Assert::AreEqual(86400.0, A, 0.1);
			Assert::AreEqual(0.95, B);

			LRFDTimeDependentConcrete::GetModelParameters(CuringType::Steam, CementType::TypeII, &A, &B);
			Assert::AreEqual(60480.0, A, 0.1);
			Assert::AreEqual(0.98, B);
		}

		TEST_METHOD(MoistCuredConcrete)
		{
			LRFDTimeDependentConcrete concrete;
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
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.5, WBFL::Units::Measure::Inch));

			{
				// this call only valid before LRFD 2005
				BDSAutoVersion av;
				BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
				Assert::AreEqual(0.75551897172962801, concrete.GetConcreteStrengthFactor());
			}
			Assert::ExpectException<XCreepCoefficient>([&]() {concrete.GetConcreteStrengthFactor(); });
			// back in the current edition: 1.56 - 0.008H and 2.00 - 0.014H, not the factors of the 3rd Edition that was used above
			Assert::AreEqual(1.00, concrete.GetRelativeHumidityFactorCreep(), 1.0e-10);
			Assert::AreEqual(1.02, concrete.GetRelativeHumidityFactorShrinkage(), 1.0e-10);

			Assert::AreEqual(40555186.953998156, concrete.GetFc(1));
			Assert::AreEqual(40557174.942530811, concrete.GetFc(10));
			Assert::AreEqual(40557316.949169643, concrete.GetFc(28));
			Assert::AreEqual(40557356.395634696, concrete.GetFc(56));
			Assert::AreEqual(40557378.584305011, concrete.GetFc(128));

			// LRFD 5.4.2.4-1 for f'c = 5 ksi and 0.150 kcf, with the change with time of ACI 209 (a = 4 seconds, b = 0.85)
			const auto get_Ec = [](Float64 age) { return 120000 * 0.150 * 0.150 * pow(5 * age / (4.0 / 86400 + 0.85 * age), 0.33); };
			Assert::AreEqual(get_Ec(1), concrete.GetEc(1) / ksi, 0.001);
			Assert::AreEqual(get_Ec(10), concrete.GetEc(10) / ksi, 0.001);
			Assert::AreEqual(get_Ec(28), concrete.GetEc(28) / ksi, 0.001);
			Assert::AreEqual(get_Ec(56), concrete.GetEc(56) / ksi, 0.001);
			Assert::AreEqual(get_Ec(128), concrete.GetEc(128) / ksi, 0.001);

			Assert::AreEqual(4013228.9557353212, concrete.GetShearFr(1));
			Assert::AreEqual(4013327.3174489806, concrete.GetShearFr(10));
			Assert::AreEqual(4013334.3435624219, concrete.GetShearFr(28));
			Assert::AreEqual(4013336.2952671489, concrete.GetShearFr(56));
			Assert::AreEqual(4013337.3931023092, concrete.GetShearFr(128));

			Assert::AreEqual(4013228.9557353212, concrete.GetFlexureFr(1));
			Assert::AreEqual(4013327.3174489806, concrete.GetFlexureFr(10));
			Assert::AreEqual(4013334.3435624219, concrete.GetFlexureFr(28));
			Assert::AreEqual(4013336.2952671489, concrete.GetFlexureFr(56));
			Assert::AreEqual(4013337.3931023092, concrete.GetFlexureFr(128));

			Assert::AreEqual(-0.00026049306785016525, concrete.GetFreeShrinkageStrain(100), 1.0e-11);
			auto shrinkage = concrete.GetFreeShrinkageStrainDetails(100);
			LRFDTimeDependentConcreteShrinkageDetails* shrinkage_details = (LRFDTimeDependentConcreteShrinkageDetails*)(shrinkage.get());
			Assert::AreEqual(-0.00026049306785016525, shrinkage_details->esh, 1.0e-11);
			Assert::AreEqual(97., shrinkage_details->shrinkage_duration);
			Assert::IsTrue(shrinkage_details->curingType == CuringType::Moist);
			Assert::AreEqual(1.0, shrinkage_details->kvs);
			Assert::AreEqual(1.02, shrinkage_details->khs);
			Assert::AreEqual(0.7265295462998868, shrinkage_details->kf, 1.0e-7);
			Assert::AreEqual(0.73232098731697270, shrinkage_details->ktd);

			Assert::AreEqual(0.0000000000000000, concrete.GetFreeShrinkageStrain(1));
			Assert::AreEqual(-5.864864290806428e-05, concrete.GetFreeShrinkageStrain(10), 1.0e-11);
			Assert::AreEqual(-0.00014709513781730466, concrete.GetFreeShrinkageStrain(28), 1.0e-11);
			Assert::AreEqual(-0.00021313036687279892, concrete.GetFreeShrinkageStrain(56), 1.0e-11);
			Assert::AreEqual(-0.000277108522232935, concrete.GetFreeShrinkageStrain(128), 1.0e-11);

			Assert::AreEqual(0.27946223330360764, concrete.GetCreepCoefficient(10, 1), 1.0e-7);
			auto creep = concrete.GetCreepCoefficientDetails(10, 1);
			LRFDTimeDependentConcreteCreepDetails* creep_details = (LRFDTimeDependentConcreteCreepDetails*)(creep.get());
			Assert::AreEqual(0.27946223330360764, creep_details->Ct, 1.0e-7);
			Assert::AreEqual(10.0, creep_details->age);
			Assert::AreEqual(1.0, creep_details->age_at_loading);
			Assert::AreEqual(40555186.953988515, creep_details->fci, 1.0);
			Assert::AreEqual(0.7265295462998868, creep_details->kf, 1.0e-7);
			Assert::AreEqual(0.0, creep_details->kc);
			Assert::AreEqual(1.0, creep_details->kvs);
			Assert::AreEqual(1.00, creep_details->khc, 1.0e-10);
			Assert::AreEqual(0.20244928330630524, creep_details->ktd, 1.0e-7);

			Assert::AreEqual(0.0000000000000000, concrete.GetCreepCoefficient(1, 1));
			Assert::AreEqual(0.27946223330360764, concrete.GetCreepCoefficient(10, 1), 1.0e-7);
			Assert::AreEqual(0.5967595952014386, concrete.GetCreepCoefficient(28, 1), 1.0e-7);
			Assert::AreEqual(0.8393328402009491, concrete.GetCreepCoefficient(56, 1), 1.0e-7);
			Assert::AreEqual(1.079135485370252, concrete.GetCreepCoefficient(128, 1), 1.0e-7);
		}

		TEST_METHOD(SteamCuredConcrete)
		{
			LRFDTimeDependentConcrete concrete;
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

			{
				// this call only valid before LRFD 2005
				BDSAutoVersion av;
				BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
				Assert::AreEqual(0.75551897172962801, concrete.GetConcreteStrengthFactor());
			}
			Assert::ExpectException<XCreepCoefficient>([&]() {concrete.GetConcreteStrengthFactor(); });
			// back in the current edition: 1.56 - 0.008H and 2.00 - 0.014H, not the factors of the 3rd Edition that was used above
			Assert::AreEqual(1.00, concrete.GetRelativeHumidityFactorCreep(), 1.0e-10);
			Assert::AreEqual(1.02, concrete.GetRelativeHumidityFactorShrinkage(), 1.0e-10);

			Assert::AreEqual(40555186.953998156, concrete.GetFc(1));
			Assert::AreEqual(40557174.942530811, concrete.GetFc(10));
			Assert::AreEqual(40557316.949169643, concrete.GetFc(28));
			Assert::AreEqual(40557356.395634696, concrete.GetFc(56));
			Assert::AreEqual(40557378.584305011, concrete.GetFc(128));

			// LRFD 5.4.2.4-1 for f'c = 5 ksi and 0.150 kcf, with the change with time of ACI 209 (a = 4 seconds, b = 0.85)
			const auto get_Ec = [](Float64 age) { return 120000 * 0.150 * 0.150 * pow(5 * age / (4.0 / 86400 + 0.85 * age), 0.33); };
			Assert::AreEqual(get_Ec(1), concrete.GetEc(1) / ksi, 0.001);
			Assert::AreEqual(get_Ec(10), concrete.GetEc(10) / ksi, 0.001);
			Assert::AreEqual(get_Ec(28), concrete.GetEc(28) / ksi, 0.001);
			Assert::AreEqual(get_Ec(56), concrete.GetEc(56) / ksi, 0.001);
			Assert::AreEqual(get_Ec(128), concrete.GetEc(128) / ksi, 0.001);

			Assert::AreEqual(4013228.9557353212, concrete.GetShearFr(1));
			Assert::AreEqual(4013327.3174489806, concrete.GetShearFr(10));
			Assert::AreEqual(4013334.3435624219, concrete.GetShearFr(28));
			Assert::AreEqual(4013336.2952671489, concrete.GetShearFr(56));
			Assert::AreEqual(4013337.3931023092, concrete.GetShearFr(128));

			Assert::AreEqual(4013228.9557353212, concrete.GetFlexureFr(1));
			Assert::AreEqual(4013327.3174489806, concrete.GetFlexureFr(10));
			Assert::AreEqual(4013334.3435624219, concrete.GetFlexureFr(28));
			Assert::AreEqual(4013336.2952671489, concrete.GetFlexureFr(56));
			Assert::AreEqual(4013337.3931023092, concrete.GetFlexureFr(128));

			Assert::AreEqual(-0.00026049306785016525, concrete.GetFreeShrinkageStrain(100), 1.0e-11);
			auto shrinkage = concrete.GetFreeShrinkageStrainDetails(100);
			LRFDTimeDependentConcreteShrinkageDetails* shrinkage_details = (LRFDTimeDependentConcreteShrinkageDetails*)(shrinkage.get());
			Assert::AreEqual(-0.00026049306785016525, shrinkage_details->esh, 1.0e-11);
			Assert::AreEqual(97., shrinkage_details->shrinkage_duration);
			Assert::IsTrue(shrinkage_details->curingType == CuringType::Steam);
			Assert::AreEqual(1.0, shrinkage_details->kvs);
			Assert::AreEqual(1.02, shrinkage_details->khs);
			Assert::AreEqual(0.7265295462998868, shrinkage_details->kf, 1.0e-7);
			Assert::AreEqual(0.73232098731697270, shrinkage_details->ktd);

			Assert::AreEqual(0.0000000000000000, concrete.GetFreeShrinkageStrain(1));
			Assert::AreEqual(-5.864864290806428e-05, concrete.GetFreeShrinkageStrain(10), 1.0e-11);
			Assert::AreEqual(-0.00014709513781730466, concrete.GetFreeShrinkageStrain(28), 1.0e-11);
			Assert::AreEqual(-0.00021313036687279892, concrete.GetFreeShrinkageStrain(56), 1.0e-11);
			Assert::AreEqual(-0.000277108522232935, concrete.GetFreeShrinkageStrain(128), 1.0e-11);

			Assert::AreEqual(0.27946223330360764, concrete.GetCreepCoefficient(10, 1), 1.0e-7);
			auto creep = concrete.GetCreepCoefficientDetails(10, 1);
			LRFDTimeDependentConcreteCreepDetails* creep_details = (LRFDTimeDependentConcreteCreepDetails*)(creep.get());
			Assert::AreEqual(0.27946223330360764, creep_details->Ct, 1.0e-7);
			Assert::AreEqual(10.0, creep_details->age);
			Assert::AreEqual(1.0, creep_details->age_at_loading);
			Assert::AreEqual(40555186.953988515, creep_details->fci, 1.0);
			Assert::AreEqual(0.7265295462998868, creep_details->kf, 1.0e-7);
			Assert::AreEqual(0.0, creep_details->kc);
			Assert::AreEqual(1.0, creep_details->kvs);
			Assert::AreEqual(1.00, creep_details->khc, 1.0e-10);
			Assert::AreEqual(0.20244928330630524, creep_details->ktd, 1.0e-7);

			Assert::AreEqual(0.0000000000000000, concrete.GetCreepCoefficient(1, 1));
			Assert::AreEqual(0.27946223330360764, concrete.GetCreepCoefficient(10, 1), 1.0e-7);
			Assert::AreEqual(0.5967595952014386, concrete.GetCreepCoefficient(28, 1), 1.0e-7);
			Assert::AreEqual(0.8393328402009491, concrete.GetCreepCoefficient(56, 1), 1.0e-7);
			Assert::AreEqual(1.079135485370252, concrete.GetCreepCoefficient(128, 1), 1.0e-7);
		}

		// Steam cured, Type III cement: a = 0.7 days, b = 0.98. The strength at 1 day is 1/(0.7 + 0.98) of that at 28 days.
		TEST_METHOD(InitialModulus_IsTheModulusAtItsAge)
		{
			BDSAutoVersion av;
			auto concrete = CreateSteamCuredConcrete();
			concrete.UserEc28(true);
			concrete.SetEc28(4877 * ksi, 1.0);
			for (auto edition : { BDSManager::Edition::ThirdEdition2004, BDSManager::Edition::SeventhEdition2014, BDSManager::Edition::SeventhEditionWith2015Interims, BDSManager::Edition::NinthEdition2020 })
			{
				BDSManager::SetEdition(edition);
				Assert::AreEqual(6321.0, concrete.GetEc28() / ksi, 1.0); // ACI 209, 4877*sqrt(1.68)
				Assert::AreEqual(4877.0, concrete.GetEc(1.0) / ksi, 0.01);
				Assert::AreEqual(6321.3 * sqrt(7. / (0.7 + 0.98 * 7.)), concrete.GetEc(7.0) / ksi, 0.1);
				Assert::AreEqual(4877.0, concrete.CreateClone()->GetEc(1.0) / ksi, 0.01);
			}
		}

		// The LRFD equation, Ec proportional to f'c^0.33 since 2015, is used for a 28 day modulus and for one computed from strength
		TEST_METHOD(OtherModulus_FollowsTheLrfdEquation)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::SeventhEditionWith2015Interims);
			auto concrete = CreateSteamCuredConcrete();
			concrete.UserEc28(true);
			concrete.SetEc28(4877 * ksi, 1.0);
			concrete.SetEc28(6000 * ksi); // replaces the initial modulus
			Assert::AreEqual(6000 * pow(1 / 1.68, 0.33), concrete.GetEc(1.0) / ksi, 0.01);

			concrete.SetEc28(4877 * ksi, 1.0);
			concrete.UserEc28(false); // the initial modulus isn't used
			Assert::AreEqual(120000 * 0.150 * 0.150 * pow(6.0, 0.33), concrete.GetEc(1.0) / ksi, 0.5);
		}

		// K1 and K2 adjust the modulus that is estimated from the strength, not one that the user gave
		TEST_METHOD(CorrectionFactors_AreOnlyForTheEstimatedModulus)
		{
			BDSAutoVersion av;
			for (auto edition : { BDSManager::Edition::ThirdEditionWith2005Interims, BDSManager::Edition::NinthEdition2020 })
			{
				BDSManager::SetEdition(edition);
				auto concrete = CreateSteamCuredConcrete();
				const Float64 estimate = concrete.GetEc(1.0);
				concrete.SetEcCorrectionFactors(0.9, 0.8);
				Assert::AreEqual(0.72 * estimate / ksi, concrete.GetEc(1.0) / ksi, 0.001);

				concrete.UserEc28(true);
				concrete.SetEc28(4877 * ksi, 1.0);
				Assert::AreEqual(4877.0, concrete.GetEc(1.0) / ksi, 0.01);

				concrete.SetEc28(5000 * ksi);
				Assert::AreEqual(5000.0, concrete.GetEc(35.0) / ksi, 0.01); // the strength ratio is 1.0 at 0.7/(1 - 0.98) = 35 days
			}
		}

		// LRFD 5.4.2.4-1. f'c = 8 ksi and 0.150 kcf in US units, and the same concrete with the equation of the SI edition (2004, page 5-16)
		TEST_METHOD(EstimatedModulus_IsTheEquationOfTheSpecification)
		{
			BDSAutoVersion av;
			const auto get_Ec28 = [](BDSManager::Edition edition, BDSManager::Units units)
			{
				BDSManager::SetEdition(edition);
				BDSManager::SetUnits(units);
				auto concrete = CreateSteamCuredConcrete();
				concrete.SetFc28(8 * ksi);
				return concrete.GetEc(35.0); // the strength ratio is 1.0 at 0.7/(1 - 0.98) = 35 days
			};
			const Float64 MPa = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::MPa);
			Assert::AreEqual(33000 * pow(0.150, 1.5) * sqrt(8.), get_Ec28(BDSManager::Edition::ThirdEdition2004, BDSManager::Units::US) / ksi, 0.01);
			Assert::AreEqual(0.043 * pow(2402.77, 1.5) * sqrt(55.158), get_Ec28(BDSManager::Edition::ThirdEdition2004, BDSManager::Units::SI) / MPa, 1.0);
			Assert::AreEqual(120000 * 0.150 * 0.150 * pow(8., 0.33), get_Ec28(BDSManager::Edition::NinthEdition2020, BDSManager::Units::US) / ksi, 0.01);
		}

		// UHPC Guide Specifications Eq. 4.2.3-1, Ec = 2500 K1 f'c^0.33, for the 28 day value and for its change with time
		TEST_METHOD(EstimatedModulusOfUHPC_IsTheEquationOfTheUhpcGuide)
		{
			BDSAutoVersion av;
			for (auto type : { ConcreteType::UHPC, ConcreteType::PCI_UHPC })
			{
				for (auto edition : { BDSManager::Edition::SeventhEdition2014, BDSManager::Edition::NinthEdition2020 })
				{
					BDSManager::SetEdition(edition);
					auto concrete = CreateSteamCuredConcrete();
					concrete.SetType(type);
					concrete.SetFc28(25 * ksi);
					Assert::AreEqual(7232.0, concrete.GetEc(35.0) / ksi, 0.1); // the strength ratio is 1.0 at 35 days
					Assert::AreEqual(2500 * pow(25 / 1.68, 0.33), concrete.GetEc(1.0) / ksi, 0.1);

					concrete.SetEcCorrectionFactors(1.1, 1.0);
					Assert::AreEqual(1.1 * 7232.0, concrete.GetEc(35.0) / ksi, 0.1);
				}
			}
		}

		// kf, LRFD 5.4.2.3.2. f'ci = 6 ksi = 41.369 MPa
		TEST_METHOD(StrengthFactor_IsTheEquationOfTheUnits)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
			for (const auto& [units, kf] : { std::pair(BDSManager::Units::US, 5. / 7.), std::pair(BDSManager::Units::SI, 35 / 48.369) })
			{
				BDSManager::SetUnits(units);
				auto concrete = CreateSteamCuredConcrete();
				concrete.SetAgeAtInitialLoading(1.0); // f'ci is the strength at this age
				auto shrinkage = concrete.GetFreeShrinkageStrainDetails(28.0);
				Assert::AreEqual(kf, static_cast<LRFDTimeDependentConcreteShrinkageDetails*>(shrinkage.get())->kf, 0.00001);
				auto creep = concrete.GetCreepCoefficientDetails(28.0, 1.0);
				Assert::AreEqual(kf, static_cast<LRFDTimeDependentConcreteCreepDetails*>(creep.get())->kf, 0.00001);
			}
		}

		// LRFD 5.4.2.3.3 before 2005, kh = (140 - H)/70. The details are the first thing that is asked for.
		TEST_METHOD(ShrinkageBefore2005_ReportsTheHumidityFactor)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			const auto concrete = CreateSteamCuredConcrete(); // H = 75%
			auto shrinkage = concrete.GetFreeShrinkageStrainDetails(28.0);
			Assert::AreEqual(65. / 70., static_cast<LRFDTimeDependentConcreteShrinkageDetails*>(shrinkage.get())->khs, 0.00001);
		}

		TEST_METHOD(ChangedHumidity_UpdatesTheFactors)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			auto concrete = CreateSteamCuredConcrete();
			concrete.SetRelativeHumidity(70);
			Assert::AreEqual(1.02, concrete.GetRelativeHumidityFactorShrinkage(), 0.00001);
			Assert::AreEqual(1.00, concrete.GetRelativeHumidityFactorCreep(), 0.00001);
			concrete.SetRelativeHumidity(40);
			Assert::AreEqual(1.44, concrete.GetRelativeHumidityFactorShrinkage(), 0.00001);
			Assert::AreEqual(1.24, concrete.GetRelativeHumidityFactorCreep(), 0.00001);
		}

		TEST_METHOD(ChangedConcreteType_UpdatesTheModulus)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			auto concrete = CreateSteamCuredConcrete();
			concrete.SetFc28(25 * ksi);
			Assert::AreEqual(120000 * 0.150 * 0.150 * pow(25., 0.33), concrete.GetEc(35.0) / ksi, 0.1);
			concrete.SetType(ConcreteType::UHPC);
			Assert::AreEqual(2500 * pow(25., 0.33), concrete.GetEc(35.0) / ksi, 0.1);
		}

		TEST_METHOD(ChangedEditionOrUnits_UpdatesTheFactors)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			auto concrete = CreateSteamCuredConcrete(); // H = 75%
			concrete.SetFc28(8 * ksi);
			Assert::AreEqual(65. / 70., concrete.GetRelativeHumidityFactorShrinkage(), 0.00001);
			Assert::AreEqual(33000 * pow(0.150, 1.5) * sqrt(8.), concrete.GetEc(35.0) / ksi, 0.1);

			BDSManager::SetUnits(BDSManager::Units::SI);
			const Float64 MPa = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::MPa);
			Assert::AreEqual(0.043 * pow(2402.77, 1.5) * sqrt(55.158), concrete.GetEc(35.0) / MPa, 1.0);

			BDSManager::SetUnits(BDSManager::Units::US);
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			Assert::AreEqual(0.95, concrete.GetRelativeHumidityFactorShrinkage(), 0.00001); // 2.00 - 0.014H
			Assert::AreEqual(120000 * 0.150 * 0.150 * pow(8., 0.33), concrete.GetEc(35.0) / ksi, 0.1);
		}

		// UHPC Guide Specifications, strain = alpha_u*f'c/Ec with alpha_u = 0.85
		TEST_METHOD(ElasticCompressiveStrainLimit_UsesTheModulusOfTheConcrete)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			auto concrete = CreateSteamCuredConcrete();
			concrete.SetType(ConcreteType::UHPC);
			concrete.SetFc28(25 * ksi);

			// estimated, no modulus was given
			Assert::AreEqual(-0.85 * 25 / 7232.03, concrete.GetElasticCompressiveStrainLimit(), 1.0e-7);

			// estimated with K1
			concrete.SetEcCorrectionFactors(1.1, 1.0);
			Assert::AreEqual(-0.85 * 25 / (1.1 * 7232.03), concrete.GetElasticCompressiveStrainLimit(), 1.0e-7);

			// there is a value, but it isn't in use
			concrete.SetEc28(8000 * ksi);
			Assert::AreEqual(-0.85 * 25 / (1.1 * 7232.03), concrete.GetElasticCompressiveStrainLimit(), 1.0e-7);

			// given by the user, K1 isn't applied
			concrete.UserEc28(true);
			Assert::AreEqual(-0.85 * 25 / 8000, concrete.GetElasticCompressiveStrainLimit(), 1.0e-7);
		}

		// LRFD 5.4.2.3.2: f'ci of a member that isn't prestressed is the strength at initial loading, not at the end of curing.
		// Deck, f'c = 4 ksi, moist cured for 7 days and loaded at 14 days. ACI 209: f'c(14) = 4*14/(4.0 + 0.85*14) = 3.522 ksi
		TEST_METHOD(InitialStrength_IsTheStrengthAtInitialLoading)
		{
			BDSAutoVersion av;
			LRFDTimeDependentConcrete concrete;
			concrete.SetTimeAtCasting(100.0);
			concrete.SetCuringType(CuringType::Moist);
			concrete.SetCureTime(7.0);
			concrete.SetAgeAtInitialLoading(14.0);
			concrete.SetRelativeHumidity(75.);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			concrete.SetA(WBFL::Units::ConvertToSysUnits(4.0, WBFL::Units::Measure::Day));
			concrete.SetBeta(0.85);
			concrete.SetFc28(4 * ksi);
			const Float64 fci = 4 * 14 / (4.0 + 0.85 * 14);
			const Float64 kf = 5 / (1 + fci);

			// 28 days after the end of curing, and 28 days after loading
			const auto check = [&](Float64 ktd)
			{
				auto shrinkage = concrete.GetFreeShrinkageStrainDetails(100. + 7 + 28);
				Assert::AreEqual(kf, static_cast<LRFDTimeDependentConcreteShrinkageDetails*>(shrinkage.get())->kf, 1.0e-6);
				Assert::AreEqual(ktd, static_cast<LRFDTimeDependentConcreteShrinkageDetails*>(shrinkage.get())->ktd, 1.0e-6);
				auto creep = concrete.GetCreepCoefficientDetails(100. + 14 + 28, 100. + 14);
				const auto* pCreep = static_cast<LRFDTimeDependentConcreteCreepDetails*>(creep.get());
				Assert::AreEqual(kf, pCreep->kf, 1.0e-6);
				Assert::AreEqual(ktd, pCreep->ktd, 1.0e-6);
				Assert::AreEqual(fci, pCreep->fci / ksi, 1.0e-6);
			};
			BDSManager::SetEdition(BDSManager::Edition::FourthEdition2007);
			check(28 / (61 - 4 * fci + 28));
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			check(28 / (12 * (100 - 4 * fci) / (fci + 20) + 28));
		}

	private:
		static inline const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);

		// f'ci = 6 ksi at 1 day
		static LRFDTimeDependentConcrete CreateSteamCuredConcrete()
		{
			LRFDTimeDependentConcrete concrete;
			concrete.SetTimeAtCasting(0.0);
			concrete.SetCureTime(1.0);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetRelativeHumidity(75.);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			concrete.SetStrengthDensity(density);
			concrete.SetWeightDensity(density);
			concrete.SetA(WBFL::Units::ConvertToSysUnits(0.7, WBFL::Units::Measure::Day));
			concrete.SetBeta(0.98);
			concrete.SetFc28(6 * ksi, 1.0);
			return concrete;
		}
	};
}
