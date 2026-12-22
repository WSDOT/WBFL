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

// Private implementation detail for WBFL::FEA2D::Member (Pimpl). Holds every field that touches the
// internal-only types, so the public header never has to include Matrix.h or MbrLoad.h.

#pragma once

#include <FEA2D\Member.h>
#include <FEA2D\Joint.h>
#include "Matrix.h"
#include "MbrLoad.h"
#include <vector>

namespace WBFL
{
   namespace FEA2D
   {
      class Member::MemberImpl
      {
      public:
         Model* m_pModel;
         MemberIDType m_ID;
         JointIDType m_StartJointID;
         JointIDType m_EndJointID;
         Float64 m_EA;
         Float64 m_EI;
         long m_StartReleases = 0; // MemberReleaseType values combined with |, the same as the BEAM_ values in Beam.h
         long m_EndReleases = 0;

         // Set by InitModel, and valid until the structure changes
         Joint* m_pStartJoint = nullptr;
         Joint* m_pEndJoint = nullptr;
         Internals::MemberProperties m_Properties;
         Internals::Matrix6 m_TransMatrix; // global to local
         Internals::Matrix6 m_Kglobal;

         // For the loading that's being analyzed
         std::vector<const Internals::MbrLoad*> m_Loads; // owned by Loading
         Internals::Vector6 m_Fglobal{}; // equivalent joint loads
         Internals::Vector6 m_Rglobal{}; // end forces
         Internals::Vector6 m_Rlocal{};
         Internals::Vector6 m_Dlocal{};  // end deflections
      };
   };
};
