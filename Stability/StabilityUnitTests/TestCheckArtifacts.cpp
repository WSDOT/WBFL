#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

// Tests for the stress and cracking checks of the check artifacts

namespace StabilityUnitTests
{
   // every stress in the section is f
   static LiftingSectionResult UniformLiftingSection(Float64 f)
   {
      LiftingSectionResult section;
      for (int i = 0; i < 3; i++) for (int c = 0; c < 4; c++)
      {
         section.fDirect[i][c] = f;
         for (int w = 0; w < 2; w++) section.f[i][w][c] = f;
      }
      return section;
   }

   static LiftingCriteria LiftingTestCriteria()
   {
      auto limit = std::make_shared<CCLiftingTensionStressLimit>();
      limit->AllowableTension = 2.0;
      limit->AllowableTensionWithRebar = 2.0;
      LiftingCriteria criteria;
      criteria.MinFScr = 1.0;
      criteria.MinFSf = 1.5;
      criteria.AllowableCompression_GlobalStress = -10.0;
      criteria.AllowableCompression_PeakStress = -10.0;
      criteria.TensionStressLimit = limit;
      return criteria;
   }

   // every stress in the section is f
   static HaulingSectionResult UniformHaulingSection(Float64 f)
   {
      HaulingSectionResult section;
      for (int s = 0; s < 2; s++) for (int i = 0; i < 3; i++) for (int c = 0; c < 4; c++)
      {
         section.fDirect[s][i][c] = f;
         for (int w = 0; w < 2; w++) section.f[s][i][w][c] = f;
      }
      return section;
   }

   static HaulingCriteria HaulingTestCriteria()
   {
      auto limit = std::make_shared<CCHaulingTensionStressLimit>();
      limit->AllowableTension = { 2.0, 2.0 };
      limit->AllowableTensionWithRebar = { 2.0, 2.0 };
      HaulingCriteria criteria;
      criteria.MinFScr = 1.0;
      criteria.MinFSf = 1.5;
      criteria.AllowableCompression_GlobalStress = -10.0;
      criteria.AllowableCompression_PeakStress = -10.0;
      criteria.TensionStressLimit = limit;
      return criteria;
   }

   // every stress in the section is f
   static OneEndSeatedSectionResult UniformOneEndSeatedSection(Float64 f)
   {
      OneEndSeatedSectionResult section;
      for (int i = 0; i < 3; i++) for (int c = 0; c < 4; c++)
      {
         section.fDirect[i][c] = f;
         for (int w = 0; w < 2; w++) section.f[i][w][c] = f;
      }
      return section;
   }

   static OneEndSeatedCriteria OneEndSeatedTestCriteria()
   {
      auto limit = std::make_shared<CCOneEndSeatedTensionStressLimit>();
      limit->AllowableTension = 2.0;
      limit->AllowableTensionWithRebar = 2.0;
      OneEndSeatedCriteria criteria;
      criteria.MinFScr = 1.0;
      criteria.MinFSf = 1.5;
      criteria.AllowableCompression_GlobalStress = -10.0;
      criteria.AllowableCompression_PeakStress = -10.0;
      criteria.TensionStressLimit = limit;
      return criteria;
   }

   TEST_CLASS(TestCheckArtifacts)
   {
   public:
      // A negative strength would mean that no strength works
      TEST_METHOD(RequiredStrengthForCompression_NothingInCompression_IsZero)
      {
         auto check = [](auto results, auto criteria, auto artifact, auto setStress, auto required)
         {
            criteria.CompressionCoefficient_GlobalStress = 0.5;
            criteria.CompressionCoefficient_PeakStress = 0.5;
            for (auto [stress, expected] : { std::pair(0.1, 0.0), std::pair(0.0, 0.0), std::pair(-4.0, 8.0) })
            {
               setStress(results, stress);
               artifact.Init(results, criteria);
               Assert::AreEqual(expected, required(artifact));
            }
         };
         auto set = [](auto& r, Float64 f) { r.MinDirectStress = r.MinStress = f; };
         auto get = [](const auto& a) { return a.RequiredFcCompression(); };
         check(LiftingResults(), LiftingTestCriteria(), LiftingCheckArtifact(), set, get);
         check(OneEndSeatedResults(), OneEndSeatedTestCriteria(), OneEndSeatedCheckArtifact(), set, get);
         check(HaulingResults(), HaulingTestCriteria(), HaulingCheckArtifact(), [](auto& r, Float64 f) { r.MinDirectStress[1] = r.MinStress[1] = f; },
            [](const auto& a) { return a.RequiredFcCompression(HaulingSlope::Superelevation); });
      }

      TEST_METHOD(Lifting_StressEqualToLimit_Passes)
      {
         LiftingResults results;
         results.vSectionResults.push_back(UniformLiftingSection(-10.0));
         results.MinStress = -10.0;
         results.MinDirectStress = -10.0;
         LiftingCheckArtifact compression(results, LiftingTestCriteria());
         const auto& section = compression.GetLiftingResults().vSectionResults.front();
         Assert::IsTrue(compression.PassedCompressionCheck());
         Assert::IsTrue(compression.PassedDirectCompressionCheck());
         Assert::IsTrue(compression.GetControllingPeakCompressionCase(section).bPassed);
         Assert::IsTrue(compression.GetControllingGlobalCompressionCase(section).bPassed);

         results.vSectionResults.front() = UniformLiftingSection(2.0);
         LiftingCheckArtifact tension(results, LiftingTestCriteria());
         Assert::IsTrue(tension.PassedTensionCheck());
         Assert::IsTrue(tension.PassedDirectTensionCheck());
         Assert::IsTrue(tension.GetControllingTensionCase(tension.GetLiftingResults().vSectionResults.front()).bPassed);

         results.vSectionResults.front() = UniformLiftingSection(2.1);
         LiftingCheckArtifact over(results, LiftingTestCriteria());
         Assert::IsFalse(over.PassedTensionCheck());
         Assert::IsFalse(over.PassedDirectTensionCheck());
         Assert::IsFalse(over.GetControllingTensionCase(over.GetLiftingResults().vSectionResults.front()).bPassed);
      }

      TEST_METHOD(Lifting_ControllingCompression_IgnoresTensionCases)
      {
         // no impact is in compression (C/D = 2), the other impact cases are in tension (C/D < 0) and can't control
         auto section = UniformLiftingSection(1.0);
         for (int c = 0; c < 4; c++)
         {
            section.fDirect[+ImpactDirection::NoImpact][c] = -5.0;
            section.f[+ImpactDirection::NoImpact][+WindDirection::Left][c] = -5.0;
         }
         LiftingCheckArtifact artifact(LiftingResults(), LiftingTestCriteria());
         auto global = artifact.GetControllingGlobalCompressionCase(section);
         Assert::IsTrue(global.impact == ImpactDirection::NoImpact);
         Assert::AreEqual(2.0, global.CD, 1.0e-9);
         auto peak = artifact.GetControllingPeakCompressionCase(section);
         Assert::IsTrue(peak.impact == ImpactDirection::NoImpact);
         Assert::IsTrue(peak.wind == WindDirection::Left);
         Assert::AreEqual(2.0, peak.CD, 1.0e-9);
      }

      TEST_METHOD(Lifting_SectionCrackingCheck)
      {
         LiftingCheckArtifact artifact(LiftingResults(), LiftingTestCriteria());
         LiftingSectionResult section;
         section.FScrMin = 1.0;
         Assert::IsFalse(artifact.PassedCrackingCheck(section));
         section.FScrMin = 1.1;
         Assert::IsTrue(artifact.PassedCrackingCheck(section));
      }

      TEST_METHOD(Hauling_StressEqualToLimit_Passes)
      {
         HaulingResults results;
         results.vSectionResults.push_back(UniformHaulingSection(-10.0));
         results.MinStress[+HaulingSlope::CrownSlope] = -10.0;
         results.MinDirectStress[+HaulingSlope::CrownSlope] = -10.0;
         HaulingCheckArtifact compression(results, HaulingTestCriteria());
         const auto& section = compression.GetHaulingResults().vSectionResults.front();
         Assert::IsTrue(compression.PassedCompressionCheck(HaulingSlope::CrownSlope));
         Assert::IsTrue(compression.PassedDirectCompressionCheck(HaulingSlope::CrownSlope));
         Assert::IsTrue(compression.GetControllingPeakCompressionCase(HaulingSlope::CrownSlope, section).bPassed);
         Assert::IsTrue(compression.GetControllingGlobalCompressionCase(HaulingSlope::CrownSlope, section).bPassed);

         results.vSectionResults.front() = UniformHaulingSection(2.0);
         HaulingCheckArtifact tension(results, HaulingTestCriteria());
         Assert::IsTrue(tension.PassedTensionCheck(HaulingSlope::CrownSlope));
         Assert::IsTrue(tension.PassedDirectTensionCheck(HaulingSlope::CrownSlope));
         Assert::IsTrue(tension.GetControllingTensionCase(HaulingSlope::CrownSlope, tension.GetHaulingResults().vSectionResults.front()).bPassed);

         results.vSectionResults.front() = UniformHaulingSection(2.1);
         HaulingCheckArtifact over(results, HaulingTestCriteria());
         Assert::IsFalse(over.PassedTensionCheck(HaulingSlope::CrownSlope));
         Assert::IsFalse(over.PassedDirectTensionCheck(HaulingSlope::CrownSlope));
         Assert::IsFalse(over.GetControllingTensionCase(HaulingSlope::CrownSlope, over.GetHaulingResults().vSectionResults.front()).bPassed);
      }

      TEST_METHOD(Hauling_ControllingCompression_IgnoresTensionCases)
      {
         // no impact is in compression (C/D = 2), the other impact cases are in tension (C/D < 0) and can't control
         auto section = UniformHaulingSection(1.0);
         for (int c = 0; c < 4; c++)
         {
            section.fDirect[+HaulingSlope::CrownSlope][+ImpactDirection::NoImpact][c] = -5.0;
            section.f[+HaulingSlope::CrownSlope][+ImpactDirection::NoImpact][+WindDirection::Left][c] = -5.0;
         }
         HaulingCheckArtifact artifact(HaulingResults(), HaulingTestCriteria());
         auto global = artifact.GetControllingGlobalCompressionCase(HaulingSlope::CrownSlope, section);
         Assert::IsTrue(global.impact == ImpactDirection::NoImpact);
         Assert::AreEqual(2.0, global.CD, 1.0e-9);
         auto peak = artifact.GetControllingPeakCompressionCase(HaulingSlope::CrownSlope, section);
         Assert::IsTrue(peak.impact == ImpactDirection::NoImpact);
         Assert::IsTrue(peak.wind == WindDirection::Left);
         Assert::AreEqual(2.0, peak.CD, 1.0e-9);
      }

      TEST_METHOD(Hauling_SectionCrackingCheck)
      {
         HaulingCheckArtifact artifact(HaulingResults(), HaulingTestCriteria());
         HaulingSectionResult section;
         section.FScrMin[+HaulingSlope::CrownSlope] = 1.0;
         Assert::IsFalse(artifact.PassedCrackingCheck(HaulingSlope::CrownSlope, section));
         section.FScrMin[+HaulingSlope::CrownSlope] = 1.1;
         Assert::IsTrue(artifact.PassedCrackingCheck(HaulingSlope::CrownSlope, section));
      }

      TEST_METHOD(OneEndSeated_StressEqualToLimit_Passes)
      {
         OneEndSeatedResults results;
         results.vSectionResults.push_back(UniformOneEndSeatedSection(-10.0));
         results.MinStress = -10.0;
         results.MinDirectStress = -10.0;
         OneEndSeatedCheckArtifact compression(results, OneEndSeatedTestCriteria());
         const auto& section = compression.GetOneEndSeatedResults().vSectionResults.front();
         Assert::IsTrue(compression.PassedCompressionCheck());
         Assert::IsTrue(compression.PassedDirectCompressionCheck());
         Assert::IsTrue(compression.GetControllingPeakCompressionCase(section).bPassed);
         Assert::IsTrue(compression.GetControllingGlobalCompressionCase(section).bPassed);

         results.vSectionResults.front() = UniformOneEndSeatedSection(2.0);
         OneEndSeatedCheckArtifact tension(results, OneEndSeatedTestCriteria());
         Assert::IsTrue(tension.PassedTensionCheck());
         Assert::IsTrue(tension.PassedDirectTensionCheck());
         Assert::IsTrue(tension.GetControllingTensionCase(tension.GetOneEndSeatedResults().vSectionResults.front()).bPassed);

         results.vSectionResults.front() = UniformOneEndSeatedSection(2.1);
         OneEndSeatedCheckArtifact over(results, OneEndSeatedTestCriteria());
         Assert::IsFalse(over.PassedTensionCheck());
         Assert::IsFalse(over.PassedDirectTensionCheck());
         Assert::IsFalse(over.GetControllingTensionCase(over.GetOneEndSeatedResults().vSectionResults.front()).bPassed);
      }

      TEST_METHOD(OneEndSeated_ControllingCompression_IgnoresTensionCases)
      {
         // no impact is in compression (C/D = 2), the other impact cases are in tension (C/D < 0) and can't control
         auto section = UniformOneEndSeatedSection(1.0);
         for (int c = 0; c < 4; c++)
         {
            section.fDirect[+ImpactDirection::NoImpact][c] = -5.0;
            section.f[+ImpactDirection::NoImpact][+WindDirection::Left][c] = -5.0;
         }
         OneEndSeatedCheckArtifact artifact(OneEndSeatedResults(), OneEndSeatedTestCriteria());
         auto global = artifact.GetControllingGlobalCompressionCase(section);
         Assert::IsTrue(global.impact == ImpactDirection::NoImpact);
         Assert::AreEqual(2.0, global.CD, 1.0e-9);
         auto peak = artifact.GetControllingPeakCompressionCase(section);
         Assert::IsTrue(peak.impact == ImpactDirection::NoImpact);
         Assert::IsTrue(peak.wind == WindDirection::Left);
         Assert::AreEqual(2.0, peak.CD, 1.0e-9);
      }

      TEST_METHOD(OneEndSeated_SectionCrackingCheck)
      {
         OneEndSeatedCheckArtifact artifact(OneEndSeatedResults(), OneEndSeatedTestCriteria());
         OneEndSeatedSectionResult section;
         section.FScrMin = 1.0;
         Assert::IsFalse(artifact.PassedCrackingCheck(section));
         section.FScrMin = 1.1;
         Assert::IsTrue(artifact.PassedCrackingCheck(section));
      }

      TEST_METHOD(RequiredConcreteStrengthForTension)
      {
         auto set = [](auto& limit, auto& coefficient, auto& withRebar) { limit.Lambda = 1.0; coefficient = 2.0; withRebar = 4.0; };
         auto l = std::make_shared<CCLiftingTensionStressLimit>();
         set(*l, l->TensionCoefficient, l->TensionCoefficientWithRebar);
         LiftingResults lr;
         lr.MaxStress = 4.0;
         lr.vSectionResults.emplace_back().f[0][0][0] = 4.0; // without reinforcement
         auto lc = LiftingTestCriteria();
         lc.TensionStressLimit = l;
         LiftingCheckArtifact lifting;
         lifting.Init(lr, lc);
         Assert::AreEqual(4.0, lifting.RequiredFcTensionWithoutRebar());
         Assert::AreEqual(1.0, lifting.RequiredFcTensionWithRebar());
         Assert::AreEqual(4.0, lifting.RequiredFcTension());
         Assert::AreEqual(4.0, lifting.RequiredFc());
         lr.MinStress = -100.0; // compression governs
         lifting.Init(lr, lc);
         Assert::IsTrue(4.0 < lifting.RequiredFcCompression());
         Assert::AreEqual(lifting.RequiredFcCompression(), lifting.RequiredFc());
         l->bMaxTension = true;
         l->MaxTension = 3.0;
         Assert::AreEqual(-99999.0, lifting.RequiredFc()); // no strength is enough for tension, whatever compression needs

         auto s = std::make_shared<CCOneEndSeatedTensionStressLimit>();
         set(*s, s->TensionCoefficient, s->TensionCoefficientWithRebar);
         OneEndSeatedResults sr;
         sr.MaxStress = 4.0;
         sr.vSectionResults.emplace_back().f[0][0][0] = 4.0; // without reinforcement
         auto sc = OneEndSeatedTestCriteria();
         sc.TensionStressLimit = s;
         OneEndSeatedCheckArtifact seated;
         seated.Init(sr, sc);
         Assert::AreEqual(4.0, seated.RequiredFcTensionWithoutRebar());
         Assert::AreEqual(1.0, seated.RequiredFcTensionWithRebar());
         Assert::AreEqual(4.0, seated.RequiredFcTension());

         const HaulingSlope slope = HaulingSlope::Superelevation;
         auto h = std::make_shared<CCHaulingTensionStressLimit>();
         set(*h, h->TensionCoefficient[+slope], h->TensionCoefficientWithRebar[+slope]);
         HaulingResults hr;
         hr.MaxStress[+slope] = 4.0;
         hr.vSectionResults.emplace_back().f[+slope][0][0][0] = 4.0; // without reinforcement
         auto hc = HaulingTestCriteria();
         hc.TensionStressLimit = h;
         HaulingCheckArtifact hauling;
         hauling.Init(hr, hc);
         Assert::AreEqual(4.0, hauling.RequiredFcTensionWithoutRebar(slope));
         Assert::AreEqual(1.0, hauling.RequiredFcTensionWithRebar(slope));
         Assert::AreEqual(4.0, hauling.RequiredFcTension(slope));
      }

      // PCI CB-02-26, 3.5.1: Eq. 3.5.1-19 requires a factor of safety against rollover of 1.5 for a girder with one end seated.
      // The girder in this test is stable, and rollover is the only check that isn't satisfied.
      TEST_METHOD(OneEndSeated_LowFactorOfSafetyAgainstRollover_Fails)
      {
         OneEndSeatedResults results;
         results.vSectionResults.push_back(UniformOneEndSeatedSection(0.0));
         results.MinFScr = 2.0;
         results.MinFsRollover = 1.6;
         Assert::IsTrue(OneEndSeatedCheckArtifact(results, OneEndSeatedTestCriteria()).Passed());

         results.MinFsRollover = 1.2;
         const OneEndSeatedCheckArtifact artifact(results, OneEndSeatedTestCriteria());
         Assert::IsFalse(artifact.PassedRolloverCheck());
         Assert::IsFalse(artifact.Passed());
      }

      // A girder that doesn't crack can still roll over. The factor of safety is not raised to the one against cracking, as it is for lifting.
      TEST_METHOD(Hauling_LowFactorOfSafetyAgainstRollover_FailsWithoutCracking)
      {
         HaulingResults results;
         for (int s = 0; s < 2; s++)
         {
            results.MinFScr[s] = 5.0;
            results.MinFsRollover[s] = 1.2;
            results.MinStress[s] = results.MinDirectStress[s] = -1.0;
         }
         const HaulingCheckArtifact artifact(results, HaulingTestCriteria());
         for (auto slope : { HaulingSlope::CrownSlope, HaulingSlope::Superelevation })
         {
            Assert::IsTrue(artifact.PassedCrackingCheck(slope));
            Assert::IsFalse(artifact.PassedRolloverCheck(slope));
            Assert::IsFalse(artifact.Passed(slope));
         }
      }

      TEST_METHOD(Unstable_Fails)
      {
         LiftingResults lifting;
         lifting.bIsStable[+ImpactDirection::ImpactDown][+WindDirection::Right] = false;
         Assert::IsFalse(LiftingCheckArtifact(lifting, LiftingTestCriteria()).Passed());
         OneEndSeatedResults seated;
         seated.bRotationalStability[+ImpactDirection::ImpactDown][+WindDirection::Right] = false;
         Assert::IsFalse(OneEndSeatedCheckArtifact(seated, OneEndSeatedTestCriteria()).Passed());
         HaulingResults hauling;
         hauling.bRolloverStability[+HaulingSlope::CrownSlope][+ImpactDirection::ImpactDown][+WindDirection::Right] = false;
         Assert::IsFalse(HaulingCheckArtifact(hauling, HaulingTestCriteria()).Passed(HaulingSlope::CrownSlope));
      }

      TEST_METHOD(Hauling_ConfigurationLimits_CanBeIgnored)
      {
         HaulingResults results;
         for (int s = 0; s < 2; s++)
         {
            results.MinFScr[s] = results.MinFsRollover[s] = 10.0;
            results.MinStress[s] = results.MinDirectStress[s] = -1.0;
         }
         results.Ls = 10.0;
         results.Lr = 1.0;
         results.Wg = 100.0;
         auto criteria = HaulingTestCriteria();
         criteria.MaxClearSpan = 10.0;
         criteria.MaxLeadingOverhang = 1.0;
         criteria.MaxGirderWeight = 100.0;
         Assert::IsTrue(HaulingCheckArtifact(results, criteria).Passed(false));
         criteria.MaxClearSpan = 9.0;
         Assert::IsFalse(HaulingCheckArtifact(results, criteria).Passed(false));
         Assert::IsTrue(HaulingCheckArtifact(results, criteria).Passed(true));
         results.MinDirectStress[0] = -11.0;
         Assert::IsFalse(HaulingCheckArtifact(results, criteria).PassedDirectStressCheck(HaulingSlope::CrownSlope));
         Assert::IsFalse(HaulingCheckArtifact(results, criteria).Passed(true));
      }
   };
}
