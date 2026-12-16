#include "pch.h"
#include "CppUnitTest.h"
#include <MathEx.h>
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

// Tests for the inline and template functions in MathEx.h.
//
// Expected values are hand calculations. Comparisons of computed floating-point
// results use EXACT_TOL, a few units in the last place for values near 1, unless
// a test is about a tolerance itself.

namespace
{
   constexpr Float64 EXACT_TOL = 1.0e-12;
   const Float64 NaN = std::numeric_limits<Float64>::quiet_NaN();
   const Float64 Inf = std::numeric_limits<Float64>::infinity();
}

namespace MathUnitTests
{
	TEST_CLASS(TestMathEx)
	{
	public:

		TEST_METHOD(TestIsEqual)
		{
         // Zeroness checks
         double a;
         double b;

         a = 1.00001;
         b = 1.00002;
         Assert::IsTrue(IsEqual(a, b));

         a = 1.0000001;
         b = 1.0000002;
         Assert::IsTrue(IsEqual(a, b));

         a = 1.000001e20;
         b = 1.000002e20;
         Assert::IsFalse(IsEqual(a, b));

         a = 1.1e20;
         b = 1.2e20;
         Assert::IsFalse(IsEqual(a, b));

         a = 12.3456789;
         b = 12.3456789;
         Assert::IsTrue(IsEqual(a, b));

         a = 12.3456798;
         b = 12.3456789;
         Assert::IsTrue(IsEqual(a, b));

         a = 0.;
         b = 1.;
         Assert::IsFalse(IsEqual(a, b));

         a = 1.;
         b = 0.;
         Assert::IsFalse(IsEqual(a, b));

         a = 0.;
         b = 0.;
         Assert::IsTrue(IsEqual(a, b));

         a = 1e-20;
         b = 1e-10;
         Assert::IsTrue(IsEqual(a, b));
      }

      ///////////////////////////////////////////////////////////////////
      // IsZero

      TEST_METHOD(IsZero_Zero_True)
      {
         Assert::IsTrue(IsZero(0.0));
         Assert::IsTrue(IsZero(-0.0));
      }

      TEST_METHOD(IsZero_AtDefaultTolerance_True)
      {
         Assert::IsTrue(IsZero(TOLERANCE));
         Assert::IsTrue(IsZero(-TOLERANCE));
      }

      TEST_METHOD(IsZero_BeyondDefaultTolerance_False)
      {
         Assert::IsFalse(IsZero(2 * TOLERANCE));
         Assert::IsFalse(IsZero(-2 * TOLERANCE));
      }

      TEST_METHOD(IsZero_CustomTolerance)
      {
         Assert::IsTrue(IsZero(0.4, 0.5));
         Assert::IsTrue(IsZero(-0.5, 0.5));
         Assert::IsFalse(IsZero(0.6, 0.5));
      }

      TEST_METHOD(IsZero_NaNAndInfinity_False)
      {
         Assert::IsFalse(IsZero(NaN));
         Assert::IsFalse(IsZero(Inf));
         Assert::IsFalse(IsZero(-Inf));
      }

      ///////////////////////////////////////////////////////////////////
      // IsEqual

      TEST_METHOD(IsEqual_DifferenceAtTolerance_True)
      {
         Assert::IsTrue(IsEqual(0.0, TOLERANCE));
         Assert::IsTrue(IsEqual(TOLERANCE, 0.0));
      }

      TEST_METHOD(IsEqual_ToleranceIsAbsolute)
      {
         // the tolerance doesn't scale with the values
         Assert::IsFalse(IsEqual(1.0e20, 1.0e20 * (1 + 1.0e-12)));
         Assert::IsTrue(IsEqual(1.0e-20, 2.0e-20));
      }

      TEST_METHOD(IsEqual_CustomTolerance)
      {
         Assert::IsTrue(IsEqual(1.0, 1.5, 0.5));
         Assert::IsFalse(IsEqual(1.0, 1.6, 0.5));
      }

      TEST_METHOD(IsEqual_NaN_False)
      {
         Assert::IsFalse(IsEqual(NaN, NaN));
         Assert::IsFalse(IsEqual(NaN, 0.0));
      }

      TEST_METHOD(IsEqual_LargestFinite_True)
      {
         Assert::IsTrue(IsEqual(Float64_Max, Float64_Max));
      }

      TEST_METHOD(IsEqual_SameInfinity_True)
      {
         // Inf - Inf is NaN, so equal values are recognized before the difference is taken
         Assert::IsTrue(IsEqual(Inf, Inf));
         Assert::IsTrue(IsEqual(-Inf, -Inf));
      }

      TEST_METHOD(IsLE_IsGE_SameInfinity_True)
      {
         Assert::IsTrue(IsLE(Inf, Inf));
         Assert::IsTrue(IsGE(-Inf, -Inf));
         Assert::IsFalse(IsLT(Inf, Inf));
         Assert::IsFalse(IsGT(Inf, Inf));
      }

      TEST_METHOD(IsEqual_OppositeInfinities_False)
      {
         Assert::IsFalse(IsEqual(Inf, -Inf));
      }

      TEST_METHOD(IsEqual_IndexType_ExactComparison)
      {
         Assert::IsTrue(IsEqual((IndexType)3, (IndexType)3));
         Assert::IsFalse(IsEqual((IndexType)3, (IndexType)4));
         Assert::IsTrue(IsEqual(INVALID_INDEX, INVALID_INDEX));
         Assert::IsFalse(IsEqual(INVALID_INDEX, (IndexType)0));
      }

      ///////////////////////////////////////////////////////////////////
      // IsNearby

      TEST_METHOD(IsNearby_WithinAndAtTolerance_True)
      {
         Assert::IsTrue(IsNearby(1.0, 1.0));
         Assert::IsTrue(IsNearby(0.0, TOLERANCE));
         Assert::IsTrue(IsNearby(2.0, 2.5, 0.5));
      }

      TEST_METHOD(IsNearby_BeyondTolerance_False)
      {
         Assert::IsFalse(IsNearby(0.0, 2 * TOLERANCE));
         Assert::IsFalse(IsNearby(2.0, 2.6, 0.5));
      }

      TEST_METHOD(IsNearby_NaN_False)
      {
         Assert::IsFalse(IsNearby(NaN, 0.0));
      }

      ///////////////////////////////////////////////////////////////////
      // InRange(min, value, max)

      TEST_METHOD(InRange_Inside_True)
      {
         Assert::IsTrue(InRange(1.0, 1.5, 2.0));
      }

      TEST_METHOD(InRange_AtEnds_True)
      {
         Assert::IsTrue(InRange(1.0, 1.0, 2.0));
         Assert::IsTrue(InRange(1.0, 2.0, 2.0));
      }

      TEST_METHOD(InRange_OutsideWithinTolerance_True)
      {
         Assert::IsTrue(InRange(1.0, 1.0 - TOLERANCE / 2, 2.0));
         Assert::IsTrue(InRange(1.0, 2.0 + TOLERANCE / 2, 2.0));
      }

      TEST_METHOD(InRange_OutsideBeyondTolerance_False)
      {
         Assert::IsFalse(InRange(1.0, 0.99, 2.0));
         Assert::IsFalse(InRange(1.0, 2.01, 2.0));
         Assert::IsFalse(InRange(1.0, 0.4, 2.0, 0.5)); // custom tolerance: 0.6 below min
      }

      TEST_METHOD(InRange_NaNAndInfinity_False)
      {
         Assert::IsFalse(InRange(1.0, NaN, 2.0));
         Assert::IsFalse(InRange(1.0, Inf, 2.0));
         Assert::IsFalse(InRange(1.0, -Inf, 2.0));
      }

      TEST_METHOD(InRange_ReversedLimits_OnlyEndsMatch)
      {
         // min and max are not swapped: a value between them is outside
         Assert::IsFalse(InRange(2.0, 1.5, 1.0));
         Assert::IsTrue(InRange(2.0, 2.0, 1.0));
      }

      ///////////////////////////////////////////////////////////////////
      // Inequalities: IsLE, IsLT, IsGT, IsGE
      // Number-line convention: the arguments are written in number-line order, left
      // first, so a call reads like the inequality it tests: IsLT(a, b) is a < b and
      // IsGT(a, b) is also a < b, read from b's side (b > a). The name says what is
      // true of the value being tested: IsLT(value, threshold), IsGT(threshold, value).
      //
      // IsLE(value, threshold), IsLT(value, threshold)

      TEST_METHOD(IsLE_Below_True)
      {
         Assert::IsTrue(IsLE(1.0, 2.0));
      }

      TEST_METHOD(IsLE_Equal_True)
      {
         Assert::IsTrue(IsLE(2.0, 2.0));
      }

      TEST_METHOD(IsLE_AboveWithinTolerance_True)
      {
         Assert::IsTrue(IsLE(TOLERANCE / 2, 0.0));
      }

      TEST_METHOD(IsLE_AboveBeyondTolerance_False)
      {
         Assert::IsFalse(IsLE(2 * TOLERANCE, 0.0));
         Assert::IsFalse(IsLE(3.0, 2.0));
      }

      TEST_METHOD(IsLE_CustomTolerance)
      {
         Assert::IsTrue(IsLE(2.4, 2.0, 0.5));
         Assert::IsFalse(IsLE(2.6, 2.0, 0.5));
      }

      TEST_METHOD(IsLE_AboveByExactlyTolerance_TrueLikeIsEqual)
      {
         // a difference of exactly the tolerance is equal, as in IsEqual
         Assert::IsTrue(IsEqual(TOLERANCE, 0.0));
         Assert::IsTrue(IsLE(TOLERANCE, 0.0));
         Assert::IsTrue(IsLE(2.5, 2.0, 0.5));
      }

      TEST_METHOD(IsLE_IsTheOppositeOfIsGT)
      {
         // across the tolerance boundary, value <= threshold exactly when not value > threshold
         const Float64 threshold = 3.0;
         for (int i = -40; i <= 40; i++)
         {
            Float64 value = threshold + i * TOLERANCE / 16;
            Assert::AreEqual(!IsGT(threshold, value), IsLE(value, threshold));
         }
         for (Float64 value : {TOLERANCE, -TOLERANCE, 2 * TOLERANCE, Inf, -Inf})
         {
            Assert::AreEqual(!IsGT(0.0, value), IsLE(value, 0.0));
         }
      }

      TEST_METHOD(IsLE_NaN_False)
      {
         Assert::IsFalse(IsLE(NaN, 0.0));
         Assert::IsFalse(IsLE(0.0, NaN));
      }

      TEST_METHOD(IsLT_Below_True)
      {
         Assert::IsTrue(IsLT(1.0, 2.0));
      }

      TEST_METHOD(IsLT_Equal_False)
      {
         Assert::IsFalse(IsLT(2.0, 2.0));
      }

      TEST_METHOD(IsLT_BelowWithinTolerance_False)
      {
         Assert::IsFalse(IsLT(-TOLERANCE / 2, 0.0));
      }

      TEST_METHOD(IsLT_BelowBeyondTolerance_True)
      {
         Assert::IsTrue(IsLT(-2 * TOLERANCE, 0.0));
      }

      TEST_METHOD(IsLT_Above_False)
      {
         Assert::IsFalse(IsLT(3.0, 2.0));
      }

      TEST_METHOD(IsLT_NaN_False)
      {
         Assert::IsFalse(IsLT(NaN, 0.0));
         Assert::IsFalse(IsLT(0.0, NaN));
      }

      ///////////////////////////////////////////////////////////////////
      // IsGT(threshold, value), IsGE(threshold, value): number-line order, so IsGT(0.0, x) is 0 < x

      TEST_METHOD(IsGT_NumberLineOrder)
      {
         Assert::IsTrue(IsGT(0.0, 1.0)); // 0 < 1
         Assert::IsFalse(IsGT(1.0, 0.0)); // 1 < 0 is false
      }

      TEST_METHOD(IsGT_Equal_False)
      {
         Assert::IsFalse(IsGT(2.0, 2.0));
      }

      TEST_METHOD(IsGT_AboveWithinTolerance_False)
      {
         Assert::IsFalse(IsGT(0.0, TOLERANCE / 2));
      }

      TEST_METHOD(IsGT_AboveBeyondTolerance_True)
      {
         Assert::IsTrue(IsGT(0.0, 2 * TOLERANCE));
      }

      TEST_METHOD(IsGT_CustomTolerance)
      {
         Assert::IsFalse(IsGT(2.0, 2.4, 0.5));
         Assert::IsTrue(IsGT(2.0, 2.6, 0.5));
      }

      TEST_METHOD(IsGT_NaN_False)
      {
         Assert::IsFalse(IsGT(0.0, NaN));
         Assert::IsFalse(IsGT(NaN, 0.0));
      }

      TEST_METHOD(IsGE_NumberLineOrder)
      {
         Assert::IsTrue(IsGE(0.0, 1.0)); // 0 <= 1
         Assert::IsFalse(IsGE(1.0, 0.0)); // 1 <= 0 is false
      }

      TEST_METHOD(IsGE_Equal_True)
      {
         Assert::IsTrue(IsGE(2.0, 2.0));
      }

      TEST_METHOD(IsGE_BelowWithinTolerance_True)
      {
         Assert::IsTrue(IsGE(0.0, -TOLERANCE / 2));
      }

      TEST_METHOD(IsGE_BelowBeyondTolerance_False)
      {
         Assert::IsFalse(IsGE(0.0, -2 * TOLERANCE));
      }

      TEST_METHOD(IsGE_BelowByExactlyTolerance_TrueLikeIsEqual)
      {
         // a difference of exactly the tolerance is equal, as in IsEqual
         Assert::IsTrue(IsEqual(0.0, -TOLERANCE));
         Assert::IsTrue(IsGE(0.0, -TOLERANCE));
         Assert::IsTrue(IsGE(2.0, 1.5, 0.5));
      }

      TEST_METHOD(IsGE_IsTheOppositeOfIsLT)
      {
         // across the tolerance boundary, value >= threshold exactly when not value < threshold
         const Float64 threshold = 3.0;
         for (int i = -40; i <= 40; i++)
         {
            Float64 value = threshold + i * TOLERANCE / 16;
            Assert::AreEqual(!IsLT(value, threshold), IsGE(threshold, value));
         }
         for (Float64 value : {TOLERANCE, -TOLERANCE, 2 * TOLERANCE, Inf, -Inf})
         {
            Assert::AreEqual(!IsLT(value, 0.0), IsGE(0.0, value));
         }
      }

      TEST_METHOD(IsGE_NaN_False)
      {
         Assert::IsFalse(IsGE(0.0, NaN));
         Assert::IsFalse(IsGE(NaN, 0.0));
      }

      ///////////////////////////////////////////////////////////////////
      // Round

      TEST_METHOD(Round_Positive_RoundsHalfUp)
      {
         Assert::AreEqual(2.0, Round(2.4));
         Assert::AreEqual(3.0, Round(2.5));
         Assert::AreEqual(3.0, Round(2.6));
      }

      TEST_METHOD(Round_Zero_Zero)
      {
         Assert::AreEqual(0.0, Round(0.0));
      }

      TEST_METHOD(Round_NegativeFractionBelowHalf_RoundsTowardZero)
      {
         Assert::AreEqual(-2.0, Round(-2.4));
      }

      TEST_METHOD(Round_NegativeFractionHalfOrMore_RoundsAwayFromZero)
      {
         // symmetric with Round(2.5), which is 3
         Assert::AreEqual(-3.0, Round(-2.5));
         Assert::AreEqual(-3.0, Round(-2.6));
         Assert::AreEqual(-1.0, Round(-0.5));
      }

      TEST_METHOD(Round_Infinity_Unchanged)
      {
         Assert::AreEqual(Inf, Round(Inf));
         Assert::AreEqual(-Inf, Round(-Inf));
      }

      TEST_METHOD(Round_NaN_NaN)
      {
         Assert::IsTrue(std::isnan(Round(NaN)));
      }

      ///////////////////////////////////////////////////////////////////
      // RoundOff(a, accuracy)

      TEST_METHOD(RoundOff_Positive_NearestMultiple)
      {
         Assert::AreEqual(2.0, RoundOff(2.4, 1.0));
         Assert::AreEqual(8.0, RoundOff(7.3, 2.0));
         Assert::AreEqual(1.23, RoundOff(1.234, 0.01), EXACT_TOL);
      }

      TEST_METHOD(RoundOff_PositiveHalf_RoundsUp)
      {
         Assert::AreEqual(3.0, RoundOff(2.5, 1.0));
      }

      TEST_METHOD(RoundOff_Negative_NearestMultiple)
      {
         Assert::AreEqual(-2.0, RoundOff(-2.4, 1.0));
         Assert::AreEqual(-3.0, RoundOff(-2.6, 1.0));
         Assert::AreEqual(-8.0, RoundOff(-7.3, 2.0));
      }

      TEST_METHOD(RoundOff_NegativeHalf_RoundsAwayFromZero)
      {
         Assert::AreEqual(-3.0, RoundOff(-2.5, 1.0));
      }

      TEST_METHOD(RoundOff_SmallNegative_PositiveZero)
      {
         Float64 result = RoundOff(-0.4, 1.0);
         Assert::AreEqual(0.0, result);
         Assert::IsFalse(std::signbit(result)); // no negative zero
      }

      TEST_METHOD(RoundOff_LargestFiniteAndInfinity_Unchanged)
      {
         Assert::AreEqual(Float64_Max, RoundOff(Float64_Max, 1.0));
         Assert::AreEqual(Inf, RoundOff(Inf, 1.0));
         Assert::AreEqual(-Inf, RoundOff(-Inf, 1.0));
      }

      TEST_METHOD(RoundOff_NaN_NaN)
      {
         Assert::IsTrue(std::isnan(RoundOff(NaN, 1.0)));
      }

      ///////////////////////////////////////////////////////////////////
      // FloorOff(a, multiple), FloorOffTol

      TEST_METHOD(FloorOff_Positive_MultipleBelow)
      {
         Assert::AreEqual(6.0, FloorOff(7.3, 2.0));
         Assert::AreEqual(0.0, FloorOff(0.5, 1.0));
         Assert::AreEqual(0.2, FloorOff(0.25, 0.1), EXACT_TOL);
      }

      TEST_METHOD(FloorOff_ExactMultiple_Unchanged)
      {
         Assert::AreEqual(6.0, FloorOff(6.0, 2.0));
         Assert::AreEqual(-6.0, FloorOff(-6.0, 2.0));
         Assert::AreEqual(0.0, FloorOff(0.0, 2.0));
      }

      TEST_METHOD(FloorOff_Negative_MultipleBelow)
      {
         Assert::AreEqual(-8.0, FloorOff(-7.3, 2.0));
         Assert::AreEqual(-1.0, FloorOff(-0.5, 1.0));
      }

      TEST_METHOD(FloorOff_LargestFiniteAndInfinity_Unchanged)
      {
         Assert::AreEqual(Float64_Max, FloorOff(Float64_Max, 1.0));
         Assert::AreEqual(Inf, FloorOff(Inf, 1.0));
      }

      TEST_METHOD(FloorOff_QuotientBeyondLong_Correct)
      {
         // quotients beyond the range of a 32-bit long, and -Inf
         Assert::AreEqual(1.0e10, FloorOff(1.0e10 + 0.5, 1.0));
         Assert::AreEqual(-1.0e10 - 1, FloorOff(-1.0e10 - 0.5, 1.0));
         Assert::AreEqual(-Inf, FloorOff(-Inf, 1.0));
      }

      TEST_METHOD(FloorCeilOff_WithinLongRange_SameAsLongFormula)
      {
         // FloorOff, CeilOff and their Tol forms once truncated a/multiple through a
         // 32-bit long. Within that range std::trunc gives exactly the same results.
         auto floor_long = [](Float64 a, Float64 m)
         {
            Float64 tst = (Float64)((long)(a / m) * m);
            return tst == a ? a : 0 <= a ? tst : (Float64)((long)(a / m - 1) * m);
         };
         auto ceil_long = [](Float64 a, Float64 m)
         {
            Float64 tst = (Float64)((long)(a / m) * m);
            return tst == a ? a : 0 < a ? (Float64)((long)(a / m + 1) * m) : tst;
         };
         auto floor_tol_long = [](Float64 a, Float64 m)
         {
            Float64 tst = (Float64)((long)(a / m) * m);
            return IsEqual(tst, a) ? a : 0 <= a ? tst : (Float64)((long)(a / m - 1) * m);
         };
         auto ceil_tol_long = [](Float64 a, Float64 m)
         {
            Float64 tst = (Float64)((long)(a / m) * m);
            return IsEqual(tst, a) ? a : 0 < a ? (Float64)((long)(a / m + 1) * m) : tst;
         };

         const Float64 multiples[] = { 0.001, 0.1, 0.25, 1.0, 2.0, 6.0, 100.0, 6894.757 * 100 };
         unsigned int seed = 12345; // fixed seed: deterministic
         auto next = [&seed]() { seed = seed * 1103515245u + 12345u; return (seed >> 8) / Float64(1 << 24); };
         for (auto m : multiples)
         {
            for (int k = -50; k <= 50; k++)
            {
               for (Float64 a : { k * m, k * m + m / 3, k * m - m / 7, (k + next()) * m * 1000 })
               {
                  Assert::AreEqual(floor_long(a, m), FloorOff(a, m));
                  Assert::AreEqual(ceil_long(a, m), CeilOff(a, m));
                  Assert::AreEqual(floor_tol_long(a, m), FloorOffTol(a, m));
                  Assert::AreEqual(ceil_tol_long(a, m), CeilOffTol(a, m));
               }
            }
         }
      }

      TEST_METHOD(FloorOffTol_ExactMultiple_Unchanged)
      {
         Assert::AreEqual(6.0, FloorOffTol(6.0, 2.0));
         Assert::AreEqual(-6.0, FloorOffTol(-6.0, 2.0));
      }

      TEST_METHOD(FloorOffTol_AboveMultipleWithinTolerance_ReturnsValue)
      {
         // within tolerance of a multiple, the value itself is returned (not the multiple)
         Assert::AreEqual(6.000001, FloorOffTol(6.000001, 2.0));
      }

      TEST_METHOD(FloorOffTol_BeyondTolerance_MultipleBelow)
      {
         Assert::AreEqual(6.0, FloorOffTol(7.3, 2.0));
         Assert::AreEqual(-8.0, FloorOffTol(-7.3, 2.0));
      }

      TEST_METHOD(FloorOffTol_LargestFiniteAndInfinity_Unchanged)
      {
         Assert::AreEqual(Float64_Max, FloorOffTol(Float64_Max, 1.0));
         Assert::AreEqual(Inf, FloorOffTol(Inf, 1.0));
         Assert::AreEqual(-Inf, FloorOffTol(-Inf, 1.0));
         Assert::AreEqual(1.0e10, FloorOffTol(1.0e10 + 0.5, 1.0));
      }

      TEST_METHOD(FloorCeilOff_NaN_NaN)
      {
         Assert::IsTrue(std::isnan(FloorOff(NaN, 1.0)));
         Assert::IsTrue(std::isnan(CeilOff(NaN, 1.0)));
         Assert::IsTrue(std::isnan(FloorOffTol(NaN, 1.0)));
         Assert::IsTrue(std::isnan(CeilOffTol(NaN, 1.0)));
      }

      ///////////////////////////////////////////////////////////////////
      // CeilOff(a, multiple), CeilOffTol

      TEST_METHOD(CeilOff_Positive_MultipleAbove)
      {
         Assert::AreEqual(8.0, CeilOff(7.3, 2.0));
         Assert::AreEqual(1.0, CeilOff(0.5, 1.0));
      }

      TEST_METHOD(CeilOff_ExactMultiple_Unchanged)
      {
         Assert::AreEqual(6.0, CeilOff(6.0, 2.0));
         Assert::AreEqual(-6.0, CeilOff(-6.0, 2.0));
         Assert::AreEqual(0.0, CeilOff(0.0, 2.0));
      }

      TEST_METHOD(CeilOff_Negative_MultipleAbove)
      {
         Assert::AreEqual(-6.0, CeilOff(-7.3, 2.0));
         Assert::AreEqual(0.0, CeilOff(-0.5, 1.0));
      }

      TEST_METHOD(CeilOff_LargestFiniteAndInfinity_Unchanged)
      {
         Assert::AreEqual(Float64_Max, CeilOff(Float64_Max, 1.0));
         Assert::AreEqual(Inf, CeilOff(Inf, 1.0));
      }

      TEST_METHOD(CeilOff_QuotientBeyondLong_Correct)
      {
         // quotients beyond the range of a 32-bit long, and -Inf
         Assert::AreEqual(1.0e10 + 1, CeilOff(1.0e10 + 0.5, 1.0));
         Assert::AreEqual(-1.0e10, CeilOff(-1.0e10 - 0.5, 1.0));
         Assert::AreEqual(-Inf, CeilOff(-Inf, 1.0));
      }

      TEST_METHOD(CeilOffTol_AboveMultipleWithinTolerance_ReturnsValue)
      {
         // CeilOff would go up to the next multiple; within tolerance the value is kept
         Assert::AreEqual(8.0, CeilOff(6.000001, 2.0));
         Assert::AreEqual(6.000001, CeilOffTol(6.000001, 2.0));
      }

      TEST_METHOD(CeilOffTol_BeyondTolerance_MultipleAbove)
      {
         Assert::AreEqual(8.0, CeilOffTol(7.3, 2.0));
         Assert::AreEqual(-6.0, CeilOffTol(-7.3, 2.0));
         Assert::AreEqual(6.0, CeilOffTol(5.9999999, 2.0));
      }

      TEST_METHOD(CeilOffTol_LargestFiniteAndInfinity_Unchanged)
      {
         Assert::AreEqual(Float64_Max, CeilOffTol(Float64_Max, 1.0));
         Assert::AreEqual(Inf, CeilOffTol(Inf, 1.0));
         Assert::AreEqual(-Inf, CeilOffTol(-Inf, 1.0));
         Assert::AreEqual(1.0e10 + 1, CeilOffTol(1.0e10 + 0.5, 1.0));
      }

      ///////////////////////////////////////////////////////////////////
      // Sign, BinarySign

      TEST_METHOD(Sign_NegativeZeroPositive)
      {
         Assert::AreEqual(-1, Sign(-3.0));
         Assert::AreEqual(0, Sign(0.0));
         Assert::AreEqual(0, Sign(-0.0));
         Assert::AreEqual(1, Sign(2.0));
         Assert::AreEqual(-1, Sign(-5));
         Assert::AreEqual(1, Sign(5));
      }

      TEST_METHOD(Sign_Infinity)
      {
         Assert::AreEqual(1, Sign(Inf));
         Assert::AreEqual(-1, Sign(-Inf));
      }

      TEST_METHOD(Sign_NaN_Zero)
      {
         Assert::AreEqual(0, Sign(NaN));
      }

      TEST_METHOD(BinarySign_ZeroIsPositive)
      {
         Assert::AreEqual(-1, BinarySign(-3.0));
         Assert::AreEqual(1, BinarySign(0.0));
         Assert::AreEqual(1, BinarySign(-0.0));
         Assert::AreEqual(1, BinarySign(2.0));
         Assert::AreEqual(-1, BinarySign(-5));
      }

      ///////////////////////////////////////////////////////////////////
      // LinInterp(a, l, h, delta), LinInterpLine

      TEST_METHOD(LinInterp_Inside)
      {
         Assert::AreEqual(12.5, LinInterp(0.25, 10.0, 20.0, 1.0));
         Assert::AreEqual(17.5, LinInterp(3.0, 10.0, 20.0, 4.0));
      }

      TEST_METHOD(LinInterp_Ends)
      {
         Assert::AreEqual(10.0, LinInterp(0.0, 10.0, 20.0, 4.0));
         Assert::AreEqual(20.0, LinInterp(4.0, 10.0, 20.0, 4.0));
      }

      TEST_METHOD(LinInterp_Outside_Extrapolates)
      {
         Assert::AreEqual(30.0, LinInterp(2.0, 10.0, 20.0, 1.0));
         Assert::AreEqual(0.0, LinInterp(-1.0, 10.0, 20.0, 1.0));
      }

      TEST_METHOD(LinInterp_ZeroDelta_ReturnsLow)
      {
         Assert::AreEqual(10.0, LinInterp(0.5, 10.0, 20.0, 0.0));
      }

      TEST_METHOD(LinInterp_DecreasingValues)
      {
         Assert::AreEqual(17.5, LinInterp(0.25, 20.0, 10.0, 1.0));
      }

      TEST_METHOD(LinInterp_IntegralDistance_NotTruncated)
      {
         // 1/4 of the way: the factor must not be truncated to 0 for integral H
         Assert::AreEqual(12.5, LinInterp((IndexType)1, 10.0, 20.0, (IndexType)4));
         Assert::AreEqual(12.5, LinInterp(1, 10.0, 20.0, 4));
      }

      TEST_METHOD(LinInterpLine_Inside)
      {
         Assert::AreEqual(25.0, LinInterpLine(0.0, 0.0, 10.0, 100.0, 2.5));
         Assert::AreEqual(5.0, LinInterpLine(0.0, 10.0, 10.0, 0.0, 5.0));
      }

      TEST_METHOD(LinInterpLine_Ends)
      {
         Assert::AreEqual(0.0, LinInterpLine(0.0, 0.0, 10.0, 100.0, 0.0));
         Assert::AreEqual(100.0, LinInterpLine(0.0, 0.0, 10.0, 100.0, 10.0));
      }

      TEST_METHOD(LinInterpLine_Outside_Extrapolates)
      {
         Assert::AreEqual(200.0, LinInterpLine(0.0, 0.0, 10.0, 100.0, 20.0));
         Assert::AreEqual(-50.0, LinInterpLine(0.0, 0.0, 10.0, 100.0, -5.0));
      }

      TEST_METHOD(LinInterpLine_Horizontal_ReturnsY)
      {
         Assert::AreEqual(7.0, LinInterpLine(0.0, 7.0, 10.0, 7.0, 3.0));
      }

      ///////////////////////////////////////////////////////////////////
      // ForceIntoRange(l, v, h)

      TEST_METHOD(ForceIntoRange_Inside_Unchanged)
      {
         Assert::AreEqual(1.5, ForceIntoRange(1.0, 1.5, 2.0));
      }

      TEST_METHOD(ForceIntoRange_Outside_Limit)
      {
         Assert::AreEqual(1.0, ForceIntoRange(1.0, 0.5, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, 2.5, 2.0));
         Assert::AreEqual(1.0, ForceIntoRange(1.0, -Inf, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, Inf, 2.0));
      }

      TEST_METHOD(ForceIntoRange_AtLimits_Unchanged)
      {
         Assert::AreEqual(1.0, ForceIntoRange(1.0, 1.0, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, 2.0, 2.0));
      }

      TEST_METHOD(ForceIntoRange_Integer)
      {
         Assert::AreEqual(3, ForceIntoRange(3, -1, 7));
         Assert::AreEqual(7, ForceIntoRange(3, 9, 7));
         Assert::AreEqual(5, ForceIntoRange(3, 5, 7));
      }

      TEST_METHOD(ForceIntoRange_NaN_NaN)
      {
         Assert::IsTrue(std::isnan(ForceIntoRange(1.0, NaN, 2.0)));
      }

      ///////////////////////////////////////////////////////////////////
      // Max, Min and their indices

      TEST_METHOD(Max_TwoThreeFour)
      {
         Assert::AreEqual(2.0, Max(1.0, 2.0));
         Assert::AreEqual(2.0, Max(2.0, 1.0));
         Assert::AreEqual(3.0, Max(1.0, 3.0, 2.0));
         Assert::AreEqual(4.0, Max(1.0, 2.0, 3.0, 4.0));
         Assert::AreEqual(4.0, Max(4.0, 3.0, 2.0, 1.0));
         Assert::AreEqual(-1.0, Max(-1.0, -2.0));
      }

      TEST_METHOD(Min_TwoThreeFour)
      {
         Assert::AreEqual(1.0, Min(1.0, 2.0));
         Assert::AreEqual(1.0, Min(2.0, 1.0));
         Assert::AreEqual(1.0, Min(2.0, 1.0, 3.0));
         Assert::AreEqual(1.0, Min(1.0, 2.0, 3.0, 4.0));
         Assert::AreEqual(1.0, Min(4.0, 3.0, 2.0, 1.0));
         Assert::AreEqual(-2.0, Min(-1.0, -2.0));
      }

      TEST_METHOD(MaxIndex_TwoThreeFour)
      {
         Assert::AreEqual((IndexType)1, MaxIndex(1.0, 2.0));
         Assert::AreEqual((IndexType)0, MaxIndex(2.0, 1.0));
         Assert::AreEqual((IndexType)0, MaxIndex(3.0, 1.0, 2.0));
         Assert::AreEqual((IndexType)1, MaxIndex(1.0, 3.0, 2.0));
         Assert::AreEqual((IndexType)2, MaxIndex(1.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)0, MaxIndex(4.0, 1.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)1, MaxIndex(1.0, 4.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)2, MaxIndex(1.0, 2.0, 4.0, 3.0));
         Assert::AreEqual((IndexType)3, MaxIndex(1.0, 2.0, 3.0, 4.0));
      }

      TEST_METHOD(MaxIndex_TieWithinTolerance_FirstWins)
      {
         Assert::AreEqual((IndexType)0, MaxIndex(2.0, 2.0));
         Assert::AreEqual((IndexType)0, MaxIndex(2.0, 2.0 + TOLERANCE / 2)); // b is larger, but within tolerance
         Assert::AreEqual((IndexType)1, MaxIndex(1.0, 3.0, 3.0));
      }

      TEST_METHOD(MinIndex_TwoThreeFour)
      {
         Assert::AreEqual((IndexType)0, MinIndex(1.0, 2.0));
         Assert::AreEqual((IndexType)1, MinIndex(2.0, 1.0));
         Assert::AreEqual((IndexType)0, MinIndex(1.0, 3.0, 2.0));
         Assert::AreEqual((IndexType)1, MinIndex(3.0, 1.0, 2.0));
         Assert::AreEqual((IndexType)2, MinIndex(3.0, 2.0, 1.0));
         Assert::AreEqual((IndexType)0, MinIndex(1.0, 4.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)1, MinIndex(4.0, 1.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)2, MinIndex(4.0, 2.0, 1.0, 3.0));
         Assert::AreEqual((IndexType)3, MinIndex(4.0, 2.0, 3.0, 1.0));
      }

      TEST_METHOD(MinIndex_TieWithinTolerance_FirstWins)
      {
         Assert::AreEqual((IndexType)0, MinIndex(2.0, 2.0));
         Assert::AreEqual((IndexType)0, MinIndex(2.0, 2.0 - TOLERANCE / 2));
      }

      ///////////////////////////////////////////////////////////////////
      // MaxMagnitude, MinMagnitude and their indices

      TEST_METHOD(MaxMagnitude_KeepsSign)
      {
         Assert::AreEqual(-5.0, MaxMagnitude(-5.0, 3.0));
         Assert::AreEqual(5.0, MaxMagnitude(5.0, -3.0));
         Assert::AreEqual(-7.0, MaxMagnitude(1.0, -7.0, 3.0));
         Assert::AreEqual(-9.0, MaxMagnitude(1.0, 2.0, -3.0, -9.0));
         Assert::AreEqual(9.0, MaxMagnitude(9.0, 2.0, -3.0, -1.0));
      }

      TEST_METHOD(MaxMagnitude_Tie_LaterValue)
      {
         Assert::AreEqual(3.0, MaxMagnitude(-3.0, 3.0));
         Assert::AreEqual(-3.0, MaxMagnitude(3.0, -3.0));
      }

      TEST_METHOD(MinMagnitude_KeepsSign)
      {
         Assert::AreEqual(3.0, MinMagnitude(-5.0, 3.0));
         Assert::AreEqual(-3.0, MinMagnitude(5.0, -3.0));
         Assert::AreEqual(1.0, MinMagnitude(-7.0, 1.0, 3.0));
         Assert::AreEqual(-1.0, MinMagnitude(9.0, 2.0, -3.0, -1.0));
      }

      TEST_METHOD(MinMagnitude_Tie_FirstValue)
      {
         Assert::AreEqual(-3.0, MinMagnitude(-3.0, 3.0));
         Assert::AreEqual(3.0, MinMagnitude(3.0, -3.0));
      }

      TEST_METHOD(MaxMagnitudeIndex_Two)
      {
         Assert::AreEqual((IndexType)0, MaxMagnitudeIndex(-5.0, 3.0));
         Assert::AreEqual((IndexType)1, MaxMagnitudeIndex(1.0, -3.0));
         Assert::AreEqual((IndexType)1, MaxMagnitudeIndex(-3.0, 3.0)); // tie: the later value
      }

      TEST_METHOD(MaxMagnitudeIndex_ThreeAndFour)
      {
         // every position can win (XBeamRate's LoadRater relies on 2 and 3 for the maximum envelope)
         Assert::AreEqual((IndexType)0, MaxMagnitudeIndex(5.0, 1.0, 2.0));
         Assert::AreEqual((IndexType)1, MaxMagnitudeIndex(1.0, -7.0, 3.0));
         Assert::AreEqual((IndexType)2, MaxMagnitudeIndex(1.0, 2.0, -9.0));
         Assert::AreEqual((IndexType)0, MaxMagnitudeIndex(-9.0, 1.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)1, MaxMagnitudeIndex(1.0, 9.0, 2.0, 3.0));
         Assert::AreEqual((IndexType)2, MaxMagnitudeIndex(1.0, 2.0, -9.0, 3.0));
         Assert::AreEqual((IndexType)3, MaxMagnitudeIndex(1.0, 2.0, 3.0, 9.0));
      }

      TEST_METHOD(MinMagnitudeIndex_Two)
      {
         Assert::AreEqual((IndexType)1, MinMagnitudeIndex(-5.0, 3.0));
         Assert::AreEqual((IndexType)0, MinMagnitudeIndex(2.0, -7.0));
         Assert::AreEqual((IndexType)0, MinMagnitudeIndex(-3.0, 3.0)); // tie: the first value
      }

      TEST_METHOD(MinMagnitudeIndex_ThreeAndFour)
      {
         // every position can win
         Assert::AreEqual((IndexType)1, MinMagnitudeIndex(5.0, 1.0, 2.0));
         Assert::AreEqual((IndexType)2, MinMagnitudeIndex(5.0, 3.0, -1.0));
         Assert::AreEqual((IndexType)0, MinMagnitudeIndex(-1.0, 9.0, 8.0, 7.0));
         Assert::AreEqual((IndexType)3, MinMagnitudeIndex(9.0, 8.0, 7.0, 1.0));
      }

      TEST_METHOD(MagnitudeIndex_AllCombinations_PointAtTheMagnitudeValue)
      {
         // Every combination of three and four values from the set below, including ties
         // and equal magnitudes of opposite sign. The expected index is found by a plain
         // search: for Max, the last value of greatest magnitude; for Min, the first value
         // of least magnitude. The value there must be what MaxMagnitude/MinMagnitude return.
         const Float64 values[] = { -3.0, -1.0, 0.0, 1.0, 3.0 };
         auto expected_max = [](const std::vector<Float64>& v)
         {
            IndexType index = 0;
            for (IndexType i = 1; i < v.size(); i++) { if (!(fabs(v[i]) < fabs(v[index]))) index = i; }
            return index;
         };
         auto expected_min = [](const std::vector<Float64>& v)
         {
            IndexType index = 0;
            for (IndexType i = 1; i < v.size(); i++) { if (fabs(v[i]) < fabs(v[index])) index = i; }
            return index;
         };

         for (auto a : values) for (auto b : values) for (auto c : values)
         {
            std::vector<Float64> v{ a, b, c };
            IndexType imax = MaxMagnitudeIndex(a, b, c);
            IndexType imin = MinMagnitudeIndex(a, b, c);
            Assert::AreEqual(expected_max(v), imax);
            Assert::AreEqual(expected_min(v), imin);
            Assert::AreEqual(MaxMagnitude(a, b, c), v[imax]);
            Assert::AreEqual(MinMagnitude(a, b, c), v[imin]);

            for (auto d : values)
            {
               std::vector<Float64> w{ a, b, c, d };
               imax = MaxMagnitudeIndex(a, b, c, d);
               imin = MinMagnitudeIndex(a, b, c, d);
               Assert::AreEqual(expected_max(w), imax);
               Assert::AreEqual(expected_min(w), imin);
               Assert::AreEqual(MaxMagnitude(a, b, c, d), w[imax]);
               Assert::AreEqual(MinMagnitude(a, b, c, d), w[imin]);
            }
         }
      }

      ///////////////////////////////////////////////////////////////////
      // PercentError(approx, exact), PercentChange(a, b), PercentDifference(a, b)

      TEST_METHOD(PercentError_PositiveExact)
      {
         Assert::AreEqual(10.0, PercentError(110.0, 100.0), EXACT_TOL);
         Assert::AreEqual(10.0, PercentError(90.0, 100.0), EXACT_TOL);
         Assert::AreEqual(0.0, PercentError(100.0, 100.0));
      }

      TEST_METHOD(PercentError_ZeroExact_Zero)
      {
         Assert::AreEqual(0.0, PercentError(5.0, 0.0));
      }

      TEST_METHOD(PercentError_NegativeExact_Positive)
      {
         // the error is relative to |exact|
         Assert::AreEqual(10.0, PercentError(-110.0, -100.0), EXACT_TOL);
      }

      TEST_METHOD(PercentChange_IncreaseAndDecrease)
      {
         Assert::AreEqual(10.0, PercentChange(100.0, 110.0), EXACT_TOL);
         Assert::AreEqual(-10.0, PercentChange(100.0, 90.0), EXACT_TOL);
         Assert::AreEqual(0.0, PercentChange(100.0, 100.0));
      }

      TEST_METHOD(PercentChange_ZeroOld_Zero)
      {
         Assert::AreEqual(0.0, PercentChange(0.0, 5.0));
      }

      TEST_METHOD(PercentDifference_Symmetric)
      {
         Assert::AreEqual(20.0, PercentDifference(90.0, 110.0), EXACT_TOL);
         Assert::AreEqual(20.0, PercentDifference(110.0, 90.0), EXACT_TOL);
         Assert::AreEqual(0.0, PercentDifference(100.0, 100.0));
      }

      TEST_METHOD(PercentDifference_ZeroSum_Zero)
      {
         Assert::AreEqual(0.0, PercentDifference(0.0, 0.0));
         Assert::AreEqual(0.0, PercentDifference(5.0, -5.0));
      }

      TEST_METHOD(PercentDifference_NegativeValues_Positive)
      {
         // the difference is relative to the magnitude of the average
         Assert::AreEqual(20.0, PercentDifference(-90.0, -110.0), EXACT_TOL);
         Assert::AreEqual(20.0, PercentDifference(-110.0, -90.0), EXACT_TOL);
      }

      ///////////////////////////////////////////////////////////////////
      // IsEven, IsOdd

      TEST_METHOD(IsEven_IsOdd)
      {
         Assert::IsTrue(IsEven(0));
         Assert::IsTrue(IsEven(2));
         Assert::IsTrue(IsEven(-2));
         Assert::IsFalse(IsEven(3));
         Assert::IsFalse(IsEven(-3));

         Assert::IsFalse(IsOdd(0));
         Assert::IsTrue(IsOdd(3));
         Assert::IsTrue(IsOdd(-3));
         Assert::IsFalse(IsOdd(-2));

         Assert::IsTrue(IsEven((IndexType)4));
         Assert::IsTrue(IsOdd((IndexType)5));
      }

      ///////////////////////////////////////////////////////////////////
      // linspace(a, b, N)

      TEST_METHOD(linspace_EvenSpacingIncludesEnds)
      {
         auto xs = linspace(0.0, 1.0, 5);
         Assert::AreEqual((size_t)5, xs.size());
         Assert::AreEqual(0.0, xs[0]);
         Assert::AreEqual(0.25, xs[1], EXACT_TOL);
         Assert::AreEqual(0.5, xs[2], EXACT_TOL);
         Assert::AreEqual(0.75, xs[3], EXACT_TOL);
         Assert::AreEqual(1.0, xs[4], EXACT_TOL);
      }

      TEST_METHOD(linspace_InexactSpacing_EndWithinRoundOff)
      {
         auto xs = linspace(0.0, 700.0, 50);
         Assert::AreEqual((size_t)50, xs.size());
         Assert::AreEqual(700.0, xs.back(), 1.0e-9);
      }

      TEST_METHOD(linspace_Decreasing)
      {
         auto xs = linspace(1.0, -1.0, 3);
         Assert::AreEqual(1.0, xs[0]);
         Assert::AreEqual(0.0, xs[1], EXACT_TOL);
         Assert::AreEqual(-1.0, xs[2], EXACT_TOL);
      }

      TEST_METHOD(linspace_TwoPoints_Ends)
      {
         auto xs = linspace(2.0, 5.0, 2);
         Assert::AreEqual((size_t)2, xs.size());
         Assert::AreEqual(2.0, xs[0]);
         Assert::AreEqual(5.0, xs[1]);
      }

      TEST_METHOD(linspace_OnePoint_Start)
      {
         auto xs = linspace(2.0, 5.0, 1);
         Assert::AreEqual((size_t)1, xs.size());
         Assert::AreEqual(2.0, xs[0]);
      }

      TEST_METHOD(linspace_NoPoints_Empty)
      {
         Assert::IsTrue(linspace(2.0, 5.0, 0).empty());
      }

      ///////////////////////////////////////////////////////////////////
      // Angles

      TEST_METHOD(ToRadians_KnownAngles)
      {
         Assert::AreEqual(0.0, ToRadians(0.0));
         Assert::AreEqual(M_PI, ToRadians(180.0), EXACT_TOL);
         Assert::AreEqual(-M_PI / 2, ToRadians(-90.0), EXACT_TOL);
         Assert::AreEqual(TWO_PI, ToRadians(360.0), EXACT_TOL);
      }

      TEST_METHOD(ToDegrees_KnownAngles)
      {
         Assert::AreEqual(0.0, ToDegrees(0.0));
         Assert::AreEqual(180.0, ToDegrees(M_PI), EXACT_TOL);
         Assert::AreEqual(90.0, ToDegrees(PI_OVER_2), EXACT_TOL);
         Assert::AreEqual(-360.0, ToDegrees(-TWO_PI), EXACT_TOL);
      }

      TEST_METHOD(ToRadians_ToDegrees_RoundTrip)
      {
         for (int i = -720; i <= 720; i += 15)
         {
            Float64 deg = i + 0.123;
            Assert::AreEqual(deg, ToDegrees(ToRadians(deg)), 1.0e-10);
         }
      }

      TEST_METHOD(AngleConstants)
      {
         Assert::AreEqual(6.28318530717958647692, TWO_PI, EXACT_TOL);
         Assert::AreEqual(1.57079632679489661923, PI_OVER_2, EXACT_TOL);
      }

      // Preconditions: a non-positive multiple or accuracy, a negative tolerance and a vertical line are caller errors

      TEST_METHOD(IsNearby_ZeroTolerance_Allowed)
      {
         Assert::IsTrue(IsNearby(1.0, 1.0, 0.0));
         Assert::IsFalse(IsNearby(1.0, 1.0 + 1.0e-15, 0.0));
      }

      TEST_METHOD(IsNearby_NegativeOrNaNTolerance_Precondition)
      {
         ExpectGeneralPrecondition([] { IsNearby(1.0, 1.0, -1.0e-9); });
         ExpectGeneralPrecondition([] { IsNearby(1.0, 1.0, NaN); });
      }

      TEST_METHOD(RoundOff_NonPositiveAccuracy_Precondition)
      {
         ExpectGeneralPrecondition([] { RoundOff(1.0, 0.0); });
         ExpectGeneralPrecondition([] { RoundOff(1.0, -0.5); });
         ExpectGeneralPrecondition([] { RoundOff(1.0, NaN); });
      }

      TEST_METHOD(FloorOff_NonPositiveMultiple_Precondition)
      {
         ExpectGeneralPrecondition([] { FloorOff(1.0, 0.0); });
         ExpectGeneralPrecondition([] { FloorOff(1.0, -0.5); });
      }

      TEST_METHOD(FloorOffTol_NonPositiveMultiple_Precondition)
      {
         ExpectGeneralPrecondition([] { FloorOffTol(1.0, 0.0); });
         ExpectGeneralPrecondition([] { FloorOffTol(1.0, -0.5); });
      }

      TEST_METHOD(CeilOff_NonPositiveMultiple_Precondition)
      {
         ExpectGeneralPrecondition([] { CeilOff(1.0, 0.0); });
         ExpectGeneralPrecondition([] { CeilOff(1.0, -0.5); });
      }

      TEST_METHOD(CeilOffTol_NonPositiveMultiple_Precondition)
      {
         ExpectGeneralPrecondition([] { CeilOffTol(1.0, 0.0); });
         ExpectGeneralPrecondition([] { CeilOffTol(1.0, -0.5); });
      }

      TEST_METHOD(RoundFloorCeil_SmallestPositiveMultiple_Allowed)
      {
         // just above the boundary: any positive multiple is accepted
         const Float64 tiny = std::numeric_limits<Float64>::denorm_min();
         Assert::AreEqual(0.0, RoundOff(0.0, tiny));
         Assert::AreEqual(0.0, FloorOff(0.0, tiny));
         Assert::AreEqual(0.0, CeilOff(0.0, tiny));
      }

      TEST_METHOD(LinInterpLine_VerticalLine_Precondition)
      {
         auto e = ExpectGeneralPrecondition([] { LinInterpLine(1.0, 0.0, 1.0, 2.0, 1.0); });
         Assert::IsTrue(e.GetErrorMessage().find(_T("x1 != x2")) != std::_tstring::npos);
      }

   private:
      template <class F>
      static WBFL::System::XProgrammingError ExpectGeneralPrecondition(F&& f)
      {
         auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>(std::forward<F>(f));
         Assert::IsTrue(WBFL::System::XProgrammingError::Reason::General == e.GetReasonCode());
         return e;
      }
   };
}
