#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;
using namespace WBFL::Geometry;
using namespace WBFL::Materials;
using Method = MomentCapacitySolver::SolutionMethod;

namespace RCSectionUnitTests
{
   // How the general section solver cuts shapes into slices. The section is 12 x 24 (kip, inch), origin at the bottom center
   TEST_CLASS(TestSlices)
   {
      static constexpr Float64 b = 12.0;
      static constexpr Float64 h = 24.0;

      // A material the library doesn't know anything about: linear, with a small jump of the stress at a strain
      class JumpModel : public StressStrainModel
      {
      public:
         JumpModel(Float64 E, Float64 jumpStrain, Float64 jump) : StressStrainModel(_T("Jump")), m_E(E), m_JumpStrain(jumpStrain), m_Jump(jump) {}
         std::unique_ptr<StressStrainModel> Clone() const override { return std::make_unique<JumpModel>(*this); }
         std::pair<Float64, bool> ComputeStress(Float64 strain) const override { return { m_E * strain * (m_JumpStrain < strain ? 1.0 + m_Jump : 1.0), true }; }
         std::pair<Float64, Float64> GetStrainLimits() const override { return { -1.0, 1.0 }; }
         Float64 GetStrainAtPeakStress() const override { return -1.0; }
         Float64 GetYieldStrain() const override { return 1.0; }
         Float64 GetModulusOfElasticity() const override { return m_E; }
      private:
         Float64 m_E, m_JumpStrain, m_Jump;
      };

      std::optional<WBFL::Units::AutoSystem> m_Units;
      std::shared_ptr<UnconfinedConcreteModel> m_Concrete;
      std::shared_ptr<RebarModel> m_Rebar;
      std::shared_ptr<PCIUHPCModel> m_UHPC;

      static std::shared_ptr<GeneralSection> CreateSection(std::shared_ptr<const StressStrainModel> material)
      {
         auto section = std::make_shared<GeneralSection>();
         section->AddShape(_T("Beam"), WBFL::Geometry::Rectangle(Point2d(0, h / 2), b, h), material, nullptr, nullptr, 1.0, true);
         return section;
      }

      // strain is top at the top of the section and bottom at the bottom
      static std::unique_ptr<GeneralSectionSolution> Solve(std::shared_ptr<const IGeneralSection> section, Float64 top, Float64 bottom, IndexType nSlices)
      {
         GeneralSectionSolver solver;
         solver.SetSlices(nSlices);
         solver.SetSection(section);
         return solver.Solve(Plane3d(Point3d(-100, h, top), Point3d(100, h, top), Point3d(0, 0, bottom)));
      }

      static Float64 GetArea(const GeneralSectionSolution& solution)
      {
         Float64 area = 0;
         for (IndexType i = 0; i < solution.GetSliceCount(); i++) area += solution.GetSlice(i)->GetArea();
         return area;
      }

   public:
      TEST_METHOD_INITIALIZE(SetUp)
      {
         m_Units.emplace();
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);
         m_Concrete = std::make_shared<UnconfinedConcreteModel>(_T("Concrete"), 4.0);
         m_Rebar = std::make_shared<RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11);
         m_UHPC = std::make_shared<PCIUHPCModel>(_T("PCI-UHPC"));
         m_UHPC->SetFc(18.0);
      }

      TEST_METHOD_CLEANUP(TearDown)
      {
         m_Units.reset();
      }

      TEST_METHOD(CrackedConcreteIsOneSlice)
      {
         auto solution = Solve(CreateSection(m_Concrete), -0.002, 0.006, 10); // the neutral axis is 6 in. from the top
         Assert::AreEqual((IndexType)11, solution->GetSliceCount());
         Assert::AreEqual(b * h, GetArea(*solution), 1.0e-6);
         for (IndexType i = 0; i < 10; i++) Assert::AreEqual(b * 0.6, solution->GetSlice(i)->GetArea(), 1.0e-6);
         Assert::AreEqual(b * 18.0, solution->GetSlice(10)->GetArea(), 1.0e-6);
         Assert::AreEqual(0.0, solution->GetTensionResultant());
      }

      TEST_METHOD(EveryRangeOfTheMaterialHasItsOwnSlices)
      {
         // PCI-UHPC: constant to -0.001, linear to 0.00012, constant to 0.005, no stress after that
         auto solution = Solve(CreateSection(m_UHPC), -0.004, 0.008, 4);
         Assert::AreEqual((IndexType)(1 + 4 + 4 + 1 + 1), solution->GetSliceCount());
         Assert::AreEqual(b * h, GetArea(*solution), 1.0e-6);

         const Float64 height = h / 0.012; // of one unit of strain
         const Float64 C = b * height * 0.85 * 18.0 * (0.003 + 0.001 / 2);
         const Float64 T = b * height * 0.75 * (0.00012 / 2 + 0.00488 + TOLERANCE);
         Assert::AreEqual(-C, solution->GetCompressionResultant(), 0.01);
         Assert::AreEqual(T, solution->GetTensionResultant(), 0.01);
      }

      TEST_METHOD(SlicesFollowTheStrainInAnyDirection)
      {
         auto section = CreateSection(m_UHPC);
         section->AddShape(_T("Top Bar"), GenericShape(1.0, Point2d(0, h - 3)), m_Rebar, m_UHPC, nullptr, 1.0);
         section->AddShape(_T("Bottom Bar"), GenericShape(1.0, Point2d(0, 3)), m_Rebar, m_UHPC, nullptr, 1.0);
         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetSection(section);
         const Float64 positive = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain)->GetMx();
         const Float64 negative = solver.Solve(0.0, M_PI, -0.003, 0.0, Method::FixedCompressionStrain)->GetMx();
         Assert::AreEqual(-positive, negative, 1.0e-4 * fabs(positive));
      }

      TEST_METHOD(MoreSlicesAreMoreAccurateWhereTheStressIsLinear)
      {
         // the compression is a triangle over half of the depth, so its resultant is h/6 from the top
         constexpr Float64 e = 0.0001;
         auto section = CreateSection(m_UHPC);
         auto error = [&](IndexType n) {return fabs(Solve(section, -e, e, n)->GetCompressionResultantLocation().Y() - (h - h / 6)); };
         for (IndexType n : { 5, 10, 20 })
         {
            Assert::AreEqual(h / 2 / (6 * n * n), error(n), 1.0e-6); // exact error of n slices
         }
      }

      TEST_METHOD(SlicesAreNotTooShallow)
      {
         // the compression zone is 0.0024 in. deep, which isn't enough for 10 slices
         auto solution = Solve(CreateSection(m_Concrete), -0.000001, 0.009999, 10);
         Assert::IsTrue(solution->GetSliceCount() < 10);
         Assert::AreEqual(b * h, GetArea(*solution), 1.0e-6);

         // the neutral axis is so close to the top that the shape isn't cut
         solution = Solve(CreateSection(m_Concrete), -0.000000001, 0.01, 10);
         Assert::AreEqual((IndexType)1, solution->GetSliceCount());
      }

      TEST_METHOD(UniformStrainIsOneSlice)
      {
         auto solution = Solve(CreateSection(m_Concrete), -0.001, -0.001, 10);
         Assert::AreEqual((IndexType)1, solution->GetSliceCount());
         Assert::AreEqual(b * h * m_Concrete->ComputeStress(-0.001).first, solution->GetFz(), 1.0e-6);
      }

      TEST_METHOD(ForcesThatVanishAreNoCapacity)
      {
         // The tension zone of UHPC ends at the localization strain. Without reinforcement it can't balance the compression at
         // crushing. As the curvature increases both zones get thinner, until the forces are gone. That isn't equilibrium.
         MomentCapacitySolver solver;
         solver.SetSection(CreateSection(m_UHPC));
         for (auto angle : { 0.0, M_PI })
         {
            auto solution = solver.Solve(0.0, angle, -0.003, 0.0, Method::FixedCompressionStrain);
            Assert::AreEqual(0.0, solution->GetMx());
            Assert::AreEqual((IndexType)0, solution->GetGeneralSectionSolution()->GetSliceCount());
         }
      }

      TEST_METHOD(EquilibriumBeforeTheForcesVanish)
      {
         // A narrow strip on a wide flange and a thin web, all UHPC. There's equilibrium only in a small range of curvatures,
         // when the neutral axis is in the strip and the flange is in tension.
         for (auto [width, strip, bBalanced] : { std::tuple(1.0, 1.0, true), std::tuple(1.0, 5.0, true), std::tuple(2.0, 0.75, true), std::tuple(2.0, 2.0, true),
            std::tuple(2.0, 3.25, true), std::tuple(2.0, 4.0, true), std::tuple(2.2, 2.75, true), std::tuple(4.0, 2.0, false) })
         {
            auto section = std::make_shared<GeneralSection>();
            section->AddShape(_T("Strip"), WBFL::Geometry::Rectangle(Point2d(0, h - strip / 2), width, strip), m_UHPC, nullptr, nullptr, 1.0);
            section->AddShape(_T("Flange"), WBFL::Geometry::Rectangle(Point2d(0, h - strip - 1.0), 40.0, 2.0), m_UHPC, nullptr, nullptr, 1.0, true);
            section->AddShape(_T("Web"), WBFL::Geometry::Rectangle(Point2d(0, (h - strip - 2.0) / 2), 1.0, h - strip - 2.0), m_UHPC, nullptr, nullptr, 1.0);

            // is there a location of the neutral axis where tension is greater than compression?
            GeneralSectionSolver general;
            general.SetSlices(20);
            general.SetSection(section);
            Float64 greatest = -Float64_Max;
            for (Float64 c = h; 0.05 < c; c *= 0.95)
            {
               greatest = Max(greatest, general.Solve(Plane3d(Point3d(-100, h, -0.003), Point3d(100, h, -0.003), Point3d(0, h - c, 0.0)))->GetFz());
            }

            MomentCapacitySolver solver;
            solver.SetSlices(20);
            solver.SetSection(section);
            auto solution = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
            Assert::AreEqual(bBalanced, 0.0 < greatest);
            Assert::AreEqual(0.0, solution->GetFz(), 0.1);
            Assert::AreEqual(bBalanced, solution->GetMx() < 0.0);
         }
      }

      TEST_METHOD(FixedStrainPastTheTensionLimit)
      {
         // The strain at the top of the section is past the greatest tension strain of the material, so there's no force until the
         // bottom is in compression. The tension of UHPC can't balance that in a rectangle, so there isn't equilibrium.
         MomentCapacitySolver solver;
         solver.SetSection(CreateSection(m_UHPC));
         try
         {
            solver.Solve(0.0, 0.0, 0.05, h, Method::FixedStrain);
            Assert::Fail();
         }
         catch (const XRCSection& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XRCSection::Reason::NeutralAxisNotBounded);
         }
      }

      TEST_METHOD(VoidIsTheSameAsAHole)
      {
         // A void is a shape without a material that takes away the concrete it's in
         const Float64 bv = 8.0, hv = 18.0, d = 21.0;
         const Float64 bw = (b - bv) / 2, tf = (h - hv) / 2;
         auto solve = [&](std::shared_ptr<GeneralSection> section, Float64 As)
         {
            section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), m_Rebar, nullptr, nullptr, 1.0);
            MomentCapacitySolver solver;
            solver.SetSection(section);
            return solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain)->GetMx();
         };

         for (Float64 As : { 1.0, 4.0, 10.0 }) // the neutral axis goes from the top flange to deep in the void
         {
            auto with_void = CreateSection(m_Concrete);
            with_void->AddShape(_T("Void"), WBFL::Geometry::Rectangle(Point2d(0, h / 2), bv, hv), nullptr, m_Concrete, nullptr, 1.0);

            auto with_hole = std::make_shared<GeneralSection>();
            with_hole->AddShape(_T("Top"), WBFL::Geometry::Rectangle(Point2d(0, h - tf / 2), b, tf), m_Concrete, nullptr, nullptr, 1.0, true);
            with_hole->AddShape(_T("Bottom"), WBFL::Geometry::Rectangle(Point2d(0, tf / 2), b, tf), m_Concrete, nullptr, nullptr, 1.0);
            with_hole->AddShape(_T("Left"), WBFL::Geometry::Rectangle(Point2d(-(b - bw) / 2, h / 2), bw, hv), m_Concrete, nullptr, nullptr, 1.0);
            with_hole->AddShape(_T("Right"), WBFL::Geometry::Rectangle(Point2d((b - bw) / 2, h / 2), bw, hv), m_Concrete, nullptr, nullptr, 1.0);

            const Float64 Mx[]{ solve(with_void, As), solve(with_hole, As) };
            Assert::IsTrue(Mx[0] < 0);
            Assert::AreEqual(Mx[1], Mx[0], 0.0001 * fabs(Mx[1]));
         }
      }

      TEST_METHOD(EquilibriumAtASmallJumpOfTheStress)
      {
         // the stress of the bar jumps a little at the strain it has at equilibrium, so the force is never zero
         auto section = CreateSection(m_Concrete);
         const Float64 As = 2.0, d = 21.0;
         section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), std::make_shared<JumpModel>(5000.0, 0.0, 0.0), nullptr, nullptr, 1.0);
         MomentCapacitySolver solver;
         solver.SetTolerance(1.0e-6);
         solver.SetSection(section);
         auto expected = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         const Float64 strain = expected->GetIncrementalStrainPlane().GetZ(0, h - d);

         section = CreateSection(m_Concrete);
         section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), std::make_shared<JumpModel>(5000.0 * 0.99998, strain, 0.00004), nullptr, nullptr, 1.0);
         solver.SetSection(section);
         auto solution = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
         Assert::AreEqual(expected->GetMx(), solution->GetMx(), 1.0e-4 * fabs(expected->GetMx()));
         Assert::IsTrue(1.0e-6 < fabs(solution->GetFz())); // that's as close as it gets
      }

      TEST_METHOD(EquilibriumAtALargeJumpIsNoSolution)
      {
         auto section = CreateSection(m_Concrete);
         const Float64 As = 2.0, d = 21.0;
         section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), std::make_shared<JumpModel>(5000.0, 0.0, 0.0), nullptr, nullptr, 1.0);
         MomentCapacitySolver solver;
         solver.SetTolerance(1.0e-6);
         solver.SetSection(section);
         const Float64 strain = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain)->GetIncrementalStrainPlane().GetZ(0, h - d);

         section = CreateSection(m_Concrete);
         section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), std::make_shared<JumpModel>(5000.0 * 0.8, strain, 0.5), nullptr, nullptr, 1.0);
         solver.SetSection(section);
         try
         {
            solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
            Assert::Fail();
         }
         catch (const XRCSection& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XRCSection::Reason::NotConverged);
         }
      }

      TEST_METHOD(VeryLittleReinforcement)
      {
         // The compression zone gets thinner than any slice can be. The capacity is force of the bar times its depth.
         const Float64 d = 21.0;
         for (Float64 As : { 1.0e-2, 1.0e-3, 1.0e-4, 3.0e-5, 1.0e-5, 3.0e-6, 1.0e-6 })
         {
            auto section = CreateSection(m_Concrete);
            section->AddShape(_T("Bar"), GenericShape(As, Point2d(0, h - d)), m_Rebar, nullptr, nullptr, 1.0);
            MomentCapacitySolver solver;
            solver.SetTolerance(1.0e-6);
            solver.SetSection(section);
            auto solution = solver.Solve(0.0, 0.0, -0.003, 0.0, Method::FixedCompressionStrain);
            const Float64 expected = As * 60.0 * d;
            if (2.0e-5 < As)
               Assert::AreEqual(expected, fabs(solution->GetMx()), 0.001 * expected);
            else // the compression zone is too thin for a slice, but there still is a solution
               Assert::AreEqual(expected, fabs(solution->GetMx()), 0.01);
         }
      }
   };
}
