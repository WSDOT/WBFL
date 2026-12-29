#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	// The expected values are worked by hand from the equations in the US and SI editions of the specification
	// for V/S = 3 in = 76.2 mm and f'c = 6 ksi = 41.369 MPa
	TEST_CLASS(TestCreepShrinkageFactors)
	{
	public:
		TEST_METHOD(Before2005_SizeFactors)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.686695, CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(VS, 90.), 1.0e-5);
			Assert::AreEqual(0.673686, CreepShrinkageFactors::CreepSizeFactorBefore2005(VS, 90.), 1.0e-5);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(0.686103, CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(VS, 90.), 1.0e-5);
			Assert::AreEqual(0.672719, CreepShrinkageFactors::CreepSizeFactorBefore2005(VS, 90.), 1.0e-5);
		}

		// V/S isn't more than 6 in (150 mm) in the equations. For V/S = 12 in the shrinkage equation would give -0.036
		TEST_METHOD(Before2005_SizeFactors_LimitTheVolumeToSurfaceRatio)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.498, CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(4 * VS, 2000.), 0.0005);
			Assert::AreEqual(0.664, CreepShrinkageFactors::CreepSizeFactorBefore2005(4 * VS, 2000.), 0.0005);

			BDSManager::SetUnits(BDSManager::Units::SI);
			const Float64 VS150 = WBFL::Units::ConvertToSysUnits(150., WBFL::Units::Measure::Millimeter);
			Assert::AreEqual(CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(VS150, 2000.), CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(4 * VS, 2000.), 1.0e-10);
			Assert::AreEqual(CreepShrinkageFactors::CreepSizeFactorBefore2005(VS150, 2000.), CreepShrinkageFactors::CreepSizeFactorBefore2005(4 * VS, 2000.), 1.0e-10);
		}

		// Table 5.4.2.3.3-1
		TEST_METHOD(Before2005_ShrinkageHumidityFactor)
		{
			Assert::AreEqual(1.43, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(40), 0.005);
			Assert::AreEqual(1.00, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(70), 0.005);
			Assert::AreEqual(0.86, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(80), 0.005);
			Assert::AreEqual(0.43, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(90), 0.005);
			Assert::AreEqual(0.00, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(100), 1.0e-10);
			Assert::AreEqual(0.00, CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(101), 1.0e-10); // never negative
		}

		TEST_METHOD(Before2005_StrengthFactor)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.74813, CreepShrinkageFactors::StrengthFactorBefore2005(fc), 1.0e-5);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(0.74368, CreepShrinkageFactors::StrengthFactorBefore2005(fc), 1.0e-5);
		}

		TEST_METHOD(Before2005_CreepFactors)
		{
			Assert::AreEqual(1.58 - 70. / 120., CreepShrinkageFactors::CreepHumidityFactorBefore2005(70), 1.0e-10);
			Assert::AreEqual(0.42476, CreepShrinkageFactors::CreepTimeFactorBefore2005(28), 1.0e-5);
		}

		TEST_METHOD(LoadingAgeFactor)
		{
			Assert::AreEqual(1.0, CreepShrinkageFactors::LoadingAgeFactor(1.0), 1.0e-10);
			Assert::AreEqual(0.79484, CreepShrinkageFactors::LoadingAgeFactor(7.0), 1.0e-5);
		}

		TEST_METHOD(SizeFactor)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(1.06, CreepShrinkageFactors::SizeFactor(VS), 1.0e-10);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(1.06138, CreepShrinkageFactors::SizeFactor(VS), 1.0e-5);
		}

		// For V/S = 6 in the equation gives 0.67
		TEST_METHOD(SizeFactor_LowerLimitDependsOnTheEdition)
		{
			BDSAutoVersion av;
			for (const auto& [edition, ks] : { std::pair(BDSManager::Edition::ThirdEditionWith2005Interims, 1.0),
				std::pair(BDSManager::Edition::ThirdEditionWith2006Interims, 0.67), std::pair(BDSManager::Edition::FourthEdition2007, 1.0) })
			{
				BDSManager::SetEdition(edition);
				BDSManager::SetUnits(BDSManager::Units::US);
				Assert::AreEqual(ks, CreepShrinkageFactors::SizeFactor(2 * VS), 1.0e-10);
			}
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.0, CreepShrinkageFactors::SizeFactor(5 * VS), 1.0e-10);
		}

		TEST_METHOD(HumidityFactors)
		{
			Assert::AreEqual(1.44, CreepShrinkageFactors::ShrinkageHumidityFactor(40), 1.0e-10);
			Assert::AreEqual(1.24, CreepShrinkageFactors::CreepHumidityFactor(40), 1.0e-10);
		}

		TEST_METHOD(StrengthFactor)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(5. / 7., CreepShrinkageFactors::StrengthFactor(fc), 1.0e-5);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(35 / 48.369, CreepShrinkageFactors::StrengthFactor(fc), 1.0e-5);
		}

		TEST_METHOD(TimeDevelopmentFactor)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims);
			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(28 / (61 - 0.58 * 41.36854 + 28), CreepShrinkageFactors::TimeDevelopmentFactor(28, fc), 1.0e-5);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(28. / 65., CreepShrinkageFactors::TimeDevelopmentFactor(28, fc), 1.0e-5);

			// PCI-UHPC uses the 2015 equation in every edition
			const Float64 ktd2015 = 28 / (12 * 76. / 26. + 28);
			Assert::AreEqual(ktd2015, CreepShrinkageFactors::TimeDevelopmentFactor2015(28, fc), 1.0e-5);
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
			Assert::AreEqual(ktd2015, CreepShrinkageFactors::TimeDevelopmentFactor(28, fc), 1.0e-5);
		}

	private:
		static inline const Float64 VS = WBFL::Units::ConvertToSysUnits(3.0, WBFL::Units::Measure::Inch);
		static inline const Float64 fc = WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::KSI);
	};
}
