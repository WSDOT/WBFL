///////////////////////////////////////////////////////////////////////
// WBFL - Washington Bridge Foundation Libraries
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

/// \file MathEx.h
/// \brief Numeric helpers used throughout WBFL and the applications: comparisons
/// with a tolerance, rounding, interpolation, minimum and maximum, percentages,
/// and angle conversions.
///
/// **Tolerances are absolute.** The comparisons treat two values as equal when
/// they differ by no more than the tolerance, whatever their size. The default
/// is #TOLERANCE; choose a tolerance that suits the units and size of the values.
///
/// **Inequalities follow the number-line convention.** IsLT(), IsLE(), IsGT() and
/// IsGE() take their arguments in number-line order, the left (smaller) value
/// first, so each call reads like the inequality it tests: `IsLT(value, threshold)`
/// is value < threshold, and `IsGT(threshold, value)` is threshold < value, that is,
/// value > threshold.
///
/// Known bugs are marked \\bug on the functions concerned. Each has an ignored test
/// in `Math/MathUnitTests/TestMathEx.cpp` that describes the correct behaviour.

#include <WBFLTypes.h>

// Use the M_PI provided by the Windows SDK.
#if !defined(_USE_MATH_DEFINES)
#define _USE_MATH_DEFINES
#endif
#include <math.h>
#include <cmath>
#include <cassert>
#include <xutility>
#include <limits>
#include <vector>

#if !defined TOLERANCE
/// The default absolute tolerance of the comparisons in this file (1.0e-5).
/// A source file may define its own TOLERANCE before including MathEx.h.
#define TOLERANCE 0.00001
#endif // TOLERANCE

/// Returns true if value is within tolerance of zero: -tolerance <= value <= tolerance.
/// @param value the value to test
/// @param tolerance the absolute tolerance, 0 or more
/// @return true if value is within tolerance of zero; false for NaN and infinities
template <class T>
inline bool IsZero(const T& value, T tolerance = TOLERANCE)
{   return (-tolerance <= value && value <= tolerance);   }

/// Returns true if val1 and val2 differ by no more than tolerance.
/// The tolerance is absolute (see the file description).
/// @param val1 the first value
/// @param val2 the second value
/// @param tolerance the absolute tolerance, 0 or more
/// @return true if |val1 - val2| <= tolerance; false if either value is NaN
/// \bug IsEqual(Inf, Inf) is false, because Inf - Inf is NaN.
template <class T>
inline bool IsEqual(const T& val1, const T& val2, T tolerance = TOLERANCE)
{   return IsZero(val1-val2,tolerance); }

/// Returns true if two indices are the same (exact comparison, no tolerance).
/// @param v1 the first index
/// @param v2 the second index
/// @return true if v1 == v2
inline bool IsEqual(IndexType v1, IndexType v2)
{
   return v1 == v2;
}

/// Returns true if value is in the closed range [minVal, maxVal]. Values within
/// tolerance of either end count as inside.
/// @param minVal the lower end of the range. The ends are not swapped, so if
///        minVal > maxVal only values at the ends are in range.
/// @param value the value to test
/// @param maxVal the upper end of the range
/// @param tolerance the absolute tolerance at the ends
/// @return true if value is in the range; false for NaN
template <class T>
inline bool InRange(const T& minVal, const T& value, const T& maxVal, T tolerance = TOLERANCE)
{   return (minVal < value) && (value < maxVal) ||
           IsEqual(minVal, value, tolerance) || IsEqual(value, maxVal, tolerance);  }

/// Returns true if value <= threshold, with a tolerance: value < threshold + tolerance.
/// Number-line order: value first, then threshold.
/// @param value the value to test
/// @param threshold the threshold
/// @param tolerance the absolute tolerance
/// @return true if value is less than, or within tolerance above, threshold; false for NaN
/// \bug A value exactly tolerance above threshold is not counted, although IsEqual()
/// counts that difference as equal.
template <class T>
inline bool IsLE(const T& value, const T& threshold, T tolerance = TOLERANCE)
{   return (value < (threshold + tolerance)); }

/// Returns true if value < threshold by more than tolerance.
/// Number-line order: value first, then threshold.
/// @param value the value to test
/// @param threshold the threshold
/// @param tolerance the absolute tolerance; a value within tolerance of threshold is not less
/// @return true if value is less than threshold and not equal to it within tolerance; false for NaN
template <class T>
inline bool IsLT(const T& value, const T& threshold, T tolerance = TOLERANCE)
{   return (value < threshold && !IsEqual(value,threshold,tolerance)); }

/// Returns true if value > threshold by more than tolerance.
/// Number-line order: threshold first, then value, so IsGT(0.0, x) tests 0 < x.
/// @param threshold the threshold
/// @param value the value to test
/// @param tolerance the absolute tolerance; a value within tolerance of threshold is not greater
/// @return true if value is greater than threshold and not equal to it within tolerance; false for NaN
template <class T>
inline bool IsGT(const T& threshold,const T& value, T tolerance = TOLERANCE)
{   return (threshold < value && !IsEqual(value,threshold,tolerance)); }

/// Returns true if value >= threshold, with a tolerance: threshold - tolerance < value.
/// Number-line order: threshold first, then value, so IsGE(0.0, x) tests 0 <= x.
/// @param threshold the threshold
/// @param value the value to test
/// @param tolerance the absolute tolerance
/// @return true if value is greater than, or within tolerance below, threshold; false for NaN
/// \bug A value exactly tolerance below threshold is not counted, although IsEqual()
/// counts that difference as equal.
template <class T>
inline bool IsGE(const T& threshold, const T& value, T tolerance = TOLERANCE)
{   return ((threshold - tolerance) < value); }

/// Returns true if val1 and val2 differ by no more than tolerance. The same test as
/// IsEqual() for Float64 values, with the tolerance checked.
/// @param val1 the first value
/// @param val2 the second value
/// @param tolerance the absolute tolerance; must be 0 or more (asserts)
/// @return true if |val1 - val2| <= tolerance; false if either value is NaN
inline bool IsNearby(Float64 val1, Float64 val2, Float64 tolerance = TOLERANCE)
{
   assert(0.0 <= tolerance);
   return fabs(val1-val2)<=tolerance;
}

/// Rounds a to the nearest whole number. Halves round away from zero (2.5 gives 3).
/// @param a the value to round; infinities and NaN are returned unchanged
/// @return the nearest whole number, as a T
/// \bug Negative values are truncated toward zero instead of rounded:
/// Round(-2.6) is -2, and Round(-2.5) is -2.
template <class T>
inline T Round(const T& a)
{
   Float64 i;
   if (0.5 <= modf(a,&i))
      return 0 <= a ? ceil(a) : floor(a);
   else
      return a < 0 ? ceil(a) : floor(a);
}

/// Rounds a to the nearest multiple of accuracy. Halves round away from zero, and
/// the result is never negative zero.
/// @param a the value to round. Float64_Max and +Inf are returned unchanged;
///        -Inf stays -Inf and NaN stays NaN.
/// @param accuracy the multiple to round to; must be greater than 0 (asserts)
/// @return the multiple of accuracy nearest to a
inline Float64 RoundOff(const Float64& a,Float64 accuracy)
{
   assert(0.0 < accuracy);
   if (a == Float64_Max || a == Float64_Inf)
   {
      return a;
   }

   Float64 i;
   if ( 0 <= a )
   {
      modf(a/accuracy+0.5,&i);
      return i*accuracy;
   }
   else
   {
      modf(0.5-a/accuracy,&i);
      i *= -accuracy;
      return IsZero(i) ? 0 : i;
   }
}

/// Returns the largest multiple of multiple that is less than or equal to a.
/// @param a the value. Float64_Max and +Inf are returned unchanged.
/// @param multiple the multiple; must be greater than 0 (asserts)
/// @return the multiple at or below a (FloorOff(-7.3, 2.0) is -8)
/// \bug a/multiple goes through a 32-bit long, so the result is wrong when
/// |a/multiple| exceeds 2,147,483,647, and -Inf is not handled.
inline Float64 FloorOff(const Float64& a,Float64 multiple)
{
   assert(0.0 < multiple);
   if (a == Float64_Max || a == Float64_Inf)
   {
      return a;
   }

   Float64 tst = (Float64)((long)(a/multiple)*multiple);
   if (tst == a)
   {
      return a;
   }
   else if (0 <= a)
   {
      return tst;
   }
   else
   {
      return (Float64)((long)(a / multiple - 1)*multiple);
   }
}

/// Like FloorOff(), but when a is within tolerance of the multiple next to it toward
/// zero, a itself is returned rather than that multiple. A value just below a
/// multiple is still floored to the multiple below it.
/// @param a the value. Float64_Max and +Inf are returned unchanged.
/// @param multiple the multiple; must be greater than 0 (asserts)
/// @param tolerance the absolute tolerance
/// @return the multiple at or below a, or a itself (see above)
/// \bug The same 32-bit long limit as FloorOff().
inline Float64 FloorOffTol(const Float64& a,Float64 multiple, Float64 tolerance = TOLERANCE)
{
   assert(0.0 < multiple);
   if (a == Float64_Max || a == Float64_Inf)
   {
      return a;
   }

   Float64 tst = (Float64)((long)(a/multiple)*multiple);
   if (IsEqual(tst, a, tolerance))
   {
      return a;
   }
   else if (0 <= a)
   {
      return tst;
   }
   else
   {
      return (Float64)((long)(a / multiple - 1)*multiple);
   }
}

/// Returns the smallest multiple of multiple that is greater than or equal to a.
/// @param a the value. Float64_Max and +Inf are returned unchanged.
/// @param multiple the multiple; must be greater than 0 (asserts)
/// @return the multiple at or above a (CeilOff(-7.3, 2.0) is -6)
/// \bug a/multiple goes through a 32-bit long, so the result is wrong when
/// |a/multiple| exceeds 2,147,483,647, and -Inf is not handled.
inline Float64 CeilOff(const Float64& a,Float64 multiple)
{
   assert(0.0 < multiple);
   if (a == Float64_Max || a == Float64_Inf)
   {
      return a;
   }

   Float64 tst = (Float64)((long)(a/multiple)*multiple);
   if (tst == a)
   {
      return a;
   }
   else if (0 < a)
   {
      return (Float64)((long)(a / multiple + 1)*multiple);
   }
   else
   {
      return tst;
   }
}

/// Like CeilOff(), but when a is within tolerance of the multiple next to it toward
/// zero, a itself is returned instead of going up to the next multiple:
/// CeilOffTol(6.000001, 2.0) is 6.000001, where CeilOff() gives 8.
/// @param a the value. Float64_Max and +Inf are returned unchanged.
/// @param multiple the multiple; must be greater than 0 (asserts)
/// @param tolerance the absolute tolerance
/// @return the multiple at or above a, or a itself (see above)
/// \bug The same 32-bit long limit as CeilOff().
inline Float64 CeilOffTol(const Float64& a,Float64 multiple, Float64 tolerance = TOLERANCE)
{
   assert(0.0 < multiple);
   if (a == Float64_Max || a == Float64_Inf)
   {
      return a;
   }

   Float64 tst = (Float64)((long)(a/multiple)*multiple);
   if (IsEqual(tst, a, tolerance))
   {
      return a;
   }
   else if (0 < a)
   {
      return (Float64)((long)(a / multiple + 1)*multiple);
   }
   else
   {
      return tst;
   }
}

/// Returns the sign of a (exact comparison with zero, no tolerance).
/// @param a the value
/// @return -1 if a < 0, 1 if a > 0, and 0 for zero (either sign) and NaN
template <class T>
inline int Sign(const T& a)
{
   return int( a < 0 ? -1 : a > 0 ? 1 : 0 );
}

/// Returns the sign of a as -1 or 1, counting zero as positive.
/// @param a the value
/// @return -1 if a < 0, otherwise 1 (including 0, -0 and NaN)
template <class T>
inline int BinarySign(const T& a)
{
   return int( a < 0 ? -1 : 1 );
}

/// Linear interpolation between two values.
/// @param a the distance from the point where the value is l. Distances outside
///        [0, delta] extrapolate. An integral distance type is allowed: the
///        factor a/delta is computed in floating point.
/// @param l the value at distance 0
/// @param h the value at distance delta
/// @param delta the distance between the two points; if it is 0, l is returned
/// @return l + (h - l)*a/delta
template <class H,class V>
inline V LinInterp( const H& a, const V& l,const V& h, const H& delta)
{
   if (delta == 0)
   {
      return l;
   }
   else
   {
#if (202002L <= _MSVC_LANG)
      auto t = static_cast<Float64>(a) / static_cast<Float64>(delta); // floating point so integral H does not truncate t to 0 or 1
      return static_cast<V>(std::lerp(l, h, t));
#else
      return l + (h - l) * (V)a / (V)delta;
#endif
   }
}

/// Returns y at x on the line through (x1, y1) and (x2, y2), extrapolating
/// outside [x1, x2].
/// @param x1 x of the first point
/// @param y1 y of the first point
/// @param x2 x of the second point
/// @param y2 y of the second point
/// @param x where to evaluate the line
/// @return y at x. For a vertical line (x1 == x2), y1 when x == x1; for any other
///         x there is no solution: asserts and returns infinity.
template <typename T>
inline T LinInterpLine(const T& x1, const T& y1, const T& x2, const T& y2, const T& x)
{
   auto dX = x - x1;
   auto deltaY = y2 - y1;
   auto deltaX = x2 - x1;
   if (deltaX == 0)
   {
      if (dX == 0)
      {
         return y1;
      }
      else
      {
         assert(false);
         return std::numeric_limits<T>::infinity(); // No Solution. For lack of better option
      }
   }
   else if (deltaY==0)
   {
      return y1;
   }
   else
   {
      return y1 + dX * deltaY / deltaX;
   }
}

#if (_MSVC_LANG < 202002L)
namespace std
{
   /// std::midpoint for builds older than C++20: the value halfway between a and b.
   inline Float64 midpoint(Float64 a, Float64 b) { return a + (b - a) / 2; }
};
#endif

/// Forces v into the range [l, h].
/// @param l the lower limit; must not be greater than h
/// @param v the value
/// @param h the upper limit
/// @return l if v <= l, h if v >= h, otherwise v (NaN is returned unchanged)
template <class T>
inline T ForceIntoRange(const T& l,const T& v,const T& h)
{
   return v <= l ? l : v >= h ? h : v;
}

/// Returns the larger of two values (exact comparison, no tolerance).
template <class T>
inline T Max(const T& a,const T& b)
{
   return max(a,b);
}

/// Returns the index of the larger of two values.
/// @return 0 for a, 1 for b. When the values are equal within #TOLERANCE, 0.
template <class T>
inline IndexType MaxIndex(const T& a,const T& b)
{
   T value = Max(a,b);
   if ( IsEqual(a,value) )
      return 0;

   return 1;
}

/// Returns the smaller of two values (exact comparison, no tolerance).
template <class T>
inline T Min(const T& a,const T& b)
{
   return min(a,b);
}

/// Returns the index of the smaller of two values.
/// @return 0 for a, 1 for b. When the values are equal within #TOLERANCE, 0.
template <class T>
inline IndexType MinIndex(const T& a,const T& b)
{
   T value = Min(a,b);
   if ( IsEqual(a,value) )
      return 0;

   return 1;
}

/// Returns the largest of three values (exact comparison, no tolerance).
template <class T>
inline T Max(const T& a,const T& b, const T& c)
{
   return Max(Max(a,b),c);
}

/// Returns the index of the largest of three values.
/// @return 0 for a, 1 for b, 2 for c. Of values equal within #TOLERANCE to the
///         largest, the first.
template <class T>
inline IndexType MaxIndex(const T& a,const T& b, const T& c)
{
   T value = Max(a,b,c);
   if ( IsEqual(a,value) )
      return 0;

   if ( IsEqual(b,value) )
      return 1;

   return 2;
}

/// Returns the smallest of three values (exact comparison, no tolerance).
template <class T>
inline T Min(const T& a,const T& b, const T& c)
{
   return Min(Min(a,b),c);
}

/// Returns the index of the smallest of three values.
/// @return 0 for a, 1 for b, 2 for c. Of values equal within #TOLERANCE to the
///         smallest, the first.
template <class T>
inline IndexType MinIndex(const T& a,const T& b, const T& c)
{
   T value = Min(a,b,c);
   if ( IsEqual(a,value) )
      return 0;

   if ( IsEqual(b,value) )
      return 1;

   return 2;
}

/// Returns the largest of four values (exact comparison, no tolerance).
template <class T>
inline T Max(const T& a,const T& b, const T& c, const T& d)
{
   return Max(Max(a,b),Max(c,d));
}

/// Returns the index of the largest of four values.
/// @return 0 for a, 1 for b, 2 for c, 3 for d. Of values equal within #TOLERANCE
///         to the largest, the first.
template <class T>
inline IndexType MaxIndex(const T& a,const T& b, const T& c, const T& d)
{
   T value = Max(a,b,c,d);
   if ( IsEqual(a,value) )
      return 0;

   if ( IsEqual(b,value) )
      return 1;

   if ( IsEqual(c,value) )
      return 2;

   return 3;
}

/// Returns the smallest of four values (exact comparison, no tolerance).
template <class T>
inline T Min(const T& a,const T& b, const T& c, const T& d)
{
   return Min(Min(a,b),Min(c,d));
}

/// Returns the index of the smallest of four values.
/// @return 0 for a, 1 for b, 2 for c, 3 for d. Of values equal within #TOLERANCE
///         to the smallest, the first.
template <class T>
inline IndexType MinIndex(const T& a,const T& b, const T& c, const T& d)
{
   T value = Min(a,b,c,d);
   if ( IsEqual(a,value) )
      return 0;

   if ( IsEqual(b,value) )
      return 1;

   if ( IsEqual(c,value) )
      return 2;

   return 3;
}

/// Returns the value with the greater magnitude (absolute value), keeping its sign.
/// @return a or b; on a tie (equal magnitudes), b
template <class T>
inline T MaxMagnitude(const T& a,const T& b)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return (fabs(b) < fabs(a) ? a : b);
}

/// Returns the value with the greatest magnitude (absolute value), keeping its sign.
/// @return a, b or c; on a tie (equal magnitudes), the later value
template <class T>
inline T MaxMagnitude(const T& a,const T& b,const T& c)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return MaxMagnitude(MaxMagnitude(a,b),c);
}

/// Returns the value with the greatest magnitude (absolute value), keeping its sign.
/// @return a, b, c or d; on a tie (equal magnitudes), the later value
template <class T>
inline T MaxMagnitude(const T& a,const T& b,const T& c,const T& d)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return MaxMagnitude(MaxMagnitude(a,b),MaxMagnitude(c,d));
}


/// Returns the index of the value with the greater magnitude (absolute value),
/// the value that MaxMagnitude(a, b) returns.
/// @return 0 for a, 1 for b; on a tie, 1
template <class T>
inline IndexType MaxMagnitudeIndex(const T& a,const T& b)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return (fabs(b) < fabs(a) ? 0 : 1);
}

/// Returns the index of the value with the greatest magnitude (absolute value),
/// the value that MaxMagnitude(a, b, c) returns.
/// @return 0 for a, 1 for b, 2 for c
/// \bug Passes the index found for a and b back in as a value, so it returns only
/// 0 or 1, and often the wrong one: MaxMagnitudeIndex(5.0, 1.0, 2.0) is 1.
template <class T>
inline IndexType MaxMagnitudeIndex(const T& a,const T& b,const T& c)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return MaxMagnitudeIndex((T)MaxMagnitudeIndex(a,b),c);
}

/// Returns the index of the value with the greatest magnitude (absolute value),
/// the value that MaxMagnitude(a, b, c, d) returns.
/// @return 0 for a, 1 for b, 2 for c, 3 for d
/// \bug Passes the indices found for (a, b) and (c, d) back in as values, so it
/// returns only 0 or 1, and often the wrong one: MaxMagnitudeIndex(1.0, 2.0, 3.0, 9.0)
/// is 1. XBeamRate's LoadRater uses this form.
template <class T>
inline IndexType MaxMagnitudeIndex(const T& a,const T& b,const T& c,const T& d)
{
   // want the value with the greatest magnitude, but we want to retain the sign
   return MaxMagnitudeIndex((T)MaxMagnitudeIndex(a,b),(T)MaxMagnitudeIndex(c,d));
}

/// Returns the value with the smaller magnitude (absolute value), keeping its sign.
/// @return a or b; on a tie (equal magnitudes), a
template <class T>
inline T MinMagnitude(const T& a,const T& b)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return (fabs(b) < fabs(a) ? b : a);
}

/// Returns the value with the smallest magnitude (absolute value), keeping its sign.
/// @return a, b or c; on a tie (equal magnitudes), the earlier value
template <class T>
inline T MinMagnitude(const T& a,const T& b,const T& c)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return MinMagnitude(MinMagnitude(a,b),c);
}

/// Returns the value with the smallest magnitude (absolute value), keeping its sign.
/// @return a, b, c or d; on a tie (equal magnitudes), the earlier value
template <class T>
inline T MinMagnitude(const T& a,const T& b,const T& c,const T& d)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return MinMagnitude(MinMagnitude(a,b),MinMagnitude(c,d));
}

/// Returns the index of the value with the smaller magnitude (absolute value),
/// the value that MinMagnitude(a, b) returns.
/// @return 0 for a, 1 for b; on a tie, 0
template <class T>
inline IndexType MinMagnitudeIndex(const T& a,const T& b)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return (fabs(b) < fabs(a) ? 1 : 0);
}

/// Returns the index of the value with the smallest magnitude (absolute value),
/// the value that MinMagnitude(a, b, c) returns.
/// @return 0 for a, 1 for b, 2 for c
/// \bug Passes the index found for a and b back in as a value, so it returns only
/// 0 or 1, and often the wrong one: MinMagnitudeIndex(5.0, 1.0, 2.0) is 0.
template <class T>
inline IndexType MinMagnitudeIndex(const T& a,const T& b,const T& c)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return MinMagnitudeIndex((T)MinMagnitudeIndex(a,b),c);
}

/// Returns the index of the value with the smallest magnitude (absolute value),
/// the value that MinMagnitude(a, b, c, d) returns.
/// @return 0 for a, 1 for b, 2 for c, 3 for d
/// \bug Passes the indices found for (a, b) and (c, d) back in as values, so it
/// returns only 0 or 1, and often the wrong one: MinMagnitudeIndex(9.0, 8.0, 7.0, 1.0) is 0.
template <class T>
inline IndexType MinMagnitudeIndex(const T& a,const T& b,const T& c,const T& d)
{
   // want the value with the smallest magnitude, but we want to retain the sign
   return MinMagnitudeIndex((T)MinMagnitudeIndex(a,b),(T)MinMagnitudeIndex(c,d));
}

/// Returns the percent error of an approximate value: |approx - exact| / exact * 100.
/// @param approx the approximate value
/// @param exact the exact value
/// @return the percent error, 0 or more; 0 if exact is 0
/// \bug Divides by exact, not |exact|, so the result is negative when exact is negative.
template <class T>
inline T PercentError(const T& approx,const T& exact)
{
   if (exact == 0)
      return 0;

   return (fabs(approx-exact)/exact)*(T)100;
}

/// Returns the percent change from an old value a to a new value b: (b - a) / a * 100.
/// @param a the old value
/// @param b the new value
/// @return the percent change (positive for an increase from a positive a); 0 if a is 0
template <class T>
inline T PercentChange(const T& a,const T& b)
{
   if ( a == 0 )
      return 0;

   return ((b-a)/a)*(T)100;
}

/// Returns the difference between two values as a percentage of their average:
/// |a - b| / ((a + b) / 2) * 100. Use it when both values mean the same kind of
/// thing and neither is more significant than the other.
/// @param a the first value
/// @param b the second value
/// @return the percent difference, 0 or more; 0 if a + b is within #TOLERANCE of 0
/// \bug Divides by the average, not its magnitude, so the result is negative when
/// both values are negative.
template <class T>
inline T PercentDifference(const T& a,const T& b)
{
   if ( IsZero(a+b) )
      return 0;

   return ((fabs(a-b)/((a+b)/2)))*(T)100;
}

/// Returns true if value is an even number (integral types; negative values too).
template <class T>
inline bool IsEven(const T& value) { return value % 2 == 0; }

/// Returns true if value is an odd number (integral types; negative values too).
template <class T>
inline bool IsOdd(const T& value) { return !IsEven(value); }


/// Returns N evenly spaced values from a to b with both ends included, like
/// numpy.linspace. The values are accumulated, so the last one can differ from b
/// by round-off.
/// @tparam T a floating-point type (with an integral type, N = 1 divides by zero)
/// @param a the first value
/// @param b the last value; b < a gives decreasing values
/// @param N the number of values; 1 gives {a}, 0 gives an empty vector
/// @return the N values
template <typename T>
std::vector<T> linspace(T a, T b, size_t N)
{
   T h = (b - a) / static_cast<T>(N - 1);
   std::vector<T> xs(N);
   typename std::vector<T>::iterator x;
   T val;
   auto end = std::end(xs);
   for (x = std::begin(xs), val = a; x != end; ++x, val += h)
   {
      *x = val;
   }
   return xs;
}

#undef  TWO_PI
/// 2 pi (6.28318530717958647692528676655901)
#define TWO_PI      (2.0*M_PI)

#undef  PI_OVER_2
/// pi / 2 (1.57079632679489661923132169163975)
#define PI_OVER_2   (M_PI/2.0)

/// Converts an angle from degrees to radians.
/// @param deg the angle in degrees
/// @return the angle in radians
inline Float64 ToRadians(Float64 deg) { return deg*M_PI/180.; }

/// Converts an angle from radians to degrees.
/// @param rad the angle in radians
/// @return the angle in degrees
inline Float64 ToDegrees(Float64 rad) { return rad*180./M_PI; }
