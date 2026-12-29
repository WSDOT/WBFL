///////////////////////////////////////////////////////////////////////
// Stability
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

#include <GenericBridgeModel/AlternativeTensileStress.h>
#include <algorithm>
#include <iterator>

namespace WBFL
{
   namespace Stability
   {
      /// Concrete strength needed at a section for tension, for all combinations of impact and wind
      ///
      /// The reinforcement in the tension zone, and therefore the tension stress limit, can be different for every combination. The calculator of the
      /// reinforcement selects the limit, so the required strength is for the same limits as the check of the stresses.
      /// @param stresses stresses at the corners, [ImpactDirection][WindDirection][Corner]
      /// @param requirements results of the calculator of the reinforcement for the same stresses, [ImpactDirection][WindDirection], or [ImpactDirection] if REBAR_FOR_DIRECT_TENSION is defined
      /// @return the greatest strength, or NoStrengthIsEnough if a combination can't be satisfied
      template <class Stresses, class Requirements>
      Float64 CalculateRequiredStrengthForTension(const Stresses& stresses, const Requirements& requirements, const WBFL::GenericBridgeTools::ConcreteTensionStressLimit& limit, const WBFL::GenericBridgeTools::ConcreteTensionStressLimit& higherLimit)
      {
         Float64 fcReqd = 0;
         for (int impact = 0; impact < 3; impact++)
         {
            for (int wind = 0; wind < 2; wind++)
            {
               const auto& corners = stresses[impact][wind];
#if defined REBAR_FOR_DIRECT_TENSION
               const auto& reinforcement = requirements[impact];
#else
               const auto& reinforcement = requirements[impact][wind];
#endif
               const Float64 fc = reinforcement.CalculateRequiredConcreteStrength(*std::max_element(std::begin(corners), std::end(corners)), limit, higherLimit);
               if (fc < 0) return fc;
               fcReqd = Max(fcReqd, fc);
            }
         }
         return fcReqd;
      }
   }
}
