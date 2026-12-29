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

#include <Lrfd\LrfdLib.h>
#include <Lrfd\CreepCoefficient2005.h>
#include <Lrfd\XCreepCoefficient.h>
#include <Lrfd/BDSManager.h>
#include <Lrfd\CreepShrinkageFactors.h>

using namespace WBFL::LRFD;

Float64 CreepCoefficient2005::GetCreepCoefficient(Float64 t, Float64 ti) const
{
    if ( NeedsUpdate() )
        Update();

    ti = GetAdjustedInitialAge(ti);

    Float64 C = GetUltimateCreep();
    Float64 ktd = GetKtd(t);
    Float64 kl = GetKl(ti);
    Float64 Ct = C * m_K1 * m_K2 * m_kvs * m_khc * m_kf * ktd * kl;
    return Ct;
}

Float64 CreepCoefficient2005::GetAdjustedInitialAge(Float64 ti) const
{
   Float64 tiAdjusted = ti;
   if (BDSManager::GetEdition() < BDSManager::Edition::FourthEdition2007 && m_CuringMethod == CuringMethod::Normal)
   {
      // NCHRP Report 496, Equation 52 (page 25): kla = ti^-0.118
      // ti = age of concrete, in days, when load is initially applied
      // for accelerated curing, or the age minus 6 days for moist (normal) curing
      // (LRFD 5.4.2.3.2: one day of accelerated curing may be taken as equal to seven days of normal curing)
      //
      // The minimum of one day is engineering judgment. It isn't in NCHRP 496 or in the LRFD specification. The report's standard
      // condition for moist curing is loading at 7 days, an adjusted age of one day, where kla = 1.0. For loading before 7 days the
      // adjusted age would be less than one day and kla would grow without limit: it is infinite at 6 days.
      Float64 one_day = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
      tiAdjusted = Max(tiAdjusted - (m_CuringMethodTimeAdjustmentFactor - one_day), one_day);
   }

   return tiAdjusted;
}


void CreepCoefficient2005::SetK1(Float64 k1)
{
   m_K1 = k1;
}

Float64 CreepCoefficient2005::GetK1() const
{
   return m_K1;
}

void CreepCoefficient2005::SetK2(Float64 k2)
{
   m_K2 = k2;
}

Float64 CreepCoefficient2005::GetK2() const
{
   return m_K2;
}

Float64 CreepCoefficient2005::GetKvs() const
{
   if ( NeedsUpdate() )
      Update();

   return m_kvs;
}

Float64 CreepCoefficient2005::GetKhc() const
{
   if ( NeedsUpdate() )
      Update();

   return m_khc;
}

Float64 CreepCoefficient2005::GetKtd(Float64 t) const
{
    return ComputeKtd(t);
}

Float64 CreepCoefficient2005::GetKl(Float64 ti) const
{
   return CreepShrinkageFactors::LoadingAgeFactor(WBFL::Units::ConvertFromSysUnits(ti, WBFL::Units::Measure::Day));
}

Float64 CreepCoefficient2005::GetUltimateCreep() const
{
   return 1.9;
}

Float64 CreepCoefficient2005::ComputeKvs() const
{
   // Sometimes, V and S are zero... like in the case of a noncomposite girder and the
   // creep due to slab shrinkage is being computed... don't divide by zero
   Float64 VS = (m_S == 0 ? 0 : m_V / m_S);
   return CreepShrinkageFactors::SizeFactor(VS);
}

Float64 CreepCoefficient2005::ComputeKhc() const
{
   return CreepShrinkageFactors::CreepHumidityFactor(m_H);
}

Float64 CreepCoefficient2005::ComputeKf() const
{
   return CreepShrinkageFactors::StrengthFactor(m_Fci);
}

Float64 CreepCoefficient2005::ComputeKtd(Float64 t) const
{
   return CreepShrinkageFactors::TimeDevelopmentFactor(WBFL::Units::ConvertFromSysUnits(t, WBFL::Units::Measure::Day), m_Fci);
}

void CreepCoefficient2005::Update() const
{
   // need to make sure spec version is ok
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
      WBFL_THROW(XCreepCoefficient, Specification);

   m_khc = ComputeKhc();
   m_kvs = ComputeKvs();
   m_kf = ComputeKf();

   m_bUpdate = false;
}
