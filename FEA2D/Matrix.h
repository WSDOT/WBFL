///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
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

// Internal implementation detail. The small fixed-size matrix that Member's stiffness calculations need.
// (The global stiffness matrix is a SymBandedMatrix.)

#pragma once

#include <WBFLTypes.h>
#include <array>

namespace WBFL
{
   namespace FEA2D
   {
      namespace Internals
      {
         // Forces or deflections at the ends of a member: x, y and rotation at the start, then at the end
         using Vector6 = std::array<Float64, 6>;

         class Matrix6
         {
         public:
            Float64 operator()(LONG row, LONG col) const { return m_Values[6 * row + col]; }
            Float64& operator()(LONG row, LONG col) { return m_Values[6 * row + col]; }

            // [this]{b}
            Vector6 Multiply(const Vector6& b) const
            {
               Vector6 c{};
               for (LONG i = 0; i < 6; i++)
                  for (LONG k = 0; k < 6; k++)
                     c[i] += (*this)(i, k) * b[k];
               return c;
            }

            // [this transposed]{b}
            Vector6 MultiplyTransposed(const Vector6& b) const
            {
               Vector6 c{};
               for (LONG i = 0; i < 6; i++)
                  for (LONG k = 0; k < 6; k++)
                     c[i] += (*this)(k, i) * b[k];
               return c;
            }

            // [this][b]
            Matrix6 Multiply(const Matrix6& b) const
            {
               Matrix6 c;
               for (LONG i = 0; i < 6; i++)
                  for (LONG j = 0; j < 6; j++)
                     for (LONG k = 0; k < 6; k++)
                        c(i, j) += (*this)(i, k) * b(k, j);
               return c;
            }

            // [this transposed][b]
            Matrix6 MultiplyTransposed(const Matrix6& b) const
            {
               Matrix6 c;
               for (LONG i = 0; i < 6; i++)
                  for (LONG j = 0; j < 6; j++)
                     for (LONG k = 0; k < 6; k++)
                        c(i, j) += (*this)(k, i) * b(k, j);
               return c;
            }

         private:
            std::array<Float64, 36> m_Values{};
         };
      }; // namespace Internals
   }; // namespace FEA2D
}; // namespace WBFL
