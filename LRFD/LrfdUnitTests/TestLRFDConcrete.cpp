#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;
using namespace WBFL::Materials;

namespace LrfdUnitTests
{
	TEST_CLASS(TestLRFDConcrete)
	{
	public:
		
		TEST_METHOD(Test)
		{
			// US units
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);
			WBFL::Units::System::SetAngleUnit(WBFL::Units::Measure::Radian);

			auto fci = WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI);
			auto fc  = WBFL::Units::ConvertToSysUnits(7.0, WBFL::Units::Measure::KSI);
			auto density = WBFL::Units::ConvertToSysUnits(0.160, WBFL::Units::Measure::KipPerFeet3);
			auto wDensity = WBFL::Units::ConvertToSysUnits(0.165, WBFL::Units::Measure::KipPerFeet3);
			auto Eci = WBFL::Units::ConvertToSysUnits(4000.0, WBFL::Units::Measure::KSI);
			auto Ec = WBFL::Units::ConvertToSysUnits(4600.0, WBFL::Units::Measure::KSI);
			auto frShear = WBFL::Units::ConvertToSysUnits(0.650, WBFL::Units::Measure::KSI);
			auto frFlexure = WBFL::Units::ConvertToSysUnits(0.700, WBFL::Units::Measure::KSI);

			SimpleConcrete initial(_T("Initial"), fci, density, wDensity, Eci, frShear, frFlexure);
			SimpleConcrete final(_T("Final"), fc, density, wDensity, Ec, frShear, frFlexure);
			SimpleConcrete final90(_T("Final90"), 1.5*fc, density, wDensity, Ec, frShear, frFlexure);

			LRFDConcrete concrete(initial, final, 1, 28);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.5, WBFL::Units::Measure::Inch));
			concrete.SetRelativeHumidity(40.0);
			concrete.SetCureTime(1.0);
			concrete.SetAgeAtInitialLoading(1.0);
			concrete.SetCuringType(CuringType::Moist);

			Assert::IsFalse(concrete.Use90DayStrength());
			Assert::AreEqual(1.0, concrete.GetLambda());

			// PCI UHPC Default parameters
			Assert::AreEqual(0.0, concrete.GetFirstCrackingStrength());
			Assert::AreEqual(0.0, concrete.GetPostCrackingTensileStrength());
			Assert::AreEqual(0.0, concrete.GetAutogenousShrinkage());

			concrete.SetFirstCrackingStrength(1.0);
			concrete.SetPostCrackingTensileStrength(1.0);
			concrete.SetAutogenousShrinkage(1.0);

			Assert::AreEqual(1.0, concrete.GetFirstCrackingStrength());
			Assert::AreEqual(1.0, concrete.GetPostCrackingTensileStrength());
			Assert::AreEqual(1.0, concrete.GetAutogenousShrinkage());

			// UHPC Default parameters
			Assert::AreEqual(0.85, concrete.GetCompressionResponseReductionFactor());
			Assert::AreEqual(0.0, concrete.GetElasticTensileStrainLimit());
			Assert::AreEqual(0.0, concrete.GetInitialEffectiveCrackingStrength());
			Assert::AreEqual(0.0, concrete.GetDesignEffectiveCrackingStrength());
			Assert::AreEqual(0.0, concrete.GetCrackLocalizationStrength());
			Assert::AreEqual(0.0, concrete.GetCrackLocalizationStrain());
			Assert::AreEqual(1.0, concrete.GetFiberOrientationReductionFactor());
			Assert::AreEqual(-0.0012934782608695656, concrete.GetElasticCompressiveStrainLimit());
			bool bIsExperimental;
			Assert::AreEqual(-0.0035, concrete.GetCompressiveStrainLimit(&bIsExperimental));
			Assert::IsFalse(bIsExperimental);

			concrete.SetCompressionResponseReductionFactor(2.0);
			concrete.SetElasticTensileStrainLimit(2.0);
			concrete.SetInitialEffectiveCrackingStrength(2.0);
			concrete.SetDesignEffectiveCrackingStrength(2.0);
			concrete.SetCrackLocalizationStrength(2.0);
			concrete.SetCrackLocalizationStrain(2.0);
			concrete.SetFiberOrientationReductionFactor(2.0);

			Assert::AreEqual(2.0, concrete.GetCompressionResponseReductionFactor());
			Assert::AreEqual(2.0, concrete.GetElasticTensileStrainLimit());
			Assert::AreEqual(2.0, concrete.GetInitialEffectiveCrackingStrength());
			Assert::AreEqual(2.0, concrete.GetDesignEffectiveCrackingStrength());
			Assert::AreEqual(2.0, concrete.GetCrackLocalizationStrength());
			Assert::AreEqual(2.0, concrete.GetCrackLocalizationStrain());
			Assert::AreEqual(2.0, concrete.GetFiberOrientationReductionFactor());

			// Time dependent values
			Assert::AreEqual(0.0, concrete.GetFc(0), 0.00001);
			Assert::AreEqual(5.0, concrete.GetFc(1), 0.00001);
			Assert::AreEqual(5.0, concrete.GetFc(10), 0.00001);
			Assert::AreEqual(7.0, concrete.GetFc(28), 0.00001);
			Assert::AreEqual(7.0, concrete.GetFc(56), 0.00001);
			Assert::AreEqual(7.0, concrete.GetFc(90), 0.00001);

			Assert::AreEqual(0.0, concrete.GetEc(0), 0.00001);
			Assert::AreEqual(4000.0, concrete.GetEc(1), 0.00001);
			Assert::AreEqual(4000.0, concrete.GetEc(10), 0.00001);
			Assert::AreEqual(4600.0, concrete.GetEc(28), 0.00001);
			Assert::AreEqual(4600.0, concrete.GetEc(56), 0.00001);
			Assert::AreEqual(4600.0, concrete.GetEc(90), 0.00001);

			Assert::AreEqual(0.0, concrete.GetShearFr(0), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(1), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(10), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(28), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(56), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(90), 0.00001);

			Assert::AreEqual(0.0, concrete.GetFlexureFr(0), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(1), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(10), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(28), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(56), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(90), 0.00001);

			// Creep and shrinkage changed in 2005 and 2015
			// Test pre2005, 2005-pre 2015, and 2015 and later
			{
				BDSAutoVersion av;
				BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(1), 0.00001);
				Assert::AreEqual(-0.00006366200387868, concrete.GetFreeShrinkageStrain(10), 0.00001);
				Assert::AreEqual(-0.00015330435508805, concrete.GetFreeShrinkageStrain(28), 0.00001);
				Assert::AreEqual(-0.00024174830330436, concrete.GetFreeShrinkageStrain(56), 0.00001);
				Assert::AreEqual(-0.00030886349645305, concrete.GetFreeShrinkageStrain(90), 0.00001);

				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(0, 0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(1, 1), 0.00001);
				Assert::AreEqual(0.35149906089825150, concrete.GetCreepCoefficient(10, 1), 0.00001);
				Assert::AreEqual(0.61296524339706626, concrete.GetCreepCoefficient(28, 1), 0.00001);
				Assert::AreEqual(0.86287074235688677, concrete.GetCreepCoefficient(56, 1), 0.00001);
				Assert::AreEqual(1.0654700927529588, concrete.GetCreepCoefficient(90, 1), 0.00001);
			}

			{
				BDSAutoVersion av;
				BDSManager::SetEdition(BDSManager::Edition::SeventhEdition2014);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(1), 0.00001);
				Assert::AreEqual(-0.00010368000000000000, concrete.GetFreeShrinkageStrain(10), 0.00001);
				Assert::AreEqual(-0.00022870588235294117, concrete.GetFreeShrinkageStrain(28), 0.00001);
				Assert::AreEqual(-0.00032999999999999994, concrete.GetFreeShrinkageStrain(56), 0.00001);
				Assert::AreEqual(-0.00039433846153846157, concrete.GetFreeShrinkageStrain(90), 0.00001);

				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(0, 0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(1, 1), 0.00001);
				Assert::AreEqual(0.35339999999999999, concrete.GetCreepCoefficient(10, 1), 0.00001);
				Assert::AreEqual(0.77955882352941175, concrete.GetCreepCoefficient(28, 1), 0.00001);
				Assert::AreEqual(1.1248263888888888, concrete.GetCreepCoefficient(56, 1), 0.00001);
				Assert::AreEqual(1.3441282051282051, concrete.GetCreepCoefficient(90, 1), 0.00001);
			}


			{
				BDSAutoVersion av;
				BDSManager::SetEdition(BDSManager::Edition::SeventhEditionWith2015Interims);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetFreeShrinkageStrain(1), 0.00001);
				Assert::AreEqual(-0.00010936708860759493, concrete.GetFreeShrinkageStrain(10), 0.00001);
				Assert::AreEqual(-0.00023779816513761466, concrete.GetFreeShrinkageStrain(28), 0.00001);
				Assert::AreEqual(-0.00033918629550321202, concrete.GetFreeShrinkageStrain(56), 0.00001);
				Assert::AreEqual(-0.00040238618524332813, concrete.GetFreeShrinkageStrain(90), 0.00001);

				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(0, 0), 0.00001);
				Assert::AreEqual(0.0, concrete.GetCreepCoefficient(1, 1), 0.00001);
				Assert::AreEqual(0.37278481012658232, concrete.GetCreepCoefficient(10, 1), 0.00001);
				Assert::AreEqual(0.81055045871559628, concrete.GetCreepCoefficient(28, 1), 0.00001);
				Assert::AreEqual(1.1561384725196289, concrete.GetCreepCoefficient(56, 1), 0.00001);
				Assert::AreEqual(1.3715593929879646, concrete.GetCreepCoefficient(90, 1), 0.00001);
			}

			concrete.Use90DayStrength(final90);
			Assert::IsTrue(concrete.Use90DayStrength());
			Assert::AreEqual(7.0, concrete.GetFc(90), 0.00001);
			Assert::AreEqual(10.5, concrete.GetFc(91), 0.00001);
			Assert::AreEqual(4600.0, concrete.GetEc(91), 0.00001);
			Assert::AreEqual(0.65, concrete.GetShearFr(91), 0.00001);
			Assert::AreEqual(0.7, concrete.GetFlexureFr(91), 0.00001);
			Assert::AreEqual(-0.00040373831775700935, concrete.GetFreeShrinkageStrain(91), 0.00001);
			Assert::AreEqual(1.3761682242990654, concrete.GetCreepCoefficient(91, 1), 0.00001);
		}

		// LRFD 2004, 5.4.2.3.3 and C5.4.2.3.3-1: steam cured for 1 day, 70% humidity, V/S = 3 in, dried for 90 days.
		// The equation is written once with constants for inches and once for millimeters.
		TEST_METHOD(ShrinkageBefore2005_SizeFactor_UsesTheConstantsOfItsUnits)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			LRFDConcrete concrete;
			concrete.SetTimeAtCasting(0.);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(1.);
			concrete.SetRelativeHumidity(70);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));

			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(-238.7e-6, concrete.GetFreeShrinkageStrain(91.), 0.1e-6);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(-238.5e-6, concrete.GetFreeShrinkageStrain(91.), 0.1e-6);
		}

		// kf, LRFD 5.4.2.3.2. f'ci = 6 ksi = 41.369 MPa
		TEST_METHOD(StrengthFactor_IsTheEquationOfTheUnits)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			const SimpleConcrete initial(_T("Initial"), 6 * ksi, density, density, 4500 * ksi, 0.6 * ksi, 0.6 * ksi);
			const SimpleConcrete final(_T("Final"), 8 * ksi, density, density, 5000 * ksi, 0.7 * ksi, 0.7 * ksi);
			LRFDConcrete concrete;
			concrete.SetConcreteModels(initial, final);
			concrete.SetStartTime(0.);
			concrete.SetStepTime(28.);
			concrete.SetTimeAtCasting(0.);
			concrete.SetAgeAtInitialLoading(1.);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(1.);
			concrete.SetRelativeHumidity(70);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			for (const auto& [units, kf] : { std::pair(BDSManager::Units::US, 5. / 7.), std::pair(BDSManager::Units::SI, 35 / 48.369) })
			{
				BDSManager::SetUnits(units);
				auto shrinkage = concrete.GetFreeShrinkageStrainDetails(28.0);
				Assert::AreEqual(kf, static_cast<LRFDConcreteShrinkageDetails*>(shrinkage.get())->kf, 0.00001);
				auto creep = concrete.GetCreepCoefficientDetails(28.0, 1.0);
				Assert::AreEqual(kf, static_cast<LRFDConcreteCreepDetails*>(creep.get())->kf, 0.00001);
			}
		}

		// LRFD 5.4.2.3.2-2, 1.45 - 0.13(V/S) = 0.93 for V/S = 4 in. The lower limit is 0.0 in the 2006 interims, 1.0 before and after
		TEST_METHOD(SizeFactor_HasTheLowerLimitOfTheEdition)
		{
			BDSAutoVersion av;
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			const SimpleConcrete initial(_T("Initial"), 6 * ksi, density, density, 4500 * ksi, 0.6 * ksi, 0.6 * ksi);
			const SimpleConcrete final(_T("Final"), 8 * ksi, density, density, 5000 * ksi, 0.7 * ksi, 0.7 * ksi);
			LRFDConcrete concrete;
			concrete.SetConcreteModels(initial, final);
			concrete.SetStartTime(0.);
			concrete.SetStepTime(28.);
			concrete.SetTimeAtCasting(0.);
			concrete.SetAgeAtInitialLoading(1.);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(1.);
			concrete.SetRelativeHumidity(70);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(4.0, WBFL::Units::Measure::Inch));
			for (const auto& [edition, ks] : { std::pair(BDSManager::Edition::ThirdEditionWith2005Interims, 1.0),
				std::pair(BDSManager::Edition::ThirdEditionWith2006Interims, 0.93), std::pair(BDSManager::Edition::FourthEdition2007, 1.0) })
			{
				BDSManager::SetEdition(edition);
				BDSManager::SetUnits(BDSManager::Units::US);
				auto shrinkage = concrete.GetFreeShrinkageStrainDetails(28.0);
				Assert::AreEqual(ks, static_cast<LRFDConcreteShrinkageDetails*>(shrinkage.get())->kvs, 1.0e-10);
				auto creep = concrete.GetCreepCoefficientDetails(28.0, 1.0);
				Assert::AreEqual(ks, static_cast<LRFDConcreteCreepDetails*>(creep.get())->kvs, 1.0e-10);
			}
		}

		// LRFD 5.4.2.3.2-2 and -5 of the SI edition with the 2006 interims. V/S = 3 in = 76.2 mm, f'ci = 6 ksi = 41.36854 MPa
		TEST_METHOD(SizeAndTimeFactors_AreTheEquationsOfTheUnits)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			const SimpleConcrete initial(_T("Initial"), 6 * ksi, density, density, 4500 * ksi, 0.6 * ksi, 0.6 * ksi);
			const SimpleConcrete final(_T("Final"), 8 * ksi, density, density, 5000 * ksi, 0.7 * ksi, 0.7 * ksi);
			LRFDConcrete concrete;
			concrete.SetConcreteModels(initial, final);
			concrete.SetStartTime(0.);
			concrete.SetStepTime(28.);
			concrete.SetTimeAtCasting(0.);
			concrete.SetAgeAtInitialLoading(1.);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(1.);
			concrete.SetRelativeHumidity(70);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			struct Case { BDSManager::Units units; Float64 ks; Float64 ktd; };
			for (const auto& c : { Case{BDSManager::Units::US, 1.45 - 0.13 * 3, 28 / (61. - 4 * 6 + 28)}, Case{BDSManager::Units::SI, 1.45 - 0.0051 * 76.2, 28 / (61 - 0.58 * 41.36854 + 28)} })
			{
				BDSManager::SetUnits(c.units);
				auto shrinkage = concrete.GetFreeShrinkageStrainDetails(29.0);
				Assert::AreEqual(c.ks, static_cast<LRFDConcreteShrinkageDetails*>(shrinkage.get())->kvs, 1.0e-6);
				Assert::AreEqual(c.ktd, static_cast<LRFDConcreteShrinkageDetails*>(shrinkage.get())->ktd, 1.0e-6);
				auto creep = concrete.GetCreepCoefficientDetails(29.0, 1.0);
				Assert::AreEqual(c.ks, static_cast<LRFDConcreteCreepDetails*>(creep.get())->kvs, 1.0e-6);
				Assert::AreEqual(c.ktd, static_cast<LRFDConcreteCreepDetails*>(creep.get())->ktd, 1.0e-6);
			}
		}

		// The strength in the details is in system units for every edition and both units of the specification.
		// Before 2005 it is f'c at 28 days, later it is f'ci.
		TEST_METHOD(CreepDetails_StrengthIsInSystemUnits)
		{
			BDSAutoVersion av;
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			const SimpleConcrete initial(_T("Initial"), 6 * ksi, density, density, 4500 * ksi, 0.6 * ksi, 0.6 * ksi);
			const SimpleConcrete final(_T("Final"), 8 * ksi, density, density, 5000 * ksi, 0.7 * ksi, 0.7 * ksi);
			LRFDConcrete concrete;
			concrete.SetConcreteModels(initial, final);
			concrete.SetStartTime(0.);
			concrete.SetStepTime(28.);
			concrete.SetTimeAtCasting(0.);
			concrete.SetAgeAtInitialLoading(1.);
			concrete.SetCuringType(CuringType::Steam);
			concrete.SetCureTime(1.);
			concrete.SetRelativeHumidity(70);
			concrete.SetVSRatio(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch));
			struct Case { BDSManager::Edition edition; BDSManager::Units units; Float64 fc; };
			for (const auto& c : { Case{BDSManager::Edition::ThirdEdition2004, BDSManager::Units::US, 8.}, Case{BDSManager::Edition::ThirdEdition2004, BDSManager::Units::SI, 8.},
				Case{BDSManager::Edition::FourthEdition2007, BDSManager::Units::US, 6.}, Case{BDSManager::Edition::NinthEdition2020, BDSManager::Units::US, 6.} })
			{
				BDSManager::SetEdition(c.edition);
				BDSManager::SetUnits(c.units);
				auto creep = concrete.GetCreepCoefficientDetails(29.0, 1.0);
				Assert::AreEqual(c.fc, static_cast<LRFDConcreteCreepDetails*>(creep.get())->fci / ksi, 1.0e-6);
			}
		}

		// K1 and K2 came into LRFD 5.4.2.4 with the 2005 interims. The caller gives the final moduli of this model with the
		// factors already in them when they apply, so GetEc returns the given moduli for every edition.
		TEST_METHOD(ModulusOfElasticity_IsNotAdjustedForK1K2)
		{
			BDSAutoVersion av;
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			const Float64 density = WBFL::Units::ConvertToSysUnits(0.150, WBFL::Units::Measure::KipPerFeet3);
			LRFDConcrete concrete;
			concrete.SetConcreteModels(SimpleConcrete(_T("Initial"), 6 * ksi, density, density, 4500 * ksi, 0.6 * ksi, 0.6 * ksi),
				SimpleConcrete(_T("Final"), 8 * ksi, density, density, 5000 * ksi, 0.7 * ksi, 0.7 * ksi));
			concrete.SetStartTime(0.);
			concrete.SetStepTime(28.);
			concrete.SetEcCorrectionFactors(0.9, 0.8);
			for (auto edition : { BDSManager::Edition::ThirdEdition2004, BDSManager::Edition::ThirdEditionWith2005Interims, BDSManager::Edition::NinthEdition2020 })
			{
				BDSManager::SetEdition(edition);
				Assert::AreEqual(4500., concrete.GetEc(1.0) / ksi, 1.0e-6);
				Assert::AreEqual(5000., concrete.GetEc(30.0) / ksi, 1.0e-6);
			}
		}
	};
}
