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

#include <Materials/StressStrainModel.h>

namespace WBFL
{
   namespace Materials
   {
      /// Stress-strain model for concrete that isn't confined and spalls, such as the cover outside the spiral of a column
      ///
      /// See Figure 8.4.4-1 of the AASHTO Guide Specifications for LRFD Seismic Bridge Design, 3rd Edition. The curve is Mander's without confinement up to
      /// twice the strain at the peak stress. From there the stress goes to zero in a straight line, and is zero at the spalling strain.
      /// Article 8.4.4 has a strain at the peak stress of 0.002 and a spalling strain of 0.005.
      ///
      /// \f$ f_c = \frac{f'_{co} x r}{r - 1 + x^r} \f$, \f$ x = \frac{\epsilon_c}{\epsilon_{co}} \f$, \f$ r = \frac{E_c}{E_c - f'_{co}/\epsilon_{co}} \f$, \f$ E_c = 60000\sqrt{f'_{co}} \f$ (psi)
      ///
      /// The model doesn't have strain limits, because the member still carries load after its cover has spalled.
      /// UnconfinedConcreteModel is Collins and Mitchell's curve. It ends at a strain of 0.003 and doesn't spall.
      class MATCLASS SpallingConcreteModel : public StressStrainModel
      {
      public:
         /// The modulus of elasticity must be greater than fco/eco, and esp must be greater than twice eco
         /// @param strName name of the model
         /// @param fco strength of the unconfined concrete
         /// @param eco strain at the peak stress, a positive value
         /// @param esp spalling strain, a positive value
         SpallingConcreteModel(const std::_tstring& strName, Float64 fco, Float64 eco, Float64 esp);
         SpallingConcreteModel(const SpallingConcreteModel&) = default;
         virtual ~SpallingConcreteModel() = default;

         SpallingConcreteModel& operator=(const SpallingConcreteModel&) = delete;

         /// Returns the modulus of elasticity of concrete with a strength of fco
         static Float64 ComputeModulusOfElasticity(Float64 fco);

         Float64 Get_fco() const;
         Float64 Get_eco() const;
         Float64 Get_esp() const;

         virtual std::unique_ptr<StressStrainModel> Clone() const override;
         virtual Float64 GetYieldStrain() const override;
         virtual Float64 GetModulusOfElasticity() const override;
         virtual std::pair<Float64, bool> ComputeStress(Float64 strain) const override;
         virtual std::pair<Float64, Float64> GetStrainLimits() const override;
         virtual Float64 GetStrainAtPeakStress() const override;
         virtual std::vector<StrainRange> GetStrainRanges() const override;

      private:
         Float64 m_fco;
         Float64 m_eco;
         Float64 m_esp;

         Float64 ComputeCurveStress(Float64 strain) const; ///< Mander's curve. Compression is positive here.
      };
   };
};
