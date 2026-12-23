#include "pch.h"
#include "CppUnitTest.h"
#include <Reporter/ReporterLib.h>
#include <Reporter/HtmlReportVisitor.h>
#include <Reporter/StyleManager.h>
#include <Stability/LiftingStabilityReporter.h>
#include <Stability/HaulingStabilityReporter.h>
#include <Stability/OneEndSeatedStabilityReporter.h>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;

// Tests that the reports show the decisions of the check artifacts, for the combinations of loads that change the layout

namespace StabilityUnitTests
{
   const Float64 Lg = 40.0;

   // one combination of the options that change the report
   struct ReportCase
   {
      bool bImpact;
      bool bWind;
      bool bSymmetric; // prismatic girder with equal overhangs
      CFType cf;
   };

   static std::vector<ReportCase> ReportCases()
   {
      std::vector<ReportCase> cases;
      for (bool bImpact : { false, true }) for (bool bWind : { false, true }) for (bool bSymmetric : { false, true })
         cases.push_back({ bImpact, bWind, bSymmetric, bImpact ? CFType::Adverse : CFType::Favorable });
      return cases;
   }

   static void BuildGirder(Girder& girder, bool bSymmetric)
   {
      if (bSymmetric)
      {
         girder.AddSection(Lg, 0.5, 0.23, 0.016, 0.0, 0.5, -0.9, 1.8, 1.0, 1.0);
      }
      else
      {
         girder.AddSection(Lg / 4, 0.6, 0.25, 0.018, 0.001, 0.51, -0.9, 1.8, 1.0, 0.7);
         girder.AddSection(3 * Lg / 4, 0.5, 0.23, 0.016, 0.001, 0.51, -0.9, 1.8, 1.0, 0.7);
      }
   }

   template <class P> void BuildProblem(P& problem, const ReportCase& rc)
   {
      WBFL::Materials::SimpleConcrete concrete;
      concrete.SetFc(48.0e6);
      concrete.SetDensity(2400.0);
      concrete.SetDensityForWeight(2500.0);
      concrete.SetE(33.0e9);
      concrete.SetFlexureFr(4.4e6);
      problem.SetConcrete(concrete);
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(0.4 * Lg));
      problem.AddAnalysisPoint(std::make_unique<AnalysisPoint>(0.5 * Lg));
      problem.AddFpe(_T("Prestress"), 0.0, 5.5e6, 0.5, -1.6);
      problem.SetSupportLocations(3.0, rc.bSymmetric ? 3.0 : 2.0);
      problem.SetSweepTolerance(0.001);
      problem.SetSupportPlacementTolerance(0.025);
      if (!rc.bSymmetric)
      {
         problem.SetSweepGrowth(0.01);
         problem.SetAppurtenanceLoading(0.3, 500.0);
      }
      if (rc.bImpact) problem.SetImpact(0.1, 0.2);
      if (rc.bWind) problem.SetWindLoading(rc.bSymmetric ? WindLoadType::Speed : WindLoadType::Pressure, rc.bSymmetric ? 10.0 : 100.0);
   }

   template <class P> void BuildTruck(P& problem)
   {
      problem.SetYRollAxis(-3.0);
      problem.SetRotationalStiffness(9.0e6);
      problem.SetSupportSlope(0.02);
      problem.SetSupportWidth(1.8);
      problem.SetHeightOfRollAxis(0.6);
   }

   // criteria that every check passes, or that every check fails
   template <class C> void BuildCriteria(C& criteria, bool bPass)
   {
      criteria.MinFScr = bPass ? 0.0 : 1.0e6;
      criteria.MinFSf = bPass ? 0.0 : 1.0e6;
      criteria.AllowableCompression_GlobalStress = bPass ? -1.0e9 : -1.0;
      criteria.AllowableCompression_PeakStress = bPass ? -1.0e9 : -1.0;
      criteria.CompressionCoefficient_GlobalStress = 0.65;
      criteria.CompressionCoefficient_PeakStress = 0.70;
   }

   static std::_tstring Html(rptChapter* pChapter)
   {
      rptReport report(_T("Stability"));
      report << pChapter; // the report owns the chapter
      std::_tostringstream os;
      rptHtmlReportVisitor visitor(&os, 96, 96, rptHtmlHelper::BrowserType::IE);
      visitor.VisitReport(&report);
      return os.str();
   }

   static IndexType Count(const std::_tstring& text, LPCTSTR word)
   {
      IndexType count = 0;
      const auto length = std::_tstring(word).size();
      for (auto pos = text.find(word); pos != std::_tstring::npos; pos = text.find(word, pos + 1))
      {
         if (pos + length == text.size() || !_istalpha(text[pos + length])) count++; // whole words only, not the "Fail" of "Failure"
      }
      return count;
   }

   // the details show the values of the girder and of both analysis points
   static void CheckDetails(const std::_tstring& html, const ReportCase& rc)
   {
      Assert::IsTrue(5000 < html.size());
      Assert::AreEqual(rc.bImpact, 0 < Count(html, _T("Impact Up")));
      Assert::IsTrue(0 < Count(html, _T("Prestress")));
   }

   // the text of a report without the HTML tags and spaces
   static std::_tstring PlainText(const std::_tstring& html)
   {
      std::_tstring text;
      bool bTag = false;
      for (auto c : html)
      {
         if (c == _T('<')) bTag = true;
         else if (c == _T('>')) bTag = false;
         else if (!bTag && !_istspace(c)) text += c;
      }
      return text;
   }

   // The report shows the equation that CheckCrackingMoment compares with the engine. The reports use the equations for symmetric
   // sections only when REBAR_FOR_DIRECT_TENSION is defined; it isn't, so their text can't be tested here.
   static void CheckCrackingMomentText(const std::_tstring& html, const std::_tstring& strLoads, const std::_tstring& strMh)
   {
      auto equation = _T("Mcr=(fdirect") + strLoads + _T("-fr)(IxxIyy-Ixy2)/(Ixx(x)-Ixy(y))") + strMh;
      Assert::IsTrue(PlainText(html).find(equation) != std::_tstring::npos, std::wstring(equation.begin(), equation.end()).c_str());
   }

   // Evaluates the equations as they are printed. fLoads is the stress due to wind and centrifugal force.
   static void CheckCrackingMoment(const Girder& girder, Float64 X, bool bSymmetric, Corner corner, Float64 fr, Float64 fDirect, Float64 fLoads, Float64 Mh, Float64 Mcr)
   {
      if (fr <= fDirect + fLoads) return; // cracked before it is tilted, the cracking moment is zero

      Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtop, Wbot;
      girder.GetSectionProperties(X, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtop, &Wbot);
      Point pnt[4];
      girder.GetStressPoints(X, &pnt[+Corner::TopLeft], &pnt[+Corner::TopRight], &pnt[+Corner::BottomLeft], &pnt[+Corner::BottomRight]);

      Float64 expected = 0;
      if (bSymmetric)
      {
         bool bLeft = (corner == Corner::TopLeft || corner == Corner::BottomLeft);
         bool bTop = (corner == Corner::TopLeft || corner == Corner::TopRight);
         expected = (bLeft ? 1 : -1) * (fr - fDirect - fLoads) * 2 * Iyy / (bTop ? Wtop : Wbot);
      }
      else
      {
         expected = (fDirect + fLoads - fr) * (Ixx * Iyy - Ixy * Ixy) / (Ixx * pnt[+corner].X() - Ixy * pnt[+corner].Y());
      }
      if (0 <= expected && expected < Mh) return; // cracked by the lateral moment, the cracking moment is zero
      Assert::AreEqual(expected - Mh, Mcr, 1.0e-6 * fabs(expected));
   }

   TEST_CLASS(TestReporters)
   {
   public:
      TEST_CLASS_INITIALIZE(InitStyles)
      {
         rptStyleManager::InitStyles();
      }

      TEST_METHOD(Lifting)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases()) for (bool bPass : { true, false })
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            LiftingStabilityProblem problem;
            BuildProblem(problem, rc);
            problem.SetYRollAxis(0.0);
            problem.SetLiftAngle(PI_OVER_2);

            auto limit = std::make_shared<CCLiftingTensionStressLimit>();
            limit->Lambda = 1.0;
            limit->TensionCoefficient = 100.0;
            limit->AllowableTension = bPass ? 1.0e9 : -1.0e9;
            LiftingCriteria criteria;
            BuildCriteria(criteria, bPass);
            criteria.TensionStressLimit = limit;
            LiftingCheckArtifact artifact = StabilityEngineer().CheckLifting(&girder, &problem, criteria);
            Assert::AreEqual(bPass, artifact.Passed());

            rptChapter* pChapter = new rptChapter;
            LiftingStabilityReporter().BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, &units, _T("Location"));
            auto html = Html(pChapter);
            Assert::AreEqual(IndexType(0), Count(html, bPass ? _T("Fail") : _T("Pass")));
            Assert::IsTrue(0 < Count(html, bPass ? _T("Pass") : _T("Fail")));

            pChapter = new rptChapter;
            LiftingStabilityReporter().BuildDetailsChapter(&girder, &problem, &artifact.GetLiftingResults(), pChapter, &units, _T("Location"));
            CheckDetails(Html(pChapter), rc);
         }
      }

      TEST_METHOD(Hauling)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases()) for (bool bPass : { true, false })
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            HaulingStabilityProblem problem;
            BuildProblem(problem, rc);
            BuildTruck(problem);
            problem.SetImpactUsage(rc.bSymmetric ? HaulingImpact::NormalCrown : HaulingImpact::Both);
            problem.SetSuperelevation(0.06);
            problem.SetVelocity(5.0);
            problem.SetTurningRadius(300.0);
            problem.SetCentrifugalForceType(rc.cf);

            auto limit = std::make_shared<CCHaulingTensionStressLimit>();
            limit->Lambda = 1.0;
            limit->TensionCoefficient = { 100.0, 100.0 };
            limit->AllowableTension.fill(bPass ? 1.0e9 : -1.0e9);
            HaulingCriteria criteria;
            BuildCriteria(criteria, bPass);
            criteria.TensionStressLimit = limit;
            criteria.MaxClearSpan = bPass ? 100.0 : 1.0;
            criteria.MaxLeadingOverhang = bPass ? 100.0 : 1.0;
            criteria.MaxGirderWeight = bPass ? 1.0e9 : 1.0;
            HaulingCheckArtifact artifact = StabilityEngineer().CheckHauling(&girder, &problem, criteria);
            Assert::AreEqual(bPass, artifact.Passed(HaulingSlope::CrownSlope));
            Assert::AreEqual(bPass, artifact.Passed(HaulingSlope::Superelevation));

            rptChapter* pChapter = new rptChapter;
            HaulingStabilityReporter().BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, &units, _T("Location"));
            auto html = Html(pChapter);
            Assert::AreEqual(IndexType(0), Count(html, bPass ? _T("Fail") : _T("Pass")));
            Assert::IsTrue(0 < Count(html, bPass ? _T("Pass") : _T("Fail")));
            // clear span, leading overhang and weight
            Assert::AreEqual(IndexType(bPass ? 0 : 3), Count(html, _T("Yes")));
            Assert::AreEqual(rc.cf == CFType::Favorable, 0 < Count(html, _T("Favorable centrifugal force will appear")));

            pChapter = new rptChapter;
            HaulingStabilityReporter().BuildDetailsChapter(&girder, &problem, &artifact.GetHaulingResults(), pChapter, &units, _T("Location"));
            CheckDetails(Html(pChapter), rc);
         }
      }

      TEST_METHOD(OneEndSeated)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases()) for (bool bPass : { true, false })
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            OneEndSeatedStabilityProblem problem;
            BuildProblem(problem, rc);
            BuildTruck(problem);
            problem.SetSeatedEnd(rc.bWind ? GirderSide::Left : GirderSide::Right);

            auto limit = std::make_shared<CCOneEndSeatedTensionStressLimit>();
            limit->Lambda = 1.0;
            limit->TensionCoefficient = 100.0;
            limit->AllowableTension = bPass ? 1.0e9 : -1.0e9;
            OneEndSeatedCriteria criteria;
            BuildCriteria(criteria, bPass);
            criteria.TensionStressLimit = limit;
            OneEndSeatedCheckArtifact artifact = StabilityEngineer().CheckOneEndSeated(&girder, &problem, criteria);
            Assert::AreEqual(bPass, artifact.Passed());

            rptChapter* pChapter = new rptChapter;
            OneEndSeatedStabilityReporter().BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, &units, _T("Location"));
            auto html = Html(pChapter);
            Assert::AreEqual(IndexType(0), Count(html, bPass ? _T("Fail") : _T("Pass")));
            Assert::IsTrue(0 < Count(html, bPass ? _T("Pass") : _T("Fail")));

            pChapter = new rptChapter;
            OneEndSeatedStabilityReporter().BuildDetailsChapter(&girder, &problem, &artifact.GetOneEndSeatedResults(), pChapter, &units, _T("Location"));
            CheckDetails(Html(pChapter), rc);
         }
      }

      TEST_METHOD(CrackingMoment_Lifting)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases()) for (Float64 liftAngle : { 1.0, PI_OVER_2 })
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            LiftingStabilityProblem problem;
            BuildProblem(problem, rc);
            problem.SetLiftAngle(liftAngle);
            auto results = StabilityEngineer().AnalyzeLifting(&girder, &problem);
            Float64 fr = problem.GetConcrete().GetFlexureFr();
            for (const auto& section : results.vSectionResults) for (int impact = 0; impact < 3; impact++) for (int wind = 0; wind < 2; wind++)
            {
               if (!results.bIsStable[impact][wind]) continue;
               for (int c = 0; c < 4; c++)
               {
                  CheckCrackingMoment(girder, problem.GetAnalysisPoint(section.AnalysisPointIndex)->GetLocation(), rc.bSymmetric, (Corner)c, fr,
                     section.fDirect[impact][c], (wind == 0 ? 1 : -1) * section.fw[c], section.Mh[impact][wind], section.Mcr[impact][wind][c]);
               }
            }

            rptChapter* pChapter = new rptChapter;
            LiftingStabilityReporter().BuildDetailsChapter(&girder, &problem, &results, pChapter, &units, _T("Location"));
            auto html = Html(pChapter);
            CheckCrackingMomentText(html, _T("+fw"), _T("-Mh"));
            if (rc.bWind) CheckCrackingMomentText(html, _T("-fw"), _T("-Mh"));
         }
      }

      TEST_METHOD(CrackingMoment_Hauling)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases()) for (CFType cf : { CFType::Adverse, CFType::Favorable })
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            HaulingStabilityProblem problem;
            BuildProblem(problem, rc);
            BuildTruck(problem);
            problem.SetImpactUsage(HaulingImpact::Both);
            problem.SetSuperelevation(0.06);
            problem.SetVelocity(5.0);
            problem.SetTurningRadius(300.0);
            problem.SetCentrifugalForceType(cf);
            auto results = StabilityEngineer().AnalyzeHauling(&girder, &problem);
            Float64 fr = problem.GetConcrete().GetFlexureFr();
            Float64 cfSign = (cf == CFType::Adverse ? -1 : 1); // the adverse force bends the girder opposite to the wind toward the left
            for (const auto& section : results.vSectionResults) for (int slope = 0; slope < 2; slope++) for (int impact = 0; impact < 3; impact++) for (int wind = 0; wind < 2; wind++)
            {
               for (int c = 0; c < 4; c++)
               {
                  Float64 fLoads = (wind == 0 ? 1 : -1) * section.fw[c];
                  if ((HaulingSlope)slope == HaulingSlope::Superelevation) fLoads += cfSign * section.fcf[c];
                  CheckCrackingMoment(girder, problem.GetAnalysisPoint(section.AnalysisPointIndex)->GetLocation(), rc.bSymmetric, (Corner)c, fr,
                     section.fDirect[slope][impact][c], fLoads, 0.0, section.Mcr[slope][impact][wind][c]);
               }
            }

            rptChapter* pChapter = new rptChapter;
            HaulingStabilityReporter().BuildDetailsChapter(&girder, &problem, &results, pChapter, &units, _T("Location"));
            auto html = Html(pChapter);
            CheckCrackingMomentText(html, _T("+fw"), _T(""));
            if (cf == CFType::Adverse) CheckCrackingMomentText(html, _T("+fw-fcf"), _T(""));
            else CheckCrackingMomentText(html, _T("+fw+fcf"), _T(""));
         }
      }

      TEST_METHOD(CrackingMoment_OneEndSeated)
      {
         WBFL::Units::IndirectMeasure units;
         for (const auto& rc : ReportCases())
         {
            Girder girder;
            BuildGirder(girder, rc.bSymmetric);
            OneEndSeatedStabilityProblem problem;
            BuildProblem(problem, rc);
            BuildTruck(problem);
            auto results = StabilityEngineer().AnalyzeOneEndSeated(&girder, &problem);
            Float64 fr = problem.GetConcrete().GetFlexureFr();
            for (const auto& section : results.vSectionResults) for (int impact = 0; impact < 3; impact++) for (int wind = 0; wind < 2; wind++)
            {
               for (int c = 0; c < 4; c++)
               {
                  CheckCrackingMoment(girder, problem.GetAnalysisPoint(section.AnalysisPointIndex)->GetLocation(), rc.bSymmetric, (Corner)c, fr,
                     section.fDirect[impact][c], (wind == 0 ? 1 : -1) * section.fw[c], 0.0, section.Mcr[impact][wind][c]);
               }
            }

            rptChapter* pChapter = new rptChapter;
            OneEndSeatedStabilityReporter().BuildDetailsChapter(&girder, &problem, &results, pChapter, &units, _T("Location"));
            CheckCrackingMomentText(Html(pChapter), _T("+fw"), _T(""));
         }
      }
   };
}
