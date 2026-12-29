#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestRebar)
	{
	public:
		
		TEST_METHOD(MaxBurstingStress)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);
			Float64 fy = WBFL::Units::ConvertToSysUnits(60.0, WBFL::Units::Measure::KSI);
			Assert::AreEqual(fy, Rebar::GetMaxBurstingStress(fy));

			BDSManager::SetEdition(BDSManager::Edition::FirstEditionWith1996Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(20.0, WBFL::Units::Measure::KSI), Rebar::GetMaxBurstingStress(fy));
			Assert::AreEqual(fy/10, Rebar::GetMaxBurstingStress(fy/10));

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(140, WBFL::Units::Measure::MPa), Rebar::GetMaxBurstingStress(fy));
			Assert::AreEqual(fy / 10, Rebar::GetMaxBurstingStress(fy / 10));
		}

		TEST_METHOD(BurstingZoneLength)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);
			Assert::AreEqual(4.0, Rebar::GetBurstingZoneLength(16.0)); // h/4

			BDSManager::SetEdition(BDSManager::Edition::FirstEditionWith1996Interims);
			Assert::AreEqual(5.0, Rebar::GetBurstingZoneLength(25.0)); // h/5

			BDSManager::SetEdition(BDSManager::Edition::SecondEditionWith2001Interims);
			Assert::AreEqual(5.0, Rebar::GetBurstingZoneLength(25.0)); // h/5

			BDSManager::SetEdition(BDSManager::Edition::SecondEditionWith2002Interims);
			Assert::AreEqual(4.0, Rebar::GetBurstingZoneLength(16.0)); // h/4

			BDSManager::SetEdition(BDSManager::Edition::LastEdition);
			Assert::AreEqual(4.0, Rebar::GetBurstingZoneLength(16.0)); // h/4
		}

		TEST_METHOD(MinConfinementBarSize)
		{
			Assert::IsTrue(WBFL::Materials::Rebar::Size::bs3 == Rebar::GetMinConfinementBarSize());
		}

		TEST_METHOD(MaxConfinmentBarSpacing)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);

			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::Inch), Rebar::GetMaxConfinementBarSpacing());

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(150.0, WBFL::Units::Measure::Millimeter), Rebar::GetMaxConfinementBarSpacing());
		}

		TEST_METHOD(MinConfinementAvS)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);

			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.00046566666666666675, Rebar::GetMinConfinementAvS());

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(0.00047311733333333338, Rebar::GetMinConfinementAvS());
		}

		TEST_METHOD(AvOverSMin)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);

			Float64 fc = WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::KSI);
			Float64 fy = WBFL::Units::ConvertToSysUnits(60.0, WBFL::Units::Measure::KSI);
			Float64 bv = WBFL::Units::ConvertToSysUnits(6.0, WBFL::Units::Measure::Inch);

			BDSManager::SetUnits(BDSManager::Units::US);
			Assert::AreEqual(0.00017947576014604313, Rebar::GetAvOverSMin(fc, bv, fy));

			BDSManager::SetUnits(BDSManager::Units::SI);
			Assert::AreEqual(0.00017953011939713382, Rebar::GetAvOverSMin(fc, bv, fy));
		}

		TEST_METHOD(MaxStirrupSpacing)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);

			Float64 sUnderLimit, sOverLimit;
			BDSManager::SetUnits(BDSManager::Units::US);
			Rebar::GetMaxStirrupSpacing(&sUnderLimit, &sOverLimit);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(24.0, WBFL::Units::Measure::Inch), sUnderLimit);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch), sOverLimit);

			BDSManager::SetUnits(BDSManager::Units::SI);
			Rebar::GetMaxStirrupSpacing(&sUnderLimit, &sOverLimit);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(600.0, WBFL::Units::Measure::Millimeter), sUnderLimit);
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(300.0, WBFL::Units::Measure::Millimeter), sOverLimit);
		}

		TEST_METHOD(TensileDevelopmentLength)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);

			Float64 fc = WBFL::Units::ConvertToSysUnits(7.5, WBFL::Units::Measure::KSI);

			// normal weight concrete, not a top bar, not epoxy coated. All factors are 1.0
			auto development_length = [fc](const WBFL::Materials::Rebar* bar)
			{
				return Rebar::GetRebarDevelopmentLengthDetails(bar->GetSize(), bar->GetNominalArea(), bar->GetNominalDimension(), bar->GetYieldStrength(), WBFL::Materials::ConcreteType::Normal, fc, false, 0.0, 0.0, 0.0, false, true).ld;
			};

			auto rebar_pool = RebarPool::GetInstance();

			std::vector<const WBFL::Materials::Rebar*> bars;
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs3));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs4));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs5));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs6));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs7));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs8));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs9));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs10));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs11));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs14));
			bars.push_back(rebar_pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs18));

			BDSManager::SetUnits(BDSManager::Units::US);

			std::vector<Float64> us_results
			{
				0.30479999999999996,
				0.30479999999999996,
				0.38100000000000001,
				0.45720000000000000,
				0.53340000000000010,
				0.60959999999999992,
				0.69560764803156094,
				0.88342171300008232,
				1.0851479309292351,
				1.5025125197481717,
				1.9477014144883706
			};
			Assert::AreEqual(bars.size(), us_results.size());

			auto bar_iter = bars.begin();
			auto bar_end = bars.end();
			auto results_iter = us_results.begin();
			for (; bar_iter != bar_end; bar_iter++, results_iter++)
			{
				Assert::AreEqual(*results_iter, development_length(*bar_iter), 0.00001);
			}


			BDSManager::SetUnits(BDSManager::Units::SI);
			std::vector<Float64> si_results
			{
				0.300, // the minimum, LRFD SI 5.11.2.1.1
				0.31522830344373237,
				0.39403537930466553,
				0.47284245516559859,
				0.55164953102653169,
				0.63045660688746474,
				0.74229671574243961,
				0.94271682899289844,
				1.1579828765582056,
				1.4382027631565029,
				1.9559557578928441
			};
			Assert::AreEqual(bars.size(), si_results.size());

			std::vector<Float64> values;
			bar_iter = bars.begin();
			results_iter = si_results.begin();
			for (; bar_iter != bar_end; bar_iter++, results_iter++)
			{
				Assert::AreEqual(*results_iter, development_length(*bar_iter), 0.00001);
			}
		}

		TEST_METHOD(HookExtension)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);

			Assert::AreEqual(0.0, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Longitudinal, Rebar::Hook::hookNone));
			Assert::AreEqual(4.5, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Longitudinal, Rebar::Hook::hook90));
			Assert::AreEqual(2.5, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Longitudinal, Rebar::Hook::hook180));
			Assert::AreEqual(4.0, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs8, 1.000, Rebar::Usage::Longitudinal, Rebar::Hook::hook180));
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Longitudinal, Rebar::Hook::hook135); });

			Assert::AreEqual(3.75, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs5, 0.625, Rebar::Usage::Transverse, Rebar::Hook::hook90));
			Assert::AreEqual(9.0, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs6, 0.750, Rebar::Usage::Transverse, Rebar::Hook::hook90));
			Assert::AreEqual(12.0, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs8, 1.000, Rebar::Usage::Transverse, Rebar::Hook::hook90));
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs9, 1.128, Rebar::Usage::Transverse, Rebar::Hook::hook90); });
			Assert::AreEqual(2.25, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Transverse, Rebar::Hook::hook135));
			Assert::AreEqual(6.0, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs8, 1.000, Rebar::Usage::Transverse, Rebar::Hook::hook135));
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs9, 1.128, Rebar::Usage::Transverse, Rebar::Hook::hook135); });
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Transverse, Rebar::Hook::hook180); });

			Assert::AreEqual(3.00, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Seismic, Rebar::Hook::hook135));
			Assert::AreEqual(3.75, Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs5, 0.625, Rebar::Usage::Seismic, Rebar::Hook::hook135));
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Seismic, Rebar::Hook::hook90); });
			ExpectThrow<XProgrammingError>([] { Rebar::GetHookExtension(WBFL::Materials::Rebar::Size::bs3, 0.375, Rebar::Usage::Seismic, Rebar::Hook::hook180); });
		}

		TEST_METHOD(ValidHooks)
		{
			using Size = WBFL::Materials::Rebar::Size;
			for (auto size : { Size::bs3, Size::bs4, Size::bs5, Size::bs6, Size::bs7, Size::bs8, Size::bs9, Size::bs10, Size::bs11, Size::bs14, Size::bs18 })
			{
				for (auto usage : { Rebar::Usage::Longitudinal, Rebar::Usage::Transverse, Rebar::Usage::Seismic })
					Assert::IsTrue(Rebar::IsValidHook(size, usage, Rebar::Hook::hookNone));

				Assert::IsTrue(Rebar::IsValidHook(size, Rebar::Usage::Longitudinal, Rebar::Hook::hook90));
				Assert::IsFalse(Rebar::IsValidHook(size, Rebar::Usage::Longitudinal, Rebar::Hook::hook135));
				Assert::IsTrue(Rebar::IsValidHook(size, Rebar::Usage::Longitudinal, Rebar::Hook::hook180));

				// stirrup and tie hooks are for #8 bars and smaller
				const bool bSmall = size <= Size::bs8;
				Assert::AreEqual(bSmall, Rebar::IsValidHook(size, Rebar::Usage::Transverse, Rebar::Hook::hook90));
				Assert::AreEqual(bSmall, Rebar::IsValidHook(size, Rebar::Usage::Transverse, Rebar::Hook::hook135));
				Assert::IsFalse(Rebar::IsValidHook(size, Rebar::Usage::Transverse, Rebar::Hook::hook180));

				Assert::IsFalse(Rebar::IsValidHook(size, Rebar::Usage::Seismic, Rebar::Hook::hook90));
				Assert::IsTrue(Rebar::IsValidHook(size, Rebar::Usage::Seismic, Rebar::Hook::hook135));
				Assert::IsFalse(Rebar::IsValidHook(size, Rebar::Usage::Seismic, Rebar::Hook::hook180));
			}
		}

		TEST_METHOD(BendDiameter)
		{
			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs3, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs4, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs5, 0.0, Rebar::Usage::Longitudinal, true));

			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs6, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs7, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(6.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs8, 0.0, Rebar::Usage::Longitudinal, true));

			Assert::AreEqual(8.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs9, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(8.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs10, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(8.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs11, 0.0, Rebar::Usage::Longitudinal, true));

			Assert::AreEqual(10.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs14, 0.0, Rebar::Usage::Longitudinal, true));
			Assert::AreEqual(10.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs18, 0.0, Rebar::Usage::Longitudinal, true));

			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs3, 0.0, Rebar::Usage::Transverse, true));
			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs4, 0.0, Rebar::Usage::Transverse, true));
			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs5, 0.0, Rebar::Usage::Transverse, true));

			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs3, 0.0, Rebar::Usage::Seismic, true));
			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs4, 0.0, Rebar::Usage::Seismic, true));
			Assert::AreEqual(4.0, Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size::bs5, 0.0, Rebar::Usage::Seismic, true));
		}

		TEST_METHOD(CompressionControlledStrainLimit)
		{
			Assert::AreEqual(0.002, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade40));
			Assert::AreEqual(0.002, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade60));
			Assert::AreEqual(0.00275, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade75));
			Assert::AreEqual(0.003, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade80));
			Assert::AreEqual(0.004, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade100));
			Assert::AreEqual(0.004, Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade120));
		}

		TEST_METHOD(TensionControlledStrainLimit)
		{
			Assert::AreEqual(0.005, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade40));
			Assert::AreEqual(0.005, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade60));
			Assert::AreEqual(0.005, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade75));
			Assert::AreEqual(0.0056, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade80));
			Assert::AreEqual(0.008, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade100));
			Assert::AreEqual(0.008, Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade::Grade120));
		}

		TEST_METHOD(RebarDevelopmentLengthDetails)
		{
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);

			auto density = WBFL::Units::ConvertToSysUnits(0.155, WBFL::Units::Measure::KipPerFeet3);

			///////////////////// Test with current latest spec version (10th or later) /////////////////////////
			// Standard bar
			auto details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, false, true);
			Assert::AreEqual(0.11, details.Ab);
			Assert::AreEqual(0.375, details.db);
			Assert::AreEqual(60.0, details.fy);
			Assert::AreEqual(7.5, details.fc);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.0, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(21.593329201452914, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(21.593329201452914, details.ldb);
			Assert::AreEqual(21.593329201452914, details.ld);

			// Epoxy coated, meeting cover
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, true, true);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.2, details.lambdaCf);
			Assert::AreEqual(1.2, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(21.593329201452914, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(21.593329201452914, details.ldb);
			Assert::AreEqual(25.911995041743495, details.ld);

			// Epoxy coated, not meeting cover
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, true, false);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.5, details.lambdaCf);
			Assert::AreEqual(1.5, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(21.593329201452914, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(21.593329201452914, details.ldb);
			Assert::AreEqual(32.389993802179369, details.ld);

			// top bar
			auto distfrombottom = WBFL::Units::ConvertToSysUnits(14.0, WBFL::Units::Measure::Inch);

			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, distfrombottom, false, true);
			Assert::AreEqual(distfrombottom, details.distFromBottom);
			Assert::AreEqual(1.3, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.3, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(21.593329201452914, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(21.593329201452914, details.ldb);
			Assert::AreEqual(28.071327961888787, details.ld);

			// not top bar, fc > 10 : this was taken out of 10th ed
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 15.0, false, 0.2, density, 0.0, false, true);
			Assert::AreEqual(15.0, details.fc);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.0, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(15.268789506740850, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(15.268789506740850, details.ldb);
			Assert::AreEqual(15.268789506740850, details.ld);

			///////////////////// Test with older spec version /////////////////////////

			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::SeventhEditionWith2016Interims);

			// Standard bar
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, false, true);
			Assert::AreEqual(0.11, details.Ab);
			Assert::AreEqual(0.375, details.db);
			Assert::AreEqual(60.0, details.fy);
			Assert::AreEqual(7.5, details.fc);
			Assert::AreEqual(0.0, details.distFromBottom);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.0, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(19.718012070156814, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(19.718012070156814, details.ldb);
			Assert::AreEqual(19.718012070156814, details.ld);


			// Epoxy coated, meeting cover
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, true, true);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.2, details.lambdaCf);
			Assert::AreEqual(1.2, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(19.718012070156814, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(19.718012070156814, details.ldb);
			Assert::AreEqual(23.661614484188174, details.ld);

			// Epoxy coated, not meeting cover
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, 0.0, true, false);
			Assert::AreEqual(1.0, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.5, details.lambdaCf);
			Assert::AreEqual(1.5, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(19.718012070156814, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(19.718012070156814, details.ldb);
			Assert::AreEqual(29.577018105235219, details.ld);

			// top bar
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 7.5, false, 0.2, density, distfrombottom, false, true);
			Assert::AreEqual(1.3, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.3, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(19.718012070156814, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(19.718012070156814, details.ldb);
			Assert::AreEqual(25.633415691203858, details.ld);

			// not top bar, fc > 10
			details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs3, 0.11, 0.375, 60, WBFL::Materials::ConcreteType::Normal, 15.0, false, 0.2, density, 0.0, false, true);
			Assert::AreEqual(15.0, details.fc);
			Assert::AreEqual(1.3, details.lambdaRl);
			Assert::AreEqual(1.0, details.lambdaLw);
			Assert::AreEqual(1.0, details.lambdaCf);
			Assert::AreEqual(1.3, details.factor);
			Assert::IsFalse(details.bRlCfLimit);
			Assert::AreEqual(13.942740046326076, details.ldb1);
			Assert::AreEqual(0.0, details.ldb2);
			Assert::AreEqual(13.942740046326076, details.ldb);
			Assert::AreEqual(18.125562060223899, details.ld);
		}

		// #5 Grade 60 bar, f'c = 5 ksi. The basic development length is 0.4(db)(fy) = 0.4(0.625)(60) = 15 in
		REBARDEVLENGTHDETAILS GetNo5BarBefore2015(WBFL::Materials::ConcreteType type, Float64 fct, Float64 distFromBottom, bool bEpoxy, bool bMeetsCover)
		{
			const Float64 in = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			auto details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs5, 0.31 * in * in, 0.625 * in, 60 * ksi, type, 5 * ksi, 0.0 < fct, fct * ksi, 0.0, distFromBottom * in, bEpoxy, bMeetsCover);
			Assert::AreEqual(15.0, details.ldb / in, 1e-6);
			Assert::AreEqual(15.0 * details.factor, details.ld / in, 1e-6);
			return details;
		}

		// LRFD 2005 5.11.2.1.2, 0.22sqrt(f'c)/fct >= 1.0
		TEST_METHOD(DevelopmentLengthBefore2015_LightweightConcrete)
		{
			using WBFL::Materials::ConcreteType;
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			for (auto type : { ConcreteType::SandLightweight, ConcreteType::AllLightweight })
			{
				Assert::AreEqual(0.22 * sqrt(5.0) / 0.40, GetNo5BarBefore2015(type, 0.40, 0, false, true).factor, 1e-6);
				Assert::AreEqual(1.0, GetNo5BarBefore2015(type, 0.55, 0, false, true).factor, 1e-6); // never reduces the length
			}
			Assert::AreEqual(1.2, GetNo5BarBefore2015(ConcreteType::SandLightweight, 0, 0, false, true).factor, 1e-6);
			Assert::AreEqual(1.3, GetNo5BarBefore2015(ConcreteType::AllLightweight, 0, 0, false, true).factor, 1e-6);
		}

		// LRFD 2005 5.11.2.1.2, 1.4 for top bars, 1.5 or 1.2 for epoxy coated bars, the product is not more than 1.7
		TEST_METHOD(DevelopmentLengthBefore2015_TopBarsAndEpoxyCoatedBars)
		{
			using WBFL::Materials::ConcreteType;
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
			BDSManager::SetUnits(BDSManager::Units::US);
			auto factor = [&](Float64 dist, bool bEpoxy, bool bMeetsCover) {return GetNo5BarBefore2015(ConcreteType::Normal, 0, dist, bEpoxy, bMeetsCover).factor; };
			Assert::AreEqual(1.0, factor(0, false, true), 1e-6);
			Assert::AreEqual(1.0, factor(12, false, true), 1e-6); // must be more than 12 in
			Assert::AreEqual(1.4, factor(12.1, false, true), 1e-6);
			Assert::AreEqual(1.2, factor(0, true, true), 1e-6);
			Assert::AreEqual(1.5, factor(0, true, false), 1e-6);
			Assert::AreEqual(1.4 * 1.2, factor(20, true, true), 1e-6);
			Assert::AreEqual(1.7, factor(20, true, false), 1e-6); // 1.4*1.5 = 2.1

			auto details = GetNo5BarBefore2015(ConcreteType::AllLightweight, 0, 20, true, false);
			Assert::IsTrue(details.bRlCfLimit);
			Assert::AreEqual(1.4, details.lambdaRl);
			Assert::AreEqual(1.5, details.lambdaCf);
			Assert::AreEqual(1.3, details.lambdaLw);
			Assert::AreEqual(1.7 * 1.3, details.factor, 1e-6); // the limit doesn't include the lightweight factor
			Assert::IsFalse(GetNo5BarBefore2015(ConcreteType::Normal, 0, 20, true, true).bRlCfLimit);
		}

		// LRFD 2015 5.11.2.1.1 and 5.11.2.1.2. The basic development length is multiplied by 1.3 for lightweight concrete, fct isn't used
		TEST_METHOD(DevelopmentLength2015_LightweightConcrete)
		{
			using WBFL::Materials::ConcreteType;
			const Float64 in = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::SeventhEditionWith2015Interims);
			for (auto [type, factor] : { std::make_pair(ConcreteType::Normal, 1.0), std::make_pair(ConcreteType::SandLightweight, 1.3), std::make_pair(ConcreteType::AllLightweight, 1.3) })
			{
				for (bool bHasFct : { false, true })
				{
					auto details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs5, 0.31 * in * in, 0.625 * in, 60 * ksi, type, 5 * ksi, bHasFct, 0.4 * ksi, 0.0, 0.0, false, true);
					Assert::AreEqual(factor, details.lambdaLw);
					Assert::AreEqual(factor, details.factor, 1e-10);
					Assert::AreEqual(2.4 * 0.625 * 60 / sqrt(5.0) * factor, details.ld / in, 1e-6);

					// combined with the factor for top bars
					details = Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs5, 0.31 * in * in, 0.625 * in, 60 * ksi, type, 5 * ksi, bHasFct, 0.4 * ksi, 0.0, 20 * in, false, true);
					Assert::AreEqual(1.3 * factor, details.factor, 1e-10);
				}
			}
		}

		// LRFD 2016 5.4.2.8, lambda = 4.7fct/sqrt(f'c) <= 1.0
		TEST_METHOD(DevelopmentLengthSince2016_LightweightConcreteWithSplittingStrength)
		{
			using WBFL::Materials::ConcreteType;
			const Float64 in = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			auto compute = [&](Float64 fct)
			{
				return Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size::bs5, 0.31 * in * in, 0.625 * in, 60 * ksi, ConcreteType::SandLightweight, 5 * ksi, true, fct * ksi, 0.0, 0.0, false, true);
			};
			const Float64 lambda = 4.7 * 0.4 / sqrt(5.0); // 0.841

			BDSAutoVersion av;
			for (auto edition : { BDSManager::Edition::SeventhEditionWith2016Interims, BDSManager::Edition::NinthEdition2020 })
			{
				BDSManager::SetEdition(edition);
				Assert::AreEqual(lambda, compute(0.4).lambdaLw, 1e-6);
				Assert::AreEqual(2.4 * 0.625 * 60 / sqrt(5.0) / lambda, compute(0.4).ld / in, 1e-5);
				Assert::AreEqual(1.0, compute(0.6).lambdaLw, 1e-6); // not more than 1.0
			}

			// lambda is in the equation for the basic development length, LRFD 2024 5.10.8.2.1a-2
			BDSManager::SetEdition(BDSManager::Edition::TenthEdition2024);
			Assert::AreEqual(lambda, compute(0.4).lambdaLw, 1e-6);
			Assert::AreEqual(0.17 * 0.625 * pow(60 / (1.97 * lambda * pow(5.0, 0.25)), 2), compute(0.4).ld / in, 1e-5);
		}

		// UHPC GS 10.8.2.1
		TEST_METHOD(DevelopmentLength_UHPC)
		{
			using Size = WBFL::Materials::Rebar::Size;
			const Float64 in = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			auto ld = [&](Size size, Float64 Ab, Float64 db, Float64 fy, Float64 fc)
			{
				return Rebar::GetRebarDevelopmentLengthDetails(size, Ab * in * in, db * in, fy * ksi, WBFL::Materials::ConcreteType::UHPC, fc * ksi, false, 0.0, 0.0, 20 * in, false, true).ld / in;
			};

			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);

			// No. 8 bars and smaller with a minimum concrete strength of 14 ksi
			for (Float64 fc : { 14.0, 14.1, 22.0 })
			{
				Assert::AreEqual(10 * 0.625, ld(Size::bs5, 0.31, 0.625, 60, fc), 1e-6);
				Assert::AreEqual(10 * 0.625, ld(Size::bs5, 0.31, 0.625, 75, fc), 1e-6);
				Assert::AreEqual(12 * 1.0, ld(Size::bs8, 0.79, 1.0, 100, fc), 1e-6);
			}

			// all other cases use the LRFD equation, f'c is not more than 15 ksi
			Assert::AreEqual(2.4 * 0.625 * 60 / sqrt(13.9), ld(Size::bs5, 0.31, 0.625, 60, 13.9), 1e-5);
			Assert::AreEqual(2.4 * 1.128 * 60 / sqrt(14.5), ld(Size::bs9, 1.0, 1.128, 60, 14.5), 1e-5);
			Assert::AreEqual(2.4 * 1.128 * 60 / sqrt(15.0), ld(Size::bs9, 1.0, 1.128, 60, 22.0), 1e-5);

			BDSManager::SetEdition(BDSManager::Edition::TenthEdition2024);
			Assert::AreEqual(0.17 * 1.128 * pow(60 / (1.97 * pow(15.0, 0.25)), 2), ld(Size::bs9, 1.0, 1.128, 60, 22.0), 1e-5);
		}
	};
}
