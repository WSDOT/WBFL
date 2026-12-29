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
#include <Lrfd\CreepCoefficient.h>
#include <Lrfd\XCreepCoefficient.h>
#include <Lrfd/BDSManager.h>
#include <Lrfd\CreepShrinkageFactors.h>

using namespace WBFL::LRFD;

Float64 CreepCoefficient::ComputeKtd(Float64 t) const
{
    return CreepShrinkageFactors::CreepSizeFactorBefore2005(m_V / m_S, WBFL::Units::ConvertFromSysUnits(t, WBFL::Units::Measure::Day)); // this is really Kc
}

Float64 CreepCoefficient::GetCreepCoefficient(Float64 t, Float64 ti) const
{
    if ( NeedsUpdate() )
        Update();

    Float64 tiAdjusted = GetAdjustedInitialAge(ti);
    tiAdjusted = WBFL::Units::ConvertFromSysUnits(tiAdjusted, WBFL::Units::Measure::Day);

    t = WBFL::Units::ConvertFromSysUnits(t, WBFL::Units::Measure::Day);

    Float64 Ct;
    if (t <= tiAdjusted)
    {
        Ct = 0;
    }
    else
    {
        // kc is for the time under load. Eq. C5.4.2.3.2-1 only has "t", which the article defines as the maturity of the concrete, but the
        // commentary says that Figure 5.4.2.3.2-1 is based on that equation and the axis of the figure is "(t - ti) time under load (days)"
        const Float64 kc = ComputeKtd(WBFL::Units::ConvertToSysUnits(t - tiAdjusted, WBFL::Units::Measure::Day));
        Ct = 3.5 * kc * m_kf * CreepShrinkageFactors::CreepHumidityFactorBefore2005(m_H) * CreepShrinkageFactors::LoadingAgeFactor(tiAdjusted) * CreepShrinkageFactors::CreepTimeFactorBefore2005(t - tiAdjusted);
    }

    return Ct;
}

void CreepCoefficient::SetRelHumidity(Float64 H)
{
   m_H = H;
   m_bUpdate = true;
}

Float64 CreepCoefficient::GetRelHumidity() const
{
   return m_H;
}

void CreepCoefficient::SetFci(Float64 fci)
{
   m_Fci = fci;
   m_bUpdate = true;
}

Float64 CreepCoefficient::GetFci() const
{
   return m_Fci;
}

void CreepCoefficient::SetVolume(Float64 V)
{
   m_V = V;
   m_bUpdate = true;
}

Float64 CreepCoefficient::GetVolume() const
{
   return m_V;
}

void CreepCoefficient::SetSurfaceArea(Float64 S)
{
   m_S = S;
   m_bUpdate = true;
}

Float64 CreepCoefficient::GetSurfaceArea() const
{
   return m_S;
}

Float64 CreepCoefficient::GetAdjustedInitialAge(Float64 ti) const
{
    Float64 tiAdjusted = ti;
    if (m_CuringMethod == CuringMethod::Accelerated && ti < WBFL::Units::ConvertToSysUnits(7.0,WBFL::Units::Measure::Day))
    {
        // NCHRP 496...
        // ti = age of concrete, in days, when load is initially applied
        // for accelerated curing, or the age minus 6 days for moist (normal) curing
        Float64 one_day = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Day);
        tiAdjusted += m_CuringMethodTimeAdjustmentFactor - one_day; // days
    }

    return tiAdjusted;
}

void CreepCoefficient::SetCuringMethod(CreepCoefficient::CuringMethod method)
{
   m_CuringMethod = method;
   m_bUpdate = true;
}

CreepCoefficient::CuringMethod CreepCoefficient::GetCuringMethod() const
{
   return m_CuringMethod;
}

void CreepCoefficient::SetCuringMethodTimeAdjustmentFactor(Float64 f)
{
   m_CuringMethodTimeAdjustmentFactor = f;
   m_bUpdate = true;
}

Float64 CreepCoefficient::GetCuringMethodTimeAdjustmentFactor() const
{
   return m_CuringMethodTimeAdjustmentFactor;
}

Float64 CreepCoefficient::GetKf() const
{
   if ( NeedsUpdate() )
   {
      Update();
   }

   return m_kf;
}

Float64 CreepCoefficient::GetKtd(Float64 t) const
{
    // this is really Kc
    return ComputeKtd(t);
}

Float64 CreepCoefficient::ComputeKf() const
{
    return CreepShrinkageFactors::StrengthFactorBefore2005(m_Fci);
}

bool CreepCoefficient::NeedsUpdate() const
{
   // The factors depend on the specification too. BDSManager is global and can change without this object knowing it.
   const auto edition = BDSManager::GetEdition();
   const auto units = BDSManager::GetUnits();
   if ( m_UpdateEdition != edition || m_UpdateUnits != units )
   {
      m_UpdateEdition = edition;
      m_UpdateUnits = units;
      m_bUpdate = true;
   }

   return m_bUpdate;
}

void CreepCoefficient::Update() const
{
   // need to make sure spec version is ok
   if ( BDSManager::Edition::ThirdEditionWith2005Interims <= BDSManager::GetEdition() )
   {
      WBFL_THROW(XCreepCoefficient, Specification);
   }

   m_kf = ComputeKf();

   m_bUpdate = false;
}
