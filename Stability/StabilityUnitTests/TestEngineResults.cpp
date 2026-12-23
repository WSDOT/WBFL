#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

// Tests for the values the engine saves for the reports, and for the preconditions of the girder and the problem

namespace StabilityUnitTests
{
   const Float64 L = 40.0;

   static void BuildGirder(Girder& girder)
   {
      girder.AddSection(L, 0.5, 0.23, 0.016, 0.0, 0.5, -0.9, 1.8, 1.0, 0.7);
   }

   template <class P> void BuildProblem(P& problem)
   {
      WBFL::Materials::SimpleConcrete concrete;
      concrete.SetFc(48.0e6);
      concrete.SetDensity(2400.0);
      concrete.SetDensityForWeight(2500.0);
      concrete.SetE(33.0e9);
      concrete.SetFlexureFr(4.4e6);
      problem.SetConcrete(concrete);
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(0.4 * L));
      problem.AddFpe(_T("Prestress"), 0.0, 5.5e6, 0.5, -1.6);
      problem.SetSupportLocations(3.0, 2.0);
      problem.SetSweepTolerance(0.001);
      problem.SetSupportPlacementTolerance(0.025);
      problem.SetImpact(0.1, 0.2);
      problem.SetWindLoading(WindLoadType::Pressure, 100.0);
      problem.SetAppurtenanceLoading(0.3, 500.0);
   }

   template <class P> void BuildTruck(P& problem)
   {
      problem.SetYRollAxis(-3.0);
      problem.SetRotationalStiffness(9.0e6);
      problem.SetSupportSlope(0.02);
      problem.SetSupportWidth(1.8);
      problem.SetHeightOfRollAxis(0.6);
   }

   static void CheckCommon(const Results& results)
   {
      Assert::AreEqual(1.0, results.ImpactFactor[+ImpactDirection::NoImpact], 1.0e-12);
      Assert::AreEqual(0.9, results.ImpactFactor[+ImpactDirection::ImpactUp], 1.0e-12);
      Assert::AreEqual(1.2, results.ImpactFactor[+ImpactDirection::ImpactDown], 1.0e-12);
      Assert::AreEqual(results.Wg - 500.0 * L, results.Wgirder, 1.0e-6);
   }

   // the saved corner has the least factor of safety
   static void CheckCorner(const Float64 (&FScr)[4], Corner corner)
   {
      for (Float64 fscr : FScr) Assert::IsTrue(::IsLE(FScr[+corner], fscr));
   }

   TEST_CLASS(TestEngineResults)
   {
   public:
      TEST_METHOD(DefaultResultsAreZero)
      {
         Results results;
         Assert::AreEqual(0.0, results.Wg);
         Assert::AreEqual(0.0, results.ZoWind[2]);
         Assert::AreEqual(0.0, HaulingResults().MotCF);
         Assert::AreEqual(0.0, OneEndSeatedResults().MotWind);
         Assert::AreEqual(0.0, LiftingSectionResult().OffsetFactor);
      }

      TEST_METHOD(Lifting)
      {
         Girder girder;
         BuildGirder(girder);
         LiftingStabilityProblem problem;
         BuildProblem(problem);
         problem.SetYRollAxis(0.0);
         problem.SetLiftAngle(PI_OVER_2);
         CheckCommon(StabilityEngineer().AnalyzeLifting(&girder, &problem));
      }

      TEST_METHOD(Hauling)
      {
         Girder girder;
         BuildGirder(girder);
         for (CFType cf : { CFType::Adverse, CFType::Favorable })
         {
            HaulingStabilityProblem problem;
            BuildProblem(problem);
            BuildTruck(problem);
            problem.SetImpactUsage(HaulingImpact::Both);
            problem.SetSuperelevation(0.06);
            problem.SetVelocity(10.0);
            problem.SetTurningRadius(300.0);
            problem.SetCentrifugalForceType(cf);
            HaulingResults results = StabilityEngineer().AnalyzeHauling(&girder, &problem);
            CheckCommon(results);

            Assert::IsTrue(0.0 < results.MotWind);
            Assert::IsTrue(0.0 < results.MotCF);
            Float64 sign = (cf == CFType::Adverse ? 1.0 : -1.0);
            Assert::AreEqual(results.MotWind, results.Mot[+HaulingSlope::CrownSlope][+WindDirection::Left], 1.0e-6);
            Assert::AreEqual(-results.MotWind, results.Mot[+HaulingSlope::CrownSlope][+WindDirection::Right], 1.0e-6);
            Assert::AreEqual(results.MotWind + sign * results.MotCF, results.Mot[+HaulingSlope::Superelevation][+WindDirection::Left], 1.0e-6);
            Assert::AreEqual(-results.MotWind + sign * results.MotCF, results.Mot[+HaulingSlope::Superelevation][+WindDirection::Right], 1.0e-6);
            Assert::AreEqual(0.9, results.Zmax, 1.0e-12);

            const auto& section = results.vSectionResults.front();
            for (int s = 0; s < 2; s++) for (int i = 0; i < 3; i++) for (int w = 0; w < 2; w++)
               CheckCorner(section.FScr[s][i][w], section.MinFScrCorner[s][i][w]);
         }
      }

      TEST_METHOD(OneEndSeated)
      {
         Girder girder;
         BuildGirder(girder);
         for (GirderSide seated : { GirderSide::Left, GirderSide::Right })
         {
            OneEndSeatedStabilityProblem problem;
            BuildProblem(problem);
            BuildTruck(problem);
            problem.SetSeatedEnd(seated);
            problem.SetRotationalStiffnessAdjustmentFactor(0.5);
            OneEndSeatedResults results = StabilityEngineer().AnalyzeOneEndSeated(&girder, &problem);
            CheckCommon(results);

            Assert::AreEqual(seated == GirderSide::Left ? 17.0 : 18.0, results.La, 1.0e-9); // to the seated support
            Assert::AreEqual(seated == GirderSide::Left ? 18.0 : 17.0, results.Lb, 1.0e-9);
            Assert::AreEqual(1.2, results.Hroll, 1.0e-9); // 3.0 below the top of a 1.8 deep girder
            Assert::AreEqual(4.5e6, results.Ktheta, 1.0e-3);
            Assert::AreEqual(0.9, results.Zmax, 1.0e-12);
            Assert::AreEqual(results.MotWind, results.Mot[+WindDirection::Left], 1.0e-6);
            Assert::AreEqual(-results.MotWind, results.Mot[+WindDirection::Right], 1.0e-6);

            const auto& section = results.vSectionResults.front();
            for (int i = 0; i < 3; i++) for (int w = 0; w < 2; w++)
               CheckCorner(section.FScr[i][w], section.MinFScrCorner[i][w]);
         }
      }

      TEST_METHOD(PointLoad_AddsToGirderWeight)
      {
         // the second load is at the end of the girder
         for (Float64 X : { 0.3 * L, L })
         {
            Girder girder;
            BuildGirder(girder);
            LiftingStabilityProblem problem;
            BuildProblem(problem);
            problem.SetLiftAngle(PI_OVER_2);
            Float64 Wg = StabilityEngineer().AnalyzeLifting(&girder, &problem).Wg;
            girder.AddPointLoad(X, 1000.0);
            Assert::AreEqual(1000.0, fabs(StabilityEngineer().AnalyzeLifting(&girder, &problem).Wg - Wg), 1.0e-6);
         }
      }

      TEST_METHOD(OffGirder_Precondition)
      {
         Girder girder;
         BuildGirder(girder);
         LiftingStabilityProblem problem;
         BuildProblem(problem);
         problem.SetLiftAngle(PI_OVER_2);

         problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(L + 1.0));
         ExpectThrow<XProgrammingError>([&] { StabilityEngineer().AnalyzeLifting(&girder, &problem); });

         problem.ClearAnalysisPoints();
         girder.AddPointLoad(L + 1.0, -1000.0);
         ExpectThrow<XProgrammingError>([&] { StabilityEngineer().AnalyzeLifting(&girder, &problem); });
      }
   };

   TEST_CLASS(TestStabilityProblem)
   {
   public:
      TEST_METHOD(Girder_Preconditions)
      {
         Float64 v[9];
         Point p[4];
         Girder girder;
         ExpectThrow<XProgrammingError>([&] { girder.GetSectionProperties(0.0, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]); });
         ExpectThrow<XProgrammingError>([&] { girder.GetStressPoints(0.0, &p[0], &p[1], &p[2], &p[3]); });

         BuildGirder(girder);
         BuildGirder(girder);
         ExpectThrow<XProgrammingError>([&] { girder.GetSectionProperties(2 * L + 1.0, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]); });

         auto index = [](auto f) { Assert::IsTrue(ExpectThrow<XProgrammingError>(f).GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange); };
         index([&] { girder.GetSectionLength(2); });
         index([&] { girder.GetSectionProperties(2, Section::Start, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]); });
         index([&] { girder.SetSectionProperties(2, L, 1, 1, 1, 0, 1, -1, 2, 1, 1); });
         index([&] { girder.GetStressPoints(2, Section::Start, &p[0], &p[1], &p[2], &p[3]); });
         index([&] { girder.SetStressPoints(2, p[0], p[1], p[2], p[3]); });
      }

      TEST_METHOD(AnalysisPoint_Preconditions)
      {
         StabilityProblemImp problem;
         auto e1 = ExpectThrow<XProgrammingError>([&] { problem.AddAnalysisPoint(nullptr); });
         Assert::IsTrue(e1.GetReasonCode() == XProgrammingError::Reason::NullArgument);
         auto e2 = ExpectThrow<XProgrammingError>([&] { problem.GetAnalysisPoint(0); });
         Assert::IsTrue(e2.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }

      TEST_METHOD(Equality_ComparesEveryInput)
      {
         StabilityProblemImp a, b;
         Assert::IsTrue(a == b);
         b.AdjustForXferLength(true);
         Assert::IsTrue(a != b);

         OneEndSeatedStabilityProblem c, d, e;
         Assert::IsTrue(c == d);
         d.SetYRollLiftEnd(1.0);
         Assert::IsFalse(c == d);
         e.SetLiftPlacementTolerance(1.0);
         Assert::IsFalse(c == e);
      }
   };
}
