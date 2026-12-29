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

#include <Materials/MatLib.h>
#include <Materials/SpallingConcreteModel.h>

#include <System/Checks.h>
#include <Units/Convert.h>
#include <Units/Measure.h>

using namespace WBFL::Materials;

SpallingConcreteModel::SpallingConcreteModel(const std::_tstring& strName, Float64 fco, Float64 eco, Float64 esp) :
   StressStrainModel(strName), m_fco(fco), m_eco(eco), m_esp(esp)
{
   PRECONDITION(0 < fco);
   PRECONDITION(0 < eco);
   PRECONDITIONX(2 * eco < esp, _T("The spalling strain must be greater than twice the strain at the peak stress"));
   PRECONDITIONX(fco / eco < ComputeModulusOfElasticity(fco), _T("The strain at the peak stress is too small for the strength"));
}

Float64 SpallingConcreteModel::ComputeModulusOfElasticity(Float64 fco)
{
   using namespace WBFL::Units;
   return ConvertToSysUnits(60000.0 * sqrt(ConvertFromSysUnits(fco, Measure::PSI)), Measure::PSI); // as in ConfinedConcreteModel
}

Float64 SpallingConcreteModel::Get_fco() const
{
   return m_fco;
}

Float64 SpallingConcreteModel::Get_eco() const
{
   return m_eco;
}

Float64 SpallingConcreteModel::Get_esp() const
{
   return m_esp;
}

std::unique_ptr<StressStrainModel> SpallingConcreteModel::Clone() const
{
   return std::make_unique<SpallingConcreteModel>(*this);
}

Float64 SpallingConcreteModel::GetYieldStrain() const
{
   return -m_fco / GetModulusOfElasticity();
}

Float64 SpallingConcreteModel::GetModulusOfElasticity() const
{
   return ComputeModulusOfElasticity(m_fco);
}

std::pair<Float64, bool> SpallingConcreteModel::ComputeStress(Float64 strain) const
{
   const Float64 compression = -strain;
   if (compression <= 0 || m_esp <= compression)
      return { 0.0, true }; // cracked or spalled

   const Float64 end_of_curve = 2 * m_eco;
   if (compression <= end_of_curve)
      return { -ComputeCurveStress(compression), true };

   return { -ComputeCurveStress(end_of_curve) * (m_esp - compression) / (m_esp - end_of_curve), true };
}

std::pair<Float64, Float64> SpallingConcreteModel::GetStrainLimits() const
{
   return { -Float64_Max, Float64_Max };
}

Float64 SpallingConcreteModel::GetStrainAtPeakStress() const
{
   return -m_eco;
}

std::vector<StrainRange> SpallingConcreteModel::GetStrainRanges() const
{
   return {
      { -Float64_Max, -m_esp, StressVariation::None },
      { -m_esp, -2 * m_eco, StressVariation::Linear },
      { -2 * m_eco, 0.0, StressVariation::Nonlinear },
      { 0.0, Float64_Max, StressVariation::None } };
}

Float64 SpallingConcreteModel::ComputeCurveStress(Float64 strain) const
{
   const Float64 Ec = GetModulusOfElasticity();
   const Float64 r = Ec / (Ec - m_fco / m_eco);
   const Float64 x = strain / m_eco;
   return m_fco * x * r / (r - 1 + pow(x, r));
}
