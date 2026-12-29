#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestCreepCoefficient2005)
	{
	public:
		
		TEST_METHOD(Test)
		{
         BDSAutoVersion av;
         BDSManager::SetUnits(BDSManager::Units::US);
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);


         CreepCoefficient2005 creep;
         creep.SetCuringMethod(CreepCoefficient2005::CuringMethod::Accelerated);
         creep.SetFci(WBFL::Units::ConvertToSysUnits(8.0, WBFL::Units::Measure::KSI));
         creep.SetCuringMethodTimeAdjustmentFactor(WBFL::Units::ConvertToSysUnits(7, WBFL::Units::Measure::Day));
         creep.SetRelHumidity(75);
         creep.SetSurfaceArea(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch2));
         creep.SetVolume(WBFL::Units::ConvertToSysUnits(2.88, WBFL::Units::Measure::Inch3));

         Float64 ti = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
         Float64 t = WBFL::Units::ConvertToSysUnits(120, WBFL::Units::Measure::Day);
         Assert::IsTrue(IsEqual(creep.GetKvs(), 1.0756));
         Assert::IsTrue(IsEqual(creep.GetKf(), 0.55555));
         Assert::IsTrue(IsEqual(creep.GetKhc(), 0.96));
         Assert::IsTrue(IsEqual(creep.GetKtd(t), 0.805369));
         Assert::IsTrue(IsEqual(creep.GetCreepCoefficient(t, ti), 0.877805));
      }

		// Moist curing: the age at loading is reduced by 6 days (NCHRP 496, Equation 52), but not to less than one day.
		// At 6 days it was zero, so the loading age factor, ti^-0.118, was infinite.
		TEST_METHOD(NormalCuring_AdjustedAgeIsAtLeastOneDay)
		{
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         const Float64 day = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
         CreepCoefficient2005 creep;
         creep.SetCuringMethod(CreepCoefficient2005::CuringMethod::Normal);
         creep.SetCuringMethodTimeAdjustmentFactor(7 * day);
         for (Float64 ti : { 1.0, 5.0, 6.0, 6.1, 6.5, 7.0 })
         {
            Assert::AreEqual(1.0, creep.GetAdjustedInitialAge(ti * day) / day, 1.0e-10);
         }
         Assert::AreEqual(4.0, creep.GetAdjustedInitialAge(10 * day) / day, 1.0e-10);
		}

		// Accelerated curing: the age isn't adjusted, not even below one day
		TEST_METHOD(AcceleratedCuring_AgeIsNotAdjusted)
		{
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         const Float64 day = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
         CreepCoefficient2005 creep;
         creep.SetCuringMethod(CreepCoefficient2005::CuringMethod::Accelerated);
         creep.SetCuringMethodTimeAdjustmentFactor(7 * day);
         Assert::AreEqual(0.75, creep.GetAdjustedInitialAge(0.75 * day) / day, 1.0e-10);
         Assert::AreEqual(6.0, creep.GetAdjustedInitialAge(6 * day) / day, 1.0e-10);
		}
	};
}
