#include "pch.h"
#include "CppUnitTest.h"
#include "BondedReinforcement.h"
#include <algorithm>
#include <System/ExpectThrow.h>
#include <functional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;

// Tests for girders, copies of problems and the special cases of the engine

namespace StabilityUnitTests
{
   namespace
   {
      const Float64 Lg = 40.0;
      const Float64 fy = BondedReinforcement::GetBar().GetYieldStrength();

      Point At(Float64 x, Float64 y) { return Point().Offset(x, y); }

      void AddSection(Girder& girder, Float64 L, Float64 Xleft = 0.5)
      {
         girder.AddSection(L, 1.8, 0.486, 0.15, 0.0, Xleft, -0.9, 1.8, 1.0, 1.0);
      }

      template <class P> void Build(P& problem, Float64 X = 0.5 * Lg)
      {
         WBFL::Materials::SimpleConcrete concrete;
         concrete.SetFc(48.0e6);
         concrete.SetDensity(2400.0);
         concrete.SetDensityForWeight(2500.0);
         concrete.SetE(33.0e9);
         concrete.SetFlexureFr(4.4e6);
         problem.SetConcrete(concrete);
         problem.SetRebarYieldStrength(fy);
         problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(X));
         problem.SetSupportLocations(3.0, 3.0);
         problem.SetSweepTolerance(0.001);
         problem.SetSupportPlacementTolerance(0.025);
      }

      template <class P> void BuildTruck(P& problem)
      {
         problem.SetYRollAxis(-3.0);
         problem.SetRotationalStiffness(9.0e6);
         problem.SetSupportSlope(0.02);
         problem.SetSupportWidth(1.8);
         problem.SetHeightOfRollAxis(0.6);
      }

      void BuildHauling(HaulingStabilityProblem& problem)
      {
         BuildTruck(problem);
         problem.SetImpactUsage(HaulingImpact::Both);
         problem.SetSuperelevation(0.06);
         problem.SetTurningRadius(300.0);
      }

      LiftingResults Lift(const Girder& girder, const std::function<void(LiftingStabilityProblem&)>& change = [](auto&) {}, Float64 X = 0.5 * Lg)
      {
         LiftingStabilityProblem problem;
         Build(problem, X);
         problem.SetLiftAngle(PI_OVER_2);
         change(problem);
         return StabilityEngineer().AnalyzeLifting(&girder, &problem);
      }

      template <class P> void CheckCopy(const std::function<void(P&)>& change)
      {
         P original;
         Build(original);
         original.AddFpe(_T("A"), 0.0, 10.0, 1.0, 2.0);
         original.SetImpact(0.1, 0.2);
         original.SetWindLoading(WindLoadType::Pressure, 100.0);
         original.SetAppurtenanceLoading(0.3, 500.0);
         original.SetCamber(0.05);
         change(original);
         P copy(original);
         Assert::IsTrue(copy == original);
         P assigned;
         assigned = original;
         Assert::IsTrue(assigned == original);

         // the copy has its own analysis points
         copy.ClearAnalysisPoints();
         Assert::IsTrue(copy.GetAnalysisPoints().empty());
         Assert::AreEqual(size_t(1), original.GetAnalysisPoints().size());

         Assert::AreEqual(IndexType(1), original.GetFpeCount(_T("A")));
         Assert::AreEqual(IndexType(0), original.GetFpeCount(_T("B")));
      }

      // A section with no tension has no tension area or force, whatever the other wind direction needs
      void CheckRequirements(const WBFL::GenericBridgeTools::AlternativeTensileStressRequirements& r, const Float64 (&f)[4], IndexType& nTension, IndexType& nCompression)
      {
         bool bTension = std::any_of(std::begin(f), std::end(f), [](Float64 v) { return ::IsLT(0.0, v); });
         (bTension ? nTension : nCompression)++;
         Assert::AreEqual(bTension, r.tensionForceSolution != nullptr);
         Assert::AreEqual(bTension, r.tensionArea != nullptr);
         Assert::AreEqual(bTension, 0.0 < r.T);
         Assert::AreEqual(bTension, 0.0 <= r.AsRequired);
      }
   }

   TEST_CLASS(TestGirder)
   {
   public:
      TEST_METHOD(Equality_ComparesEveryInput)
      {
         auto data = std::make_shared<BondedReinforcement>(1.0, 1.8, 4);
         using Change = std::function<void(Girder&)>;
         std::vector<Change> changes{
            [&](Girder& g) { g.SetAlternateTensStressDataProvider(data); },
            [](Girder& g) { g.AddPointLoad(1.0, 2.0); },
            [](Girder& g) { g.SetAdditionalLoads({ { 1.0, 2.0 } }); },
            [](Girder& g) { AddSection(g, 1.0); },
            [](Girder& g) { g.ClearSections(); },
            [](Girder& g) { g.SetDragCoefficient(g.GetDragCoefficient() + 1.0); },
            [](Girder& g) { g.SetPrecamber(1.0); },
            [](Girder& g) { g.SetStressPoints(0, At(1, 0), At(2, 0), At(3, 0), At(4, 0)); },
         };
         // every section property, at the start and at the end
         for (int i = 0; i < 19; i++) changes.push_back([i](Girder& g)
         {
            Float64 v[19] = { Lg, 1.8, 0.486, 0.15, 0.0, 0.5, -0.9, 1.8, 1.0, 1.0, 1.8, 0.486, 0.15, 0.0, 0.5, -0.9, 1.8, 1.0, 1.0 };
            v[i] += 0.1;
            g.SetSectionProperties(0, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11], v[12], v[13], v[14], v[15], v[16], v[17], v[18]);
            Assert::AreEqual(v[0], g.GetGirderLength());
         });

         for (const auto& change : changes)
         {
            Girder a, b;
            AddSection(a, Lg);
            AddSection(b, Lg);
            Assert::IsTrue(a == b);
            change(a);
            Assert::IsTrue(a != b);
            Assert::IsTrue(b != a);
            change(b);
            Assert::IsTrue(a == b);
         }

         Girder a, b;
         a.SetAlternateTensStressDataProvider(data);
         b.SetAlternateTensStressDataProvider(std::make_shared<BondedReinforcement>(1.0, 1.8, 4));
         Assert::IsTrue(a != b);
      }

      TEST_METHOD(Equality_ComparesEveryStressPoint)
      {
         for (int i = 0; i < 8; i++)
         {
            Girder a, b;
            for (Girder* g : { &a, &b })
            {
               AddSection(*g, Lg);
               Point p[8];
               if (g == &b) p[i].Offset(1.0, 2.0);
               g->SetStressPoints(0, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
            }
            Assert::IsTrue(a != b);
         }
      }

      TEST_METHOD(SectionProperties_SameAtBothEnds)
      {
         Girder girder;
         AddSection(girder, 1.0);
         girder.SetSectionProperties(0, Lg, 1, 2, 3, 4, 5, 6, 7, 8, 9);
         Assert::AreEqual(Lg, girder.GetSectionLength(0));
         for (Section section : { Section::Start, Section::End })
         {
            Float64 v[9];
            girder.GetSectionProperties(0, section, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]);
            for (int i = 0; i < 9; i++) Assert::AreEqual(i + 1.0, v[i]);
         }
      }

      TEST_METHOD(StressPoints_Assigned)
      {
         Girder girder;
         AddSection(girder, Lg);
         girder.SetStressPoints(0, At(0, 1), At(0, 2), At(0, 3), At(0, 4), At(10, 1), At(10, 2), At(10, 3), At(10, 4));
         Point p[4];
         girder.GetStressPoints(Lg / 2, &p[0], &p[1], &p[2], &p[3]);
         for (int i = 0; i < 4; i++)
         {
            Assert::AreEqual(5.0, p[i].X(), 1.0e-9);
            Assert::AreEqual(i + 1.0, p[i].Y(), 1.0e-9);
         }
      }

      TEST_METHOD(PointLoads_Cleared)
      {
         Girder girder;
         girder.AddPointLoad(1.0, 2.0);
         Assert::AreEqual(size_t(1), girder.GetAdditionalLoads().size());
         girder.ClearPointLoads();
         Assert::IsTrue(girder.GetAdditionalLoads().empty());
      }
   };

   TEST_CLASS(TestEngineCases)
   {
   public:
      TEST_METHOD(ProblemsAreCopied)
      {
         CheckCopy<LiftingStabilityProblem>([](auto& p) { p.SetLiftAngle(1.0); });
         CheckCopy<HaulingStabilityProblem>([](auto& p) { BuildHauling(p); });
         CheckCopy<OneEndSeatedStabilityProblem>([](auto& p) { BuildTruck(p); p.SetSeatedEnd(GirderSide::Right); });
      }

      TEST_METHOD(LateralRollAxisOffset_AddsToEccentricity)
      {
         Girder girder;
         AddSection(girder, Lg, 0.52);
         auto without = Lift(girder, [](auto& p) { p.IncludeLateralRollAxisOffset(false); p.SetLateralCamber(0.01); });
         auto with = Lift(girder, [](auto& p) { p.IncludeLateralRollAxisOffset(true); p.SetLateralCamber(0.01); });
         Assert::AreEqual(without.OffsetFactor * 0.01 + 0.02, with.EccLateralSweep[0] - without.EccLateralSweep[0], 1.0e-9);
      }

      TEST_METHOD(TaperedSection_CenterOfGravity)
      {
         // weighted by the area at each end: (1.8*0.00 + 0.9*0.06)/(1.8 + 0.9)
         Girder girder;
         girder.AddSection(Lg, 1.8, 0.486, 0.15, 0.0, 0.5, -0.9, 1.8, 1.0, 1.0, 0.9, 0.3, 0.1, 0.0, 0.56, -0.9, 1.8, 1.0, 1.0);
         auto results = Lift(girder);
         Assert::IsTrue(results.XcgMethod == CalculationMethod::Approximate);
         Assert::AreEqual(0.02, results.Xleft, 1.0e-9);
      }

      TEST_METHOD(JointsCloseTogether_DontChangeTheResults)
      {
         // section changes at, or within the tolerance (0.004) of, the ends, the supports and each other
         Girder whole;
         AddSection(whole, Lg);
         auto expected = Lift(whole);
         const std::vector<std::vector<Float64>> joints{
            { 3.0 }, { 3.002 }, { 2.998 }, { 36.998 }, { 37.002 }, { 0.002 }, { 39.998 }, { 20.0, 20.002 }, { 20.0, 20.0 }
         };
         for (const auto& vX : joints)
         {
            Girder girder;
            Float64 start = 0.0;
            for (Float64 X : vX) { AddSection(girder, X - start); start = X; }
            AddSection(girder, Lg - start);
            auto results = Lift(girder);
            Assert::AreEqual(expected.Wg, results.Wg, 1.0);
            Assert::AreEqual(expected.Rl, results.Rl, 1.0e-3 * expected.Rl);
            Assert::AreEqual(expected.Zo[0], results.Zo[0], 1.0e-2 * expected.Zo[0]);
            Assert::AreEqual(expected.vSectionResults[0].Mg, results.vSectionResults[0].Mg, 1.0e-3 * expected.vSectionResults[0].Mg);
         }
      }

      TEST_METHOD(SupportsAtTheEnds)
      {
         Girder girder;
         AddSection(girder, Lg);
         auto results = Lift(girder, [](auto& p) { p.SetSupportLocations(0.0, 0.0); });
         Assert::AreEqual(results.Wg / 2, results.Rl, 1.0e-3);
         Assert::AreEqual(results.Wg * Lg / 8, results.vSectionResults[0].Mg, 1.0e-6 * results.Wg * Lg);
      }

      TEST_METHOD(InclinedCable_OnlyCompressesBetweenTheLiftPoints)
      {
         Girder girder;
         AddSection(girder, Lg);
         auto outside = Lift(girder, [](auto& p) { p.SetLiftAngle(1.0); }, 1.0).vSectionResults[0];
         auto inside = Lift(girder, [](auto& p) { p.SetLiftAngle(1.0); }).vSectionResults[0];
         for (int c = 0; c < 4; c++) Assert::AreEqual(0.0, outside.fcable[c]);
         Assert::AreEqual(0.0, outside.Mh[0][0]);
         Assert::IsTrue(inside.fcable[+Corner::BottomLeft] < 0.0 || inside.fcable[+Corner::TopLeft] < 0.0);
         Assert::IsTrue(0.0 < inside.Mh[0][0]);
      }

      // PCI CB-02-26, 2nd edition, Eq. 3.5.2-7
      TEST_METHOD(InclinedCable_LateralMoment_UsesTheFullSweep)
      {
         constexpr Float64 sweepTolerance = 0.001, eLift = 0.025, a = 3.0, angle = 1.0;
         Girder girder;
         AddSection(girder, Lg);
         for (Float64 X : { a, 0.25 * Lg, 0.4 * Lg, 0.5 * Lg })
         {
            const auto check = [&](Float64 initialSweep, Float64 rollAxisOffset, const Girder& g, const std::function<void(LiftingStabilityProblem&)>& change)
            {
               const auto results = Lift(g, [&](auto& p) { p.SetLiftAngle(angle); change(p); }, X);
               const Float64 Ph = 0.5 * results.Wg / tan(angle);
               const Float64 me = 1 / (1 - Ph / results.Pcrit);
               const Float64 offset = pow((Lg - 2 * a) / Lg, 2) - pow((Lg - 2 * X) / Lg, 2);
               const Float64 Mhyi = Ph * me * (eLift + rollAxisOffset + initialSweep * offset);
               Assert::AreEqual(Mhyi, results.vSectionResults[0].Mh[0][0], 1.0e-9 * Mhyi);
               Assert::AreEqual(Mhyi / Ph, results.vSectionResults[0].eh[0][0], 1.0e-9);
            };
            const Float64 sweep = sweepTolerance * Lg;
            check(sweep, 0.0, girder, [](auto&) {});
            // the brackets move the center of mass, not the girder
            check(sweep, 0.0, girder, [](auto& p) { p.SetAppurtenanceLoading(0.3, 500.0); });

            // lateral camber is an initial lateral deflection like sweep. The lifting devices aren't over the centroid of an asymmetric girder.
            Girder asymmetric;
            AddSection(asymmetric, Lg, 0.45);
            check(sweep + 0.01, 0.05, asymmetric, [](auto& p) { p.IncludeLateralRollAxisOffset(true); p.SetLateralCamber(0.01); });
         }
      }

      // PCI CB-02-26, 2nd edition, Eq. 3.5.2-8 and 3.5.2-13
      TEST_METHOD(InclinedCable_LateralMoment_UsesTheDeflectionAtTheSection)
      {
         constexpr Float64 a = 3.0, angle = 1.0, sweepTolerance = 0.001, eLift = 0.025, up = 0.1, down = 0.2;
         Girder girder;
         AddSection(girder, Lg);
         IndexType nChecks = 0;
         for (Float64 X : { a, 0.25 * Lg, 0.4 * Lg, 0.5 * Lg, 0.75 * Lg })
         {
            const auto results = Lift(girder, [&](auto& p) { p.SetLiftAngle(angle); p.SetImpact(up, down); p.SetWindLoading(WindLoadType::Pressure, 100.0); }, X);
            const auto& section = results.vSectionResults[0];

            // deflection of a uniformly loaded beam with equal overhangs, relative to the supports (PCI Design Handbook, Design Aid 11.1.7)
            const Float64 Ls = Lg - 2 * a, x = X - a, EIy = 33.0e9 * 0.15;
            const auto deflection = [&](Float64 load) { return load / Lg * x * (Ls - x) * (x * (Ls - x) + Ls * Ls - 6 * a * a) / (24 * EIy); };
            const Float64 offset = pow(Ls / Lg, 2) - pow((Lg - 2 * X) / Lg, 2);
            const Float64 IM[]{ 1.0, 1.0 - up, 1.0 + down };
            for (int impact = 0; impact < 3; impact++) for (int wind = 0; wind < 2; wind++)
            {
               // PCI's W is the effective weight, with impact, and the cable force is from this weight. It is the same force for the stresses and for cracking.
               const Float64 Ph = 0.5 * IM[impact] * results.Wg / tan(angle);
               const Float64 me = 1 / (1 - Ph / results.Pcrit);
               const Float64 Mhyi = Ph * me * (eLift + sweepTolerance * Lg * offset);
               const Float64 Mwind = (wind == 0 ? 1 : -1) * Ph * me * deflection(results.Wwind);
               Assert::AreEqual(Mhyi + Mwind, section.Mh[impact][wind], 1.0e-6 * Mhyi);

               const Float64 M = IM[impact] * section.Mg + Ph * me * deflection(IM[impact] * results.Wg);
               for (int c = 0; c < 4; c++)
               {
                  if (0.39 < fabs(section.ThetaCrack[impact][wind][c])) continue; // limited
                  Assert::AreEqual(section.Mcr[impact][wind][c] / M, section.ThetaCrack[impact][wind][c], 1.0e-6);
                  nChecks++;
               }

               const Float64 My = M * results.ThetaEq[impact][wind] + section.Mh[impact][wind];
               Assert::AreEqual(0.5 * My / 0.15, section.fTilt[impact][wind][+Corner::TopLeft], 1.0e-6 * fabs(My));
            }
         }
         Assert::IsTrue(0 < nChecks);
      }

      // PCI CB-02-26, 2nd edition, Eq. 3.5.2-5
      TEST_METHOD(InclinedCable_VerticalMoment_UsesTheCamberOffsetAtTheSection)
      {
         constexpr Float64 a = 3.0, angle = 1.0, camber = 0.05, multiplier = 1.5, precamber = 0.02, yLift = 0.3;
         constexpr Float64 A = 1.8, Ix = 0.486, yt = 0.9; // the section is 1.8 m deep and the centroid is at mid-depth
         Girder girder;
         AddSection(girder, Lg);
         girder.SetPrecamber(precamber);
         for (Float64 X : { a, 0.25 * Lg, 0.5 * Lg })
         {
            const auto results = Lift(girder, [&](auto& p) { p.SetLiftAngle(angle); p.SetYRollAxis(yLift); p.SetCamber(camber); p.SetCamberMultiplier(multiplier); }, X);
            const Float64 Ph = 0.5 * results.Wg / tan(angle);
            const Float64 offset = pow((Lg - 2 * a) / Lg, 2) - pow((Lg - 2 * X) / Lg, 2);
            const Float64 Mhz = Ph * (yt + yLift - (multiplier * camber + precamber) * offset);
            const auto& fcable = results.vSectionResults[0].fcable; // tension is positive
            Assert::AreEqual(-Ph / A - Mhz * yt / Ix, fcable[+Corner::TopLeft], 1.0e-9 * Mhz);
            Assert::AreEqual(-Ph / A + Mhz * yt / Ix, fcable[+Corner::BottomLeft], 1.0e-9 * Mhz);
         }
      }

      // Nothing brings a hanging girder back if its center of mass is above the roll axis (PCI CB-02-26, 2nd edition, 3.3.2)
      TEST_METHOD(Lifting_RollAxisBelowCenterOfMass_IsUnstable)
      {
         Girder girder;
         AddSection(girder, Lg);
         const auto lift = [&](Float64 yRollAxis) { return Lift(girder, [yRollAxis](auto& p) { p.SetYRollAxis(yRollAxis); p.SetCamber(0.05); }); };
         const auto top = lift(0.0);
         const Float64 yr = top.Dra[0];
         Assert::IsTrue(top.bIsStable[0][0] && 0.0 < yr);
         Assert::AreEqual(yr - 0.1, lift(-0.1).Dra[0], 1.0e-9); // below the top of the girder, and above the center of mass

         for (Float64 distance : { 0.0, 0.1, 3.0 }) // below the center of mass of the cambered girder
         {
            const auto results = lift(-yr - distance);
            for (int impact = 0; impact < 3; impact++)
            {
               Assert::AreEqual(-distance, results.Dra[impact], 1.0e-9);
               Assert::IsFalse(results.bIsStable[impact][0] || results.bIsStable[impact][1]);
            }
            Assert::AreEqual(0.0, results.FScrMin);
            Assert::AreEqual(0.0, results.MinFsFailure);
            Assert::AreEqual(0.0, results.MinAdjFsFailure);
         }
      }

      TEST_METHOD(LateralMomentCracksTheGirder)
      {
         // The lateral moment of a flat cable is larger than the cracking moment, so the tilt angle at cracking is zero.
         // The other stresses stay below the modulus of rupture.
         Girder girder;
         AddSection(girder, Lg);
         auto results = Lift(girder, [](auto& p)
         {
            p.SetYRollAxis(3.0);
            p.SetLiftAngle(0.5);
            p.SetSweepTolerance(0.05);
            p.AddFpe(_T("A"), 0.0, 11.0e6, 0.5, -1.6);
         });
         const auto& section = results.vSectionResults[0];
         bool bCracked = false;
         Assert::IsTrue(results.bIsStable[0][0]);
         for (int c = 0; c < 4; c++) if (section.fDirect[0][c] < 4.4e6 && section.Mcr[0][0][c] == 0.0) bCracked = true;
         Assert::IsTrue(bCracked);
         Assert::AreEqual(0.0, section.FScrMin);
      }

      TEST_METHOD(Lifting_AngleOfTheCablesIsOutOfRange_Throws)
      {
         Girder girder;
         AddSection(girder, Lg);
         for (Float64 angle : { 0.0, -0.5, 1.6, std::numeric_limits<Float64>::quiet_NaN() })
            WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { Lift(girder, [angle](auto& p) { p.SetLiftAngle(angle); }); });
      }

      TEST_METHOD(Hauling_TurningRadiusIsNotPositive_Throws)
      {
         Girder girder;
         AddSection(girder, Lg);
         for (Float64 radius : { 0.0, -300.0, std::numeric_limits<Float64>::quiet_NaN() })
         {
            HaulingStabilityProblem problem;
            Build(problem);
            BuildHauling(problem);
            problem.SetTurningRadius(radius);
            WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { StabilityEngineer().AnalyzeHauling(&girder, &problem); });
         }
      }

      // The girder buckles when the horizontal force of the lifting cables, including impact, is not less than the critical load
      TEST_METHOD(Lifting_CableForceBucklesTheGirder_IsNotStable)
      {
         Girder girder;
         AddSection(girder, Lg);
         constexpr Float64 up = 0.1, down = 0.2;
         const auto lift = [&](Float64 angle) { return Lift(girder, [&](auto& p) { p.SetYRollAxis(3.0); p.SetSweepTolerance(1.0e-6); p.SetSupportPlacementTolerance(1.0e-6); p.SetImpact(up, down); p.SetLiftAngle(angle); }); };
         const auto vertical = lift(PI_OVER_2);
         const Float64 bucklingAngle = atan(0.5 * vertical.Wg / vertical.Pcrit); // Plift = Wg/2/tan(angle) = Pcrit

         const auto check = [&](Float64 angle, std::array<bool, 3> expected)
         {
            const auto results = lift(angle);
            for (int impact = 0; impact < 3; impact++)
            {
               Assert::AreEqual(expected[impact], results.bIsBuckled[impact]);
               for (int wind = 0; wind < 2; wind++) if (expected[impact]) Assert::IsFalse(results.bIsStable[impact][wind]);
            }
            if (expected[0] || expected[1] || expected[2])
            {
               Assert::AreEqual(0.0, results.FScrMin);
               Assert::AreEqual(0.0, results.MinAdjFsFailure);
            }
         };
         constexpr int none = +ImpactDirection::NoImpact, u = +ImpactDirection::ImpactUp, d = +ImpactDirection::ImpactDown;
         std::array<bool, 3> buckled;
         buckled.fill(true);
         check(0.5 * bucklingAngle, buckled); // twice the critical load: the magnification factor of PCI Eq. 3.5.2-16 is -1
         check(0.02 * bucklingAngle, buckled);
         buckled[u] = false; // less load, but near the critical load
         check(0.95 * bucklingAngle, buckled);
         buckled[none] = false;
         check(1.1 * bucklingAngle, buckled); // only with downwards impact
         Assert::IsTrue(vertical.bIsStable[d][0] && vertical.bIsStable[none][0]);
      }

      TEST_METHOD(Lifting_WindReversesRotation)
      {
         Girder girder;
         AddSection(girder, Lg);
         auto results = Lift(girder, [](auto& p) { p.SetWindLoading(WindLoadType::Pressure, 3000.0); p.AddFpe(_T("A"), 0.0, 11.0e6, 0.5, -1.4); });
         Assert::IsTrue(results.bIsStable[0][+WindDirection::Left]);
         Assert::IsTrue(results.ThetaEq[0][+WindDirection::Left] < 0.0);
         Assert::IsTrue(results.ThetaMax[0][+WindDirection::Left] < 0.0);
         Assert::IsTrue(0.0 < results.FsFailure[0][+WindDirection::Left]);

         // half of the girder cracks when it tilts to the right, the other half can't crack
         const auto& FScr = results.vSectionResults[0].FScr[0][+WindDirection::Left];
         Assert::AreEqual(std::ptrdiff_t(2), std::count(std::begin(FScr), std::end(FScr), Float64_Max));
      }

      TEST_METHOD(Truck_WindBalancesSlope_TiltIsLessThanSlope)
      {
         Girder girder;
         AddSection(girder, Lg);
         HaulingStabilityProblem hauling;
         Build(hauling);
         BuildHauling(hauling);
         OneEndSeatedStabilityProblem seated;
         Build(seated);
         BuildTruck(seated);
         // wind to the right leaves the girder tilted to the left by less than the slope
         hauling.SetWindLoading(WindLoadType::Pressure, 1200.0);
         seated.SetWindLoading(WindLoadType::Pressure, 1800.0);
         const int none = +ImpactDirection::NoImpact, right = +WindDirection::Right, crown = +HaulingSlope::CrownSlope;
         auto h = StabilityEngineer().AnalyzeHauling(&girder, &hauling);
         Assert::IsTrue(0.0 < h.ThetaEq[crown][none][right] && h.ThetaEq[crown][none][right] < 0.02);
         auto s = StabilityEngineer().AnalyzeOneEndSeated(&girder, &seated);
         Assert::IsTrue(0.0 < s.ThetaEq[none][right] && s.ThetaEq[none][right] < 0.02);
      }

      // PCI CB-02-26, Eq. 3.4.3-6: the lateral deflection due to wind is zo(WS)/W. Impact is in the weight and in zo, so it cancels out.
      // The factors of safety are calculated here from Eq. 3.4.3-10 and -14 with that deflection.
      TEST_METHOD(Truck_ImpactDoesNotChangeTheWindDeflection)
      {
         Girder girder;
         AddSection(girder, Lg);
         HaulingStabilityProblem hauling;
         Build(hauling);
         BuildHauling(hauling);
         hauling.SetImpact(0.2, 0.2);
         hauling.SetWindLoading(WindLoadType::Pressure, 300.0);
         OneEndSeatedStabilityProblem seated;
         Build(seated);
         BuildTruck(seated);
         seated.SetImpact(0.2, 0.2);
         seated.SetWindLoading(WindLoadType::Pressure, 300.0);

         const int none = +ImpactDirection::NoImpact, left = +WindDirection::Left, crown = +HaulingSlope::CrownSlope, corner = +Corner::TopLeft;
         constexpr Float64 Kh = 9.0e6, alpha = 0.02; // one end seated has only the stiffness of that end, Ktheta in its results
         const auto fs = [&](const auto& r, Float64 K, int impact, Float64 Mot, Float64 theta, bool bCracked)
         {
            const Float64 W = r.ImpactFactor[impact] * r.Wg;
            const Float64 zo = r.ImpactFactor[impact] * r.Zo[none];
            const Float64 reduction = bCracked ? 1.0 + 2.5 * theta : 1.0;
            return K * (theta - alpha) / (W * ((zo * theta + r.ZoWind[none]) * reduction + r.Dra[none] * theta + r.EccLateralSweep[impact]) + Mot);
         };

         const auto h = StabilityEngineer().AnalyzeHauling(&girder, &hauling);
         const auto s = StabilityEngineer().AnalyzeOneEndSeated(&girder, &seated);
         Assert::IsTrue(1.0e-4 < h.ZoWind[none] && 1.0e-4 < s.ZoWind[none]);
         for (int impact = 0; impact < 3; impact++)
         {
            Assert::AreEqual(h.ZoWind[none], h.ZoWind[impact], 1.0e-12);
            const auto& hs = h.vSectionResults.front();
            Assert::AreEqual(fs(h, Kh, impact, h.Mot[crown][left], hs.ThetaCrack[crown][impact][left][corner], false), hs.FScr[crown][impact][left][corner], 1.0e-9);
            Assert::AreEqual(fs(h, Kh, impact, h.Mot[crown][left], h.ThetaRollover[crown][impact][left], true), h.FsRollover[crown][impact][left], 1.0e-9);
            const auto& ss = s.vSectionResults.front();
            Assert::AreEqual(fs(s, s.Ktheta, impact, s.Mot[left], ss.ThetaCrack[impact][left][corner], false), ss.FScr[impact][left][corner], 1.0e-9);
            Assert::AreEqual(fs(s, s.Ktheta, impact, s.Mot[left], s.ThetaRollover[impact][left], true), s.FsRollover[impact][left], 1.0e-9);
         }
      }

      TEST_METHOD(Truck_UpwardImpactLiftsTheWholeGirder)
      {
         // the girder has no weight, so only wind turns it
         Girder girder;
         AddSection(girder, Lg);
         HaulingStabilityProblem hauling;
         Build(hauling);
         BuildHauling(hauling);
         hauling.SetImpact(1.0, 0.2);
         hauling.SetWindLoading(WindLoadType::Pressure, 100.0);
         OneEndSeatedStabilityProblem seated;
         Build(seated);
         BuildTruck(seated);
         seated.SetImpact(1.0, 0.2);
         seated.SetWindLoading(WindLoadType::Pressure, 100.0);

         const int up = +ImpactDirection::ImpactUp, left = +WindDirection::Left, crown = +HaulingSlope::CrownSlope;
         auto h = StabilityEngineer().AnalyzeHauling(&girder, &hauling);
         Assert::AreEqual(0.02 + h.MotWind / 9.0e6, h.ThetaEq[crown][up][left], 1.0e-9);
         Assert::IsFalse(h.bRolloverStability[crown][up][left]);
         Assert::IsTrue(h.HasRotationalStablity());
         Assert::IsFalse(h.HasRolloverStability());
         Assert::IsFalse(h.IsStable());

         auto s = StabilityEngineer().AnalyzeOneEndSeated(&girder, &seated);
         Assert::IsFalse(s.bRolloverStability[up][left]);
         Assert::IsTrue(s.HasRotationalStablity());
         Assert::IsFalse(s.HasRolloverStability());
         Assert::IsFalse(s.IsStable());

         // just enough to hold the girder, so it turns too far
         hauling.SetRotationalStiffness(4.0e6);
         seated.SetRotationalStiffness(3.2e6);
         Assert::IsFalse(StabilityEngineer().AnalyzeHauling(&girder, &hauling).HasRotationalStablity());
         Assert::IsFalse(StabilityEngineer().AnalyzeOneEndSeated(&girder, &seated).HasRotationalStablity());
      }

      TEST_METHOD(BondedReinforcement_EachWindDirection)
      {
         Girder girder;
         AddSection(girder, Lg);
         girder.SetAlternateTensStressDataProvider(std::make_shared<BondedReinforcement>(1.0, 1.8, 4));

         IndexType nTension = 0, nCompression = 0;
         for (Float64 wind : { 0.0, 400.0, 1200.0 }) for (Float64 Fpe : { 0.0, 4.0e6, 8.0e6, 12.0e6 })
         {
            auto load = [&](auto& p)
            {
               p.SetWindLoading(WindLoadType::Pressure, wind);
               p.AddFpe(_T("A"), 0.0, Fpe, 0.5, -1.2);
            };
            auto l = Lift(girder, load);
            const auto& lifting = l.vSectionResults[0];

            HaulingStabilityProblem hauling;
            Build(hauling);
            BuildHauling(hauling);
            load(hauling);
            auto h = StabilityEngineer().AnalyzeHauling(&girder, &hauling);
            const auto& hauled = h.vSectionResults[0];

            OneEndSeatedStabilityProblem problem;
            Build(problem);
            BuildTruck(problem);
            load(problem);
            auto s = StabilityEngineer().AnalyzeOneEndSeated(&girder, &problem);
            const auto& seated = s.vSectionResults[0];

            for (int i = 0; i < 3; i++) for (int w = 0; w < 2; w++)
            {
               CheckRequirements(lifting.altTensionRequirements[i][w], lifting.f[i][w], nTension, nCompression);
               CheckRequirements(seated.altTensionRequirements[i][w], seated.f[i][w], nTension, nCompression);
               for (int slope = 0; slope < 2; slope++) CheckRequirements(hauled.altTensionRequirements[slope][i][w], hauled.f[slope][i][w], nTension, nCompression);
            }
         }
         Assert::IsTrue(0 < nTension);
         Assert::IsTrue(0 < nCompression);
      }
   };
}
