#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>
#include <System/Logger.h>
#include <System/LogSinks.h>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;
using namespace WBFL::Geometry;
using namespace WBFL::System;
using Method = MomentCapacitySolver::SolutionMethod;

namespace RCSectionUnitTests
{
   // What the library does when it's used incorrectly, when there's no solution, and what it logs
   TEST_CLASS(TestDiagnostics)
   {
      std::optional<WBFL::Units::AutoSystem> m_Units;
      std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> m_Concrete;
      std::shared_ptr<WBFL::Materials::RebarModel> m_Rebar;

      struct LoggerReset
      {
         LoggerReset() { WBFL::System::Logger::Reset(); }
         ~LoggerReset() { WBFL::System::Logger::Reset(); }
      };

      std::shared_ptr<GeneralSection> CreateBeam() const
      {
         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Beam"), WBFL::Geometry::Rectangle(Point2d(0, 12), 12, 24), m_Concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bottom"), GenericShape(4.0, Point2d(0, 3)), m_Rebar, m_Concrete, nullptr, 1.0);
         section->AddShape(_T("Top"), GenericShape(1.0, Point2d(0, 21)), m_Rebar, m_Concrete, nullptr, 1.0);
         return section;
      }

      static void Fails(XRCSection::Reason reason, const std::function<void()>& function)
      {
         try
         {
            function();
         }
         catch (const XRCSection& e)
         {
            Assert::AreEqual((int)reason, (int)e.GetReasonCode(), e.GetErrorMessage().c_str());
            return;
         }
         Assert::Fail(_T("XRCSection was not thrown"));
      }

      static void IsMisuse(const std::function<void()>& function)
      {
         Assert::ExpectException<XProgrammingError>(function);
      }

   public:
      TEST_METHOD_INITIALIZE(SetUp)
      {
         m_Units.emplace();
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);
         m_Concrete = std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0);
         m_Rebar = std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11);
      }

      TEST_METHOD_CLEANUP(TearDown)
      {
         m_Units.reset();
      }

      TEST_METHOD(ReasonsWithoutASolution)
      {
         auto beam = CreateBeam();

         GeneralSectionSolver general;
         general.SetSection(std::make_shared<GeneralSection>());
         Fails(XRCSection::Reason::NoPrimaryShape, [&] {general.Solve(Plane3d(0.001)); });

         MomentCapacitySolver solver;
         solver.SetSection(beam);
         Fails(XRCSection::Reason::AxialForceExceedsCapacity, [&] {solver.Solve(-5000.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain); });
         Fails(XRCSection::Reason::AxialForceExceedsCapacity, [&] {solver.Solve(5000.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain); });

         // UHPC carries no tension past its strain limit. With this much curvature, the part of the plate that does is too thin to carry the force
         auto uhpc = std::make_shared<WBFL::Materials::UHPCModel>(_T("UHPC"));
         uhpc->SetFc(22.0);
         uhpc->SetCompressiveStrainLimit(-0.0035);
         uhpc->SetFtcr(1.2);
         uhpc->SetFtloc(1.2);
         uhpc->Set_etloc(0.0045);
         auto plate = std::make_shared<GeneralSection>();
         plate->AddShape(_T("Plate"), WBFL::Geometry::Rectangle(Point2d(0, 12), 12, 24), uhpc, nullptr, nullptr, 1.0, true);
         MomentCapacitySolver plate_solver;
         plate_solver.SetSection(plate);
         Fails(XRCSection::Reason::NeutralAxisNotBounded, [&] {plate_solver.Solve(150.0, 0.0, 1.0, 0.0, Method::FixedCurvature); });
         Fails(XRCSection::Reason::NeutralAxisNotBounded, [&] {plate_solver.Solve(150.0, 0.0, 1.0, 100.0, Method::FixedStrain); });

         solver.SetMaxIterations(1);
         solver.SetTolerance(0.0);
         Fails(XRCSection::Reason::NotConverged, [&] {solver.Solve(-10.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain); });

         CrackedSectionSolver cracked;
         cracked.SetSection(beam);
         cracked.SetMaxIterations(1);
         cracked.SetTolerance(0.0);
         Fails(XRCSection::Reason::NotConverged, [&] {cracked.Solve(0.0); });

         // one bar: the strain can't vary over a point
         auto bar = std::make_shared<GeneralSection>();
         bar->AddShape(_T("Bar"), GenericShape(1.0, Point2d(0, 0)), m_Rebar, nullptr, nullptr, 1.0, true);
         MomentCapacitySolver bar_solver;
         bar_solver.SetSection(bar);
         Fails(XRCSection::Reason::NoDepth, [&] {bar_solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain); });

         // a void
         auto hole = std::make_shared<GeneralSection>();
         hole->AddShape(_T("Void"), WBFL::Geometry::Rectangle(Point2d(0, 0), 1, 1), nullptr, nullptr, nullptr, 1.0, true);
         MomentCapacitySolver hole_solver;
         hole_solver.SetSection(hole);
         Fails(XRCSection::Reason::NoCompressionCapacity, [&] {hole_solver.GetPlasticCentroid(); });
      }

      TEST_METHOD(SolverMisuse)
      {
         GeneralSectionSolver general;
         IsMisuse([&] {general.Solve(Plane3d(0.001)); }); // no section
         IsMisuse([&] {general.SetSlices(0); });
         IsMisuse([&] {general.SetSliceGrowthFactor(-1.0); });

         MomentCapacitySolver capacity;
         IsMisuse([&] {capacity.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain); });
         IsMisuse([&] {capacity.GetCompressionLimit(); });
         IsMisuse([&] {capacity.SetTolerance(-1.0); });
         IsMisuse([&] {capacity.SetMaxIterations(0); });

         CrackedSectionSolver cracked;
         IsMisuse([&] {cracked.Solve(0.0); });
         IsMisuse([&] {cracked.SetSlices(0); });
         IsMisuse([&] {cracked.SetSliceGrowthFactor(-1.0); });
         IsMisuse([&] {cracked.SetTolerance(-1.0); });
         IsMisuse([&] {cracked.SetMaxIterations(0); });

         MomentCurvatureSolver curvature;
         IsMisuse([&] {curvature.SetInitialCurvatureStep(0.0); });
      }

      TEST_METHOD(SectionMisuse)
      {
         const Circle circle(Point2d(0, 0), 1.0);
         GeneralSection section;
         IsMisuse([&] {section.AddShape(nullptr, circle, m_Concrete, nullptr, nullptr, 1.0); });
         IsMisuse([&] {section.AddShape(_T("A"), std::shared_ptr<const Shape>(), m_Concrete, nullptr, nullptr, 1.0); });
         IsMisuse([&] {section.AddShape(_T("A"), circle, m_Concrete, nullptr, nullptr, 0.0); });
         IsMisuse([&] {section.SetPrimaryShapeIndex(0); });
         section.AddShape(_T("A"), circle, m_Concrete, nullptr, nullptr, 1.0);
         IsMisuse([&] {section.SetElongationLength(0, 0.0); });
         IsMisuse([&] {section.SetName(0, nullptr); });
         IsMisuse([&] {section.GetShape(1); });

         IsMisuse([&] {SectionBuilder::RectangularColumn(48, 24, 2, 1, 2, 0.79, m_Concrete, m_Rebar, true); });
         IsMisuse([&] {SectionBuilder::RectangularColumn(48, 24, 2, 2, 1, 0.79, m_Concrete, m_Rebar, true); });
         IsMisuse([&] {SectionBuilder::CircularColumn(48, 2, 0, 0.79, 0.0, m_Concrete, m_Rebar, true); });
      }

      TEST_METHOD(SolutionMisuse)
      {
         MomentCurvatureSolution curvature;
         IsMisuse([&] {curvature.GetMaxMoment(); });
         IsMisuse([&] {curvature.AddPoint(nullptr); });
         InteractionCurveSolution interaction;
         IsMisuse([&] {interaction.AddSolutionPoint(nullptr); });

         // a solution that isn't initialized is a section without capacity
         MomentCapacitySolution capacity;
         Assert::AreEqual(0.0, capacity.GetMx());
         Assert::AreEqual((IndexType)0, capacity.GetGeneralSectionSolution()->GetSliceCount());
      }

      TEST_METHOD(CurvatureWhenTheAxialForceAloneExceedsAStrainLimit)
      {
         // the ordinary bar ruptures at a strain of 0.005, but the high strength bars are still elastic and carry on
         auto brittle = std::make_shared<WBFL::Materials::RebarModel>(_T("Brittle"), 60.0, 29000.0, 0.005);
         auto strong = std::make_shared<WBFL::Materials::RebarModel>(_T("Strong"), 200.0, 29000.0, 0.11);
         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Beam"), WBFL::Geometry::Rectangle(Point2d(0, 12), 12, 24), m_Concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bottom"), GenericShape(2.0, Point2d(0, 3)), strong, nullptr, nullptr, 1.0);
         section->AddShape(_T("Middle"), GenericShape(1.0, Point2d(0, 12)), brittle, nullptr, nullptr, 1.0);
         section->AddShape(_T("Top"), GenericShape(2.0, Point2d(0, 21)), strong, nullptr, nullptr, 1.0);
         MomentCurvatureSolver solver;
         solver.SetSection(section);
         Assert::AreEqual((IndexType)0, solver.Solve(700.0, 0.0)->GetPointCount()); // strain = 700/(4*29000) = 0.006
         Assert::IsTrue(0 < solver.Solve(0.0, 0.0)->GetPointCount());
      }

      TEST_METHOD(SolverSettings)
      {
         auto section = CreateBeam();
         auto check = [&](auto& solver)
         {
            solver.SetSection(section);
            solver.SetSlices(12);
            solver.SetSliceGrowthFactor(2.0);
            solver.SetTolerance(0.02);
            solver.SetMaxIterations(60);
            Assert::IsTrue(section == solver.GetSection());
            Assert::AreEqual((IndexType)12, solver.GetSlices());
            Assert::AreEqual(2.0, solver.GetSliceGrowthFactor());
            Assert::AreEqual(0.02, solver.GetTolerance());
            Assert::AreEqual((IndexType)60, solver.GetMaxIterations());
         };

         MomentCapacitySolver capacity;
         check(capacity);
         CrackedSectionSolver cracked;
         check(cracked);
         MomentCurvatureSolver curvature;
         check(curvature);
         AxialInteractionCurveSolver axial;
         check(axial);
         MomentInteractionCurveSolver moment;
         check(moment);

         // all solvers report the same limits
         Assert::AreEqual(capacity.GetCompressionLimit().Fz, axial.GetCompressionLimit().Fz);
         Assert::AreEqual(capacity.GetTensionLimit().Fz, axial.GetTensionLimit().Fz);
         Assert::AreEqual(capacity.GetCompressionLimit().Fz, moment.GetCompressionLimit().Fz);
         Assert::AreEqual(capacity.GetTensionLimit().Fz, moment.GetTensionLimit().Fz);
      }

      TEST_METHOD(PlasticCentroid)
      {
         // the centroid of the compression forces when the section is uniformly strained
         MomentCapacitySolver solver;
         auto section = CreateBeam();
         solver.SetSection(section);
         const auto centroid = solver.GetPlasticCentroid();
         const auto& limit = solver.GetCompressionLimit();
         const Float64 fc = -m_Concrete->ComputeStress(limit.eo).first;
         const Float64 fs = -m_Rebar->ComputeStress(limit.eo).first;
         const Float64 P = fc * 288 + (fs - fc) * 5;
         Assert::AreEqual(-P, limit.Fz, 1.0e-6 * P);
         Assert::AreEqual(0.0, centroid.X());
         Assert::AreEqual((fc * 288 * 12 + (fs - fc) * (4 * 3 + 1 * 21)) / P, centroid.Y(), 1.0e-6);
      }

      TEST_METHOD(ShapeNames)
      {
         auto section = CreateBeam();
         section->SetName(0, _T("Girder"));
         section->SetName(1, std::_tstring(_T("Strand")));
         Assert::AreEqual(std::_tstring(_T("Girder")), section->GetName(0));
         Assert::AreEqual(std::_tstring(_T("Strand")), section->GetName(1));
      }

      TEST_METHOD(ValueObjects)
      {
         RCBeam beam;
         beam.SetDps(1);
         beam.SetDpsMax(2);
         beam.SetDs(3);
         beam.SetDsMax(4);
         beam.SetFcBeam(5);
         beam.SetFcSlab(6);
         beam.SetFpy(7);
         beam.SetFpu(8);
         beam.SetAps(9);
         beam.SetFy(10);
         beam.SetAs(11);
         beam.setHf(12);
         beam.SetBw(13);
         beam.SetB(14);
         Assert::AreEqual(1.0, beam.GetDps());
         Assert::AreEqual(2.0, beam.GetDpsMax());
         Assert::AreEqual(3.0, beam.GetDs());
         Assert::AreEqual(4.0, beam.GetDsMax());
         Assert::AreEqual(5.0, beam.GetFcBeam());
         Assert::AreEqual(6.0, beam.GetFcSlab());
         Assert::AreEqual(7.0, beam.GetFpy());
         Assert::AreEqual(8.0, beam.GetFpu());
         Assert::AreEqual(9.0, beam.GetAps());
         Assert::AreEqual(10.0, beam.GetFy());
         Assert::AreEqual(11.0, beam.GetAs());
         Assert::AreEqual(12.0, beam.GetHf());
         Assert::AreEqual(13.0, beam.GetBw());
         Assert::AreEqual(14.0, beam.GetB());

         RCSolution solution;
         solution.SetMn(1);
         solution.SetC(2);
         solution.SetAlpha1(3);
         solution.SetBeta1(4);
         solution.SetFps(5);
         solution.Set_et(6);
         Assert::AreEqual(1.0, solution.GetMn());
         Assert::AreEqual(2.0, solution.GetC());
         Assert::AreEqual(3.0, solution.GetAlpha1());
         Assert::AreEqual(4.0, solution.GetBeta1());
         Assert::AreEqual(5.0, solution.GetFps());
         Assert::AreEqual(6.0, solution.Get_et());

         ConstantStressBlockFactor factor(0.8, 0.7);
         ConstantStressBlockFactor copy(factor);
         ConstantStressBlockFactor assigned;
         assigned = factor;
         Assert::AreEqual(0.8, copy.GetIntensityFactor());
         Assert::AreEqual(0.7, assigned.GetDepthFactor());

         // the neutral axis is available from both solutions
         MomentCapacitySolver solver;
         solver.SetSection(CreateBeam());
         auto capacity = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         Assert::IsTrue(capacity->GetNeutralAxis() == capacity->GetGeneralSectionSolution()->GetNeutralAxis());
      }

      TEST_METHOD(ColumnsWithRoundBars)
      {
         // modeling the bars as circles or as generic shapes gives the same areas
         for (bool bGeneric : { true, false })
         {
            auto rectangular = SectionBuilder::RectangularColumn(48, 24, 2, 3, 4, 0.79, m_Concrete, m_Rebar, bGeneric);
            Assert::AreEqual((IndexType)(1 + 10), rectangular->GetShapeCount());
            auto circular = SectionBuilder::CircularColumn(48, 2, 8, 0.79, 0.0, m_Concrete, m_Rebar, bGeneric);
            Assert::AreEqual((IndexType)(1 + 8), circular->GetShapeCount());
            for (IndexType i = 1; i <= 8; i++)
            {
               Assert::AreEqual(0.79, rectangular->GetShape(i).GetProperties().GetArea(), 0.01);
               Assert::AreEqual(0.79, circular->GetShape(i).GetProperties().GetArea(), 0.01);
            }
         }
      }

      TEST_METHOD(CrackedSectionOfUncrackedMaterial)
      {
         // steel doesn't crack, so the first trial is the exact solution
         auto plate = std::make_shared<GeneralSection>();
         plate->AddShape(_T("Plate"), WBFL::Geometry::Rectangle(Point2d(0, 12), 2, 24), m_Rebar, nullptr, nullptr, 1.0, true);
         CrackedSectionSolver solver;
         solver.SetSection(plate);
         solver.SetTolerance(0.0);
         auto solution = solver.Solve(0.0);
         Assert::AreEqual(12.0, solution->GetCentroid().Y(), 1.0e-9);
         Assert::AreEqual(29000.0 * 2 * 24 * 24 * 24 / 12, solution->GetElasticProperties().GetEIxx(), 1.0);

         Float64 area = 0;
         for (IndexType i = 0; i < solution->GetSliceCount(); i++) area += solution->GetSlice(i).GetArea();
         Assert::AreEqual(48.0, area, 1.0e-6);
         IsMisuse([] {CrackedSectionSlice().GetShape(); });
      }

      TEST_METHOD(CurvatureOfAVoidAndOfASectionThatDoesNotFail)
      {
         auto hole = std::make_shared<GeneralSection>();
         hole->AddShape(_T("Void"), WBFL::Geometry::Rectangle(Point2d(0, 0), 1, 1), nullptr, nullptr, nullptr, 1.0, true);
         MomentCurvatureSolver solver;
         solver.SetSection(hole);
         auto solution = solver.Solve(0.0, 0.0);
         Assert::AreEqual((IndexType)1, solution->GetPointCount());
         Assert::AreEqual(0.0, solution->GetMaxMoment());

         // the steps are too small to get anywhere near a strain limit
         auto plate = std::make_shared<GeneralSection>();
         plate->AddShape(_T("Plate"), WBFL::Geometry::Rectangle(Point2d(0, 0), 1, 2), m_Rebar, nullptr, nullptr, 1.0, true);
         solver.SetSection(plate);
         solver.SetSlices(2);
         solver.SetInitialCurvatureStep(1.0e-8);
         Fails(XRCSection::Reason::StrainLimitNotReached, [&] {solver.Solve(0.0, 0.0); });
      }

      TEST_METHOD(NothingIsLoggedByDefault)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         MomentCapacitySolver solver;
         solver.SetSection(CreateBeam());
         solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         Assert::AreEqual((size_t)0, capture->GetRecords().size());
         Assert::AreEqual((size_t)0, WBFL::System::Logger::GetFlightRecorderRecords().size());
      }

      TEST_METHOD(AnalysisIsLoggedAtTrace)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);
         WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection"), LogSeverity::Trace);
         WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection.Slices"), LogSeverity::Debug);

         auto section = CreateBeam();
         MomentCapacitySolver solver;
         solver.SetSection(section);
         auto solution = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);

         auto records = capture->GetRecords();
         Assert::IsTrue(3 < records.size()); // problem, bracket, iterations, solution
         for (const auto& record : records)
         {
            Assert::AreEqual(std::_tstring(_T("WBFL.RCSection")), record.Category);
            Assert::IsTrue(record.Severity == LogSeverity::Trace);
         }
         Assert::IsTrue(records.front().GetMessage().find(_T("moment capacity")) != std::_tstring::npos);
         const auto moment = std::format(_T("Mx = {:.4f} kip-ft"), solution->GetMx() / 12);
         Assert::IsTrue(records.back().GetMessage().find(moment) != std::_tstring::npos, records.back().GetMessage().c_str());

         // the method is named in the log
         solver.Solve(0.0, 0.0, 0.001, 0.0, Method::FixedTensionStrain);
         Assert::IsTrue(capture->Contains(LogSeverity::Trace, _T("WBFL.RCSection"), _T("fixed tension strain")));

         // the state of each slice is logged only if it's asked for
         WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection.Slices"), LogSeverity::Trace);
         capture->Clear();
         CrackedSectionSolver cracked;
         cracked.SetSection(section);
         cracked.Solve(0.0);
         solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         bool bSlices = false, bIterations = false;
         for (const auto& record : capture->GetRecords())
         {
            bSlices |= record.Category == _T("WBFL.RCSection.Slices");
            bIterations |= record.GetMessage().find(_T("cracked section, iteration")) != std::_tstring::npos;
         }
         Assert::IsTrue(bSlices);
         Assert::IsTrue(bIterations);
      }
   };
}
