#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestCreepCoefficient)
	{
	public:
		
		// kc is a function of the time under load, t - ti (LRFD Figure 5.4.2.3.2-1, 2004). V/S = 3 in, H = 70%, f'c = 6 ksi.
		// Loaded at 90 days, creep at 120 days: kc is for 30 days
		//    kc = [30/(26e^(0.36*3) + 30)]/[30/(45 + 30)]*(1.80 + 1.77e^(-0.54*3))/2.587 = 0.5850
		//    kf = 1/(0.67 + 6/9) = 0.7481
		//    Ct = 3.5*0.5850*0.7481*(1.58 - 70/120)*90^-0.118*30^0.6/(10 + 30^0.6) = 0.3904
		TEST_METHOD(SizeFactorUsesTheTimeUnderLoad)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			const Float64 day = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
			CreepCoefficient creep;
			creep.SetRelHumidity(70);
			creep.SetVolume(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch3));
			creep.SetSurfaceArea(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch2));
			creep.SetFci(WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::KSI));
			creep.SetCuringMethod(CreepCoefficient::CuringMethod::Normal);
			Assert::AreEqual(0.3904, creep.GetCreepCoefficient(120 * day, 90 * day), 0.0001);

			// there isn't any creep when the load is applied
			Assert::AreEqual(0.0, creep.GetCreepCoefficient(90 * day, 90 * day));
		}

		TEST_METHOD(NormalCuring)
		{
			BDSAutoVersion av;

			CreepCoefficient creep;
			creep.SetRelHumidity(75);
			creep.SetVolume(WBFL::Units::ConvertToSysUnits(10.0,WBFL::Units::Measure::Inch3));
			creep.SetSurfaceArea(WBFL::Units::ConvertToSysUnits(7.0,WBFL::Units::Measure::Inch2));
			creep.SetFci(WBFL::Units::ConvertToSysUnits(5.0,WBFL::Units::Measure::KSI));
			creep.SetCuringMethod(CreepCoefficient::CuringMethod::Normal);

			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // became invalid in 2005
			Assert::ExpectException<XCreepCoefficient>([&]() {creep.GetKf(); });

			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994); // version of LRFD where both US and SI are valid
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(172800.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.81595648232094276, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(1.0458686681362190, creep.GetKtd(WBFL::Units::ConvertToSysUnits(2.0,WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.239120182972231, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(1.568894429492361, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(172800.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.8107353233737583, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(1.0444222588878544, creep.GetKtd(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.237256563763428, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(1.557680643653562, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
		}

		TEST_METHOD(AcceleratedCuring)
		{
			BDSAutoVersion av;

			CreepCoefficient creep;
			creep.SetRelHumidity(75);
			creep.SetVolume(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Inch3));
			creep.SetSurfaceArea(WBFL::Units::ConvertToSysUnits(7.0, WBFL::Units::Measure::Inch2));
			creep.SetFci(WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI));
			creep.SetCuringMethod(CreepCoefficient::CuringMethod::Accelerated);

			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // became invalid in 2005
			Assert::ExpectException<XCreepCoefficient>([&]() {creep.GetKf(); });

			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994); // version of LRFD where both US and SI are valid
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(691200.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.81595648232094276, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(1.0458686681362190, creep.GetKtd(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.0, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(1.312997286834281, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(691200.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.8107353233737583, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(1.0444222588878544, creep.GetKtd(WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.0, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(1.303595304980064, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(2.0, WBFL::Units::Measure::Day)), 1.0e-12);
		}

		TEST_METHOD(LimitingVSRatio)
		{
			BDSAutoVersion av;

			CreepCoefficient creep;
			creep.SetRelHumidity(75);
			creep.SetVolume(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Inch3));
			creep.SetSurfaceArea(WBFL::Units::ConvertToSysUnits(7.0, WBFL::Units::Measure::Inch2));
			creep.SetFci(WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI));
			creep.SetCuringMethod(CreepCoefficient::CuringMethod::Normal);

			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // became invalid in 2005
			Assert::ExpectException<XCreepCoefficient>([&]() {creep.GetKf(); });

			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994); // version of LRFD where both US and SI are valid
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.81595648232094276, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(0.16879206127745114, creep.GetKtd(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.384378376530911, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)), 1.0e-12);

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(864000.0, creep.GetAdjustedInitialAge(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)));
			Assert::AreEqual(0.8107353233737583, creep.GetKf(), 1.0e-12);
			Assert::AreEqual(0.17400435400684902, creep.GetKtd(WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)), 1.0e-12);
			Assert::AreEqual(0.390825855263714, creep.GetCreepCoefficient(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Day), WBFL::Units::ConvertToSysUnits(10.0, WBFL::Units::Measure::Day)), 1.0e-12);
		}
	};
}
