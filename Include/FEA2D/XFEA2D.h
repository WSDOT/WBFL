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

#pragma once

#include <FEA2D/FEA2DExp.h>
#include <System/Exception.h>

namespace WBFL
{
   namespace FEA2D
   {
      /// Reasons for XFEA2D: the model or a loading can't be analyzed, or a file can't be read or written.
      /// Mistakes in calling the library (an ID that's already used or doesn't exist, a stiffness that isn't positive)
      /// are failed preconditions (WBFL::System::XProgrammingError), not XFEA2D.
      enum class XFEA2DReason
      {
         InvalidModel,            ///< The structure can't be analyzed; the cause (WBFL::System::XValidation) lists everything that's wrong with it
         MissingJoint,            ///< A member or load refers to a joint that isn't in the model; context: joint, and the member or load
         MissingMember,           ///< A load or POI refers to a member that isn't in the model; context: member, and the load or POI
         ZeroLengthMember,        ///< A member's joints are at the same place; context: member
         OffMember,               ///< A load or POI is beyond the end of its member; context: member, location, and the load or POI
         DisplacedFreeJoint,      ///< A joint displacement is applied in a direction that isn't supported; context: joint, joint displacement
         UnstableStructure,       ///< The structure or a member of it can move without resistance; context: joint and direction, or member
         EquilibriumNotSatisfied, ///< The solution isn't in equilibrium: the structure is unstable or nearly so; context: joint or member
         LoadFailed,              ///< The model couldn't be read; the cause has the details
         SaveFailed,              ///< The model couldn't be written; the cause has the details
         BadVersion,              ///< The file was saved by a newer version of FEA2D
         InvalidFormat            ///< The file isn't valid: something is missing, or a value can't be used; context: item
      };

      /// @brief A FEA2D model can't be analyzed, or can't be read or written
      class FEA2DCLASS XFEA2D : public WBFL::System::XBaseT<XFEA2D, XFEA2DReason>
      {
      public:
         using Reason = XFEA2DReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};

/// Throws XFEA2D, e.g. THROW_FEA2D(ZeroLengthMember, {{_T("member"), memberID}});
#define THROW_FEA2D(reason, ...) WBFL_THROW(WBFL::FEA2D::XFEA2D, reason, __VA_ARGS__)
