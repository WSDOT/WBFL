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

// Internal implementation detail. PointLoad, DistributedLoad, and MemberStrain each implement this interface
// via a private companion object (see the Pimpl design note in PointLoad.h); Member only ever talks to its
// applied loads through this interface.

#pragma once

#include <WBFLTypes.h>
#include <FEA2D\Enums.h>
#include <FEA2D\Member.h>
#include <FEA2D\XFEA2D.h>
#include "Beam.h"

#include <array>
#include <cmath>

namespace WBFL
{
   namespace FEA2D
   {
      namespace Internals
      {
         struct MemberProperties
         {
            Float64 Length = 0;
            Float64 Angle = 0;
            Float64 EA = 0;
            Float64 EI = 0;
         };

         // Fx, Fy, Mz at a section
         using SectionForces = std::array<Float64, 3>;

         // A load on a member, in the member's coordinates
         class MbrLoad
         {
         public:
            virtual ~MbrLoad() = default;

            // Reactions and end deflections for the given end conditions (BEAM_FIXED, BEAM_RELEASE_...)
            virtual BeamEnds GetReactions(const MemberProperties& mbr, long leftBC, long rightBC) const = 0;
            virtual BeamEnds GetEndDeflections(const MemberProperties& mbr, long leftBC, long rightBC) const = 0;

            // Deflection at x if both ends are fixed
            virtual BeamDeflection GetFixedEndDeflection(const MemberProperties& mbr, Float64 x) const = 0;

            // Resultant at x of the part of the load that's left of x (Left face) or right of x (Right face)
            virtual SectionForces GetInternalForces(const MemberProperties& mbr, Float64 x, MemberFaceType face) const = 0;

            // Resultant at the start of the member of the whole load
            virtual SectionForces GetOriginForces(const MemberProperties& mbr) const = 0;
         };

         inline void Accumulate(BeamEnds& sum, const BeamEnds& values)
         {
            for (size_t i = 0; i < sum.size(); i++) sum[i] += values[i];
         }

         inline bool IsValidOrientation(LoadOrientation orientation)
         {
            return orientation == LoadOrientation::Global || orientation == LoadOrientation::Member || orientation == LoadOrientation::GlobalProjected;
         }

         inline bool IsValidDirection(LoadDirection direction)
         {
            return direction == LoadDirection::Fx || direction == LoadDirection::Fy;
         }

         // A distance from the start of the member (0 or more), or a fraction of its length (-1 to 0)
         inline bool IsValidLocation(Float64 location)
         {
            return std::isfinite(location) && -1.0 <= location;
         }

         // The distance from the start of the member to a location on it. Throws XFEA2D if it's beyond the end.
         inline Float64 GetLocationOnMember(const MemberProperties& mbr, Float64 location, MemberIDType memberID, LoadCaseIDType loadingID, LPCTSTR loadType, LoadIDType loadID)
         {
            const Float64 x = Member::GetRealLocation(mbr.Length, location);
            if (x < 0.0)
            {
               THROW_FEA2D(OffMember, {{_T("member"), memberID}, {_T("length"), mbr.Length}, {_T("location"), location}, {_T("loading"), loadingID}, {loadType, loadID}});
            }
            return x;
         }
      };
   };
};
