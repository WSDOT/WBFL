#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;
using namespace WBFL::Geometry;
using Method = MomentCapacitySolver::SolutionMethod;

namespace RCSectionUnitTests
{
   // Beams with known answers: 12 x 24 (kip, inch), origin at the bottom center
   TEST_CLASS(TestSolverFixes)
   {
      static constexpr Float64 b = 12.0;
      static constexpr Float64 h = 24.0;
      static constexpr Float64 d = 21.0; // depth to the bottom steel
      static constexpr Float64 dt = 3.0; // depth to the top steel

      std::optional<WBFL::Units::AutoSystem> m_Units;
      std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> m_Concrete;
      std::shared_ptr<WBFL::Materials::RebarModel> m_Rebar;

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

      std::shared_ptr<GeneralSection> CreateBeam(Float64 As, Float64 Ast) const
      {
         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Beam"), WBFL::Geometry::Rectangle(Point2d(0, h / 2), b, h), m_Concrete, nullptr, nullptr, 1.0, true);
         if (0 < As) section->AddShape(_T("Bottom"), GenericShape(As, Point2d(0, h - d)), m_Rebar, m_Concrete, nullptr, 1.0);
         if (0 < Ast) section->AddShape(_T("Top"), GenericShape(Ast, Point2d(0, h - dt)), m_Rebar, m_Concrete, nullptr, 1.0);
         return section;
      }

      static void AreClose(Float64 expected, Float64 actual, Float64 relative = 1.0e-6)
      {
         Assert::AreEqual(expected, actual, relative * Max(fabs(expected), 1.0e-9));
      }

      TEST_METHOD(CrackedSectionCountsSteelAsNAsInTensionAndNMinusOneInCompression)
      {
         const Float64 As = 4.0, Ast = 2.0;
         CrackedSectionSolver solver;
         solver.SetTolerance(1.0e-9);
         solver.SetMaxIterations(200);
         solver.SetSection(CreateBeam(As, Ast));
         auto solution = solver.Solve(0.0);

         // exact solution: b*c^2/2 + (n-1)As'(c-d') = n*As*(d-c)
         const Float64 Ec = m_Concrete->GetModulusOfElasticity();
         const Float64 n = 29000.0 / Ec;
         const Float64 B = (n - 1) * Ast + n * As;
         const Float64 C = (n - 1) * Ast * dt + n * As * d;
         const Float64 c = (-B + sqrt(B * B + 2 * b * C)) / b;
         const Float64 I = b * c * c * c / 3 + (n - 1) * Ast * (c - dt) * (c - dt) + n * As * (d - c) * (d - c);

         auto props = solution->GetElasticProperties();
         AreClose(h - c, solution->GetCentroid().Y());
         AreClose(h - c, props.GetCentroid().Y());
         AreClose(Ec * I, props.GetEIxx());
      }

      TEST_METHOD(CrackedSectionFollowsTheNeutralAxisAngle)
      {
         auto section = CreateBeam(4.0, 1.0);
         CrackedSectionSolver solver, fresh;
         solver.SetSection(section);
         fresh.SetSection(section);
         solver.Solve(0.0);
         auto second = solver.Solve(M_PI);
         auto expected = fresh.Solve(M_PI);
         AreClose(expected->GetCentroid().Y(), second->GetCentroid().Y());
         AreClose(expected->GetElasticProperties().GetEIxx(), second->GetElasticProperties().GetEIxx());
      }

      TEST_METHOD(CrackedSectionFollowsTheSliceGrowthFactor)
      {
         auto section = CreateBeam(4.0, 0.0);
         CrackedSectionSolver solver, fresh;
         solver.SetSlices(5);
         fresh.SetSlices(5);
         solver.SetSection(section);
         fresh.SetSection(section);
         solver.Solve(0.0);
         solver.SetSliceGrowthFactor(3.0);
         fresh.SetSliceGrowthFactor(3.0);
         auto second = solver.Solve(0.0);
         auto expected = fresh.Solve(0.0);
         AreClose(expected->GetSlice(0).GetCentroid().Y(), second->GetSlice(0).GetCentroid().Y());
      }

      TEST_METHOD(FixedStrainReproducesTheOtherMethods)
      {
         // the same strain state, described by the strain at different elevations, is the same solution
         for (auto angle : { 0.0, M_PI })
         {
            MomentCapacitySolver solver;
            solver.SetSection(CreateBeam(4.0, 1.0));
            solver.SetTolerance(1.0e-7);
            solver.SetMaxIterations(200);
            auto expected = solver.Solve(0.0, angle, -0.002, 0.0, Method::FixedCompressionStrain);
            const auto& plane = expected->GetIncrementalStrainPlane();
            for (auto Y : { 0.0, 3.0, 10.0, 12.0, 21.0, 24.0 })
            {
               auto solution = solver.Solve(0.0, angle, plane.GetZ(0, Y), Y, Method::FixedStrain);
               AreClose(expected->GetMx(), solution->GetMx(), 1.0e-5);
               AreClose(expected->GetCurvature(), solution->GetCurvature(), 1.0e-5);
            }
         }
      }

      TEST_METHOD(FixedStrainOfZero)
      {
         // zero strain at an elevation puts the neutral axis there; the axial force is what balances it
         MomentCapacitySolver solver;
         solver.SetSection(CreateBeam(4.0, 1.0));
         auto known = solver.Solve(-100.0, 0.0, -0.002, 0.0, Method::FixedCompressionStrain);
         const Float64 Yna = h - known->GetDepthToNeutralAxis();
         auto solution = solver.Solve(-100.0, 0.0, 0.0, Yna, Method::FixedStrain);
         AreClose(known->GetMx(), solution->GetMx(), 1.0e-3);
      }

      TEST_METHOD(CurvatureSign)
      {
         // the input is positive when compression is on the left side of the neutral axis. The result is positive when
         // compression is at the top of the section, or at the left if the neutral axis is vertical.
         const Float64 k = 0.0002;
         auto section = CreateBeam(4.0, 4.0);
         for (auto [angle, sign] : std::vector<std::pair<Float64, Float64>>{ {0.0, 1.0}, {M_PI / 4, 1.0}, {PI_OVER_2, 1.0}, {3 * M_PI / 4, -1.0}, {M_PI, -1.0}, {5 * M_PI / 4, -1.0}, {3 * PI_OVER_2, -1.0}, {7 * M_PI / 4, 1.0} })
         {
            MomentCapacitySolver solver;
            solver.SetSection(section);
            auto solution = solver.Solve(0.0, angle, k, 0.0, Method::FixedCurvature);
            AreClose(sign * k, solution->GetCurvature());
         }
      }

      TEST_METHOD(SmallCurvatureIsNotZero)
      {
         MomentCapacitySolver solver;
         solver.SetTolerance(1.0e-9);
         solver.SetMaxIterations(500);
         solver.SetSection(CreateBeam(4.0, 4.0));
         auto solution = solver.Solve(0.0, 0.0, 5.0e-7, 0.0, Method::FixedCurvature);
         AreClose(5.0e-7, solution->GetCurvature());
         Assert::IsTrue(solution->GetMx() < -1.0); // compression top: negative Mx
      }

      TEST_METHOD(CurvatureWithOneSlice)
      {
         MomentCapacitySolver solver;
         solver.SetSlices(1);
         solver.SetSection(CreateBeam(4.0, 4.0));
         auto solution = solver.Solve(-500.0, 0.0, 0.0, 0.0, Method::FixedCurvature);
         Assert::AreEqual(0.0, solution->GetCurvature());
      }

      TEST_METHOD(StrainPlaneAtTheCapacityLimits)
      {
         MomentCapacitySolver solver;
         solver.SetSection(CreateBeam(4.0, 4.0));
         auto compression = solver.GetCompressionLimit();
         auto tension = solver.GetTensionLimit();
         auto solution = solver.Solve(compression.Fz, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         AreClose(compression.eo, solution->GetIncrementalStrainPlane().GetZ(0, 10));
         AreClose(compression.Fz, solution->GetFz());
         solution = solver.Solve(tension.Fz, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         AreClose(tension.eo, solution->GetIncrementalStrainPlane().GetZ(0, 10));
         AreClose(tension.Fz, solution->GetFz());
      }

      TEST_METHOD(SlicesAreKeptWhenTheLimitsCantBeFound)
      {
         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Beam"), WBFL::Geometry::Rectangle(Point2d(0, 0), b, h), m_Concrete, nullptr, nullptr, 1.0); // not primary
         MomentCapacitySolver solver;
         solver.SetSlices(25);
         solver.SetSection(section);
         Assert::ExpectException<XRCSection>([&] {solver.GetCompressionLimit(); });
         Assert::AreEqual((IndexType)25, solver.GetSlices());
      }

      TEST_METHOD(MildSteelOnlyWithoutStrandStrength)
      {
         // no strand: its strength isn't used, so leaving it zero is fine
         auto with = RCSolver::Solve(RCBeam(4.0, 4.0, 243.0, 270.0, 60.0, 0.0, 4.0, 8.0, 48.0, 12.0, 21.0, 21.0, 0.0, 0.0));
         auto without = RCSolver::Solve(RCBeam(4.0, 4.0, 0.0, 0.0, 60.0, 0.0, 4.0, 8.0, 48.0, 12.0, 21.0, 21.0, 0.0, 0.0));
         AreClose(with.GetMn(), without.GetMn());
         AreClose(with.GetC(), without.GetC());
      }

      TEST_METHOD(CrackedSectionWithAVoidInCompression)
      {
         // hole at the top, given as a void with concrete behind it: the same as a narrower beam there
         auto section = CreateBeam(4.0, 0.0);
         section->AddShape(_T("Hole"), WBFL::Geometry::Rectangle(Point2d(0, h - 1.0), 4.0, 2.0), nullptr, m_Concrete, nullptr, 1.0);
         CrackedSectionSolver solver;
         solver.SetTolerance(1.0e-9);
         solver.SetMaxIterations(200);
         solver.SetSection(section);
         auto solution = solver.Solve(0.0);

         // b*c^2/2 - 4*2*(c-1) = n*As*(d-c)
         const Float64 Ec = m_Concrete->GetModulusOfElasticity();
         const Float64 nAs = 4.0 * 29000.0 / Ec;
         const Float64 B = nAs - 8.0;
         const Float64 C = nAs * d - 8.0;
         const Float64 c = (-B + sqrt(B * B + 2 * b * C)) / b;
         const Float64 I = b * c * c * c / 3 - (4.0 * 8.0 / 12.0 + 8.0 * (c - 1) * (c - 1)) + nAs * (d - c) * (d - c);
         auto props = solution->GetElasticProperties();
         AreClose(h - c, solution->GetCentroid().Y());
         AreClose(Ec * I, props.GetEIxx());
      }

      TEST_METHOD(SectionWithoutCapacity)
      {
         auto section = CreateBeam(0.0, 0.0); // concrete only: no tension capacity
         MomentCapacitySolver solver;
         solver.SetSection(section);
         auto solution = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         Assert::IsNotNull(solution->GetGeneralSectionSolution());
         Assert::AreEqual(0.0, solution->GetFz());
         Assert::AreEqual(0.0, solution->GetMx());
         Assert::AreEqual(0.0, solution->GetMy());
         Assert::AreEqual(0.0, solution->GetM());
         Assert::AreEqual(0.0, solution->GetCurvature());
         Assert::AreEqual(0.0, solution->GetCompressionResultant());
         Assert::AreEqual(0.0, solution->GetTensionResultant());
         Assert::AreEqual(0.0, solution->GetMomentArm());
         Assert::AreEqual((IndexType)0, solution->GetGeneralSectionSolution()->GetSliceCount());
      }
   };
}
