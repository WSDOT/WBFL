///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Materials/StressStrainModel.h>
#include <algorithm>

/// @brief A material that carries tension only, with a stress that is equal to its "strain"
///
/// The general section solver integrates stresses over a cross section from a plane of strains and a material. The tension force
/// in a section with a known plane of stress is found by using the plane of stress for the plane of strain, with this material.
class TensionStressModel : public WBFL::Materials::StressStrainModel
{
public:
   TensionStressModel() : StressStrainModel(_T("Tension Stress")) {}

   std::unique_ptr<WBFL::Materials::StressStrainModel> Clone() const override { return std::make_unique<TensionStressModel>(*this); }

   /// The "strain" is a stress, so there isn't a limit to exceed
   std::pair<Float64, bool> ComputeStress(Float64 stress) const override { return { (std::max)(stress, 0.0), true }; }
   std::pair<Float64, Float64> GetStrainLimits() const override { return { -Float64_Max, Float64_Max }; }
   std::vector<WBFL::Materials::StrainRange> GetStrainRanges() const override
   {
      return { { -Float64_Max, 0.0, WBFL::Materials::StressVariation::None }, { 0.0, Float64_Max, WBFL::Materials::StressVariation::Linear } };
   }

   // the stress is equal to the strain and there isn't a yield or peak stress
   Float64 GetModulusOfElasticity() const override { return 1.0; }
   Float64 GetYieldStrain() const override { return Float64_Max; }
   Float64 GetStrainAtPeakStress() const override { return Float64_Max; }
};
