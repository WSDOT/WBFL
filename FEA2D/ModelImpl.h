///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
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

// Private implementation detail for WBFL::FEA2D::Model (Pimpl). Holds the global stiffness matrix and the
// results, which use internal-only types.

#pragma once

#include <FEA2D\Model.h>
#include "SymBandedMatrix.h"
#include <array>
#include <map>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace FEA2D
   {
      // In the member's coordinates
      struct Model::PoiResult
      {
         std::array<Float64, 3> LeftForce{};
         std::array<Float64, 3> RightForce{};
         std::array<Float64, 3> Deflection{};
      };

      class Model::ModelImpl
      {
      public:
         Float64 m_ForceEquilibriumTolerance = 0.10;
         Float64 m_MomentEquilibriumTolerance = 0.10;
         std::_tstring m_Name;

         bool m_bFactored = false; // true if m_K is factored for the current structure
         LONG m_NumDOF = 0;        // number of free degrees of freedom
         Float64 m_MaxMemberLength = 0;
         Internals::SymBandedMatrix m_K;

         // Each is Fx, Fy, Mz or Dx, Dy, Rz
         struct JointResult
         {
            std::array<Float64, 3> Reaction{};
            std::array<Float64, 3> Deflection{};
         };

         // At the start and then at the end of the member, in its coordinates
         struct MemberResult
         {
            std::array<Float64, 6> Force{};
            std::array<Float64, 6> Deflection{};
         };

         struct LoadingResults
         {
            std::map<JointIDType, JointResult> Joints;
            std::map<MemberIDType, MemberResult> Members;
            std::map<PoiIDType, PoiResult> POIs; // computed when they are asked for
         };

         // The results of the loadings that have been analyzed. A change to a loading removes its results, and a
         // change to the structure removes them all, so the results that are here are always current.
         std::map<LoadCaseIDType, LoadingResults> m_Results;

         // Loadings with negative IDs are influence loads (LBAM), and there can be thousands of them. Only the last
         // POI result for one of them is kept, because the same one is often asked for several times in a row.
         struct LastPoiResult
         {
            LoadCaseIDType LoadingID;
            PoiIDType PoiID;
            PoiResult Result;
         };
         std::optional<LastPoiResult> m_LastPoiResult;

         void ClearResults() noexcept
         {
            m_Results.clear();
            m_LastPoiResult.reset();
         }
      };
   };
};
