#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;

namespace RCSectionUnitTests
{
	TEST_CLASS(TestMomentCurvatureSolver)
	{
	public:
		
      TEST_METHOD(ConfinedConcrete)
      {
         // Confined concrete doesn't have a strain limit in tension. The analysis must use the limit of the reinforcement.
         using namespace WBFL::Units;
         const Float64 D = ConvertToSysUnits(72, Measure::Inch);

         auto mander = std::make_shared<WBFL::Materials::CircularManderSection>();
         mander->SetDiameter(D);
         mander->SetCover(ConvertToSysUnits(1.5, Measure::Inch));
         mander->SetS(ConvertToSysUnits(3, Measure::Inch));
         mander->Set_db(ConvertToSysUnits(0.75, Measure::Inch));
         mander->SetAsp(ConvertToSysUnits(0.44, Measure::Inch2));
         mander->SetAs(ConvertToSysUnits(28 * 1.56, Measure::Inch2));
         mander->SetTransvYieldStrength(ConvertToSysUnits(60, Measure::KSI));
         mander->SetTransvReinforcementRuptureStrian(0.06);

         auto concrete = std::make_shared<WBFL::Materials::ConfinedConcreteModel>(_T("Concrete"));
         concrete->Set_fco(ConvertToSysUnits(5, Measure::KSI));
         concrete->Set_eco(0.003);
         concrete->SetSection(mander);
         Assert::AreEqual(Float64_Max, concrete->GetStrainLimits().second);

         const Float64 rupture_strain = 0.06;
         auto rebar = std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), ConvertToSysUnits(60, Measure::KSI), ConvertToSysUnits(90, Measure::KSI), ConvertToSysUnits(29000, Measure::KSI), 0.0115, rupture_strain);

         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Column"), WBFL::Geometry::Circle(WBFL::Geometry::Point2d(0, 0), D / 2), concrete, nullptr, nullptr, 1.0, true);

         MomentCurvatureSolver solver;
         solver.SetSection(section);
         solver.SetSlices(20);
         solver.SetInitialCurvatureStep(ConvertToSysUnits(1.0e-5, Measure::PerInch));

         // no limit in tension at all, and concrete doesn't have tension capacity: the curve is the point (0,0)
         auto solution = solver.Solve(0.0, 0.0);
         Assert::AreEqual((IndexType)1, solution->GetPointCount());
         Assert::AreEqual(0.0, solution->GetMoment(0));

         const Float64 radius = ConvertToSysUnits(33.4, Measure::Inch);
         std::vector<WBFL::Geometry::Point2d> points;
         WBFL::Geometry::GeometricOperations::GenerateCircle(28, WBFL::Geometry::Point2d(0, 0), radius, 0.0, &points);
         for (const auto& point : points)
         {
            section->AddShape(_T("Bar"), WBFL::Geometry::GenericShape(ConvertToSysUnits(1.56, Measure::Inch2), point), rebar, nullptr, nullptr, 1.0);
         }
         solver.SetSection(section);

         for (auto P : { 0.0, 1000.0, -500.0 }) // compression is negative
         {
            const Float64 Fz = ConvertToSysUnits(-P, Measure::Kip);
            solution = solver.Solve(Fz, 0.0);
            const IndexType nPoints = solution->GetPointCount();
            Assert::IsTrue(50 < nPoints);
            Assert::AreEqual(0.0, solution->GetCurvature(0));
            Assert::AreEqual(0.0, solution->GetMoment(0), ConvertToSysUnits(0.1, Measure::KipFeet));

            const auto& ultimate = solution->GetCapacitySolution(nPoints - 1);
            Assert::AreEqual(Fz, ultimate.GetFz(), ConvertToSysUnits(0.01, Measure::Kip));

            // the last point is just before the bottom bar ruptures or the concrete crushes
            const Float64 bar_strain = ultimate.GetIncrementalStrainPlane().GetZ(0, -radius);
            Float64 concrete_strain = 0;
            for (const auto* slice : ultimate.GetGeneralSectionSolution()->FindSlices(0))
            {
               concrete_strain = Min(concrete_strain, slice->GetTotalStrain());
            }

            const Float64 crushing_strain = concrete->GetStrainLimits().first;
            if (P == 1000.0)
            {
               Assert::AreEqual(crushing_strain, concrete_strain, 0.01 * fabs(crushing_strain));
               Assert::IsTrue(bar_strain < rupture_strain);
            }
            else
            {
               Assert::AreEqual(rupture_strain, bar_strain, 0.01 * rupture_strain);
               Assert::IsTrue(crushing_strain < concrete_strain);
            }
         }
      }

		TEST_METHOD(Test)
		{
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());

         //
         // materials
         //

         // concrete
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));

         // rebar
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         //
         // shapes
         //

         // main beam
         Float64 H = WBFL::Units::ConvertToSysUnits(8, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         // #6 rebar
         Float64 radius = 0.74848;
         WBFL::Geometry::Circle bar1(WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)), radius);
         WBFL::Geometry::Circle bar2(WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)), radius);
         WBFL::Geometry::Circle bar3(WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)), radius);
         WBFL::Geometry::Circle bar4(WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)), radius);

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, concrete, nullptr, 1.0);

         MomentCurvatureSolver solver;
         solver.SetSlices(20);
         solver.SetSection(section);

         auto solution = solver.Solve(-200.0, 0.0);

         auto nPoints = solution->GetPointCount();

         auto [Mmax, k] = solution->GetPeakCapacity();
         Assert::IsTrue(IsClose(Mmax, 28999.266));
         Assert::AreEqual(0.00099, k, 0.00002); // the curve is flat near the peak

         // solution with 2000 slices of equal height
         static std::pair<Float64, Float64> datum[] =
         {
            {0, 0},
            {1e-05, 15343.5347},
            {2e-05, 23251.9009},
            {3e-05, 27818.788},
            {4e-05, 28038.2579},
            {5e-05, 28185.5611},
            {6e-05, 28292.8156},
            {7e-05, 28375.4358},
            {8e-05, 28440.4538},
            {9e-05, 28493.973},
            {0.0001, 28538.6988},
            {0.00011, 28576.7435},
            {0.00012, 28609.5625},
            {0.00013, 28638.2108},
            {0.00014, 28663.4706},
            {0.00015, 28685.9353},
            {0.00016, 28706.0643},
            {0.00017, 28724.2309},
            {0.00018, 28740.6888},
            {0.00019, 28755.7061},
            {0.0002, 28769.4632},
            {0.00021, 28782.1184},
            {0.00022, 28793.8033},
            {0.00023, 28804.6296},
            {0.00024, 28814.6914},
            {0.00025, 28824.4428},
            {0.00026, 28832.8621},
            {0.00027, 28841.0655},
            {0.00028, 28848.9878},
            {0.00029, 28856.0013},
            {0.0003, 28862.8356},
            {0.00031, 28869.2887},
            {0.00032, 28875.3917},
            {0.00033, 28881.1725},
            {0.00034, 28886.6559},
            {0.00035, 28891.8641},
            {0.00036, 28896.8169},
            {0.00037, 28901.5323},
            {0.00038, 28906.0264},
            {0.00039, 28910.3137},
            {0.0004, 28914.4081},
            {0.00041, 28918.3212},
            {0.00042, 28922.0641},
            {0.00043, 28925.6468},
            {0.00044, 28929.0789},
            {0.00045, 28932.3685},
            {0.00046, 28935.5234},
            {0.00047, 28938.5619},
            {0.00048, 28941.4575},
            {0.00049, 28944.2498},
            {0.0005, 28946.9605},
            {0.00051, 28949.607},
            {0.00052, 28951.9917},
            {0.00053, 28954.3777},
            {0.00054, 28956.6729},
            {0.00055, 28958.8823},
            {0.00056, 28961.104},
            {0.00057, 28963.4862},
            {0.00058, 28965.0273},
            {0.00059, 28966.9252},
            {0.0006, 28968.8121},
            {0.00061, 28970.5138},
            {0.00062, 28972.209},
            {0.00063, 28973.8418},
            {0.00064, 28975.5015},
            {0.00065, 28976.927},
            {0.00066, 28978.3842},
            {0.00067, 28979.7881},
            {0.00068, 28981.1355},
            {0.00069, 28982.4338},
            {0.0007, 28983.4736},
            {0.00071, 28984.8546},
            {0.00072, 28985.9757},
            {0.00073, 28987.0493},
            {0.00074, 28988.0625},
            {0.00075, 28988.9204},
            {0.00076, 28989.8729},
            {0.00077, 28990.7963},
            {0.00078, 28991.6093},
            {0.00079, 28992.3736},
            {0.0008, 28993.095},
            {0.00081, 28993.7665},
            {0.00082, 28994.4014},
            {0.00083, 28994.9863},
            {0.00084, 28995.1694},
            {0.00085, 28996.0393},
            {0.00086, 28996.4906},
            {0.00087, 28996.9313},
            {0.00088, 28997.3176},
            {0.00089, 28997.668},
            {0.0009, 28997.9851},
            {0.00091, 28998.2589},
            {0.00092, 28998.5015},
            {0.00093, 28998.7114},
            {0.00094, 28998.8817},
            {0.00095, 28999.0228},
            {0.00096, 28999.13},
            {0.00097, 28999.1145},
            {0.00098, 28998.8387},
            {0.00099, 28999.2663},
            {0.001, 28999.2454},
            {0.00101, 28999.197},
            {0.00102, 28999.1225},
            {0.00103, 28999.017},
            {0.00104, 28998.8814},
            {0.00105, 28998.721},
            {0.00106, 28998.5362},
            {0.00107, 28998.3173},
            {0.00108, 28998.0743},
            {0.00109, 28997.8082},
            {0.0011, 28997.5174},
            {0.00111, 28997.1962},
            {0.00112, 28996.853},
            {0.00113, 28996.4882},
            {0.00114, 28996.1},
            {0.00115, 28995.6837},
            {0.00116, 28995.2474},
            {0.00117, 28994.7912},
            {0.00118, 28994.3147},
            {0.00119, 28993.8102}
         };

         Assert::IsTrue(std::size(datum) < nPoints);
         Assert::AreEqual(0.0012, solution->GetCurvature(nPoints - 1), 0.00001); // where the concrete crushes

         for (IndexType i = 0; i < std::size(datum); i++)
         {
            Float64 M = solution->GetMoment(i);
            Float64 k = solution->GetCurvature(i);
            //std::cout.precision(12);
            //std::cout << "{" << k << ", " << M << "}," << std::endl;
            Assert::IsTrue(IsEqual(datum[i].first, k));
            Assert::IsTrue(IsClose(M, datum[i].second));
         }
      }

      TEST_METHOD(TestAccessors)
      {
         MomentCurvatureSolver solver;

         solver.SetSlices(15);
         Assert::IsTrue(solver.GetSlices() == 15);

         solver.SetTolerance(0.0025);
         Assert::IsTrue(IsEqual(solver.GetTolerance(), 0.0025));

         solver.SetMaxIterations(30);
         Assert::IsTrue(solver.GetMaxIterations() == 30);

         solver.SetInitialCurvatureStep(0.00001);
         Assert::IsTrue(IsEqual(solver.GetInitialCurvatureStep(), 0.00001));
      }

      TEST_METHOD(TestUnboundedCurvatureIsCapped)
      {
         // Regression test: Solve()'s outer curvature-stepping loop previously had no cap other
         // than a material eventually exceeding its strain limit. An absurdly tiny curvature step
         // means MAX_CURVATURE_STEPS worth of steps accumulate essentially zero total curvature,
         // so the (real, non-degenerate) section never approaches failure - proving the new
         // iteration cap throws instead of hanging.
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(8 * 12);
         beam.SetWidth(4 * 12);

         WBFL::Geometry::Circle bar1(WBFL::Geometry::Point2d(22, 46), 0.37424);
         WBFL::Geometry::Circle bar2(WBFL::Geometry::Point2d(-22, 46), 0.37424);
         WBFL::Geometry::Circle bar3(WBFL::Geometry::Point2d(-22, -46), 0.37424);
         WBFL::Geometry::Circle bar4(WBFL::Geometry::Point2d(22, -46), 0.37424);

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, concrete, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, concrete, nullptr, 1.0);

         MomentCurvatureSolver solver;
         solver.SetSlices(10);
         solver.SetSection(section);
         solver.SetInitialCurvatureStep(1.0e-12);

         auto solve = [&solver]() { solver.Solve(0.0, 0.0); };
         Assert::ExpectException<WBFL::RCSection::XRCSection>(solve);
      }
	};
}
