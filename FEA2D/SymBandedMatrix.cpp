///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State Department of
// Transportation, Bridge and Structures Office, P.O. Box  47340,
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <FEA2D\FEA2DLib.h>
#include "SymBandedMatrix.h"
#include <System\Checks.h>
#include <MathEx.h>

#include <limits>

using namespace WBFL::FEA2D::Internals;

void SymBandedMatrix::Resize(LONG size, LONG bandWidth)
{
   CHECK(0 < size);
   CHECK(0 < bandWidth && bandWidth <= size);

   m_Size = size;
   m_BandWidth = bandWidth;
   m_Values.assign(static_cast<size_t>(size) * bandWidth, 0.0);
}

void SymBandedMatrix::Add(LONG row, LONG col, Float64 value)
{
   CHECK(0 <= row && row <= col && col < m_Size);
   CHECK(col - row < m_BandWidth);
   GetRow(row)[col - row] += value;
}

// Gauss-Doolittle method.
// Original Fortran source code by Walter Haisler of Texas A&M University
// converted to C by Richard Brice. Hacked once again by Richard Pickings in 12/00
std::optional<LONG> SymBandedMatrix::Factor()
{
   // A pivot is what's left of the diagonal after subtracting the contributions of the earlier rows. If the matrix
   // is singular, that's zero, but in floating point it's the rounding error of the subtractions, with either sign.
   // So a pivot that isn't larger than its rounding error is taken to be zero.
   //
   // The error can't be compared with the diagonal alone, because an earlier pivot that's small, but not zero, magnifies
   // its own error in the rows below it. pivotError is an estimate of the error of each pivot that includes that.
   // Pivots of unstable structures are up to about 1.2 times the estimate. A stable structure with a pivot that's within
   // SAFETY of it would have no accuracy left.
   constexpr Float64 SAFETY = 4;

   std::vector<Float64> pivotError(m_Size);
   for (LONG n = 0; n < m_Size; n++) pivotError[n] = std::numeric_limits<Float64>::epsilon() * GetRow(n)[0];

   for (LONG n = 0; n < m_Size; n++)
   {
      Float64* pn = GetRow(n);
      const Float64 pivot = pn[0];
      if (!(SAFETY * pivotError[n] < pivot)) return n; // written so NaN fails

      const LONG nCols = Min(m_BandWidth, m_Size - n);
      for (LONG l = 1; l < nCols; l++)
      {
         const Float64 cp = pn[l] / pivot;
         Float64* pi = GetRow(n + l);
         for (LONG k = l; k < nCols; k++) pi[k - l] -= cp * pn[k];
         pivotError[n + l] += cp * cp * pivotError[n];
         pn[l] = cp;
      }
   }
   return std::nullopt;
}

void SymBandedMatrix::Solve(std::vector<Float64>& F) const
{
   CHECK(static_cast<LONG>(F.size()) == m_Size);

   // forward elimination
   for (LONG n = 0; n < m_Size; n++)
   {
      const Float64* pn = GetRow(n);
      const LONG nCols = Min(m_BandWidth, m_Size - n);
      const Float64 cp = F[n];
      F[n] = cp / pn[0];
      for (LONG l = 1; l < nCols; l++) F[n + l] -= pn[l] * cp;
   }

   // back substitution
   for (LONG n = m_Size - 2; 0 <= n; n--)
   {
      const Float64* pn = GetRow(n);
      const LONG nCols = Min(m_BandWidth, m_Size - n);
      for (LONG k = 1; k < nCols; k++) F[n] -= pn[k] * F[n + k];
   }
}
