#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestShear)
	{
	public:
		
		TEST_METHOD(ShearStress)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims); // changed in 2007
			Assert::AreEqual(0.29320987654320985, Shear::ComputeShearStress(100, 90, 0.9, 6, 12), 0.001);
			Assert::AreEqual(-1.0956790123456788, Shear::ComputeShearStress(10, 90, 0.9, 6, 12), 0.001);

			BDSManager::SetEdition(BDSManager::Edition::FourthEdition2007);
			Assert::AreEqual(0.29320987654320985, Shear::ComputeShearStress(100, 90, 0.9, 6, 12), 0.001);
			Assert::AreEqual(1.0956790123456788, Shear::ComputeShearStress(10, 90, 0.9, 6, 12), 0.001);
		}

		TEST_METHOD(VciVcw)
		{
			// US units
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);
			WBFL::Units::System::SetAngleUnit(WBFL::Units::Measure::Radian);

			BDSAutoVersion av;

			ShearData data;
			// This method is only valid between 3rd Edition 2006 and was removed in 8th Edition 2017
			BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2006Interims);
			Assert::ExpectException<XCodeVersion>([&]() {Shear::ComputeVciVcw(&data); });

			BDSManager::SetEdition(BDSManager::Edition::EighthEdition2017);
			Assert::ExpectException<XCodeVersion>([&]() {Shear::ComputeVciVcw(&data); });

			BDSManager::SetEdition(BDSManager::Edition::FourthEdition2007);

			data.Mu = 500;
			data.Nu = 100;
			data.Vu = 50;
			data.phi = 0.85;
			data.Vp = 20;
			data.dv = 48;
			data.bv = 6;
			data.Es = 28000;
			data.As = 1.25;
			data.Eps = 28500;
			data.Aps = 6.27;
			data.EptSegment = 28500;
			data.AptSegment = 1.29;
			data.EptGirder = 28500;
			data.AptGirder = 1.88;
			data.Ec = 4000;
			data.Ac = 500;
			data.fpops = 200;
			data.fpoptSegment = 200;
			data.fpoptGirder = 200;
			data.fc = 7;
			data.Vd = 45;
			data.Vi = 65;
			data.Mcre = 235;
			data.fpc = 0.55;
			data.lambda = 1.0;

			Shear::ComputeVciVcw(&data);

			Assert::AreEqual(45.718582655252860, data.VciMin, 0.0001);
			Assert::AreEqual(90.789527551750950, data.VciCalc, 0.0001);
			Assert::AreEqual(90.789527551750950, data.Vci, 0.0001);
			Assert::AreEqual(113.23858265524154, data.Vcw, 0.0001);
		}

		TEST_METHOD(BetaTheta_Details)
		{
			// US units
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);
			WBFL::Units::System::SetAngleUnit(WBFL::Units::Measure::Radian);

			BDSAutoVersion av;

			ShearData data;
			data.Mu = 500;
			data.Nu = 100;
			data.Vu = 50;
			data.phi = 0.85;
			data.Vp = 20;
			data.dv = 48;
			data.bv = 6;
			data.Es = 28000;
			data.As = 1.25;
			data.Eps = 28500;
			data.Aps = 6.27;
			data.EptSegment = 28500;
			data.AptSegment = 1.29;
			data.EptGirder = 28500;
			data.AptGirder = 1.88;
			data.Ec = 4000;
			data.Ac = 500;
			data.fpops = 200;
			data.fpoptSegment = 200;
			data.fpoptGirder = 200;
			data.fc = 7;
			data.Vd = 45;
			data.Vi = 65;
			data.Mcre = 235;
			data.fpc = 0.55;
			data.lambda = 1.0;
			data.fy = 60.0;
			data.AvS = 0.9;
			data.sx = 2;
			data.ag = 0.1;

			Shear::ComputeThetaAndBeta(&data, Shear::Method::Tables);
			Assert::AreEqual(6.32, data.Beta);
			Assert::AreEqual(0.38920842319377003, data.Theta);
			Assert::AreEqual((Int16)1, data.BetaTheta_tbl);
			Assert::AreEqual(0.019257703081232497, data.vufc);
			Assert::AreEqual(0.075, data.vufc_tbl, 0.001);
			Assert::AreEqual(-0.00038866720069596433, data.ex, 1.0e-12); // less than the strain in the first column
			Assert::AreEqual(-0.0002, data.ex_tbl);
			Assert::AreEqual(-1.0, data.Fe);


			Shear::ComputeThetaAndBeta(&data, Shear::Method::Equations);
			Assert::AreEqual(6.8571428571428577, data.Beta);
			Assert::AreEqual(0.48171087354924003, data.Theta);
			Assert::AreEqual((Int16)1, data.BetaTheta_tbl);
			Assert::AreEqual(0.019257703081232497, data.vufc);
			Assert::AreEqual(-1.0, data.vufc_tbl, 0.001);
			Assert::AreEqual(-0.0004, data.ex);
			Assert::AreEqual(-0.0002, data.ex_tbl);
			Assert::AreEqual(-1.0, data.Fe);
		}


		TEST_METHOD(BetaTheta_StrainLimit)
		{
			// The calculated strain is more than 0.002 for every angle. The last column of the table is used
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::SecondEdition1998);
			ShearData data;
			data.Mu = 1.0e6;
			data.Nu = 0;
			data.Vu = 50;
			data.phi = 0.9;
			data.Vp = 0;
			data.dv = 48;
			data.bv = 6;
			data.Es = 28000;
			data.As = 1;
			data.Eps = 28500;
			data.Aps = 1;
			data.Ec = 4000;
			data.Ac = 500;
			data.fpops = 189;
			data.fc = 7;
			Shear::ComputeThetaAndBeta(&data, Shear::Method::Tables);
			Assert::AreEqual(0.002, data.ex, 1.0e-9);
		}

		TEST_METHOD(BetaTheta_WSDOT)
		{
			// LRFD Shear 2001 Interims, modified by WSDOT Design Memo 7-2001... Dated June 18, 2001

			// US units
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);
			WBFL::Units::System::SetAngleUnit(WBFL::Units::Measure::Radian);

			BDSAutoVersion av;

			ShearData data;
			data.Mu = 500;
			data.Nu = 100;
			data.Vu = 50;
			data.phi = 0.85;
			data.Vp = 20;
			data.dv = 48;
			data.bv = 6;
			data.Es = 28000;
			data.As = 1.25;
			data.Eps = 28500;
			data.Aps = 6.27;
			data.EptSegment = 28500;
			data.AptSegment = 1.29;
			data.EptGirder = 28500;
			data.AptGirder = 1.88;
			data.Ec = 4000;
			data.Ac = 500;
			data.fpops = 200;
			data.fpoptSegment = 200;
			data.fpoptGirder = 200;
			data.fc = 7;
			data.Vd = 45;
			data.Vi = 65;
			data.Mcre = 235;
			data.fpc = 0.55;
			data.lambda = 1.0;
			data.fy = 60.0;
			data.AvS = 0.9;
			data.sx = 2;
			data.ag = 0.1;

			WsdotShear::ComputeThetaAndBeta(&data, true);
			Assert::AreEqual(6.32, data.Beta);
			Assert::AreEqual(0.38920842319377003, data.Theta);
			Assert::AreEqual((Int16)0, data.BetaTheta_tbl);
			Assert::AreEqual(0.019257703081232497, data.vufc);
			Assert::AreEqual(0.075, data.vufc_tbl, 0.001);
			Assert::AreEqual(-0.00039009377730710691, data.ex);
			Assert::AreEqual(-0.0002, data.ex_tbl);
			Assert::AreEqual(-1.0, data.Fe);


			WsdotShear::ComputeThetaAndBeta(&data, false);
			Assert::AreEqual(6.32, data.Beta);
			Assert::AreEqual(0.38920842319377003, data.Theta);
			Assert::AreEqual((Int16)0, data.BetaTheta_tbl);
			Assert::AreEqual(0.019257703081232497, data.vufc);
			Assert::AreEqual(0.075, data.vufc_tbl, 0.001);
			Assert::AreEqual(-0.00039009377730710691, data.ex);
			Assert::AreEqual(-0.0002, data.ex_tbl);
			Assert::AreEqual(-1.0, data.Fe);
		}

		TEST_METHOD(BetaTheta_AllSpecs)
		{
			// US units
			WBFL::Units::AutoSystem au;
			WBFL::Units::System::SetMassUnit(WBFL::Units::Measure::_12KSlug);
			WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Inch);
			WBFL::Units::System::SetAngleUnit(WBFL::Units::Measure::Radian);

			BDSAutoVersion av;

			ShearData data;
			data.Mu = 500;
			data.Nu = 100;
			data.Vu = 50;
			data.phi = 0.85;
			data.Vp = 20;
			data.dv = 48;
			data.bv = 6;
			data.Es = 28000;
			data.As = 1.25;
			data.Eps = 28500;
			data.Aps = 6.27;
			data.EptSegment = 28500;
			data.AptSegment = 1.29;
			data.EptGirder = 28500;
			data.AptGirder = 1.88;
			data.Ec = 4000;
			data.Ac = 500;
			data.fpops = 200;
			data.fpoptSegment = 200;
			data.fpoptGirder = 200;
			data.fc = 7;
			data.Vd = 45;
			data.Vi = 65;
			data.Mcre = 235;
			data.fpc = 0.55;
			data.lambda = 1.0;
			data.fy = 60.0;
			data.AvS = 0.9;
			data.sx = 2;
			data.ag = 0.1;

			std::vector<BDSManager::Edition> specs
			{
				BDSManager::Edition::FirstEdition1994,
				BDSManager::Edition::FirstEditionWith1997Interims,
				BDSManager::Edition::SecondEditionWith1999Interims,
				BDSManager::Edition::SecondEditionWith2000Interims,
				BDSManager::Edition::SecondEditionWith2002Interims,
				BDSManager::Edition::SecondEditionWith2003Interims,
				BDSManager::Edition::ThirdEditionWith2005Interims,
				BDSManager::Edition::FourthEditionWith2008Interims,
			};

			std::vector<std::pair<Float64, Float64>> expected_tables
			{
				{ 6.78, 0.47123889803730001 }, // 1st Edition 1994
				{ 6.78, 0.47123889803730001 }, // 1st Edition 1997
				{ 6.78, 0.47123889803730001 }, // 2nd Edition 1999
				{ 6.32, 0.38920842319377003 }, // 2nd Edition 2000
				{ 6.32, 0.38920842319377003 }, // 2nd Edition 2002
				{ 6.32, 0.38920842319377003 }, // 2nd Edition 2003
				{ 6.32, 0.38920842319377003 }, // 3rd Edition 2005
				{ 6.32, 0.38920842319377003 }, // 4th Edition 2008
			};

			std::vector<std::pair<Float64, Float64>> expected_equations
			{
				{ -1.0, -1.0 },// 1st Edition 1994
				{ -1.0, -1.0 },// 1st Edition 1997
				{ -1.0, -1.0 },// 2nd Edition 1999
				{ -1.0, -1.0 },// 2nd Edition 2000
				{ -1.0, -1.0 },// 2nd Edition 2002
				{ -1.0, -1.0 },// 2nd Edition 2003
				{ -1.0, -1.0 },// 3rd Edition 2005
				{ 6.8571428571428577, 0.48171087354924003 },// 4th Edition 2008
			};

			int i = 0;
			for(const auto& spec : specs)
			{
				BDSManager::SetEdition(spec);

				Shear::ComputeThetaAndBeta(&data, Shear::Method::Tables);
				Assert::AreEqual(expected_tables[i].first, data.Beta, 0.0001);
				Assert::AreEqual(expected_tables[i].second, data.Theta, 0.0001);

				if (BDSManager::Edition::FourthEditionWith2008Interims <= BDSManager::GetEdition())
				{
					// equations where introduced in 2008 interims to the 4th edition
					Shear::ComputeThetaAndBeta(&data, Shear::Method::Equations);
					Assert::AreEqual(expected_equations[i].first, data.Beta, 0.0001);
					Assert::AreEqual(expected_equations[i].second, data.Theta, 0.0001);
				}

				i++;
			}
		}

		// data for a section with v/f'c = 0.10
		ShearData CreateShearData()
		{
			const Float64 in = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
			const Float64 ksi = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::KSI);
			ShearData data;
			data.phi = 0.9;
			data.fc = 7 * ksi;
			data.fy = 60 * ksi;
			data.bv = 6 * in;
			data.dv = 48 * in;
			data.Vu = 0.10 * data.fc * data.phi * data.bv * data.dv;
			data.Es = 29000 * ksi;
			data.Eps = 28500 * ksi;
			data.Aps = 5 * in * in;
			data.Ec = 5000 * ksi;
			data.Ac = 700 * in * in;
			data.ag = 0.75 * in;
			data.sx = 20 * in;
			return data;
		}

		TEST_METHOD(BetaTheta_1998_InterpolationNearAStrainInTheTable)
		{
			// Row v/f'c = 0.10 of the table: beta = 3.26 for strain 0 and 2.61 for strain 0.125e-3
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::SecondEdition1998);
			auto data = CreateShearData();
			for (Float64 strain : { 0.1e-5, 0.5e-5, 0.9e-5, 2.0e-5 })
			{
				// find the moment that causes this strain
				Float64 low = -1000 * data.Vu * data.dv, high = -low;
				for (int i = 0; i < 100; i++)
				{
					data.Mu = (low + high) / 2;
					Shear::ComputeThetaAndBeta(&data);
					(data.ex < strain ? low : high) = data.Mu;
				}
				Assert::AreEqual(strain, data.ex, 1e-10);
				Assert::AreEqual(3.26 + (2.61 - 3.26) * strain / 0.125e-3, data.Beta, 1e-5);
			}
		}

		// Beta and theta with minimum stirrups for v/f'c = 0.225 and a strain that is in the table
		ShearData ComputeHighShearStress(BDSManager::Edition edition, Float64 strain)
		{
			BDSManager::SetEdition(edition);
			auto data = CreateShearData();
			data.AvS = 1.0; // more than the minimum
			data.Vu = 0.225 * data.fc * data.phi * data.bv * data.dv;
			// find the moment that causes this strain
			Float64 low = -1000 * data.Vu * data.dv, high = -low;
			for (int i = 0; i < 100; i++)
			{
				data.Mu = (low + high) / 2;
				Shear::ComputeThetaAndBeta(&data);
				(data.ex < strain ? low : high) = data.Mu;
			}
			Assert::AreEqual(strain, data.ex, 1e-9);
			return data;
		}

		TEST_METHOD(BetaTheta_HighShearStress_ValuesOfThePrintedTables)
		{
			BDSAutoVersion av;
			using Edition = BDSManager::Edition;
			// Table 5.8.3.4.2-1, v/f'c <= 0.225, strain -0.15e-3: beta changed from 2.38 to 2.44 in the 2nd Edition 1998
			Assert::AreEqual(2.38, ComputeHighShearStress(Edition::FirstEditionWith1997Interims, -0.15e-3).Beta, 0.001);
			Assert::AreEqual(2.44, ComputeHighShearStress(Edition::SecondEdition1998, -0.15e-3).Beta, 0.001);
			Assert::AreEqual(2.44, ComputeHighShearStress(Edition::SecondEditionWith1999Interims, -0.15e-3).Beta, 0.001);

			// Theta is 32.3 degrees in the column for strains <= 0.50e-3 since the 2000 interims. These editions don't interpolate.
			// The strain is reported for the next column, so it is chosen well inside of this one.
			for (auto edition : { Edition::SecondEditionWith2000Interims, Edition::ThirdEdition2004 })
			{
				Assert::AreEqual(32.3, WBFL::Units::ConvertFromSysUnits(ComputeHighShearStress(edition, 0.40e-3).Theta, WBFL::Units::Measure::Degree), 0.005);
			}
		}

		TEST_METHOD(BetaTheta_LessThanMinimumStirrups_ShearStressIsRecorded)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			auto data = CreateShearData();
			data.AvS = 0; // table 2 is for sections with less than the minimum stirrups
			for (auto ratio : { 0.10, 0.20 }) // strut and tie is required when this is more than 0.18
			{
				data.Vu = ratio * data.fc * data.phi * data.bv * data.dv;
				Shear::ComputeThetaAndBeta(&data);
				Assert::AreEqual((Int16)2, data.BetaTheta_tbl);
				Assert::AreEqual(ratio, data.vufc, 1e-10);
				Assert::AreEqual(ratio * data.fc, data.vu, 1.0);
			}
		}

		TEST_METHOD(BetaTheta_StrainLessThanTheTable_IsRecorded)
		{
			BDSAutoVersion av;
			BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
			auto data = CreateShearData();
			data.fpops = WBFL::Units::ConvertToSysUnits(400.0, WBFL::Units::Measure::KSI); // large compression
			const Float64 EA = 2 * (data.Ec * data.Ac + data.Eps * data.Aps); // LRFD 5.8.3.4.2-3
			for (auto [AvS, table] : { std::make_pair(1.0, 1), std::make_pair(0.0, 2) })
			{
				data.AvS = WBFL::Units::ConvertToSysUnits(AvS, WBFL::Units::Measure::Inch);

				auto aashto = data;
				Shear::ComputeThetaAndBeta(&aashto);
				Assert::AreEqual((Int16)table, aashto.BetaTheta_tbl);
				Assert::AreEqual(-0.2e-3, aashto.ex_tbl, 1e-10); // first column
				Assert::IsTrue(aashto.ex < -0.2e-3);
				Assert::AreEqual((0.5 * data.Vu / tan(aashto.Theta) - data.Aps * data.fpops) / EA, aashto.ex, 1e-10);

				auto wsdot = data;
				WsdotShear::ComputeThetaAndBeta(&wsdot, true);
				Assert::AreEqual((data.Vu - data.Aps * data.fpops) / EA, wsdot.ex, 1e-10);
			}
		}
	};
}
