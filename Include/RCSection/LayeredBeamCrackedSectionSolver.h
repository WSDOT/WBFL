///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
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

#include <RCSection/RCSectionExp.h>
#include <RCSection/LayeredBeam.h>

namespace WBFL
{
   namespace RCSection
   {
      /// Cracked section properties of a LayeredBeam, computed by LayeredBeamCrackedSectionSolver::Solve().
      ///
      /// All properties are zero if the section doesn't have developed reinforcement.
      class RCSCLASS LayeredBeamCrackedSectionSolution
      {
      public:
         LayeredBeamCrackedSectionSolution() = default;
         LayeredBeamCrackedSectionSolution(
            Float64 c, ///< Depth to the neutral axis
            Float64 Icr ///< Cracked moment of inertia
         );

         /// Distance from the top of the section to the neutral axis, which is at the centroid of the cracked section
         Float64 GetNeutralAxisDepth() const;

         /// Moment of inertia about the neutral axis, transformed to the concrete of the beam (\f$ I_{cr} \f$)
         Float64 GetMomentOfInertia() const;

      private:
         Float64 m_c = 0.0;
         Float64 m_Icr = 0.0;
      };

      /// Computes the elastic properties of a cracked LayeredBeam. See \ref WBFL_RCSection_LayeredBeam.
      class RCSCLASS LayeredBeamCrackedSectionSolver
      {
      public:
         LayeredBeamCrackedSectionSolver() = delete;

         /// Computes the cracked section properties with the same modulus of elasticity for the concrete of the slab and the beam.
         /// Use Es/n for a rounded modular ratio n, or Es/2n for permanent loads.
         static LayeredBeamCrackedSectionSolution Solve(
            const LayeredBeam& beam,
            Float64 Ec ///< Modulus of elasticity of the concrete
         );

         /// Computes the cracked section properties
         static LayeredBeamCrackedSectionSolution Solve(
            const LayeredBeam& beam,
            Float64 EcBeam, ///< Modulus of elasticity of the beam concrete
            Float64 EcSlab ///< Modulus of elasticity of the slab concrete
         );
      };
   };
};
