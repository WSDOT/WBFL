#include "pch.h"
#include "CppUnitTest.h"
#include <Reporter/ReporterLib.h>
#include <functional>

using namespace WBFL::Reporter;

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Stability;

// Tests for the inputs of the three stability problems and for the tension stress limits

namespace StabilityUnitTests
{
   // every change makes a problem different from a new one, and the same as another with the same change
   template <class P> void CheckEquality(const std::vector<std::function<void(P&)>>& changes)
   {
      for (const auto& change : changes)
      {
         P a, b;
         Assert::IsTrue(a == b);
         change(a);
         Assert::IsTrue(a != b);
         Assert::IsFalse(a == b);
         change(b);
         Assert::IsTrue(a == b);
         Assert::IsFalse(a != b);
      }
   }

   // the inputs the three problems have in common
   template <class P> std::vector<std::function<void(P&)>> CommonChanges()
   {
      return {
         [](P& p) { p.GetConcrete().SetFc(1.0e6); },
         [](P& p) { p.SetRebarYieldStrength(1.0); },
         [](P& p) { p.SetMaxCoverToUseHigherTensionStressLimit(1.0); },
         [](P& p) { p.AddAnalysisPoint(std::make_unique<AnalysisPoint>(1.0)); },
         [](P& p) { p.SetXferLength(1.0, 0.0); },
         [](P& p) { p.AdjustForXferLength(!p.AdjustForXferLength()); },
         [](P& p) { p.SetXferLength(0.0, 1.0); },
         [](P& p) { p.AddFpe(_T("A"), 1.0, 2.0, 3.0, 4.0); },
         [](P& p) { p.SetCamber(1.0); },
         [](P& p) { p.SetCamberMultiplier(3.0); },
         [](P& p) { p.IncludeLateralRollAxisOffset(!p.IncludeLateralRollAxisOffset()); },
         [](P& p) { p.SetLateralCamber(1.0); },
         [](P& p) { p.SetSupportLocations(1.0, 0.0); },
         [](P& p) { p.SetSupportLocations(0.0, 1.0); },
         [](P& p) { p.SetSweepTolerance(1.0); },
         [](P& p) { p.SetSweepGrowth(1.0); },
         [](P& p) { p.SetSupportPlacementTolerance(1.0); },
         [](P& p) { p.SetYRollAxis(1.0); },
         [](P& p) { p.SetImpact(1.0, 0.0); },
         [](P& p) { p.SetImpact(0.0, 1.0); },
         [](P& p) { p.SetWindLoading(WindLoadType::Speed, 1.0); },
         [](P& p) { p.SetWindLoading(WindLoadType::Pressure, 1.0); },
         [](P& p) { p.SetAppurtenanceLoading(1.0, 0.0); },
         [](P& p) { p.SetAppurtenanceLoading(0.0, 1.0); }
      };
   }

   template <class P> void CheckCommonValues()
   {
      P p;
      p.SetRebarYieldStrength(1.0);
      p.SetMaxCoverToUseHigherTensionStressLimit(2.0);
      p.SetXferLength(3.0, 40.0);
      p.SetCamberMultiplier(4.0);
      p.SetLateralCamber(5.0);
      p.SetCamber(6.0);
      p.SetSweepGrowth(7.0);
      Assert::AreEqual(1.0, p.GetRebarYieldStrength());
      Assert::AreEqual(2.0, p.GetMaxCoverToUseHigherTensionStressLimit());
      Assert::AreEqual(3.0, p.GetXferLength());
      Assert::AreEqual(4.0, p.GetCamberMultiplier());
      Assert::AreEqual(5.0, p.GetLateralCamber());
      Assert::AreEqual(6.0, p.GetCamber());
      Assert::AreEqual(7.0, p.GetSweepGrowth());

      p.AddFpe(_T("A"), 0.0, 10.0, 1.0, 2.0);
      p.AddFpe(_T("A"), 40.0, 30.0, 3.0, 4.0);
      p.SetFpe(_T("A"), 1, 40.0, 20.0, 3.0, 4.0);
      Float64 X, Fpe, Xps, Yps;
      p.GetFpe(_T("A"), 1, &X, &Fpe, &Xps, &Yps);
      Assert::AreEqual(40.0, X);
      Assert::AreEqual(20.0, Fpe);
      Assert::AreEqual(3.0, Xps);
      Assert::AreEqual(4.0, Yps);

      // linear between the points, and to zero in the transfer length at both ends
      p.AdjustForXferLength(true);
      p.GetFpe(_T("A"), 20.0, &Fpe, &Xps, &Yps);
      Assert::AreEqual(15.0, Fpe, 1.0e-9);
      Assert::AreEqual(2.0, Xps, 1.0e-9);
      Assert::AreEqual(3.0, Yps, 1.0e-9);
      p.GetFpe(_T("A"), 0.0, &Fpe, &Xps, &Yps);
      Assert::AreEqual(0.0, Fpe, 1.0e-9);
      p.GetFpe(_T("A"), 40.0, &Fpe, &Xps, &Yps);
      Assert::AreEqual(0.0, Fpe, 1.0e-9);

      // between the last two of three points
      p.AdjustForXferLength(false);
      p.AddFpe(_T("A"), 20.0, 10.0, 1.0, 2.0);
      p.GetFpe(_T("A"), 30.0, &Fpe, &Xps, &Yps);
      Assert::AreEqual(15.0, Fpe, 1.0e-9);
      Assert::AreEqual(2.0, Xps, 1.0e-9);
      Assert::AreEqual(3.0, Yps, 1.0e-9);

      p.ClearFpe();
      Assert::IsTrue(p.GetPrestressNames().empty());

      // every value of a prestress force and the location of an analysis point are compared
      for (int i = 0; i < 5; i++)
      {
         P a, b;
         Float64 v[5] = { 1.0, 2.0, 3.0, 4.0, 5.0 };
         for (P* problem : { &a, &b })
         {
            problem->AddFpe(_T("A"), v[0], v[1], v[2], v[3]);
            problem->AddAnalysisPoint(std::make_unique<AnalysisPoint>(v[4]));
            v[i] += 1.0;
         }
         Assert::IsFalse(a == b);
      }
   }

   static const HaulingSectionResult haulingSection;
   static const LiftingSectionResult liftingSection;
   static const OneEndSeatedSectionResult seatedSection;

   const Float64 Never = -99999; // the required strength when no strength is enough

   TEST_CLASS(TestProblemsAndLimits)
   {
   public:
      TEST_METHOD(LiftingProblem)
      {
         using P = LiftingStabilityProblem;
         CheckCommonValues<P>();
         auto changes = CommonChanges<P>();
         changes.push_back([](P& p) { p.SetLiftAngle(1.0); });
         CheckEquality<P>(changes);
      }

      TEST_METHOD(HaulingProblem)
      {
         using P = HaulingStabilityProblem;
         CheckCommonValues<P>();
         auto changes = CommonChanges<P>();
         changes.push_back([](P& p) { p.SetImpactUsage(p.GetImpactUsage() == HaulingImpact::Both ? HaulingImpact::MaxSuper : HaulingImpact::Both); });
         changes.push_back([](P& p) { p.SetRotationalStiffness(1.0); });
         changes.push_back([](P& p) { p.SetSupportWidth(1.0); });
         changes.push_back([](P& p) { p.SetHeightOfRollAxis(1.0); });
         changes.push_back([](P& p) { p.SetSupportSlope(1.0); });
         changes.push_back([](P& p) { p.SetSuperelevation(1.0); });
         changes.push_back([](P& p) { p.SetVelocity(1.0); });
         changes.push_back([](P& p) { p.SetTurningRadius(1.0); });
         changes.push_back([](P& p) { p.SetCentrifugalForceType(p.GetCentrifugalForceType() == CFType::Adverse ? CFType::Favorable : CFType::Adverse); });
         CheckEquality<P>(changes);
      }

      TEST_METHOD(OneEndSeatedProblem)
      {
         using P = OneEndSeatedStabilityProblem;
         CheckCommonValues<P>();
         auto changes = CommonChanges<P>();
         changes.push_back([](P& p) { p.SetSeatedEnd(p.GetSeatedEnd() == GirderSide::Left ? GirderSide::Right : GirderSide::Left); });
         changes.push_back([](P& p) { p.SetRotationalStiffness(1.0); });
         changes.push_back([](P& p) { p.SetSupportWidth(1.0); });
         changes.push_back([](P& p) { p.SetHeightOfRollAxis(1.0); });
         changes.push_back([](P& p) { p.SetSupportSlope(1.0); });
         changes.push_back([](P& p) { p.SetRotationalStiffnessAdjustmentFactor(3.0); });
         changes.push_back([](P& p) { p.SetYRollLiftEnd(1.0); });
         changes.push_back([](P& p) { p.SetLiftPlacementTolerance(1.0); });
         CheckEquality<P>(changes);
      }

      TEST_METHOD(AnalysisPoint_Location)
      {
         AnalysisPoint point;
         Assert::AreEqual(0.0, point.GetLocation());
         point.SetLocation(3.0);
         Assert::AreEqual(3.0, point.GetLocation());
         Assert::AreEqual(3.0, point.Clone()->GetLocation());
         WBFL::Units::IndirectMeasure units;
         Assert::IsTrue(point.AsString(units.SpanLength, 1.0, true) == point.AsString(units.SpanLength, 1.0, false) + _T(" ") + units.SpanLength.UnitOfMeasure.UnitTag());
      }

      TEST_METHOD(LiftingLimits)
      {
         LiftingResults results;
         results.MaxStress = 4.0;
         LiftingCheckArtifact artifact(results, LiftingCriteria());

         CCLiftingTensionStressLimit cc;
         cc.Lambda = 1.0;
         cc.TensionCoefficient = 2.0;
         cc.TensionCoefficientWithRebar = 4.0;
         cc.AllowableTension = 5.0;
         CheckConventional(cc, artifact);
         Assert::AreEqual(5.0, cc.GetTensionLimit(liftingSection, ImpactDirection::NoImpact, WindDirection::Left));

         PCIUHPCLiftingTensionStressLimit pci;
         pci.ffc = 3.0;
         pci.fc28 = 10.0;
         pci.AllowableTension = 5.0;
         Assert::AreEqual(5.0, pci.GetTensionLimit(liftingSection, ImpactDirection::NoImpact, WindDirection::Left));
         CheckUHPC(pci, artifact, 40.0); // (1.5*4/3)^2*10

         UHPCLiftingTensionStressLimit uhpc;
         uhpc.gamma_u = 0.8;
         uhpc.AllowableTension = 5.0;
         Assert::AreEqual(5.0, uhpc.GetTensionLimit(liftingSection, ImpactDirection::NoImpact, WindDirection::Left));
         CheckUHPC(uhpc, artifact, 5.0); // 4/0.8
      }

      TEST_METHOD(OneEndSeatedLimits)
      {
         OneEndSeatedResults results;
         results.MaxStress = 4.0;
         OneEndSeatedCheckArtifact artifact(results, OneEndSeatedCriteria());

         CCOneEndSeatedTensionStressLimit cc;
         cc.Lambda = 1.0;
         cc.TensionCoefficient = 2.0;
         cc.TensionCoefficientWithRebar = 4.0;
         cc.AllowableTension = 5.0;
         CheckConventional(cc, artifact);
         Assert::AreEqual(5.0, cc.GetTensionLimit(seatedSection, ImpactDirection::NoImpact, WindDirection::Left));

         UHPCOneEndSeatedTensionStressLimit uhpc;
         uhpc.ffc = 3.0;
         uhpc.fc28 = 10.0;
         uhpc.AllowableTension = 5.0;
         Assert::AreEqual(5.0, uhpc.GetTensionLimit(seatedSection, ImpactDirection::NoImpact, WindDirection::Left));
         CheckUHPC(uhpc, artifact, 0.0); // the limit doesn't depend on f'c, and 4 < 5
         uhpc.AllowableTension = 4.0;
         CheckUHPC(uhpc, artifact, 0.0); // a stress equal to the limit is OK
         uhpc.AllowableTension = 2.0; // (2/3)ffc
         CheckUHPC(uhpc, artifact, Never);
      }

      TEST_METHOD(HaulingLimits)
      {
         const HaulingSlope slope = HaulingSlope::Superelevation;
         HaulingResults results;
         results.MaxStress[+slope] = 4.0;
         HaulingCheckArtifact artifact(results, HaulingCriteria());

         CCHaulingTensionStressLimit cc;
         cc.Lambda = 1.0;
         cc.TensionCoefficient[+slope] = 2.0;
         cc.TensionCoefficientWithRebar[+slope] = 4.0;
         cc.AllowableTension[+slope] = 5.0;
         Assert::AreEqual(5.0, cc.GetTensionLimit(slope, haulingSection, ImpactDirection::NoImpact, WindDirection::Left));
         Assert::AreEqual(4.0, cc.GetRequiredFcTensionWithoutRebar(slope, &artifact));
         Assert::AreEqual(1.0, cc.GetRequiredFcTensionWithRebar(slope, &artifact));
         Report(slope, cc, artifact);
         cc.bMaxTension[+slope] = true;
         cc.MaxTension[+slope] = 3.0;
         cc.bWithRebarLimit[+slope] = true;
         Assert::AreEqual(Never, cc.GetRequiredFcTensionWithoutRebar(slope, &artifact));
         Report(slope, cc, artifact);

         PCIUHPCHaulingTensionStressLimit pci;
         Assert::AreEqual(0.0, pci.ffc);
         Assert::AreEqual(0.0, pci.fc28);
         pci.ffc = 3.0;
         pci.fc28 = 10.0;
         pci.AllowableTension[+slope] = 5.0;
         Assert::AreEqual(5.0, pci.GetTensionLimit(slope, haulingSection, ImpactDirection::NoImpact, WindDirection::Left));
         // the limit doesn't depend on f'c: 4 < 5, 4 = 4, and 4 > 2
         for (auto [limit, expected] : { std::pair(5.0, 0.0), std::pair(4.0, 0.0), std::pair(2.0, Never) })
         {
            pci.AllowableTension[+slope] = limit;
            Assert::AreEqual(expected, pci.GetRequiredFcTension(slope, &artifact));
            Assert::AreEqual(expected, pci.GetRequiredFcTensionWithoutRebar(slope, &artifact));
            Assert::AreEqual(expected, pci.GetRequiredFcTensionWithRebar(slope, &artifact));
            Report(slope, pci, artifact);
         }

         UHPCHaulingTensionStressLimit uhpc;
         uhpc.gamma_u = 0.8;
         uhpc.AllowableTension[+slope] = 5.0;
         Assert::AreEqual(5.0, uhpc.GetTensionLimit(slope, haulingSection, ImpactDirection::NoImpact, WindDirection::Left));
         Assert::AreEqual(5.0, uhpc.GetRequiredFcTension(slope, &artifact), 1.0e-9);
         Assert::AreEqual(5.0, uhpc.GetRequiredFcTensionWithoutRebar(slope, &artifact), 1.0e-9);
         Assert::AreEqual(5.0, uhpc.GetRequiredFcTensionWithRebar(slope, &artifact), 1.0e-9);
         Report(slope, uhpc, artifact);
      }

      TEST_METHOD(ConventionalLimits_WithSufficientReinforcement)
      {
         LiftingSectionResult lifting;
         OneEndSeatedSectionResult seated;
         HaulingSectionResult hauling;
         CCLiftingTensionStressLimit l;
         CCOneEndSeatedTensionStressLimit s;
         CCHaulingTensionStressLimit h;
         l.AllowableTension = s.AllowableTension = h.AllowableTension[0] = 1.0;
         l.AllowableTensionWithRebar = s.AllowableTensionWithRebar = h.AllowableTensionWithRebar[0] = 2.0;
         auto check = [&](bool bAdequate, Float64 AsRequired, Float64 expected)
         {
            for (auto* p : { &lifting.altTensionRequirements[0][0], &seated.altTensionRequirements[0][0], &hauling.altTensionRequirements[0][0][0] })
            {
               p->bIsAdequateRebar = bAdequate;
               p->AsRequired = AsRequired;
            }
            Assert::AreEqual(expected, l.GetTensionLimit(lifting, ImpactDirection::NoImpact, WindDirection::Left));
            Assert::AreEqual(expected, s.GetTensionLimit(seated, ImpactDirection::NoImpact, WindDirection::Left));
            Assert::AreEqual(expected, h.GetTensionLimit(HaulingSlope::CrownSlope, hauling, ImpactDirection::NoImpact, WindDirection::Left));
         };
         check(true, 1.0, 2.0);
         check(false, 1.0, 1.0);
         check(true, -1.0, 1.0); // all in compression
      }

      // The limits are 2*sqrt(f'c), and 4*sqrt(f'c) if the reinforcement of the section is sufficient. A limit that applies at another section doesn't matter.
      TEST_METHOD(RequiredStrengthForTension_IsForTheLimitThatAppliesAtEachSection)
      {
         CheckRequiredStrength({ { 4.0, true } }, 1.0);
         CheckRequiredStrength({ { 4.0, false } }, 4.0);
         CheckRequiredStrength({ { 4.0, true }, { 1.0, false } }, 1.0); // 1.0 and 0.25
         CheckRequiredStrength({ { 4.0, true }, { 3.0, false } }, 2.25); // 1.0 and 2.25. the section with less stress governs
         CheckRequiredStrength({ { -4.0, false } }, 0.0);
         CheckRequiredStrength({}, 0.0);
      }

      TEST_METHOD(RequiredStrengthForTension_AboveTheUpperLimit)
      {
         constexpr Float64 maxTension = 3.0; // of the limit without reinforcement
         CheckRequiredStrength({ { 4.0, true } }, 1.0, maxTension); // the upper limit doesn't apply
         CheckRequiredStrength({ { 4.0, false } }, Never, maxTension);
         CheckRequiredStrength({ { 4.0, false }, { 8.0, true } }, Never, maxTension); // one section without a solution is enough
         CheckRequiredStrength({ { 3.0, false } }, 2.25, maxTension); // a stress equal to the limit is OK
      }

      TEST_METHOD(UHPCLimits_NoTension_NothingRequired)
      {
         LiftingResults lifting;
         lifting.MaxStress = -4.0;
         UHPCLiftingTensionStressLimit l;
         l.gamma_u = 0.8;
         CheckUHPC(l, LiftingCheckArtifact(lifting, LiftingCriteria()), 0.0);

         HaulingResults hauling;
         hauling.MaxStress[0] = -4.0;
         HaulingCheckArtifact artifact(hauling, HaulingCriteria());
         UHPCHaulingTensionStressLimit h;
         h.gamma_u = 0.8;
         Assert::AreEqual(0.0, h.GetRequiredFcTension(HaulingSlope::CrownSlope, &artifact));
         Report(HaulingSlope::CrownSlope, h, artifact);
      }

      // The required strength is from the square of the stress, so compression must not be taken as tension
      TEST_METHOD(PCIUHPCLimits_NoTension_NothingRequired)
      {
         LiftingResults lifting;
         lifting.MaxStress = -4.0;
         PCIUHPCLiftingTensionStressLimit l;
         l.ffc = 3.0;
         l.fc28 = 10.0;
         CheckUHPC(l, LiftingCheckArtifact(lifting, LiftingCriteria()), 0.0);

         OneEndSeatedResults seated;
         seated.MaxStress = -4.0;
         UHPCOneEndSeatedTensionStressLimit s;
         s.ffc = 3.0;
         s.fc28 = 10.0;
         CheckUHPC(s, OneEndSeatedCheckArtifact(seated, OneEndSeatedCriteria()), 0.0);

         HaulingResults hauling;
         hauling.MaxStress[0] = -4.0;
         HaulingCheckArtifact artifact(hauling, HaulingCriteria());
         PCIUHPCHaulingTensionStressLimit h;
         h.ffc = 3.0;
         h.fc28 = 10.0;
         Assert::AreEqual(0.0, h.GetRequiredFcTension(HaulingSlope::CrownSlope, &artifact));
         Report(HaulingSlope::CrownSlope, h, artifact);
      }

      TEST_METHOD(NewConventionalConcreteLimits_AreZero)
      {
         // the memory isn't zero before the limit is created in it
         auto check = [](auto type)
         {
            using Limit = typename decltype(type)::type;
            alignas(Limit) unsigned char memory[sizeof(Limit)];
            std::fill(std::begin(memory), std::end(memory), static_cast<unsigned char>(0x7F));
            auto* pLimit = new (memory) Limit;
            const bool bZero = pLimit->Lambda == 0 && pLimit->TensionCoefficient == 0 && !pLimit->bMaxTension && pLimit->MaxTension == 0 && pLimit->AllowableTension == 0
               && !pLimit->bWithRebarLimit && pLimit->TensionCoefficientWithRebar == 0 && pLimit->AllowableTensionWithRebar == 0;
            pLimit->~Limit();
            Assert::IsTrue(bZero);
         };
         check(std::type_identity<CCLiftingTensionStressLimit>{});
         check(std::type_identity<CCOneEndSeatedTensionStressLimit>{});
      }

   private:
      struct Section { Float64 Stress; bool bSufficientReinforcement; };

      // The stress is in one corner, for the last case of impact and wind. The other cases are in compression.
      static void CheckRequiredStrength(const std::vector<Section>& sections, Float64 expected, std::optional<Float64> maxTension = std::nullopt)
      {
         const auto set_stress = [](auto& f, auto& requirements, const Section& section)
         {
            for (auto& impact : f) for (auto& wind : impact) for (auto& corner : wind) corner = -1.0;
            for (auto& impact : requirements) for (auto& wind : impact) { wind.bIsAdequateRebar = true; wind.AsRequired = -1; } // all in compression
            f[2][1][3] = section.Stress;
            requirements[2][1].bIsAdequateRebar = section.bSufficientReinforcement;
            requirements[2][1].AsRequired = section.Stress < 0 ? -1.0 : 1.0;
         };

         const auto check = [&](auto limit, auto results, auto criteria, auto artifactType)
         {
            for (const auto& section : sections)
            {
               auto& result = results.vSectionResults.emplace_back();
               set_stress(result.f, result.altTensionRequirements, section);
               results.MaxStress = Max(results.MaxStress, section.Stress);
            }
            limit.Lambda = 1.0;
            limit.TensionCoefficient = 2.0;
            limit.TensionCoefficientWithRebar = 4.0;
            limit.bMaxTension = maxTension.has_value();
            limit.MaxTension = maxTension.value_or(0.0);
            typename decltype(artifactType)::type artifact(results, criteria);
            Assert::AreEqual(expected, limit.GetRequiredFcTension(&artifact), 1.0e-9);
         };
         check(CCLiftingTensionStressLimit(), LiftingResults(), LiftingCriteria(), std::type_identity<LiftingCheckArtifact>());
         check(CCOneEndSeatedTensionStressLimit(), OneEndSeatedResults(), OneEndSeatedCriteria(), std::type_identity<OneEndSeatedCheckArtifact>());

         const HaulingSlope slope = HaulingSlope::Superelevation;
         HaulingResults results;
         for (const auto& section : sections)
         {
            auto& result = results.vSectionResults.emplace_back();
            set_stress(result.f[+slope], result.altTensionRequirements[+slope], section);
            results.MaxStress[+slope] = Max(results.MaxStress[+slope], section.Stress);
            set_stress(result.f[0], result.altTensionRequirements[0], { 100.0, false }); // the other slope doesn't matter
         }
         CCHaulingTensionStressLimit limit;
         limit.Lambda = 1.0;
         limit.TensionCoefficient[+slope] = 2.0;
         limit.TensionCoefficientWithRebar[+slope] = 4.0;
         limit.bMaxTension[+slope] = maxTension.has_value();
         limit.MaxTension[+slope] = maxTension.value_or(0.0);
         HaulingCheckArtifact artifact(results, HaulingCriteria());
         Assert::AreEqual(expected, limit.GetRequiredFcTension(slope, &artifact), 1.0e-9);
      }

      template <class T, class A> static void Report(const T& limit, const A& artifact)
      {
         WBFL::Units::IndirectMeasure units;
         Paragraph limits, strength;
         limit.ReportTensionLimit(&limits, &units);
         limit.ReportRequiredConcreteStrength(&artifact, &strength, &units);
      }

      template <class T, class A> static void Report(HaulingSlope slope, const T& limit, const A& artifact)
      {
         WBFL::Units::IndirectMeasure units;
         Paragraph limits, strength;
         limit.ReportTensionLimit(slope, &limits, &units);
         limit.ReportRequiredConcreteStrength(slope, &artifact, &strength, &units);
      }

      template <class T, class A> static void CheckConventional(T& limit, const A& artifact)
      {
         Assert::AreEqual(4.0, limit.GetRequiredFcTensionWithoutRebar(&artifact)); // (4/2)^2
         Assert::AreEqual(1.0, limit.GetRequiredFcTensionWithRebar(&artifact)); // (4/4)^2
         Report(limit, artifact);

         // more than the upper limit: no strength is enough
         limit.bMaxTension = true;
         limit.MaxTension = 3.0;
         limit.bWithRebarLimit = true;
         Assert::AreEqual(Never, limit.GetRequiredFcTensionWithoutRebar(&artifact));
         Report(limit, artifact);
      }

      template <class T, class A> static void CheckUHPC(const T& limit, const A& artifact, Float64 fc)
      {
         Assert::AreEqual(fc, limit.GetRequiredFcTension(&artifact), 1.0e-9);
         Assert::AreEqual(fc, limit.GetRequiredFcTensionWithoutRebar(&artifact), 1.0e-9);
         Assert::AreEqual(fc, limit.GetRequiredFcTensionWithRebar(&artifact), 1.0e-9);
         Report(limit, artifact);
      }
   };
}
