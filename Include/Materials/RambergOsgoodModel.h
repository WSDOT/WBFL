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
#include <Materials/StressStrainModel.h>

namespace WBFL
{
   namespace Materials
   {
      /// Parameters of the modified Ramberg-Osgood model (see RambergOsgoodModel)
      struct MATCLASS RambergOsgoodParameters
      {
         Float64 A{ 0.0 };
         Float64 B{ 0.0 };
         Float64 C{ 0.0 };
         Float64 Eps{ 0.0 }; ///< modulus of elasticity
         Float64 fpu{ 0.0 }; ///< ultimate strength, the largest stress the model gives
         Float64 minStrain{ 0.0 }; ///< least strain the model applies to
         Float64 maxStrain{ 0.0 }; ///< greatest strain the model applies to, and the strain at peak stress
      };

      /// Material model for pretensioning strands based on the modified Ramberg-Osgood model
      ///
      /// \f$ f_{ps} = E_p \epsilon_p \left[ A + \frac{1-A}{\left[1+(B \epsilon_p)^C \right]^\frac{1}{C}} \right] \f$
      ///
      /// \todo - Add reference to publication
      class MATCLASS RambergOsgoodModel : public StressStrainModel
      {
      public:
         RambergOsgoodModel() = default;
         RambergOsgoodModel(const std::_tstring& strName, const RambergOsgoodParameters& parameters);
         RambergOsgoodModel(const RambergOsgoodModel&) = default;
         virtual ~RambergOsgoodModel() = default;

         RambergOsgoodModel& operator=(const RambergOsgoodModel&) = delete;

         /// Model parameters
         void SetModelParameters(const RambergOsgoodParameters& parameters);
         const RambergOsgoodParameters& GetModelParameters() const;

         /// Creates a clone of the stress-strain model
         virtual std::unique_ptr<StressStrainModel> Clone() const override;

         /// Returns the strain associated with yielding of the material
         virtual Float64 GetYieldStrain() const override;

         /// Returns the modulus of elasticity
         virtual Float64 GetModulusOfElasticity() const override;

         /// Returns the stress at a given level of strain
         virtual std::pair<Float64, bool> ComputeStress(Float64 strain) const override;

         /// Returns the range of strain values applicable to the model
         virtual std::pair<Float64,Float64> GetStrainLimits() const override;

         /// Returns the strain that corresponds to the peak stress
         virtual Float64 GetStrainAtPeakStress() const override;

      private:
         RambergOsgoodParameters m_Parameters;
      };
   };
};
