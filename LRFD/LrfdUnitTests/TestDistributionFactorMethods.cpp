#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

using DF = ILiveLoadDistributionFactor;
using Loc = DF::Location;
using Lanes = DF::NumLoadedLanes;
using Action = RangeOfApplicabilityAction;
using Reason = XRangeOfApplicability::Reason;

// Tests the choice between the equations of LRFD 4.6.2.2, the lever rule and the rigid method, the skew corrections and
// the range of applicability. The expected values come from the equations in the specification, in US units,
// and from hand calculations for the lever rule and the rigid method.
namespace LrfdUnitTests
{
   namespace
   {
      constexpr Loc Int = Loc::IntGirder;
      constexpr Loc Ext = Loc::ExtGirder;
      constexpr Lanes One = Lanes::One;
      constexpr Lanes Two = Lanes::TwoOrMore;

      Float64 Feet(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::Feet); }
      Float64 Inch(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::Inch); }
      Float64 Inch4(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::Inch4); }
      Float64 Degree(Float64 v) { return WBFL::Units::ConvertToSysUnits(v, WBFL::Units::Measure::Degree); }
      Float64 Tan(Float64 degrees) { return tan(Degree(degrees)); }

      // Lever rule for the exterior girder, with the hinge at the first interior girder.
      // The first wheel line is 2 ft from the curb, the wheel lines are 6 ft apart and the lanes are 12 ft wide.
      Float64 ExtLever(Float64 S, Float64 de, bool bOneLane, IndexType Nl, bool bNoSingleLaneFactor = false)
      {
         const Float64 m[] = { 0.0, bNoSingleLaneFactor ? 1.0 : 1.2, 1.0, 0.85, 0.65 };
         Float64 g = 0;
         for (IndexType n = (bOneLane ? 1 : 2); n <= (bOneLane ? 1 : Nl); n++)
         {
            Float64 sum = 0;
            IndexType used = 0;
            for (IndexType i = 0; i < n; i++)
            {
               const Float64 left = S + de - 2 - 12.0 * i;
               if (0 < left) { sum += left; used++; }
               if (0 < left - 6) sum += left - 6;
            }
            g = max(g, m[used] * sum / (2 * S));
         }
         return g;
      }

      // Lever rule for an interior girder with one lane: one wheel line over the girder and the other 6 ft away
      Float64 IntLever1(Float64 S) { return 1.2 * (S + (S - 6)) / (2 * S); }

      // S = 8 ft, two lanes: wheel lines at the girder, 6 ft to one side and 4 ft to the other: (8 + 2 + 4)/(2*8)
      constexpr Float64 IntLever2_8ft = 0.875;

      // S = 20 ft, two lanes: wheel lines at the girder, 6 ft to one side, 4 ft and 10 ft to the other: (20 + 14 + 16 + 10)/(2*20).
      // A third lane adds 8 ft and 2 ft, but (70/40)*0.85 is less.
      constexpr Float64 IntLever2_20ft = 1.5;

      void Check(Float64 mg, WBFL::System::FlagSet<DFMethod> method, const DF::DFResult& g)
      {
         Assert::AreEqual(mg, g.mg, 1.0e-6);
         Assert::AreEqual((int)method.ToInteger(), (int)g.ControllingMethod.ToInteger());
      }

      void CheckNotApplicable(Reason reason, const DF& df, Loc loc = Loc::IntGirder)
      {
         try
         {
            df.MomentDF(loc, Lanes::One, LimitState::StrengthI);
         }
         catch (const XRangeOfApplicability& e)
         {
            Assert::AreEqual((int)reason, (int)e.GetReasonCode());
            Assert::IsFalse(e.GetReasonText().empty());
            return;
         }
         Assert::Fail(_T("XRangeOfApplicability wasn't thrown"));
      }

      DF::DFResult M(const DF& df, Loc loc, Lanes lanes, LimitState ls = LimitState::StrengthI) { return df.MomentDFEx(loc, lanes, ls); }
      DF::DFResult V(const DF& df, Loc loc, Lanes lanes, LimitState ls = LimitState::StrengthI) { return df.ShearDFEx(loc, lanes, ls); }

      // The input for all the methods, in feet, inches and degrees
      struct Bridge
      {
         Action action = Action::Enforce;
         GirderIndexType gdr = 1;
         GirderIndexType Nb = 5;
         Uint32 Nl = 3;
         Float64 S = 8, L = 100, leftDe = 2, rightDe = 2;
         Float64 leftOverhang = 2, rightOverhang = 2; // to the curb
         Float64 slabOverhang = 5;
         Float64 ts = 7.5, Kg = 2.0e6; // types a, e, k, i, j
         Float64 d = 50;
         bool bXFrames = false;
         Float64 W = 32, I = 200000, J = 300000, b = 48, nu = 0.2; // types f, g, h
         Float64 skew1 = 0, skew2 = 0;
         bool bSkewMoment = false, bSkewShear = false;
         std::vector<Float64> spacings; // if different from S

         std::vector<Float64> Spacings() const
         {
            std::vector<Float64> v(spacings.empty() ? std::vector<Float64>(Nb - 1, S) : spacings);
            for (auto& s : v) s = Feet(s);
            return v;
         }

         template <class T> T Finish(T df) const { df.SetRangeOfApplicability(action, 0); return df; }

         LldfTypeAEKIJ AEKIJ() const { return Finish(LldfTypeAEKIJ(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(leftDe), Feet(rightDe), Feet(L), Inch(ts), 1.0, Inch4(Kg), 0, 0, Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         LldfTypeAEK AEK() const { return Finish(LldfTypeAEK(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(L), Inch(ts), 1.0, Inch4(Kg), 0, 0, bXFrames, Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         WsdotLldfTypeAEK WsdotAEK() const { return Finish(WsdotLldfTypeAEK(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(L), Inch(ts), 1.0, Inch4(Kg), 0, 0, Feet(slabOverhang), Feet(slabOverhang), bXFrames, Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear, 0.5)); }
         LldfTypeBC BC() const { return Finish(LldfTypeBC(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Inch(d), Feet(L), Feet(leftDe), Feet(rightDe), Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         WsdotLldfTypeBC WsdotBC() const { return Finish(WsdotLldfTypeBC(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Inch(d), Feet(L), Feet(leftDe), Feet(rightDe), Feet(slabOverhang), Feet(slabOverhang), Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         TxDotLldfTypeBC TxDotBC(Float64 roadway) const { return Finish(TxDotLldfTypeBC(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Inch(d), Feet(L), Feet(leftDe), Feet(rightDe), Feet(roadway), Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         template <class T> T GF() const { return Finish(T(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(L), Feet(W), Inch4(I), Inch4(J), Inch(b), Inch(d), Feet(leftDe), Feet(rightDe), nu, Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         template <class T> T TxDotGF() const { return Finish(T(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(L), Feet(W), Inch4(I), Inch4(J), Inch(b), Inch(d), Feet(leftDe), Feet(rightDe), nu, Degree(skew1), Degree(skew2))); }
         LldfTypeHIJ HIJ() const { return Finish(LldfTypeHIJ(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(L), Feet(W), Inch4(I), Inch4(J), nu, Feet(leftDe), Feet(rightDe), Degree(skew1), Degree(skew2), bSkewMoment, bSkewShear)); }
         TxdotLldfMultiWeb MultiWeb(Float64 K) const { return Finish(TxdotLldfMultiWeb(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Feet(W), Feet(L), K, Degree(skew1), Degree(skew2))); }
         TxdotLldfSpreadSlab SpreadSlab() const { return Finish(TxdotLldfSpreadSlab(gdr, Feet(S), Spacings(), Feet(leftOverhang), Feet(rightOverhang), Nl, Feet(12), Inch(d), Feet(L), Inch(ts), Degree(skew1), Degree(skew2))); }

         void Skew(Float64 angle) { skew1 = skew2 = angle; bSkewMoment = bSkewShear = true; }

         // Equations
         Float64 AEK_M1() const { return 0.06 + pow(S / 14, 0.4) * pow(S / L, 0.3) * pow(Kg / (12 * L * pow(ts, 3)), 0.1); }
         Float64 AEK_M2() const { return 0.075 + pow(S / 9.5, 0.6) * pow(S / L, 0.2) * pow(Kg / (12 * L * pow(ts, 3)), 0.1); }
         Float64 AEK_V1() const { return 0.36 + S / 25; }
         Float64 AEK_V2() const { return 0.2 + S / 12 - pow(S / 35, 2); }
         Float64 AEK_MomentSkew() const { return 1 - 0.25 * pow(Kg / (12 * L * pow(ts, 3)), 0.25) * sqrt(S / L) * pow(Tan(skew1), 1.5); }
         Float64 AEK_ShearSkew() const { return 1 + 0.2 * pow(12 * L * pow(ts, 3) / Kg, 0.3) * Tan(skew1); }
         Float64 BC_M1() const { return pow(S / 3, 0.35) * pow(S * d / (12 * L * L), 0.25); }
         Float64 BC_M2() const { return pow(S / 6.3, 0.6) * pow(S * d / (12 * L * L), 0.125); }
         Float64 BC_V1() const { return pow(S / 10, 0.6) * pow(d / (12 * L), 0.1); }
         Float64 BC_V2() const { return pow(S / 7.4, 0.8) * pow(d / (12 * L), 0.1); }
         Float64 BC_ShearSkew() const { return 1 + sqrt(L * d / 12) / (6 * S) * Tan(skew1); }
         Float64 MomentSkew() const { return min(1.05 - 0.25 * Tan(skew1), 1.0); }
         Float64 G_M() const
         {
            const Float64 K = sqrt((1 + nu) * I / J);
            const Float64 C = min(K, K * W / L);
            return S / (C <= 5 ? 11.5 - Nl + 1.4 * Nl * pow(1 - 0.2 * C, 2) : 11.5 - Nl);
         }
         Float64 F_k() const { return max(2.5 * pow((Float64)Nb, -0.2), 1.5); }
         Float64 F_M1() const { return F_k() * sqrt(b / (33.3 * L)) * pow(I / J, 0.25); }
         Float64 F_M2() const { return F_k() * pow(b / 305, 0.6) * pow(b / (12 * L), 0.2) * pow(I / J, 0.06); }
         Float64 FG_V1() const { return pow(b / (130 * L), 0.15) * pow(I / J, 0.05); }
         Float64 FG_V2() const { return pow(b / 156, 0.4) * pow(b / (12 * L), 0.1) * pow(I / J, 0.05) * max(b / 48, 1.0); }
         Float64 FG_ShearSkew() const { return 1 + 12 * L / (90 * d) * sqrt(Tan(skew1)); }
      };

      // 4 ft wide adjacent beams
      Bridge AdjacentBeams()
      {
         Bridge b;
         b.Nb = 8; b.S = 4; b.L = 80; b.d = 30; b.leftDe = b.rightDe = b.leftOverhang = b.rightOverhang = 1; b.Nl = 2;
         return b;
      }

      Bridge SpreadSlabBeams()
      {
         Bridge b;
         b.S = 7.5; b.L = 40; b.d = 15; b.ts = 8; b.leftOverhang = b.rightOverhang = 3.75;
         return b;
      }
   }

   TEST_CLASS(TestDistributionFactorMethods)
   {
      BDSAutoVersion m_AutoVersion;

   public:
      TEST_METHOD_INITIALIZE(Initialize)
      {
         BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
         BDSManager::SetUnits(BDSManager::Units::US);
      }

      TEST_METHOD(DefaultIsToEnforceTheRange)
      {
         LldfTypeHIJ df(0, 1.0, { 1.0, 1.0, 1.0 }, 0.0, 0.0, 1, 3.6, 20.0, 4.0, 1.0, 1.0, 0.2, 0.0, 0.0, 0.0, 0.0, false, false);
         Assert::IsTrue(df.GetRangeOfApplicabilityAction() == Action::Enforce);
      }

      TEST_METHOD(SideOfTheBridge)
      {
         // different curb overhangs: each exterior girder uses the overhang on its own side
         Bridge b;
         b.action = Action::IgnoreUseLeverRule;
         b.leftOverhang = b.leftDe = 1; b.rightOverhang = b.rightDe = 3;
         for (GirderIndexType Nb : { 2, 3, 4, 5 })
         {
            b.Nb = Nb;
            b.gdr = 0;
            Check(ExtLever(8, 1, true, 3), DFMethod::LeverRule, M(b.AEKIJ(), Ext, One));
            b.gdr = Nb - 1;
            Check(ExtLever(8, 3, true, 3), DFMethod::LeverRule, M(b.AEKIJ(), Ext, One));
         }
      }

      TEST_METHOD(RigidMethodUnequalSpacing)
      {
         // Spacings 6, 8, 10 ft from left to right, seen from the right: 10, 8, 6 ft. No overhang.
         // Girders at 0, 10, 18, 24 from the right girder: cg = 13, x^2 = 169 + 9 + 25 + 121 = 324, truck at 5 ft: e = 8
         LiveLoadDistributionFactorMixin mixin;
         const std::vector<Float64> spacings{ Feet(6), Feet(8), Feet(10) };
         auto right = mixin.DistributeByRigidMethod(DF::DfSide::RightSide, spacings, 0, 0, Feet(12), 1, 1, false);
         Assert::AreEqual(1.0 / 4 + 13.0 * 8 / 324, right.mg, 1.0e-6);
         Assert::AreEqual(Feet(13), right.Xext, 1.0e-6);

         // from the left: 0, 6, 14, 24: cg = 11, x^2 = 121 + 25 + 9 + 169 = 324, e = 6
         auto left = mixin.DistributeByRigidMethod(DF::DfSide::LeftSide, spacings, 0, 0, Feet(12), 1, 1, false);
         Assert::AreEqual(1.0 / 4 + 11.0 * 6 / 324, left.mg, 1.0e-6);
      }

      TEST_METHOD(SingleGirder)
      {
         // the girder carries all the lanes, the number of loaded lanes that gives the most controls
         LiveLoadDistributionFactorMixin mixin;
         Assert::AreEqual(1.2, mixin.DistributeByLeverRule(0, {}, 1, 1, 12, 1, true).mg, 1.0e-6);
         Assert::AreEqual(2.0, mixin.DistributeByLeverRule(0, {}, 1, 1, 12, 2, true).mg, 1.0e-6);
         auto g = mixin.DistributeByLeverRule(0, {}, 1, 1, 12, 4, true); // 2*1.0, 3*0.85, 4*0.65
         Assert::AreEqual(2.6, g.mg, 1.0e-6);
         Assert::AreEqual((IndexType)4, g.nLanesUsed);
         g = mixin.DistributeByLeverRule(0, {}, 1, 1, 12, 3, false);
         Assert::AreEqual(3.0, g.mg, 1.0e-6);
         Assert::AreEqual(1.0, g.m, 1.0e-6);
      }

      // The fatigue load is a single truck, LRFD 3.6.1.4.3b. There isn't a fatigue factor for two or more loaded lanes.
      TEST_METHOD(FatigueWithTwoOrMoreLanes_Precondition)
      {
         using WBFL::System::ExpectThrow;
         using WBFL::System::XProgrammingError;
         const auto df = Bridge().AEKIJ();
         for (auto ls : { LimitState::FatigueI, LimitState::FatigueII })
         {
            for (auto loc : { Int, Ext })
            {
               ExpectThrow<XProgrammingError>([&] { df.MomentDFEx(loc, Two, ls); });
               ExpectThrow<XProgrammingError>([&] { df.ShearDFEx(loc, Two, ls); });
               ExpectThrow<XProgrammingError>([&] { df.ReactionDFEx(loc, Two, ls); });

               Assert::IsTrue(0 < df.MomentDF(loc, One, ls));
               Assert::IsTrue(0 < df.ShearDF(loc, One, ls));
               Assert::IsTrue(0 < df.ReactionDF(loc, One, ls));
            }
         }
      }

      TEST_METHOD(MultiplePresenceFactorOfTheResult)
      {
         Bridge b;
         Assert::AreEqual(1.2, M(b.AEKIJ(), Int, One).GetMultiplePresenceFactor(), 1.0e-6);
         Assert::AreEqual(1.0, M(b.AEKIJ(), Int, Two).GetMultiplePresenceFactor(), 1.0e-6);
         Assert::AreEqual(1.0, V(b.AEKIJ(), Int, Two).GetMultiplePresenceFactor(), 1.0e-6);
         Assert::AreEqual(1.0, M(b.BC(), Int, Two).GetMultiplePresenceFactor(), 1.0e-6);
         Assert::AreEqual(1.2, M(b.AEKIJ(), Ext, One).GetMultiplePresenceFactor(), 1.0e-6);
         b.bXFrames = true;
         Assert::AreEqual(1.0, M(b.AEK(), Ext, Two).GetMultiplePresenceFactor(), 1.0e-6); // rigid method
         b.action = Action::Ignore; b.Nb = 2; b.Nl = 3;
         Assert::AreEqual(0.85, M(b.TxDotBC(30), Ext, Two).GetMultiplePresenceFactor(), 1.0e-6); // lanes/beams
         Assert::AreEqual(1.2, M(b.MultiWeb(2.2), Int, One).GetMultiplePresenceFactor(), 1.0e-6); // S/10
      }

      TEST_METHOD(TypeAEKIJ_RangeOfApplicability)
      {
         struct { Reason reason; Loc loc; void (*change)(Bridge&); } cases[] =
         {
            { Reason::Spacing,        Int, [](Bridge& b) { b.S = 3; } },
            { Reason::SlabDepth,      Int, [](Bridge& b) { b.ts = 4; } },
            { Reason::SlabDepth,      Ext, [](Bridge& b) { b.ts = 13; } },
            { Reason::SpanLength,     Int, [](Bridge& b) { b.L = 250; } },
            { Reason::LongStiffness,  Int, [](Bridge& b) { b.Kg = 9000; } },
            { Reason::CurbLineOffset, Ext, [](Bridge& b) { b.leftDe = 6; } },
            { Reason::NumGirders,     Ext, [](Bridge& b) { b.Nb = 2; } },
            { Reason::NumGirders,     Int, [](Bridge& b) { b.Nb = 2; } },
            { Reason::NumGirders,     Int, [](Bridge& b) { b.Nb = 3; b.Skew(20); } },
            { Reason::SkewAngle,      Int, [](Bridge& b) { b.Skew(65); } },
         };
         for (auto& c : cases)
         {
            Bridge b;
            c.change(b);
            CheckNotApplicable(c.reason, b.AEKIJ(), c.loc);
         }

         Bridge b;
         b.leftDe = -2; // since 2014, only the upper limit of de applies, and de isn't taken as less than -1 ft
         Check(b.AEK_M2() * (0.77 - 1 / 9.1), { DFMethod::SpecEqn, DFMethod::EOverride }, M(b.AEKIJ(), Ext, Two));

         BDSManager::SetEdition(BDSManager::Edition::FirstEdition1994);
         b.Nb = 3;
         CheckNotApplicable(Reason::NumGirders, b.AEKIJ()); // four girders were needed
         b.Nb = 4;
         CheckNotApplicable(Reason::CurbLineOffset, b.AEKIJ(), Ext); // -1 ft was the lower limit
      }

      TEST_METHOD(TypeAEKIJ_LeverRule)
      {
         Bridge b;
         b.action = Action::IgnoreUseLeverRule;
         b.L = 250;
         Check(IntLever1(8), DFMethod::LeverRule, M(b.AEKIJ(), Int, One));
         Check(IntLever2_8ft, DFMethod::LeverRule, M(b.AEKIJ(), Int, Two));
         Check(ExtLever(8, 2, false, 3), DFMethod::LeverRule, M(b.AEKIJ(), Ext, Two));
         Check(IntLever1(8), DFMethod::LeverRule, V(b.AEKIJ(), Int, One));
         Check(IntLever2_8ft, DFMethod::LeverRule, V(b.AEKIJ(), Int, Two));
         Check(ExtLever(8, 2, false, 3), DFMethod::LeverRule, V(b.AEKIJ(), Ext, Two));

         b = Bridge();
         b.S = 20; // the lever rule applies, whatever the action is
         Check(IntLever1(20), DFMethod::LeverRule, M(b.AEKIJ(), Int, One));
         Check(IntLever2_20ft, DFMethod::LeverRule, M(b.AEKIJ(), Int, Two));
         Check(ExtLever(20, 2, false, 3), DFMethod::LeverRule, M(b.AEKIJ(), Ext, Two));
      }

      TEST_METHOD(TypeAEKIJ_ThreeGirders)
      {
         // the lesser of the equation and the lever rule. S = 4 ft: a wheel line on the girder only, 4/8 of a truck
         Bridge b;
         b.Nb = 3; b.S = 4; b.leftOverhang = b.leftDe = 0;
         b.L = 20; b.Kg = 6.0e6;
         Assert::IsTrue(0.6 < b.AEK_M1());
         Check(0.6, DFMethod::LeverRule, M(b.AEKIJ(), Int, One));
         Assert::IsTrue(0.6 < b.AEK_M2());
         Check(0.6, DFMethod::LeverRule, M(b.AEKIJ(), Int, Two)); // no room for a second truck

         // exterior girder: the equation controls the interior girder, the lever rule the exterior girder
         b = Bridge();
         b.Nb = 3; b.leftOverhang = 0; b.leftDe = 2;
         b.Skew(40);
         b.action = Action::IgnoreUseLeverRule;
         Assert::IsTrue(ExtLever(8, 0, false, 3) < b.AEK_M2() * (0.77 + 2 / 9.1));
         Check(ExtLever(8, 0, false, 3) * b.AEK_MomentSkew(), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Ext, Two));
      }

      TEST_METHOD(TypeAEKIJ_Skew)
      {
         Bridge b;
         b.Skew(40);
         const Float64 m = b.AEK_MomentSkew(), v = b.AEK_ShearSkew();
         Check(m * b.AEK_M1(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Int, One));
         Check(m * b.AEK_M2(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Int, Two));
         Check(m * ExtLever(8, 2, true, 3), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Ext, One));
         Check(m * b.AEK_M2() * (0.77 + 2 / 9.1), { DFMethod::SpecEqn, DFMethod::EOverride, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Ext, Two));
         Check(v * b.AEK_V1(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.AEKIJ(), Int, One));
         Check(v * b.AEK_V2(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.AEKIJ(), Int, Two));
         Check(v * ExtLever(8, 2, true, 3), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.AEKIJ(), Ext, One));
         Check(v * b.AEK_V2() * 0.8, { DFMethod::SpecEqn, DFMethod::EOverride, DFMethod::ShearSkewCorrection }, V(b.AEKIJ(), Ext, Two));

         b.S = 20; // lever rule
         Check(b.AEK_MomentSkew() * ExtLever(20, 2, false, 3), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.AEKIJ(), Ext, Two));
         Check(b.AEK_ShearSkew() * ExtLever(20, 2, false, 3), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.AEKIJ(), Ext, Two));

         b = Bridge();
         b.Skew(20); // no reduction of the moment under 30 degrees
         Assert::AreEqual(1.0, b.AEKIJ().MomentSkewCorrectionFactor(), 1.0e-9);
         b.Skew(40); b.skew2 = 55; // or with skew angles that differ by more than 10 degrees
         Assert::AreEqual(1.0, b.AEKIJ().MomentSkewCorrectionFactor(), 1.0e-9);
         b.Skew(60);
         const Float64 at60 = b.AEK_MomentSkew();
         b.Skew(70); // 60 degrees is the most that is used
         Assert::AreEqual(at60, b.AEKIJ().MomentSkewCorrectionFactor(), 1.0e-9);
      }

      TEST_METHOD(TypeAEK_RigidMethod)
      {
         // Two lanes, 5 girders at 8 ft, curb 2 ft outside: x^2 = 2(16^2 + 8^2) = 640, trucks at e = 13 ft and 1 ft
         const Float64 rigid2 = 2.0 / 5 + 16.0 * (13 + 1) / 640;
         Bridge b;
         b.bXFrames = true;
         Check(rigid2, DFMethod::RigidMethod, M(b.AEK(), Ext, Two));
         Check(rigid2, DFMethod::RigidMethod, V(b.AEK(), Ext, Two));
         Check(ExtLever(8, 2, true, 3), DFMethod::LeverRule, M(b.AEK(), Ext, One)); // 1.2(1/5 + 16*13/640) = 0.63 is less
         b.Skew(40);
         Check(rigid2 * b.AEK_MomentSkew(), { DFMethod::RigidMethod, DFMethod::MomentSkewCorrection }, M(b.AEK(), Ext, Two));
         Check(rigid2 * b.AEK_ShearSkew(), { DFMethod::RigidMethod, DFMethod::ShearSkewCorrection }, V(b.AEK(), Ext, Two));

         // One lane, 3 girders: x^2 = 2*8^2 = 128, e = 5 ft
         const Float64 rigid1 = 1.2 * (1.0 / 3 + 8.0 * 5 / 128);
         b.Nb = 3;
         b.action = Action::Ignore;
         Check(rigid1 * b.AEK_MomentSkew(), { DFMethod::RigidMethod, DFMethod::MomentSkewCorrection }, M(b.AEK(), Ext, One));
         Check(rigid1 * b.AEK_ShearSkew(), { DFMethod::RigidMethod, DFMethod::ShearSkewCorrection }, V(b.AEK(), Ext, One));
         b.bSkewMoment = b.bSkewShear = false;
         Check(rigid1, DFMethod::RigidMethod, M(b.AEK(), Ext, One));
         Check(rigid1 / 1.2, DFMethod::RigidMethod, M(b.AEK(), Ext, One, LimitState::FatigueI)); // no multiple presence for fatigue
      }

      TEST_METHOD(TypeAEK_WSDOT)
      {
         // the slab overhang is more than S/2: the exterior girder is designed for its own factor, but not less than the interior girder's.
         // The multiple presence factor for one lane isn't used with the lever rule.
         Bridge b;
         b.Skew(40);
         const Float64 m = b.AEK_MomentSkew(), v = b.AEK_ShearSkew();
         Check(m * ExtLever(8, 2, true, 3, true), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.WsdotAEK(), Ext, One));
         b.leftOverhang = 4;
         Check(v * ExtLever(8, 4, true, 3, true), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.WsdotAEK(), Ext, One));

         // curb inside of the exterior girder: the interior girder controls
         b = Bridge();
         b.leftOverhang = b.rightOverhang = -1;
         Check(b.AEK_M1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotAEK(), Ext, One));
         Check(b.AEK_M2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotAEK(), Ext, Two));
         Check(b.AEK_V1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotAEK(), Ext, One));
         Check(b.AEK_V2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotAEK(), Ext, Two));

         b.action = Action::IgnoreUseLeverRule;
         b.L = 250;
         Check(IntLever2_8ft, { DFMethod::LeverRule, DFMethod::InteriorOverride }, M(b.WsdotAEK(), Ext, Two));
         Check(IntLever2_8ft, { DFMethod::LeverRule, DFMethod::InteriorOverride }, V(b.WsdotAEK(), Ext, Two));

         b = Bridge();
         b.leftOverhang = 5; // e = 0.77 + 5/9.1
         Check(b.AEK_M2() * (0.77 + 5 / 9.1), { DFMethod::SpecEqn, DFMethod::EOverride }, M(b.WsdotAEK(), Ext, Two));

         b.slabOverhang = 3; // less than S/2: interior girder design
         Check(b.AEK_M1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotAEK(), Ext, One));
         Check(b.AEK_M2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotAEK(), Ext, Two));
         Check(b.AEK_V1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotAEK(), Ext, One));
         Check(b.AEK_V2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotAEK(), Ext, Two));
      }

      TEST_METHOD(TypeBC_RangeOfApplicability)
      {
         struct { Reason reason; Loc loc; void (*change)(Bridge&); } cases[] =
         {
            { Reason::NumGirders,     Int, [](Bridge& b) { b.Nb = 2; } },
            { Reason::Spacing,        Int, [](Bridge& b) { b.S = 5; } },
            { Reason::SpanLength,     Int, [](Bridge& b) { b.L = 150; } },
            { Reason::GirderDepth,    Int, [](Bridge& b) { b.d = 70; } },
            { Reason::CurbLineOffset, Ext, [](Bridge& b) { b.leftDe = 5; } },
            { Reason::SkewAngle,      Int, [](Bridge& b) { b.Skew(65); } },
            { Reason::Spacing,        Int, [](Bridge& b) { b.S = 12; b.Skew(30); } }, // 11.5 ft with a skew
         };
         for (auto& c : cases)
         {
            Bridge b;
            c.change(b);
            CheckNotApplicable(c.reason, b.BC(), c.loc);
            CheckNotApplicable(c.reason, b.TxDotBC(40), c.loc);
         }
      }

      // The 1994 and 1996 tables have a maximum spacing of 11.5 ft and nothing for larger spacings. The lever rule came with the 1997 interims.
      TEST_METHOD(TypeBC_MaximumSpacingBefore1997)
      {
         // S = 14 ft, wheel lines at the girder, 6 ft on one side, 4 ft and 10 ft on the other side
         const Float64 lever1 = 1.2 * (1 + 8. / 14) / 2;
         const Float64 lever2 = 1.0 * (1 + 8. / 14 + 10. / 14 + 4. / 14) / 2;

         Bridge b;
         b.S = 14;
         for (auto edition : { BDSManager::Edition::FirstEdition1994, BDSManager::Edition::FirstEditionWith1996Interims })
         {
            BDSManager::SetEdition(edition);
            b.action = Action::Enforce;
            CheckNotApplicable(Reason::Spacing, b.BC(), Int);
            CheckNotApplicable(Reason::Spacing, b.BC(), Ext);

            b.action = Action::IgnoreUseLeverRule;
            Check(lever1, DFMethod::LeverRule, M(b.BC(), Int, One));
            Check(lever2, DFMethod::LeverRule, M(b.BC(), Int, Two));
            Check(lever1, DFMethod::LeverRule, V(b.BC(), Int, One));
            Check(lever2, DFMethod::LeverRule, V(b.BC(), Int, Two));

            b.action = Action::Ignore;
            Check(b.BC_M1(), DFMethod::SpecEqn, M(b.BC(), Int, One));
            Check(b.BC_M2(), DFMethod::SpecEqn, M(b.BC(), Int, Two));
            Check(lever2, DFMethod::LeverRule, V(b.BC(), Int, Two)); // the range is never ignored for shear

            // 11.5 ft is in the range
            Bridge b2;
            b2.S = 11.5;
            Check(b2.BC_M2(), DFMethod::SpecEqn, M(b2.BC(), Int, Two));
            Check(b2.BC_V2(), DFMethod::SpecEqn, V(b2.BC(), Int, Two));
         }

         // "Use Lever Rule" since the 1997 interims
         BDSManager::SetEdition(BDSManager::Edition::FirstEditionWith1997Interims);
         b.action = Action::Enforce;
         Check(lever2, DFMethod::LeverRule, M(b.BC(), Int, Two));
      }

      TEST_METHOD(TypeBC_LeverRule)
      {
         Bridge b;
         b.S = 20; // more than 18 ft
         Check(IntLever1(20), DFMethod::LeverRule, M(b.BC(), Int, One));
         Check(IntLever2_20ft, DFMethod::LeverRule, M(b.BC(), Int, Two));
         Check(ExtLever(20, 2, false, 3), DFMethod::LeverRule, M(b.BC(), Ext, Two));
         Check(IntLever1(20), DFMethod::LeverRule, V(b.BC(), Int, One));
         Check(IntLever2_20ft, DFMethod::LeverRule, V(b.BC(), Int, Two));
         Check(ExtLever(20, 2, false, 3), DFMethod::LeverRule, V(b.BC(), Ext, Two));

         b.action = Action::IgnoreUseLeverRule;
         b.Skew(30);
         Check(b.MomentSkew() * ExtLever(20, 2, false, 3), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.BC(), Ext, Two));
         Check(b.BC_ShearSkew() * ExtLever(20, 2, false, 3), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.BC(), Ext, Two));
      }

      TEST_METHOD(TypeBC_Skew)
      {
         Bridge b;
         Check(b.BC_V1(), DFMethod::SpecEqn, V(b.BC(), Int, One)); // the skew flag is only set if the correction was applied

         b.Skew(30);
         const Float64 m = b.MomentSkew(), v = b.BC_ShearSkew();
         Check(m * b.BC_M1(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.BC(), Int, One));
         Check(m * b.BC_M2(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.BC(), Int, Two));
         Check(m * ExtLever(8, 2, true, 3), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.BC(), Ext, One));
         Check(m * b.BC_M2() * (0.97 + 2 / 28.5), { DFMethod::SpecEqn, DFMethod::EOverride, DFMethod::MomentSkewCorrection }, M(b.BC(), Ext, Two));
         Check(v * b.BC_V1(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.BC(), Int, One));
         Check(v * b.BC_V2(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.BC(), Int, Two));
         Check(v * ExtLever(8, 2, true, 3), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.BC(), Ext, One));
         Check(v * b.BC_V2() * (0.8 + 2 / 10.), { DFMethod::SpecEqn, DFMethod::EOverride, DFMethod::ShearSkewCorrection }, V(b.BC(), Ext, Two));

         b.skew2 = 45;
         Assert::AreEqual(1.0, b.BC().MomentSkewCorrectionFactor(), 1.0e-9);
         b.Skew(0);
         Assert::AreEqual(1.0, b.BC().MomentSkewCorrectionFactor(), 1.0e-9);
         Assert::AreEqual(1.0, b.BC().ShearSkewCorrectionFactor(), 1.0e-9);
         b.Skew(70);
         Assert::AreEqual(1.05 - 0.25 * Tan(60), b.BC().MomentSkewCorrectionFactor(), 1.0e-9);
      }

      TEST_METHOD(TypeBC_SI)
      {
         BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004);
         BDSManager::SetUnits(BDSManager::Units::SI);
         const Float64 S = 2400, L = 30000, d = 1250, de = 600; // mm
         LldfTypeBC df(1, S / 1000, std::vector<Float64>(4, S / 1000), de / 1000, de / 1000, 3, 3.6, d / 1000, L / 1000, de / 1000, de / 1000, 0, 0, false, false);
         Check(pow(S / 910, 0.35) * pow(S * d / (L * L), 0.25), DFMethod::SpecEqn, M(df, Int, One));
         Check(pow(S / 1900, 0.6) * pow(S * d / (L * L), 0.125) * (0.97 + de / 8700), { DFMethod::SpecEqn, DFMethod::EOverride }, M(df, Ext, Two));
         Check(pow(S / 3050, 0.6) * pow(d / L, 0.1), DFMethod::SpecEqn, V(df, Int, One));
         Check(pow(S / 2250, 0.8) * pow(d / L, 0.1) * (0.8 + de / 3050), { DFMethod::SpecEqn, DFMethod::EOverride }, V(df, Ext, Two));
      }

      TEST_METHOD(TypeBC_WSDOT)
      {
         Bridge b;
         b.Skew(30);
         const Float64 m = b.MomentSkew(), v = b.BC_ShearSkew();
         Check(m * ExtLever(8, 2, true, 3, true), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.WsdotBC(), Ext, One));
         b.leftOverhang = 4;
         Check(v * ExtLever(8, 4, true, 3, true), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.WsdotBC(), Ext, One));
         Check(m * b.BC_M2() * (0.97 + 2 / 28.5), { DFMethod::SpecEqn, DFMethod::EOverride, DFMethod::MomentSkewCorrection }, M(b.WsdotBC(), Ext, Two));

         // the interior girder controls
         b = Bridge();
         b.leftOverhang = -1; b.leftDe = 0;
         Check(b.BC_M1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotBC(), Ext, One));
         Check(b.BC_M2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.WsdotBC(), Ext, Two));
         Check(b.BC_V1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotBC(), Ext, One));
         Check(b.BC_V2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.WsdotBC(), Ext, Two));
      }

      TEST_METHOD(TypeBC_TxDOT)
      {
         // two girders: lanes/beams
         Bridge b;
         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 2; b.Nl = 3;
         const Float64 lanesBeams = 0.85 * 3 / 2;
         Check(lanesBeams, DFMethod::LanesDivBeams, M(b.TxDotBC(40), Ext, One));
         Check(lanesBeams, DFMethod::LanesDivBeams, M(b.TxDotBC(40), Ext, Two));
         Check(lanesBeams, DFMethod::LanesDivBeams, V(b.TxDotBC(40), Ext, One));
         Check(lanesBeams, DFMethod::LanesDivBeams, V(b.TxDotBC(40), Ext, Two));
         Check(lanesBeams / 0.85, DFMethod::LanesDivBeams, M(b.TxDotBC(40), Ext, One, LimitState::FatigueI)); // no multiple presence for fatigue

         // 0.9 times the lever rule for the exterior girder. The multilane factor governs in roadways of 20 ft or more, except for fatigue
         b = Bridge();
         b.Skew(30);
         const Float64 m = b.MomentSkew(), v = b.BC_ShearSkew();
         Check(m * 0.9 * ExtLever(8, 2, true, 3, true), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.TxDotBC(19), Ext, One));
         Check(m * 0.9 * ExtLever(8, 2, true, 3, true), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection, DFMethod::MultilaneFactorOverride }, M(b.TxDotBC(20), Ext, One));
         Check(m * 0.9 * ExtLever(8, 2, true, 3, true), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.TxDotBC(20), Ext, One, LimitState::FatigueI));
         b.leftOverhang = 4;
         Check(v * 0.9 * ExtLever(8, 4, true, 3, true), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection, DFMethod::MultilaneFactorOverride }, V(b.TxDotBC(20), Ext, One));

         // lever rule for two lanes
         b.action = Action::IgnoreUseLeverRule;
         b.S = 20;
         Check(b.MomentSkew() * IntLever2_20ft, { DFMethod::LeverRule, DFMethod::MomentSkewCorrection, DFMethod::InteriorOverride }, M(b.TxDotBC(40), Ext, Two));
         b.leftOverhang = 8; // 0.9(26 + 20 + 14 + 8)/40 = 1.53
         Check(b.MomentSkew() * 0.9 * ExtLever(20, 8, false, 3), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.TxDotBC(40), Ext, Two));

         // the interior girder controls
         b = Bridge();
         b.leftOverhang = -1; b.leftDe = 0;
         Check(b.BC_M1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.TxDotBC(19), Ext, One));
         Check(b.BC_M2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, M(b.TxDotBC(19), Ext, Two));
         Check(b.BC_V1(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.TxDotBC(19), Ext, One));
         Check(b.BC_V2(), { DFMethod::SpecEqn, DFMethod::InteriorOverride }, V(b.TxDotBC(19), Ext, Two));
      }

      TEST_METHOD(TypeG_RangeOfApplicability)
      {
         struct { Reason reason; void (*change)(Bridge&); } cases[] =
         {
            { Reason::NumLanes,       [](Bridge& b) { b.Nl = 7; } },
            { Reason::NumGirders,     [](Bridge& b) { b.Nb = 3; } },
            { Reason::SkewAngle,      [](Bridge& b) { b.Skew(50); } },
            { Reason::CurbLineOffset, [](Bridge& b) { b.leftDe = 3; } },
            { Reason::SpanLength,     [](Bridge& b) { b.Skew(30); b.L = 130; } }, // these limits are for the skew corrections
            { Reason::GirderDepth,    [](Bridge& b) { b.Skew(30); b.d = 65; } },
            { Reason::BeamWidth,      [](Bridge& b) { b.Skew(30); b.b = 65; } },
         };
         for (auto& c : cases)
         {
            Bridge b = AdjacentBeams();
            c.change(b);
            CheckNotApplicable(c.reason, b.GF<LldfTypeG>());
         }
      }

      TEST_METHOD(TypeG_Methods)
      {
         Bridge b = AdjacentBeams();
         b.Skew(30);
         const Float64 m = b.MomentSkew(), v = b.FG_ShearSkew();
         const DFMethod sd = DFMethod::SOverDMethod;
         Check(m * b.G_M(), { DFMethod::SpecEqn, sd, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Int, One));
         Check(m * b.G_M() * (1.125 + 1 / 30.), { DFMethod::SpecEqn, sd, DFMethod::EOverride, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Ext, One));
         Check(m * b.G_M() * (1.04 + 1 / 25.), { DFMethod::SpecEqn, sd, DFMethod::EOverride, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Ext, Two));
         Check(v * b.FG_V1(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Int, One));
         Check(v * b.FG_V2(), { DFMethod::SpecEqn, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Int, Two));

         // I or J out of range: the moment equation is used for shear
         b.I = 700000; b.J = 700000;
         Check(v * b.G_M(), { DFMethod::SpecEqn, sd, DFMethod::MomentOverride, DFMethod::MomentSkewCorrection, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Int, One));
         Check(v * b.G_M(), { DFMethod::SpecEqn, sd, DFMethod::MomentOverride, DFMethod::MomentSkewCorrection, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Int, Two));

         // lever rule, S = 4 ft: a wheel line on the girder only for one lane, a second one never gets closer than 4 ft
         b = AdjacentBeams();
         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 3;
         b.Skew(30);
         Check(m * 0.6, { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Int, One));
         Check(m * ExtLever(4, 1, true, 2), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Ext, One));
         Check(m * ExtLever(4, 1, false, 2), { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeG>(), Ext, Two));
         Check(v * 0.6, { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Int, One));
         Check(v * ExtLever(4, 1, true, 2), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Ext, One));
         Check(v * ExtLever(4, 1, false, 2), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Ext, Two));
      }

      // The S/D equation is for any number of loaded lanes, the lever rule isn't
      TEST_METHOD(TypeG_InteriorMomentLeverRule_DependsOnNumberOfLanes)
      {
         Bridge b = AdjacentBeams();
         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 3; // out of range, at least 4 are required
         b.b = 48;

         // S = 4 ft: one wheel line on the girder. The closest wheel line of the second truck is 4 ft away, at the next girder.
         // The library uses the largest result of one lane up to all lanes. One lane controls up to a spacing of 5 ft.
         Check(1.2 * 0.5, DFMethod::LeverRule, M(b.GF<LldfTypeG>(), Int, One));
         Check(1.2 * 0.5, DFMethod::LeverRule, M(b.GF<LldfTypeG>(), Int, Two));

         // S = 6 ft: the second truck adds (6-4)/6 of a wheel line
         b.S = 6;
         Check(1.2 * 0.5, DFMethod::LeverRule, M(b.GF<LldfTypeG>(), Int, One));
         Check(1.0 * 0.5 * (1 + 2. / 6.), DFMethod::LeverRule, M(b.GF<LldfTypeG>(), Int, Two));
      }

      // I is out of range for the shear equation and the skew is out of range for the moment equation.
      // The exterior girder uses its own lever rule, not the lever rule of the interior girder.
      TEST_METHOD(TypeG_ExteriorShearLeverRule_WhenNoEquationIsApplicable)
      {
         Bridge b = AdjacentBeams();
         b.action = Action::IgnoreUseLeverRule;
         b.I = 700000; b.J = 700000;
         b.Skew(50);

         for (Float64 overhang : { 1.0, 3.0 })
         {
            b.leftOverhang = b.rightOverhang = overhang;
            const Float64 v = b.FG_ShearSkew();
            Check(v * ExtLever(4, overhang, true, 2), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Ext, One));
            Check(v * ExtLever(4, overhang, false, 2), { DFMethod::LeverRule, DFMethod::ShearSkewCorrection }, V(b.GF<LldfTypeG>(), Ext, Two));
         }
      }

      TEST_METHOD(TypeF_RangeOfApplicability)
      {
         struct { Reason reason; void (*change)(Bridge&); } cases[] =
         {
            { Reason::BeamWidth,      [](Bridge& b) { b.b = 65; } },
            { Reason::SpanLength,     [](Bridge& b) { b.L = 130; } },
            { Reason::NumGirders,     [](Bridge& b) { b.Nb = 4; } },
            { Reason::CurbLineOffset, [](Bridge& b) { b.leftDe = 3; } },
            { Reason::SkewAngle,      [](Bridge& b) { b.Skew(65); } },
            { Reason::SkewAngleDiff,  [](Bridge& b) { b.Skew(30); b.skew2 = 45; } },
            { Reason::GirderDepth,    [](Bridge& b) { b.Skew(30); b.d = 65; } },
         };
         for (auto& c : cases)
         {
            Bridge b = AdjacentBeams();
            c.change(b);
            CheckNotApplicable(c.reason, b.GF<LldfTypeF>());
         }
      }

      TEST_METHOD(TypeF_Methods)
      {
         Bridge b = AdjacentBeams();
         b.Skew(30);
         const Float64 m = b.MomentSkew();
         Check(m * b.F_M1(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeF>(), Int, One));
         Check(m * b.F_M2(), { DFMethod::SpecEqn, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeF>(), Int, Two));

         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 4;
         Check(m * 0.6, { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeF>(), Int, One));
         Check(m * 0.6, { DFMethod::LeverRule, DFMethod::MomentSkewCorrection }, M(b.GF<LldfTypeF>(), Int, Two)); // no room for a second truck
      }

      TEST_METHOD(TxDOT_VoidedSlab)
      {
         // no skew correction, and the interior girder's factor for one lane for everything
         Bridge b = AdjacentBeams();
         b.leftDe = b.rightDe = 0; b.leftOverhang = b.rightOverhang = 2; // half of the beam width
         b.skew1 = b.skew2 = 30;
         for (auto loc : { Int, Ext }) for (auto lanes : { One, Two })
         {
            Check(b.G_M(), { DFMethod::SpecEqn, DFMethod::SOverDMethod }, M(b.TxDotGF<TxdotVoidedSlab>(), loc, lanes));
            Check(b.G_M(), { DFMethod::SpecEqn, DFMethod::SOverDMethod }, V(b.TxDotGF<TxdotVoidedSlab>(), loc, lanes));
         }

         b.leftOverhang = 3; // deck overhang
         CheckNotApplicable(Reason::CurbLineOffset, b.TxDotGF<TxdotVoidedSlab>());
         b.gdr = 7;
         Check(b.G_M(), { DFMethod::SpecEqn, DFMethod::SOverDMethod }, M(b.TxDotGF<TxdotVoidedSlab>(), Ext, One)); // none on this side
         b.gdr = 1;
         b.action = Action::IgnoreUseLeverRule;
         Check(0.6, DFMethod::LeverRule, M(b.TxDotGF<TxdotVoidedSlab>(), Int, One));
         Check(ExtLever(4, 3, true, 2), DFMethod::LeverRule, M(b.TxDotGF<TxdotVoidedSlab>(), Ext, One));

         // the other limits
         b = AdjacentBeams();
         b.leftOverhang = b.rightOverhang = 2; b.leftDe = 3;
         CheckNotApplicable(Reason::CurbLineOffset, b.TxDotGF<TxdotVoidedSlab>());
         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 3;
         Check(ExtLever(4, 2, true, 2), DFMethod::LeverRule, M(b.TxDotGF<TxdotVoidedSlab>(), Ext, One));
      }

      TEST_METHOD(TxDOT_AdjacentBox)
      {
         // The moment isn't corrected for skew. The flag is set, with a factor of 1.0
         Bridge b = AdjacentBeams();
         b.skew1 = b.skew2 = 30;
         const DFMethod ms = DFMethod::MomentSkewCorrection, vs = DFMethod::ShearSkewCorrection, eqn = DFMethod::SpecEqn, e = DFMethod::EOverride;
         const Float64 v = b.FG_ShearSkew();
         auto df = b.TxDotGF<TxdotLldfAdjacentBox>();
         Check(b.F_M1() * (1.125 + 1 / 30.), { eqn, e, ms }, M(df, Ext, One));
         Check(b.F_M2() * (1.04 + 1 / 25.), { eqn, e, ms }, M(df, Ext, Two));
         Check(v * b.FG_V1() * (1.25 + 1 / 20.), { eqn, e, vs }, V(df, Ext, One));
         Check(v * b.FG_V2() * (1 + sqrt((1 + 4 - 2) / 40.)), { eqn, e, vs }, V(df, Ext, Two));

         // I or J out of range: the moment factor is used for shear
         b.I = 700000; b.J = 700000;
         df = b.TxDotGF<TxdotLldfAdjacentBox>();
         Check(v * b.F_M1() * (1.125 + 1 / 30.), { eqn, e, ms, vs, DFMethod::MomentOverride }, V(df, Ext, One));
         Check(v * b.F_M2() * (1.04 + 1 / 25.), { eqn, e, ms, vs, DFMethod::MomentOverride }, V(df, Ext, Two));

         // Lever rule. The curb is inside of the exterior beam, so the interior beam controls: 0.6 for one lane
         b = AdjacentBeams();
         b.action = Action::IgnoreUseLeverRule;
         b.skew1 = b.skew2 = 30;
         b.Nb = 4;
         b.leftOverhang = -0.5;
         Assert::IsTrue(ExtLever(4, -0.5, true, 2) < 0.6);
         df = b.TxDotGF<TxdotLldfAdjacentBox>();
         Check(0.6, { DFMethod::LeverRule, ms, DFMethod::InteriorOverride }, M(df, Ext, One));
         Check(0.6, { DFMethod::LeverRule, ms, DFMethod::InteriorOverride }, M(df, Ext, Two));
         Check(v * 0.6, { DFMethod::LeverRule, vs, DFMethod::InteriorOverride }, V(df, Ext, One));
         Check(v * 0.6, { DFMethod::LeverRule, vs, DFMethod::InteriorOverride }, V(df, Ext, Two));
      }

      TEST_METHOD(TypeHIJ)
      {
         Bridge b = AdjacentBeams();
         b.Skew(30);
         b.action = Action::Ignore;
         const DFMethod ms = DFMethod::MomentSkewCorrection, vs = DFMethod::ShearSkewCorrection, lever = DFMethod::LeverRule;
         const Float64 m = b.MomentSkew();
         Check(m * b.G_M(), { DFMethod::SpecEqn, DFMethod::SOverDMethod, ms }, M(b.HIJ(), Int, One));
         Check(m * b.G_M(), { DFMethod::SpecEqn, DFMethod::SOverDMethod, ms }, M(b.HIJ(), Int, Two));
         Check(m * ExtLever(4, 1, true, 2), { lever, ms }, M(b.HIJ(), Ext, One));
         Check(m * ExtLever(4, 1, false, 2), { lever, ms }, M(b.HIJ(), Ext, Two));
         Check(0.6, { lever, vs }, V(b.HIJ(), Int, One)); // no skew correction for shear
         Check(0.6, { lever, vs }, V(b.HIJ(), Int, Two));
         Check(ExtLever(4, 1, true, 2), { lever, vs }, V(b.HIJ(), Ext, One));
         Check(ExtLever(4, 1, false, 2), { lever, vs }, V(b.HIJ(), Ext, Two));

         b.action = Action::IgnoreUseLeverRule;
         b.Nb = 3;
         Check(m * 0.6, { lever, ms }, M(b.HIJ(), Int, One));
         b.S = 8;
         Check(m * IntLever2_8ft, { lever, ms }, M(b.HIJ(), Int, Two));

         struct { Reason reason; void (*change)(Bridge&); } cases[] =
         {
            { Reason::NumLanes,   [](Bridge& b) { b.Nl = 7; } },
            { Reason::NumGirders, [](Bridge& b) { b.Nb = 3; } },
            { Reason::SkewAngle,  [](Bridge& b) { b.skew1 = b.skew2 = 50; } },
            { Reason::SkewAngle,  [](Bridge& b) { b.skew1 = b.skew2 = 10; } }, // any skew
         };
         for (auto& c : cases)
         {
            b = AdjacentBeams();
            c.change(b);
            CheckNotApplicable(c.reason, b.HIJ());
         }
         BDSManager::SetEdition(BDSManager::Edition::SixthEdition2012);
         CheckNotApplicable(Reason::SkewAngle, b.HIJ());
         b.Skew(30);
         Assert::AreEqual(1.0, b.HIJ().MomentSkewCorrectionFactor(), 1.0e-9); // the correction came with the 7th Edition
         BDSManager::SetEdition(BDSManager::Edition::SeventhEdition2014);
         b.Skew(70);
         Assert::AreEqual(1.05 - 0.25 * Tan(60), b.HIJ().MomentSkewCorrectionFactor(), 1.0e-9);
         b.Skew(30); b.skew2 = 45;
         Assert::AreEqual(1.0, b.HIJ().MomentSkewCorrectionFactor(), 1.0e-9);
      }

      TEST_METHOD(TxDOT_MultiWeb)
      {
         Bridge b = AdjacentBeams();
         b.S = 6;
         const Float64 K = 2.2, C = K * b.W / b.L;
         const Float64 sd = b.S / (11.5 - b.Nl + 1.4 * b.Nl * pow(1 - 0.2 * C, 2));
         Check(sd, { DFMethod::SpecEqn, DFMethod::SOverDMethod }, M(b.MultiWeb(K), Int, One));

         b.Nl = 6; // D = 5.5 + 8.4(1 - 0.2C)^2 is still more than 10 ft here
         b.L = 20; // C = K, D = 5.5 + 8.4(0.56)^2 = 8.13 ft: not more than S/10
         Check(0.6, DFMethod::SpecialOverride, M(b.MultiWeb(K), Ext, Two));

         b.Nl = 7;
         CheckNotApplicable(Reason::NumLanes, b.MultiWeb(K));
         b.Nl = 2; b.Nb = 3;
         CheckNotApplicable(Reason::NumGirders, b.MultiWeb(K));
      }

      TEST_METHOD(TxDOT_SpreadSlab_RangeOfApplicability)
      {
         struct { Reason reason; void (*change)(Bridge&); } cases[] =
         {
            { Reason::SpanLength,  [](Bridge& b) { b.L = 30; } },
            { Reason::SpanLength,  [](Bridge& b) { b.L = 52; } },
            { Reason::Spacing,     [](Bridge& b) { b.S = 6; } },
            { Reason::Spacing,     [](Bridge& b) { b.S = 12; } },
            { Reason::GirderDepth, [](Bridge& b) { b.d = 11; } },
            { Reason::GirderDepth, [](Bridge& b) { b.d = 22; } },
            { Reason::SlabDepth,   [](Bridge& b) { b.ts = 7; } },
            { Reason::SlabDepth,   [](Bridge& b) { b.ts = 9; } },
            { Reason::SkewAngle,   [](Bridge& b) { b.skew1 = 10; } },
            { Reason::NumGirders,  [](Bridge& b) { b.Nb = 2; } },
         };
         for (auto& c : cases)
         {
            Bridge b = SpreadSlabBeams();
            c.change(b);
            CheckNotApplicable(c.reason, b.SpreadSlab());
         }

         // the limits themselves are in range
         for (auto [L, S, d, ts] : { std::array{ 31.0, 6.5, 12.0, 8.0 }, std::array{ 51.0, 11.0, 21.0, 8.5 } })
         {
            Bridge b = SpreadSlabBeams();
            b.L = L; b.S = S; b.d = d; b.ts = ts;
            Assert::IsTrue(M(b.SpreadSlab(), Int, One).ControllingMethod == DFMethod::SpecEqn);
         }
      }

      TEST_METHOD(TxDOT_SpreadSlab_Methods)
      {
         // out of range: lever rule
         Bridge b = SpreadSlabBeams();
         b.action = Action::IgnoreUseLeverRule;
         b.S = 20;
         Check(IntLever1(20), DFMethod::LeverRule, M(b.SpreadSlab(), Int, One));
         Check(IntLever2_20ft, DFMethod::LeverRule, M(b.SpreadSlab(), Int, Two));
         Check(IntLever1(20), DFMethod::LeverRule, V(b.SpreadSlab(), Int, One));
         Check(IntLever2_20ft, DFMethod::LeverRule, V(b.SpreadSlab(), Int, Two));
         b.leftOverhang = 8;
         Check(ExtLever(20, 8, true, 3), DFMethod::LeverRule, M(b.SpreadSlab(), Ext, One));
         Check(ExtLever(20, 8, false, 3), DFMethod::LeverRule, M(b.SpreadSlab(), Ext, Two));
         Check(ExtLever(20, 8, true, 3), DFMethod::LeverRule, V(b.SpreadSlab(), Ext, One));
         Check(ExtLever(20, 8, false, 3), DFMethod::LeverRule, V(b.SpreadSlab(), Ext, Two));
         b.leftOverhang = 0;
         Check(IntLever1(20), { DFMethod::LeverRule, DFMethod::InteriorOverride }, M(b.SpreadSlab(), Ext, One));

         // one girder: lanes/beams
         b = SpreadSlabBeams();
         b.action = Action::Ignore;
         b.Nb = 1; b.gdr = 0; b.Nl = 2;
         for (auto loc : { Int, Ext }) for (auto lanes : { One, Two })
         {
            Check(2.0, DFMethod::LanesDivBeams, M(b.SpreadSlab(), loc, lanes));
            Check(2.0, DFMethod::LanesDivBeams, V(b.SpreadSlab(), loc, lanes));
         }
      }
   };
}
