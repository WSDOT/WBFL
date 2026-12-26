///////////////////////////////////////////////////////////////////////
// Materials - Analytical and Product modeling of civil engineering materials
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

#include <Materials/MaterialsExp.h>
#include <vector>

namespace WBFL
{
   namespace Materials
   {
      /// How the stress changes over a range of strains
      enum class StressVariation
      {
         None,     ///< there isn't any stress
         Constant, ///< the stress is the same at all strains
         Linear,   ///< the stress varies linearly with the strain
         Nonlinear ///< the stress follows a curve
      };

      /// A part of a stress-strain curve
      struct StrainRange
      {
         Float64 Min; ///< strain at the start of the range
         Float64 Max; ///< strain at the end of the range
         StressVariation Variation;
      };

      /// Abstract base class for the constituitive model of an engineering material
      class MATCLASS StressStrainModel
      {
      public:
         StressStrainModel() = default;
         StressStrainModel(const std::_tstring& strName);
         StressStrainModel(const StressStrainModel&) = default;
         virtual ~StressStrainModel() = default;

         StressStrainModel& operator=(const StressStrainModel&) = delete;

         /// Creates a clone of the stress-strain model
         virtual std::unique_ptr<StressStrainModel> Clone() const = 0;

         /// Sets the name of the stress-strain model
         void SetName(const std::_tstring& name);

         /// Returns the name of the stress-strain model
         std::_tstring GetName() const;

         /// Returns the strain associated with yielding of the material
         virtual Float64 GetYieldStrain() const = 0;

         /// Returns the modulus of elasticity
         virtual Float64 GetModulusOfElasticity() const = 0;

         /// Returns the stress at a given level of strain
         /// 
         /// @return a pair that contains the stress level for the strain and a boolean that indicates if the strain is within the material limits
         virtual std::pair<Float64,bool> ComputeStress(Float64 strain) const = 0;

         /// Returns the range of strain values applicable to the model
         /// @return a pair that contains the min and max strains
         virtual std::pair<Float64,Float64> GetStrainLimits() const = 0;

         /// Returns the strain that corresponds to the peak stress
         virtual Float64 GetStrainAtPeakStress() const = 0;

         /// Returns the ranges of strain where the stress varies in different ways, from the most compression to the most tension.
         ///
         /// Each range starts where the one before it ends, the first starts at -Float64_Max and the last ends at Float64_Max.
         /// The section solvers cut shapes where the strain goes from one range to the next, and use few slices where the stress is simple.
         /// Give a range an end wherever the stress jumps, at the strain where ComputeStress() makes the jump.
         ///
         /// The default works for all models: nonlinear in compression and in tension. It takes more slices than needed if the model is simpler.
         virtual std::vector<StrainRange> GetStrainRanges() const;

      private:
         std::_tstring m_Name{_T("Unknown")};
      };
   };
};
