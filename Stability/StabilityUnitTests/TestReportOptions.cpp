#include "pch.h"
#include "CppUnitTest.h"
#include <Reporter/ReporterLib.h>
#include <Reporter/HtmlReportVisitor.h>
#include <Reporter/StyleManager.h>
#include <Stability/LiftingStabilityReporter.h>
#include <Stability/HaulingStabilityReporter.h>
#include <Stability/OneEndSeatedStabilityReporter.h>
#include "BondedReinforcement.h"
#include <sstream>

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;

// Tests for the options, warnings and special cases of the three reports

namespace StabilityUnitTests
{
   namespace
   {
      const Float64 Lg = 40.0;
      const Float64 fy = BondedReinforcement::GetBar().GetYieldStrength();

      enum class Rebar { None, WithDetails, WithoutDetails };

      struct Options
      {
         bool bUS = false;
         bool bSections = false;          // more than one section
         bool bWideBottom = false;
         bool bLateralOffset = false;
         bool bBrackets = false;
         bool bImpact = false;
         bool bUnequalOverhangs = false;
         bool bCGRight = false;           // the center of gravity is right of the middle
         bool bPrestress = true;
         Float64 Fpe = 5.5e6;
         Float64 Yps = -1.6;
         bool bUHPC = false;
         bool bLabel = true;
         Float64 wind = 0.0;              // pressure
         Float64 X = 0.5 * Lg;            // analysis point
         Float64 sweep = 0.001;
         Float64 liftAngle = PI_OVER_2;
         Float64 slope = 0.02;
         Float64 velocity = 5.0;
         Float64 stiffness = 9.0e6;
         Float64 supportWidth = 1.8;
         HaulingImpact impactUsage = HaulingImpact::Both;
         Rebar rebar = Rebar::None;
      };

      struct Reports { std::_tstring check, details; };

      void Build(Girder& girder, const Options& o)
      {
         Float64 top = o.bWideBottom ? 0.7 : 1.0, bottom = o.bWideBottom ? 1.0 : 0.7;
         Float64 Xleft = o.bCGRight ? 0.52 : 0.5;
         if (o.bSections)
         {
            girder.AddSection(Lg / 4, 1.9, 0.5, 0.16, 0.0, Xleft, -0.9, 1.8, top, bottom);
            girder.AddSection(3 * Lg / 4, 1.8, 0.486, 0.15, 0.0, Xleft, -0.9, 1.8, top, bottom);
         }
         else
         {
            girder.AddSection(Lg, 1.8, 0.486, 0.15, 0.0, Xleft, -0.9, 1.8, top, bottom);
         }
         if (o.rebar != Rebar::None) girder.SetAlternateTensStressDataProvider(std::make_shared<BondedReinforcement>(1.0, 1.8, 4));
      }

      template <class P> void Build(P& problem, const Options& o)
      {
         WBFL::Materials::SimpleConcrete concrete;
         if (o.bUHPC) concrete.SetType(WBFL::Materials::ConcreteType::UHPC);
         concrete.SetFc(48.0e6);
         concrete.SetDensity(2400.0);
         concrete.SetDensityForWeight(2500.0);
         concrete.SetE(33.0e9);
         concrete.SetFlexureFr(4.4e6);
         problem.SetConcrete(concrete);
         problem.SetRebarYieldStrength(fy);
         problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(o.X));
         if (o.bPrestress) problem.AddFpe(_T("Prestress"), 0.0, o.Fpe, 0.5, o.Yps);
         problem.SetSupportLocations(3.0, o.bUnequalOverhangs ? 2.0 : 3.0);
         problem.SetSweepTolerance(o.sweep);
         problem.SetSupportPlacementTolerance(0.025);
         problem.IncludeLateralRollAxisOffset(o.bLateralOffset);
         if (o.bLateralOffset) problem.SetLateralCamber(0.01);
         if (o.bBrackets) problem.SetAppurtenanceLoading(0.3, 500.0);
         if (o.bImpact) problem.SetImpact(0.1, 0.2);
         problem.SetWindLoading(WindLoadType::Pressure, o.wind);
      }

      template <class P> void BuildTruck(P& problem, const Options& o)
      {
         problem.SetYRollAxis(-3.0);
         problem.SetRotationalStiffness(o.stiffness);
         problem.SetSupportSlope(o.slope);
         problem.SetSupportWidth(o.supportWidth);
         problem.SetHeightOfRollAxis(0.6);
      }

      template <class C, class L> C Criteria()
      {
         auto limit = std::make_shared<L>();
         limit->Lambda = 1.0;
         C criteria;
         criteria.MinFScr = 1.0;
         criteria.MinFSf = 1.5;
         criteria.AllowableCompression_GlobalStress = -30.0e6;
         criteria.AllowableCompression_PeakStress = -30.0e6;
         criteria.CompressionCoefficient_GlobalStress = 0.65;
         criteria.CompressionCoefficient_PeakStress = 0.70;
         if constexpr (std::is_same_v<L, CCHaulingTensionStressLimit>)
         {
            limit->TensionCoefficient = { 100.0, 100.0 };
            limit->TensionCoefficientWithRebar = { 200.0, 200.0 };
            limit->AllowableTension = { 1.0e6, 1.0e6 };
            limit->AllowableTensionWithRebar = { 2.0e6, 2.0e6 };
         }
         else
         {
            limit->TensionCoefficient = 100.0;
            limit->TensionCoefficientWithRebar = 200.0;
            limit->AllowableTension = 1.0e6;
            limit->AllowableTensionWithRebar = 2.0e6;
         }
         criteria.TensionStressLimit = limit;
         return criteria;
      }

      std::_tstring Html(Chapter* pChapter)
      {
         Report report(_T("Stability"));
         report << pChapter; // the report owns the chapter
         std::_tostringstream os;
         HtmlReportVisitor visitor(&os, 96, 96, HtmlHelper::BrowserType::IE);
         visitor.VisitReport(&report);
         return os.str();
      }

      // the text of a report without the HTML tags
      std::_tstring Text(const std::_tstring& html)
      {
         std::_tstring text;
         bool bTag = false;
         for (auto c : html)
         {
            if (c == _T('<')) bTag = true;
            else if (c == _T('>')) bTag = false;
            else if (!bTag) text += c;
         }
         return text;
      }

      bool Contains(const std::_tstring& text, LPCTSTR str) { return text.find(str) != std::_tstring::npos; }

      template <class Reporter, class P, class A, class R> Reports Build(const Girder& girder, const P& problem, const A& artifact, const R& results, const Options& o)
      {
         WBFL::Units::IndirectMeasure units;
         if (o.bUS) units.ComponentDim.UnitOfMeasure = WBFL::Units::Measure::Inch;
         LPCTSTR label = o.bLabel ? _T("My Location") : nullptr;

         Reports reports;
         Chapter* pChapter = new Chapter;
         Reporter().BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, &units, label);
         reports.check = Text(Html(pChapter));
         pChapter = new Chapter;
         Reporter().BuildDetailsChapter(&girder, &problem, &results, pChapter, &units, label, 0.0, o.rebar != Rebar::WithoutDetails);
         reports.details = Text(Html(pChapter));

         // unlimited values are shown as infinity, not as the largest number
         for (const auto* text : { &reports.check, &reports.details })
         {
            for (std::_tstring bad : { _T("e+308"), _T("nan"), _T("inf") })
            {
               for (auto pos = text->find(bad); pos != std::_tstring::npos; pos = text->find(bad, pos + 1))
               {
                  bool bWord = (pos == 0 || !_istalpha((*text)[pos - 1])) && (pos + bad.size() == text->size() || !_istalpha((*text)[pos + bad.size()]));
                  if (bWord) Assert::Fail(text->substr(pos < 150 ? 0 : pos - 150, 200).c_str());
               }
            }
         }
         return reports;
      }

      Reports Lifting(const Options& o)
      {
         Girder girder;
         Build(girder, o);
         LiftingStabilityProblem problem;
         Build(problem, o);
         problem.SetYRollAxis(0.0);
         problem.SetLiftAngle(o.liftAngle);
         auto artifact = StabilityEngineer().CheckLifting(&girder, &problem, Criteria<LiftingCriteria, CCLiftingTensionStressLimit>());
         return Build<LiftingStabilityReporter>(girder, problem, artifact, artifact.GetLiftingResults(), o);
      }

      Reports Hauling(const Options& o)
      {
         Girder girder;
         Build(girder, o);
         HaulingStabilityProblem problem;
         Build(problem, o);
         BuildTruck(problem, o);
         problem.SetImpactUsage(o.impactUsage);
         problem.SetSuperelevation(0.06);
         problem.SetVelocity(o.velocity);
         problem.SetTurningRadius(300.0);
         auto artifact = StabilityEngineer().CheckHauling(&girder, &problem, Criteria<HaulingCriteria, CCHaulingTensionStressLimit>());
         return Build<HaulingStabilityReporter>(girder, problem, artifact, artifact.GetHaulingResults(), o);
      }

      Reports OneEndSeated(const Options& o)
      {
         Girder girder;
         Build(girder, o);
         OneEndSeatedStabilityProblem problem;
         Build(problem, o);
         BuildTruck(problem, o);
         auto artifact = StabilityEngineer().CheckOneEndSeated(&girder, &problem, Criteria<OneEndSeatedCriteria, CCOneEndSeatedTensionStressLimit>());
         return Build<OneEndSeatedStabilityReporter>(girder, problem, artifact, artifact.GetOneEndSeatedResults(), o);
      }

      using BuildReports = Reports(*)(const Options&);
      const BuildReports allReports[] = { Lifting, Hauling, OneEndSeated };
   }

   TEST_CLASS(TestReportOptions)
   {
   public:
      TEST_CLASS_INITIALIZE(InitStyles)
      {
         StyleManager::InitStyles();
      }

      TEST_METHOD(SweepTolerance_InDisplayUnits)
      {
         for (auto build : allReports)
         {
            Options o;
            Assert::IsTrue(Contains(build(o).details, _T("mm/m")));
            o.bUS = true;
            o.sweep = 1.0 / 960.0; // 1/8 in per 10 ft
            auto text = build(o).details;
            Assert::IsFalse(Contains(text, _T("mm/m")));
            Assert::IsTrue(Contains(text, _T("1/8 in per 10 ft")));
         }
      }

      TEST_METHOD(LocationLabel)
      {
         for (auto build : allReports)
         {
            Options o;
            auto labeled = build(o);
            Assert::IsTrue(Contains(labeled.check, _T("My Location")));
            Assert::IsTrue(Contains(labeled.details, _T("My Location")));
            o.bLabel = false;
            o.rebar = Rebar::WithDetails;
            auto unlabeled = build(o);
            Assert::IsTrue(Contains(unlabeled.check, _T("Dist from left")));
            Assert::IsTrue(Contains(unlabeled.details, _T("Dist from")));
         }
      }

      TEST_METHOD(LateralOffset)
      {
         for (auto build : allReports) for (bool bSections : { false, true }) for (bool bWideBottom : { false, true }) for (bool bBrackets : { false, true })
         {
            Options o;
            o.bSections = bSections;
            o.bWideBottom = bWideBottom;
            o.bBrackets = bBrackets;
            o.bUnequalOverhangs = bBrackets;
            Assert::IsFalse(Contains(build(o).details, _T("Eccentricity of CG from roll axis")));
            o.bLateralOffset = true;
            Assert::IsTrue(Contains(build(o).details, _T("Eccentricity of CG from roll axis")));
         }
      }

      TEST_METHOD(LiftingInstability)
      {
         for (bool bImpact : { false, true }) for (Float64 wind : { 0.0, 100.0 })
         {
            Options o;
            o.bImpact = bImpact;
            o.wind = wind;
            Assert::IsFalse(Contains(Lifting(o).check, _T("WARNING")));
            o.sweep = 0.05;
            auto reports = Lifting(o);
            Assert::IsTrue(Contains(reports.check, _T("WARNING: Lifting instability")));
            Assert::AreEqual(bImpact, Contains(reports.check, _T("Impact Down case")));
            Assert::AreEqual(0.0 < wind, Contains(reports.check, _T("with wind towards the Right")));
            Assert::IsFalse(Contains(reports.check, _T("Pass"))); // nothing else is reported
            Assert::IsTrue(Contains(reports.details, _T("WARNING: Lifting instability")));
         }
      }

      TEST_METHOD(TruckInstability)
      {
         for (BuildReports build : { &Hauling, &OneEndSeated }) for (bool bImpact : { false, true }) for (Float64 wind : { 0.0, 100.0 })
         {
            Options o;
            o.bImpact = bImpact;
            o.wind = wind;
            Assert::IsFalse(Contains(build(o).check, _T("WARNING")));

            Options rotation = o;
            // just enough to hold the girder, or not enough with downward impact, so it turns too far
            if (build == Hauling) rotation.stiffness = bImpact ? 4.5e6 : 4.0e6;
            else rotation.stiffness = bImpact ? 3.1e6 : 2.7e6;
            auto reports = build(rotation);
            Assert::IsTrue(Contains(reports.check, _T("WARNING: Rotational instability")));
            Assert::AreEqual(bImpact, Contains(reports.check, _T("Impact Down case")));
            Assert::AreEqual(0.0 < wind, Contains(reports.check, _T("with wind towards the Right")));
            Assert::IsFalse(Contains(reports.check, _T("Pass")));
            Assert::IsTrue(Contains(reports.details, _T("WARNING: Rotational instability")));

            Options rollover = o;
            rollover.supportWidth = 0.01;
            reports = build(rollover);
            Assert::IsTrue(Contains(reports.check, _T("WARNING: Rollover instability")));
            Assert::AreEqual(bImpact, Contains(reports.check, _T("Impact Down case")));
            Assert::AreEqual(0.0 < wind, Contains(reports.check, _T("with wind towards the Right")));
            Assert::IsFalse(Contains(reports.check, _T("Pass")));
            Assert::IsTrue(Contains(reports.details, _T("ollover instability")));
         }
      }

      TEST_METHOD(WindReversesRotation)
      {
         Options o;
         o.wind = 3000.0;
         Assert::IsTrue(Contains(Lifting(o).details, _T("Wind loading is sufficient to reverse the direction of girder tilt")));
         o.wind = 1500.0;
         o.slope = 0.0;
         Assert::IsTrue(Contains(Hauling(o).details, _T("lateral loading is sufficient to cause the girder to reverse rotational direction")));
         Assert::IsTrue(Contains(OneEndSeated(o).details, _T("lateral loading is sufficient to cause the girder to reverse rotational direction")));
      }

      TEST_METHOD(Superelevation_LateralLoads)
      {
         // wind reverses the direction of tilt on the superelevation too
         Options o;
         o.wind = 8000.0;
         Assert::IsTrue(Contains(Hauling(o).details, _T("Assumed direction of tilt is")));

         // neither wind nor centrifugal force
         o.wind = 0.0;
         o.velocity = 0.0;
         Assert::IsTrue(Contains(Hauling(o).details, _T("Factor of Safety Against Failure at Rollover")));
      }

      // A girder on a truck fails by rollover. Lateral bending of the cracked girder is a check of hanging girders only (PCI CB-02-26, 3.4.1).
      TEST_METHOD(FailureByLateralBending_OnlyReportedForLifting)
      {
         Options o;
         const auto lifting = Lifting(o);
         Assert::IsTrue(Contains(lifting.check, _T("Factor of Safety Against Failure (")));
         Assert::IsTrue(Contains(lifting.details, _T("The minimum factor of safety against failure, ")));
         for (const auto& seated : { Hauling(o), OneEndSeated(o) })
         {
            Assert::IsTrue(Contains(seated.check, _T("Factor of Safety Against Failure at Rollover (")));
            Assert::IsTrue(Contains(seated.details, _T("The minimum Factor of Safety Against Failure at Rollover, ")));
            Assert::IsFalse(Contains(seated.check, _T("Factor of Safety Against Failure (")));
            Assert::IsFalse(Contains(seated.details, _T("The minimum factor of safety against failure, ")));
         }
      }

      TEST_METHOD(UnlimitedFactorsOfSafety)
      {
         // at the end of the girder there is no moment to crack it, and the wind balances the slope
         for (auto build : allReports) for (Float64 wind : { 0.0, 400.0, 800.0 }) for (bool bPrestress : { false, true })
         {
            Options o;
            o.X = 0.0;
            o.bCGRight = true;
            o.bPrestress = bPrestress;
            o.wind = wind;
            build(o);
         }
      }

      TEST_METHOD(HaulingImpactUsage)
      {
         Options o;
         o.bImpact = true;
         o.impactUsage = HaulingImpact::MaxSuper;
         Assert::IsTrue(Contains(Hauling(o).details, _T("Impact applied only to superelevation analysis")));
         o.impactUsage = HaulingImpact::NormalCrown;
         Assert::IsTrue(Contains(Hauling(o).details, _T("Impact applied only to crown slope analysis")));
      }

      TEST_METHOD(BondedReinforcementTable)
      {
         for (auto build : allReports) for (Rebar rebar : { Rebar::None, Rebar::WithDetails, Rebar::WithoutDetails }) for (bool bPrestress : { false, true }) for (bool bUHPC : { false, true })
         {
            Options o;
            o.rebar = rebar;
            o.bPrestress = bPrestress; // without prestress the bottom is in tension
            o.bUHPC = bUHPC;
            auto text = build(o).details;
            bool bTable = (rebar != Rebar::None && !bUHPC);
            Assert::AreEqual(bTable, Contains(text, _T("Bonded reinforcement requirements")));
            if (bTable) Assert::AreEqual(rebar == Rebar::WithDetails, Contains(text, _T("Tension Force Details")));
         }
      }

      TEST_METHOD(BondedReinforcementTable_AllInCompression)
      {
         for (auto build : allReports)
         {
            Options o;
            o.rebar = Rebar::WithDetails;
            o.Fpe = 12.0e6;
            o.Yps = -1.2;
            auto text = build(o).details;
            Assert::IsTrue(Contains(text, _T("Bonded reinforcement requirements")));
            Assert::IsTrue(Contains(text, _T("N/A")));
         }
      }
   };
}
