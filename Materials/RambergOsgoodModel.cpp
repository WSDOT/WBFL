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
#include <Materials/RambergOsgoodModel.h>

#include <Units/Convert.h>
#include <Units/Measure.h>

using namespace WBFL::Materials;

RambergOsgoodModel::RambergOsgoodModel(const std::_tstring& strName, const RambergOsgoodParameters& parameters) :
   StressStrainModel(strName),
   m_Parameters(parameters)
{
}

void RambergOsgoodModel::SetModelParameters(const RambergOsgoodParameters& parameters)
{
   m_Parameters = parameters;
}

const RambergOsgoodParameters& RambergOsgoodModel::GetModelParameters() const
{
   return m_Parameters;
}

std::unique_ptr<StressStrainModel> RambergOsgoodModel::Clone() const
{
   return std::make_unique<RambergOsgoodModel>(*this);
}

Float64 RambergOsgoodModel::GetYieldStrain() const
{
   return 0.9*m_Parameters.fpu/m_Parameters.Eps;
}

Float64 RambergOsgoodModel::GetModulusOfElasticity() const
{
   return m_Parameters.Eps;
}

std::pair<Float64, bool> RambergOsgoodModel::ComputeStress(Float64 strain) const
{
   Float64 sign = BinarySign(strain);
   strain = fabs(strain);

   const auto& [A, B, C, Eps, fpu, minStrain, maxStrain] = m_Parameters;
   Float64 D = 1 + pow(B * strain, C);
   Float64 fps = Min(Eps * strain * (A + (1 - A) / pow(D, 1.0 / C)), fpu);

   Float64 stress = sign * fps;

   // this is a model for rebar and strand that is usually in tension and embedded in concrete. 
   // the return value assumes the material is infinite strain capacity in compression
   return std::make_pair(stress,::IsLT(maxStrain, sign * strain) ? false : true);
}

std::pair<Float64, Float64> RambergOsgoodModel::GetStrainLimits() const
{
   return { m_Parameters.minStrain, m_Parameters.maxStrain };
}

Float64 RambergOsgoodModel::GetStrainAtPeakStress() const
{
   return m_Parameters.maxStrain;
}
