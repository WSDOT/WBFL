#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>
#include <RCSection/LayeredBeamCapacitySolver.h>
#include <RCSection/LayeredBeamCrackedSectionSolver.h>
#include <System/Logger.h>
#include <System/LogSinks.h>
#include <functional>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;
using namespace WBFL::Geometry;
using WBFL::Materials::StrandGrade;
using WBFL::Materials::StrandType;

namespace RCSectionUnitTests
{
   namespace
   {
      constexpr Float64 Es = 29000.0;
      constexpr Float64 fy = 60.0;
      constexpr Float64 fc = 4.0; // alpha1 = beta1 = 0.85

      void AreClose(Float64 expected, Float64 actual, Float64 relative = 1.0e-7)
      {
         Assert::AreEqual(expected, actual, relative * Max(fabs(expected), 1.0e-9));
      }

      WBFL::Geometry::Rectangle CreateRectangle(Float64 width, Float64 height, const Point2d& center = Point2d(0, 0))
      {
         return WBFL::Geometry::Rectangle(center, width, height);
      }

      // A material with the given stress at every strain
      class ConstantStress : public WBFL::Materials::StressStrainModel
      {
      public:
         ConstantStress(Float64 stress) : StressStrainModel(_T("Constant")), m_Stress(stress) {}
         std::unique_ptr<StressStrainModel> Clone() const override { return std::make_unique<ConstantStress>(m_Stress); }
         Float64 GetYieldStrain() const override { return 0.0; }
         Float64 GetModulusOfElasticity() const override { return 1.0; }
         std::pair<Float64, bool> ComputeStress(Float64) const override { return { m_Stress, true }; }
         std::pair<Float64, Float64> GetStrainLimits() const override { return { -1.0, 1.0 }; }
         Float64 GetStrainAtPeakStress() const override { return 0.0; }
      private:
         Float64 m_Stress;
      };

      // WSDOT W74G girder (inch)
      std::unique_ptr<Shape> CreateW74G()
      {
         auto beam = std::make_unique<PrecastBeam>();
         beam->SetW1(16.5); beam->SetW2(2.0); beam->SetW3(9.5); beam->SetW4(0.0);
         beam->SetD1(2.875); beam->SetD2(2.625); beam->SetD3(2.0); beam->SetD4(6.0); beam->SetD5(3.0); beam->SetD6(0.0);
         beam->SetHeight(73.5);
         beam->SetT1(6.0); beam->SetT2(6.0);
         return beam;
      }
   }

   // kip, inch
   TEST_CLASS(TestLayeredBeam)
   {
      std::optional<WBFL::Units::AutoSystem> m_Units;

      static void IsMisuse(const std::function<void()>& function)
      {
         Assert::ExpectException<WBFL::System::XProgrammingError>(function);
      }

      // compression = tension, and the moment of the forces is Mn
      static void IsInEquilibrium(const LayeredBeam& beam, const LayeredBeamCapacitySolution& solution)
      {
         Float64 T = 0, M = 0;
         for (IndexType i = 0; i < beam.GetLayerCount(); i++)
         {
            T += solution.GetLayer(i).Force;
            M += solution.GetLayer(i).Force * beam.GetLayer(i).Depth;
         }
         const auto& flange = solution.GetFlangeCompression();
         const auto& web = solution.GetWebCompression();
         AreClose(T, flange.Force + web.Force);
         AreClose(M - flange.Force * flange.Depth - web.Force * web.Depth, solution.GetMn());
      }

   public:
      TEST_METHOD_INITIALIZE(SetUp)
      {
         m_Units.emplace();
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);
      }

      TEST_METHOD_CLEANUP(TearDown)
      {
         m_Units.reset();
      }

      TEST_METHOD(BeamDescribesTheProblem)
      {
         const auto shape = CreateRectangle(12, 24, Point2d(100, 200));
         LayeredBeam beam(shape, fc);
         Assert::AreEqual(24.0, beam.GetDepth(), 1e-12);
         Assert::AreEqual(fc, beam.GetFc());
         Assert::IsFalse(beam.GetSlab().has_value());
         Assert::IsTrue(beam.GetBeam().GetLocatorPoint(Shape::LocatorPoint::TopCenter) == Point2d(0, 0));
         Assert::IsTrue(shape.GetLocatorPoint(Shape::LocatorPoint::CenterCenter) == Point2d(100, 200)); // the caller's shape isn't moved

         beam.AddRebar(21, 3, Es, fy, 0.5);
         beam.AddStrand(20, 2, StrandGrade::Grade250, StrandType::StressRelieved, 142.5);
         beam.AddStrand(19, 1, StrandGrade::Grade270, StrandType::LowRelaxation, 0.0, 0.25);
         beam.AddStrand(18, 1, StrandGrade::Grade300, StrandType::LowRelaxation, 0.0);
         Assert::AreEqual((IndexType)4, beam.GetLayerCount());
         const auto& bars = beam.GetLayer(0);
         Assert::AreEqual(21.0, bars.Depth);
         Assert::AreEqual(3.0, bars.Area);
         Assert::AreEqual(fy, bars.Strength);
         Assert::AreEqual(0.5, bars.DevelopmentFactor);
         Assert::AreEqual(0.0, bars.InitialStrain);
         Assert::AreEqual(Es, bars.Material->GetModulusOfElasticity(), 1e-6);
         Assert::AreEqual(250.0, beam.GetLayer(1).Strength, 1e-9);
         Assert::AreEqual(142.5 / 28500, beam.GetLayer(1).InitialStrain, 1e-12);
         Assert::AreEqual(1.0, beam.GetLayer(1).DevelopmentFactor);
         Assert::AreEqual(270.0, beam.GetLayer(2).Strength, 1e-9);
         Assert::AreEqual(0.25, beam.GetLayer(2).DevelopmentFactor);
         Assert::AreEqual(300.0, beam.GetLayer(3).Strength, 1e-9);

         LayeredBeam tee(shape, fc, { 72, 6, 5 });
         Assert::AreEqual(30.0, tee.GetDepth(), 1e-12);
         Assert::AreEqual(72.0, tee.GetSlab()->Width);
         Assert::AreEqual(6.0, tee.GetSlab()->Thickness);
         Assert::AreEqual(5.0, tee.GetSlab()->Fc);
         Assert::IsTrue(tee.GetBeam().GetLocatorPoint(Shape::LocatorPoint::TopCenter) == Point2d(0, -6));

         LayeredBeam copy(beam); // a copy is independent
         copy.AddRebar(3, 1, Es, fy);
         Assert::AreEqual((IndexType)5, copy.GetLayerCount());
         Assert::AreEqual((IndexType)4, beam.GetLayerCount());
      }

      TEST_METHOD(WrongInputIsAFailedPrecondition)
      {
         const auto shape = CreateRectangle(12, 24);
         IsMisuse([&] { LayeredBeam beam(shape, 0.0); });
         IsMisuse([&] { LayeredBeam beam(shape, fc, { 0, 6, 4 }); });
         IsMisuse([&] { LayeredBeam beam(shape, fc, { 72, 0, 4 }); });
         IsMisuse([&] { LayeredBeam beam(shape, fc, { 72, 6, 0 }); });
         IsMisuse([&] { LayeredBeam beam(WBFL::Geometry::Polygon(), fc); });

         auto skewed = CreateRectangle(12, 24);
         skewed.Rotate(Point2d(0, 0), 0.3);
         IsMisuse([&] { LayeredBeam beam(skewed, fc); });

         LayeredBeam beam(shape, fc);
         IsMisuse([&] { beam.AddRebar(-0.1, 1, Es, fy); });
         IsMisuse([&] { beam.AddRebar(24.1, 1, Es, fy); });
         IsMisuse([&] { beam.AddRebar(21, -1, Es, fy); });
         IsMisuse([&] { beam.AddRebar(21, 1, 0, fy); });
         IsMisuse([&] { beam.AddRebar(21, 1, Es, 0); });
         IsMisuse([&] { beam.AddRebar(21, 1, Es, fy, -0.1); });
         IsMisuse([&] { beam.AddRebar(21, 1, Es, fy, 1.1); });
         IsMisuse([&] { beam.AddStrand(21, 1, StrandGrade::Grade270, StrandType::LowRelaxation, -1); });
         IsMisuse([&] { beam.AddLayer({ 21, 1, nullptr, fy }); });
         IsMisuse([&] { beam.AddLayer({ 21, 1, std::make_shared<ConstantStress>(1.0), -1 }); });
         IsMisuse([&] { beam.GetLayer(0); });
         IsMisuse([&] { LayeredBeamCapacitySolution().GetLayer(0); });
         IsMisuse([&] { LayeredBeamCrackedSectionSolver::Solve(beam, 0.0); });
         IsMisuse([&] { LayeredBeamCrackedSectionSolver::Solve(beam, 1.0, 0.0); });

         beam.AddRebar(21, 1, Es, fy);
         IsMisuse([&] { LayeredBeamCapacitySolution solution(0.85, 0.85, 1, {}, {}, 0, beam, {}); });
      }

      TEST_METHOD(RectangularBeam)
      {
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         beam.AddRebar(21, 3, Es, fy);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);

         const Float64 a = 3 * fy / (0.85 * fc * 12);
         const Float64 c = a / 0.85;
         AreClose(0.85, solution.GetAlpha1());
         AreClose(0.85, solution.GetBeta1());
         AreClose(c, solution.GetNeutralAxisDepth());
         AreClose(3 * fy * (21 - a / 2), solution.GetMn());
         Assert::AreEqual(0.0, solution.GetFlangeCompression().Force);
         AreClose(180.0, solution.GetWebCompression().Force);
         AreClose(a / 2, solution.GetWebCompression().Depth);
         AreClose(a / 2, solution.GetDepthToCompressionResultant());
         AreClose(21.0, solution.GetDepthToTensionResultant());
         AreClose(0.003 * (21 - c) / c, solution.GetNetTensileStrain());
         Assert::AreEqual((IndexType)1, solution.GetLayerCount());
         AreClose(solution.GetNetTensileStrain(), solution.GetLayer(0).Strain);
         AreClose(fy, solution.GetLayer(0).Stress);
         AreClose(180.0, solution.GetLayer(0).Force);
      }

      TEST_METHOD(CompressionSteelAndPartialDevelopment)
      {
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         beam.AddRebar(3, 2, Es, fy);
         beam.AddRebar(18, 1, Es, fy, 0.5);
         beam.AddRebar(21, 4, Es, fy);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);

         // 0.85*4*12*0.85*c + 2*29000*0.003*(1 - 3/c) = 30 + 240: a quadratic equation in c
         const Float64 A = 0.85 * fc * 12 * 0.85, B = 2 * Es * 0.003 - 270, C = -2 * Es * 0.003 * 3;
         const Float64 c = (-B + sqrt(B * B - 4 * A * C)) / (2 * A);
         AreClose(c, solution.GetNeutralAxisDepth());
         AreClose(-Es * 0.003 * (1 - 3 / c), solution.GetLayer(0).Stress);
         AreClose(30.0, solution.GetLayer(1).Stress);
         AreClose(60.0, solution.GetLayer(2).Stress);
         AreClose((30 * 18 + 240 * 21) / 270.0, solution.GetDepthToTensionResultant()); // without the compression steel
         IsInEquilibrium(beam, solution);
      }

      TEST_METHOD(TeeBeam)
      {
         // the slab is the weaker concrete, which is used for all of the section
         LayeredBeam beam(CreateRectangle(6, 62), 7, { 72, 6, fc });
         beam.AddRebar(65, 10, Es, fy);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);
         Float64 a = 600 / (0.85 * fc * 72);
         AreClose(a / 0.85, solution.GetNeutralAxisDepth()); // in the slab
         AreClose(600.0, solution.GetFlangeCompression().Force);
         AreClose(a / 2, solution.GetFlangeCompression().Depth);
         Assert::AreEqual(0.0, solution.GetWebCompression().Force);
         AreClose(600 * (65 - a / 2), solution.GetMn());

         beam.AddRebar(63, 20, Es, fy);
         solution = LayeredBeamCapacitySolver::Solve(beam);
         const Float64 Cf = 0.85 * fc * 72 * 6;
         const Float64 Cw = 1800 - Cf;
         a = 6 + Cw / (0.85 * fc * 6);
         AreClose(a / 0.85, solution.GetNeutralAxisDepth()); // in the web
         AreClose(Cf, solution.GetFlangeCompression().Force);
         AreClose(3.0, solution.GetFlangeCompression().Depth);
         AreClose(Cw, solution.GetWebCompression().Force);
         AreClose((6 + a) / 2, solution.GetWebCompression().Depth);
         AreClose((Cf * 3 + Cw * (6 + a) / 2) / 1800, solution.GetDepthToCompressionResultant());
         AreClose(600.0 * 65 + 1200.0 * 63 - Cf * 3 - Cw * (6 + a) / 2, solution.GetMn());
      }

      TEST_METHOD(ConcreteStrengthOfTheBeamGoverns)
      {
         LayeredBeam weakBeam(CreateRectangle(6, 62), fc, { 72, 6, 8 }), weakSlab(CreateRectangle(6, 62), 8, { 72, 6, fc });
         weakBeam.AddRebar(65, 10, Es, fy);
         weakSlab.AddRebar(65, 10, Es, fy);
         AreClose(LayeredBeamCapacitySolver::Solve(weakSlab).GetMn(), LayeredBeamCapacitySolver::Solve(weakBeam).GetMn());
      }

      // From the RCCapacity unit tests (TestSolver, Test1), with the strand stress model of its LRFDSolver2
      TEST_METHOD(ResultsOfLRFDSolver2)
      {
         auto material = std::make_shared<WBFL::Materials::LRFDPrestressModel>(_T("Strand"));
         LayeredBeam beam(CreateRectangle(6, 62), 7, { 72, 6, fc });
         const Float64 kN = WBFL::Units::ConvertToSysUnits(1000.0, WBFL::Units::Measure::Newton);
         const Float64 m = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Meter);

         // LRFDSolver2 adds the prestrain to the strain at nominal capacity
         auto old = beam;
         old.AddLayer({ 65, 4, material, 270, 1.0, 149.0 / 28600.0 });
         auto solution = LayeredBeamCapacitySolver::Solve(old);
         AreClose(0.12928927678176022 * m, solution.GetNeutralAxisDepth(), 1e-6);
         AreClose(7519.5629114392512 * kN * m, solution.GetMn(), 1e-6);
         AreClose(4711.3519115628917 * kN, solution.GetFlangeCompression().Force, 1e-6);

         // fps = fpu(1 - k c/dp) already has the prestrain in it. This is the closed form solution of LRFDSolver.
         beam.AddLayer({ 65, 4, material, 270 });
         solution = LayeredBeamCapacitySolver::Solve(beam);
         AreClose(0.12895079406405 * m, solution.GetNeutralAxisDepth(), 1e-6);
         AreClose(7500.5524763888 * kN * m, solution.GetMn(), 1e-6);
         AreClose(solution.GetMn(), RCSolver::Solve(RCBeam(7, fc, 243, 270, 60, 4, 0, 6, 72, 6, 65, 65, 65, 65)).GetMn(), 1e-6);
      }

      TEST_METHOD(PrestressedGirderWithSlab)
      {
         // The girder of the RCCapacity unit tests (TestSolver, Test2), with less strand so the bars are in tension
         LayeredBeam beam(*CreateW74G(), 7, { 72, 6, fc });
         beam.AddStrand(71.5, 6, StrandGrade::Grade270, StrandType::LowRelaxation, 149);
         beam.AddStrand(71.5, 6, StrandGrade::Grade270, StrandType::LowRelaxation, 149, 0.2);
         beam.AddRebar(69.5, 1.24, Es, fy);
         beam.AddRebar(69.5, 1.24, Es, fy, 0.2);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);
         IsInEquilibrium(beam, solution);

         const Float64 c = solution.GetNeutralAxisDepth();
         WBFL::Materials::PSPowerFormulaModel strand(_T("Strand"));
         const Float64 strain = 0.003 * (71.5 / c - 1) + 149.0 / 28500.0;
         AreClose(strain, solution.GetLayer(0).Strain);
         AreClose(strand.ComputeStress(strain).first, solution.GetLayer(0).Stress);
         AreClose(54.0, solution.GetLayer(1).Stress);
         AreClose(60.0, solution.GetLayer(2).Stress);
         AreClose(12.0, solution.GetLayer(3).Stress);
         AreClose(0.003 * (71.5 / c - 1), solution.GetNetTensileStrain()); // without the prestrain

         // the stress block goes into the girder
         Assert::IsTrue(6 < 0.85 * c && 0.85 * c < 20);
         AreClose(0.85 * fc * 72 * 6, solution.GetFlangeCompression().Force);
         Rect2d box = beam.GetBeam().GetBoundingBox();
         auto block = beam.GetBeam().CreateClippedShape(Rect2d(box.Left() - 1, -0.85 * c, box.Right() + 1, 1));
         AreClose(0.85 * fc * block->GetProperties().GetArea(), solution.GetWebCompression().Force);
         AreClose(-block->GetProperties().GetCentroid().Y(), solution.GetWebCompression().Depth);
      }

      // Seguirant, Brice, Khaleghi, "Flexural Strength of Reinforced and Prestressed Concrete T-Beams", PCI Journal, Jan-Feb 2005,
      // Appendix B: W83G girder with a deck, PCI BDM strain compatibility with beta1 = 0.65
      TEST_METHOD(PublishedStrainCompatibilityExample)
      {
         // The example has 0.85f'c for a 6 ksi deck and a 15 ksi girder. The solver has one strength for the whole section and
         // alpha1 = 0.75 for 15 ksi, so the widths are scaled to give the same forces.
         const Float64 k = 0.85 / 0.75;
         LayeredBeam beam(CreateRectangle(6.10 * k, 82.68), 15, { 72 * k * 6 / 15, 7, 15 });
         beam.AddLayer({ 85.45, 15.19, std::make_shared<WBFL::Materials::PSPowerFormulaModel>(_T("Strand")), 270, 1.0, 148.0 / 28600.0 });
         auto solution = LayeredBeamCapacitySolver::Solve(beam);

         // The published iteration ends when the forces agree to 1 kip, which is 0.02 in of neutral axis depth
         Assert::AreEqual(0.75, solution.GetAlpha1(), 1e-6);
         Assert::AreEqual(0.65, solution.GetBeta1(), 1e-6);
         Assert::AreEqual(32.87, solution.GetNeutralAxisDepth(), 0.02);
         Assert::AreEqual(0.009974, solution.GetLayer(0).Strain, 5e-6);
         Assert::AreEqual(242.83, solution.GetLayer(0).Stress, 0.05);
         Assert::AreEqual(3689.0, solution.GetLayer(0).Force, 1.0);
         Assert::AreEqual(290323.0, solution.GetMn(), 100.0);
      }

      TEST_METHOD(NoCapacityWithoutDevelopedReinforcement)
      {
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);
         Assert::AreEqual(0.0, solution.GetMn());
         Assert::AreEqual(0.0, solution.GetNeutralAxisDepth());
         AreClose(0.85, solution.GetAlpha1());
         AreClose(0.85, solution.GetBeta1());
         Assert::AreEqual(0.0, solution.GetDepthToCompressionResultant());
         Assert::AreEqual(0.0, solution.GetDepthToTensionResultant());
         Assert::AreEqual(0.0, solution.GetNetTensileStrain());
         auto cracked = LayeredBeamCrackedSectionSolver::Solve(beam, 3600);
         Assert::AreEqual(0.0, cracked.GetNeutralAxisDepth());
         Assert::AreEqual(0.0, cracked.GetMomentOfInertia());

         beam.AddRebar(21, 3, Es, fy, 0.0);
         solution = LayeredBeamCapacitySolver::Solve(beam);
         Assert::AreEqual(0.0, solution.GetMn());
         Assert::AreEqual((IndexType)1, solution.GetLayerCount());
         Assert::AreEqual(0.0, solution.GetLayer(0).Stress);
         Assert::AreEqual(0.0, LayeredBeamCrackedSectionSolver::Solve(beam, 3600).GetMomentOfInertia());

         beam.AddRebar(0, 3, Es, fy); // at the top, always in compression
         Assert::AreEqual(0.0, LayeredBeamCapacitySolver::Solve(beam).GetMn());
         Assert::AreEqual(0.0, LayeredBeamCrackedSectionSolver::Solve(beam, 3600).GetMomentOfInertia());
      }

      TEST_METHOD(NeutralAxisBelowTheSection)
      {
         // T = 850 kip needs a stress block of 20.83 in, so c = 24.5 in
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         beam.AddLayer({ 21, 1, std::make_shared<ConstantStress>(850.0), 1000 });
         auto solution = LayeredBeamCapacitySolver::Solve(beam);
         const Float64 a = 850 / (0.85 * fc * 12);
         AreClose(a / 0.85, solution.GetNeutralAxisDepth());
         Assert::IsTrue(beam.GetDepth() < solution.GetNeutralAxisDepth());
         AreClose(850 * (21 - a / 2), solution.GetMn());
      }

      TEST_METHOD(TooMuchTensionIsAnError)
      {
         LayeredBeam beam(CreateRectangle(12, 24), fc); // the concrete can carry 979 kip
         beam.AddLayer({ 21, 1, std::make_shared<ConstantStress>(1000.0), 1000 });
         try
         {
            LayeredBeamCapacitySolver::Solve(beam);
            Assert::Fail();
         }
         catch (const XRCSection& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XRCSection::Reason::NeutralAxisNotBounded);
         }
      }

      TEST_METHOD(JumpInTheStressStrainCurve)
      {
         // The stress of LRFDPrestressModel goes from -0.72fpu to 0.72fpu at zero strain. The forces can't be equal, and
         // LRFDSolver2 didn't stop. The neutral axis is at the middle layer.
         auto material = std::make_shared<WBFL::Materials::LRFDPrestressModel>(_T("Strand"));
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         beam.AddLayer({ 6, 2, material, 270 });
         beam.AddRebar(21, 3.5, Es, fy);
         auto solution = LayeredBeamCapacitySolver::Solve(beam);
         AreClose(6.0, solution.GetNeutralAxisDepth());
      }

      TEST_METHOD(CrackedRectangularBeam)
      {
         LayeredBeam beam(CreateRectangle(12, 24), fc);
         beam.AddRebar(3, 2, Es, fy);
         beam.AddRebar(21, 5, Es, fy, 0.8); // counts for 4
         const Float64 n = 8;
         auto solution = LayeredBeamCrackedSectionSolver::Solve(beam, Es / n);

         // b*c^2/2 + (n-1)As'(c-d') = n*As*(d-c)
         const Float64 B = (n - 1) * 2 + n * 4, C = (n - 1) * 2 * 3 + n * 4 * 21;
         const Float64 c = (-B + sqrt(B * B + 2 * 12 * C)) / 12;
         AreClose(c, solution.GetNeutralAxisDepth());
         AreClose(12 * c * c * c / 3 + (n - 1) * 2 * (c - 3) * (c - 3) + n * 4 * (21 - c) * (21 - c), solution.GetMomentOfInertia());
      }

      TEST_METHOD(CrackedSectionAgreesWithTheGeneralSolver)
      {
         // a girder with a slab, reinforcement in both, and the neutral axis in the slab and in the girder
         for (Float64 Aps : { 2.0, 21.6 })
         {
            auto slabConcrete = std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Slab"), fc);
            auto beamConcrete = std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Beam"), 7.0);
            auto rebar = std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), fy, Es, 0.11);
            auto strand = std::make_shared<WBFL::Materials::PSPowerFormulaModel>(_T("Strand"));

            LayeredBeam beam(*CreateW74G(), 7, { 72, 6, fc });
            beam.AddRebar(2, 3, Es, fy);
            beam.AddRebar(8, 1, Es, fy);
            beam.AddStrand(71.5, Aps, StrandGrade::Grade270, StrandType::LowRelaxation, 149);
            auto solution = LayeredBeamCrackedSectionSolver::Solve(beam, beamConcrete->GetModulusOfElasticity(), slabConcrete->GetModulusOfElasticity());

            auto section = std::make_shared<GeneralSection>();
            section->AddShape(_T("Beam"), beam.GetBeam(), beamConcrete, nullptr, nullptr, 1.0, true);
            section->AddShape(_T("Slab"), CreateRectangle(72, 6, Point2d(0, -3)), slabConcrete, nullptr, nullptr, 1.0);
            section->AddShape(_T("Slab bars"), GenericShape(3, Point2d(0, -2)), rebar, slabConcrete, nullptr, 1.0);
            section->AddShape(_T("Beam bars"), GenericShape(1, Point2d(0, -8)), rebar, beamConcrete, nullptr, 1.0);
            section->AddShape(_T("Strand"), GenericShape(Aps, Point2d(0, -71.5)), strand, beamConcrete, nullptr, 1.0);
            CrackedSectionSolver solver;
            solver.SetTolerance(1.0e-9);
            solver.SetMaxIterations(200);
            solver.SetSection(section);
            auto general = solver.Solve(0.0);

            AreClose(-general->GetCentroid().Y(), solution.GetNeutralAxisDepth(), 1e-6);
            AreClose(general->GetElasticProperties().GetEIxx(), beamConcrete->GetModulusOfElasticity() * solution.GetMomentOfInertia(), 1e-6);
            Assert::AreEqual(Aps < 10, solution.GetNeutralAxisDepth() < 6);
         }
      }

      TEST_METHOD(AnalysesAreLogged)
      {
         struct LoggerReset
         {
            LoggerReset() { WBFL::System::Logger::Reset(); }
            ~LoggerReset() { WBFL::System::Logger::Reset(); }
         } reset;

         LayeredBeam beam(CreateRectangle(12, 24), fc), plain(CreateRectangle(12, 24), fc);
         beam.AddRebar(21, 3, Es, fy);
         auto solve = [&]
         {
            const Float64 Mn = LayeredBeamCapacitySolver::Solve(beam).GetMn() + LayeredBeamCapacitySolver::Solve(plain).GetMn();
            return Mn + LayeredBeamCrackedSectionSolver::Solve(beam, 3600).GetMomentOfInertia() + LayeredBeamCrackedSectionSolver::Solve(plain, 3600).GetMomentOfInertia();
         };

         auto capture = std::make_shared<WBFL::System::CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);
         const Float64 quiet = solve();
         Assert::AreEqual((size_t)0, capture->GetRecords().size());

         WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection"), WBFL::System::LogSeverity::Trace);
         Assert::AreEqual(quiet, solve()); // logging doesn't change the results
         size_t nSolutions = 0, nIterations = 0, nLayers = 0, nEmpty = 0;
         for (const auto& record : capture->GetRecords())
         {
            Assert::IsTrue(record.Severity == WBFL::System::LogSeverity::Trace);
            nSolutions += record.GetMessage().starts_with(_T("solution:"));
            nIterations += (record.GetMessage().find(_T("iteration")) != std::_tstring::npos);
            nEmpty += record.GetMessage().starts_with(_T("the section has no"));
            nLayers += (record.Category == _T("WBFL.RCSection.Slices"));
         }
         Assert::AreEqual((size_t)2, nSolutions);
         Assert::AreEqual((size_t)2, nEmpty);
         Assert::IsTrue(6 < nIterations);
         Assert::IsTrue(3 < nLayers);
      }
   };

   // Problems recorded from XBeamRate, with the results of RCCapacity's LRFDSolver2 (N, m)
   TEST_CLASS(TestLayeredBeamXBeamRate)
   {
      struct Layer { Float64 ds, As, Es, fy, DevelopmentFactor, fs; };
      struct Problem { Float64 h, b, fc, Mn, c; std::vector<Layer> Layers; };

   public:
      TEST_METHOD(ResultsOfLRFDSolver2)
      {
         WBFL::Units::AutoSystem units;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::Kilogram, WBFL::Units::Measure::Meter, WBFL::Units::Measure::Second, WBFL::Units::Measure::Celsius, WBFL::Units::Measure::Radian);

         const std::vector<Problem> problems =
         {
         { 1.5242216727272724, 1.524, 27579029.17268, 2968929.0699479524, 0.0685536332182285,
            { { 1.4552930000000002, 0.005032248, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 } } },
         { 0.9144000000000005, 0.9144000000000001, 20684271.87951, 308157.7491741609, 0.04733273535174583,
            { { 0.06512559999999779, 0.00129032, 199947961501.93002, 275790291.7268, 1.0, 225487518.68614623 },
              { 0.8492744000000019, 0.00129032, 199947961501.93002, 275790291.7268, 1.0, 275790291.7268 } } },
         { 1.8287999999999993, 1.524, 34473786.46585, 3618574.302197028, 0.0627968263399157,
            { { 0.06692900000000002, 0.004096766, 199947961501.93002, 413685437.5902, 1.0, 39471088.65503228 },
              { 1.760093, 0.005032248, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 } } },
         { 1.524, 1.524, 27579029.17268, 68331.40291505857, 0.04864962337806049,
            { { 0.0669289999999998, 0.0065548256000000004, 199947961501.93002, 413685437.5902, 1.0, 225382469.95336828 },
              { 1.457071, 0.008193532, 199947961501.93002, 413685437.5902, 0.0, 0.0 } } },
         { 1.5240000000000002, 1.524, 27579029.17268, 3789990.442305954, 0.07459030499351735,
            { { 0.06692900000000002, 0.0065548256000000004, 199947961501.93002, 413685437.5902, 1.0, -61611049.158391945 },
              { 1.4570710000000007, 0.008193532, 199947961501.93002, 413685437.5902, 0.7874015748031498, 325736565.03165364 } } },
         { 1.8288000000000002, 1.524, 34473786.46585, 2885141.5713747405, 0.05749340662916958,
            { { 0.06692899999999957, 0.004096766, 199947961501.93002, 413685437.5902, 0.8803417234251142, 98444035.79495269 },
              { 1.7600929999999995, 0.005032248, 199947961501.93002, 413685437.5902, 0.7929319069148191, 328024382.89128864 } } },
         { 1.7195089984948737, 1.8288000000000002, 27579029.17268, 10394008.907258878, 0.20838649438209017,
            { { 0.24790399999999702, 0.008193532, 199947961501.93002, 413685437.5902, 1.0, 113751777.17784911 },
              { 1.6086379984948764, 0.0080515968, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 },
              { 1.6444519984948642, 0.0080515968, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 } } },
         { 0.9144000000000005, 0.9144000000000001, 20684271.87951, 355580.2041409528, 0.04902152835054154,
            { { 0.06512559999999779, 0.00129032, 199947961501.93002, 275790291.7268, 1.0, 197054829.16594306 },
              { 0.8492743999999948, 0.00129032, 199947961501.93002, 275790291.7268, 0.1679459725867429, 46317868.774038985 },
              { 0.8492744000000019, 0.00129032, 199947961501.93002, 275790291.7268, 1.0, 275790291.7268 } } },
         { 4.545215512360361, 2.1336, 27579029.17268, 48406118.78215833, 0.17452339692926738,
            { { 0.05960109999999963, 0.017419319999999995, 199947961501.93002, 413685437.5902, 1.0, -394992523.74922925 },
              { 2.4535511000000176, 0.017419319999999995, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 },
              { 4.466564412360361, 0.017419319999999995, 199947961501.93002, 413685437.5902, 0.9844457570387875, 407250873.7844065 } } },
         { 3.1001831505093485, 1.524, 27579029.17268, 11207338.543163043, 0.10266485346753519,
            { { 0.06870699999994667, 0.0080515968, 199947961501.93002, 413685437.5902, 0.9171017205148407, -198406855.3696222 },
              { 1.9274789999998774, 0.0065548256000000004, 199947961501.93002, 413685437.5902, 0.9514435695538052, 393598349.41324776 },
              { 3.035057550509279, 0.00516128, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 } } },
         { 1.5239999999999998, 1.524, 27579029.17268, 3068253.095054303, 0.08093871174835662,
            { { 0.06349999999999967, 0.005096763999999999, 199947961501.93002, 413685437.5902, 0.9999999999999997, -129239820.7230372 },
              { 0.11429999999999962, 0.0040774112, 199947961501.93002, 413685437.5902, 0.9999999999999997, 247243430.3031668 },
              { 1.4605, 0.005096763999999999, 199947961501.93002, 413685437.5902, 0.9999999999999997, 413685437.5901999 } } },
         { 4.0255031795989105, 1.8288000000000002, 27579029.17268, 28106063.840800937, 0.1660378923474226,
            { { 0.05600699999999881, 0.010064496000000001, 199947961501.93002, 413685437.5902, 1.0, -397507803.47906315 },
              { 2.3768050000000094, 0.0080515968, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 },
              { 2.412618999999997, 0.0080515968, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 },
              { 3.7775991795988992, 0.008193532, 199947961501.93002, 413685437.5902, 1.0, 413685437.5902 } } },
         };

         for (const auto& problem : problems)
         {
            LayeredBeam beam(CreateRectangle(problem.b, problem.h), problem.fc);
            for (const auto& layer : problem.Layers)
            {
               beam.AddRebar(layer.ds, layer.As, layer.Es, layer.fy, layer.DevelopmentFactor);
            }
            auto solution = LayeredBeamCapacitySolver::Solve(beam);
            AreClose(problem.Mn, solution.GetMn());
            AreClose(problem.c, solution.GetNeutralAxisDepth());
            for (IndexType i = 0; i < problem.Layers.size(); i++)
            {
               Assert::AreEqual(problem.Layers[i].fs, solution.GetLayer(i).Stress, 1e-7 * problem.Layers[i].fy);
            }
         }
      }
   };
}
