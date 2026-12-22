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

// Internal implementation detail, not part of the public FEA2D API

#pragma once

#include <WBFLTypes.h>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace FEA2D
   {
      namespace Internals
      {
         // A symmetric banded matrix, for solving [K]{x} = {F}: Resize, Add the values, Factor once, then
         // Solve for as many right hand sides as needed. Only the upper triangle is stored.
         class SymBandedMatrix
         {
         public:
            // Sets the size and fills the matrix with zeros
            void Resize(LONG size, LONG bandWidth);

            // Adds to a value in the upper triangle (row <= col), within the band width
            void Add(LONG row, LONG col, Float64 value);

            // Factors the matrix. Returns the row where it isn't positive definite, or nothing if it is.
            std::optional<LONG> Factor();

            // Replaces F with the solution. Factor must have succeeded.
            void Solve(std::vector<Float64>& F) const;

         private:
            // The diagonal and the values to the right of it
            Float64* GetRow(LONG row) { return m_Values.data() + static_cast<size_t>(row) * m_BandWidth; }
            const Float64* GetRow(LONG row) const { return m_Values.data() + static_cast<size_t>(row) * m_BandWidth; }

            LONG m_Size = 0;
            LONG m_BandWidth = 0;
            std::vector<Float64> m_Values;
         };
      };
   };
};
