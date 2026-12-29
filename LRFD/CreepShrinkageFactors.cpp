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

#include <LRFD\LrfdLib.h>
#include <LRFD\CreepShrinkageFactors.h>

using namespace WBFL::LRFD;

namespace
{
   Float64 to_inch(Float64 v) { return WBFL::Units::ConvertFromSysUnits(v, WBFL::Units::Measure::Inch); }
   Float64 to_mm(Float64 v) { return WBFL::Units::ConvertFromSysUnits(v, WBFL::Units::Measure::Millimeter); }
   Float64 to_ksi(Float64 v) { return WBFL::Units::ConvertFromSysUnits(v, WBFL::Units::Measure::KSI); }
   Float64 to_MPa(Float64 v) { return WBFL::Units::ConvertFromSysUnits(v, WBFL::Units::Measure::MPa); }
   bool is_SI() { return BDSManager::GetUnits() == BDSManager::Units::SI; }

   // V/S for the size factors before 2005, in the units of the specification.
   // The commentary (C5.4.2.3.2 and C5.4.2.3.3, 2004) says that V/S was not more than 6 in (150 mm) when the equations were developed, and
   // to use that value for larger ratios. Without the limit the shrinkage factor is negative for V/S over 11.3 in: 1064 - 94(V/S) < 0
   Float64 limited_VS(Float64 VS)
   {
      return is_SI() ? Min(to_mm(VS), 150.0) : Min(to_inch(VS), 6.0);
   }

   // The first term of the size factors before 2005, [t/(26e^(x1*V/S) + t)]/[t/(45 + t)]. vs has the units of x1
   Float64 drying_term(Float64 x1, Float64 vs, Float64 t)
   {
      const Float64 a = t / (26.0 * exp(x1 * vs) + t);
      const Float64 b = t / (45.0 + t);
      return a / b;
   }
}

Float64 CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(Float64 VS, Float64 dryingTime)
{
   // The constants depend on the units of V/S
   //    inch:       exp(0.36 V/S)    1064 - 94 V/S
   //    millimeter: exp(0.0142 V/S)  1064 - 3.7 V/S    (0.36/25.4 = 0.0142 and 94/25.4 = 3.7)
   // Both give the same factor for the same concrete. For V/S = 3 in = 76.2 mm and 90 days of drying ks = 0.687 (inch) and 0.686 (mm)
   if (is_SI())
   {
      const Float64 vs = limited_VS(VS);
      return drying_term(0.0142, vs, dryingTime) * ((1064 - 3.7 * vs) / 923);
   }

   const Float64 vs = limited_VS(VS);
   return drying_term(0.36, vs, dryingTime) * ((1064 - 94 * vs) / 923);
}

Float64 CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(Float64 H)
{
   const Float64 kh = (H < 80.0) ? (140.0 - H) / 70.0 : 3 * (100.0 - H) / 70.0;
   return Max(kh, 0.0);
}

Float64 CreepShrinkageFactors::CreepSizeFactorBefore2005(Float64 VS, Float64 maturity)
{
   const bool bSI = is_SI();
   const Float64 vs = limited_VS(VS);
   const Float64 x1 = bSI ?  0.0142 :  0.36;
   const Float64 x2 = bSI ? -0.0213 : -0.54;
   return drying_term(x1, vs, maturity) * ((1.80 + 1.77 * exp(x2 * vs)) / 2.587);
}

Float64 CreepShrinkageFactors::CreepHumidityFactorBefore2005(Float64 H)
{
   return 1.58 - H / 120.0;
}

Float64 CreepShrinkageFactors::StrengthFactorBefore2005(Float64 fc)
{
   if (is_SI())
   {
      return 62.0 / (42.0 + to_MPa(fc));
   }

   return 1.0 / (0.67 + to_ksi(fc) / 9.0);
}

Float64 CreepShrinkageFactors::CreepTimeFactorBefore2005(Float64 maturity)
{
   const Float64 tx = pow(maturity, 0.6);
   return tx / (10.0 + tx);
}

Float64 CreepShrinkageFactors::SizeFactor(Float64 VS)
{
   // The SI edition with the 2005 interims prints 1.45 - 0.13(V/S). 0.13 is the constant for inches. The 2006 interims corrected it to 0.0051
   // for millimeters (0.13/25.4 = 0.0051), which is used for 2005 as well.
   const Float64 kvs = is_SI() ? 1.45 - 0.0051 * to_mm(VS) : 1.45 - 0.13 * to_inch(VS);
   // The 2006 interims (Eq. 5.4.2.3.2-2) changed the lower limit from 1.0 to 0.0 and the 4th Edition of 2007 changed it back
   const Float64 limit = (BDSManager::GetEdition() == BDSManager::Edition::ThirdEditionWith2006Interims) ? 0.0 : 1.0;
   return Max(limit, kvs);
}

Float64 CreepShrinkageFactors::ShrinkageHumidityFactor(Float64 H)
{
   return 2.0 - 0.014 * H;
}

Float64 CreepShrinkageFactors::CreepHumidityFactor(Float64 H)
{
   return 1.56 - 0.008 * H;
}

Float64 CreepShrinkageFactors::StrengthFactor(Float64 fci)
{
   // The US and SI equations are the same except for rounding: 5 ksi = 34.5 MPa and 1 ksi = 6.9 MPa.
   // The SI equation gives 1.2% to 1.4% more for f'ci from 4 to 8 ksi.
   if (is_SI())
   {
      return 35.0 / (7.0 + to_MPa(fci));
   }

   return 5.0 / (1.0 + to_ksi(fci));
}

Float64 CreepShrinkageFactors::TimeDevelopmentFactor(Float64 t, Float64 fci)
{
   if (BDSManager::Edition::SeventhEditionWith2015Interims <= BDSManager::GetEdition())
   {
      return TimeDevelopmentFactor2015(t, fci); // these editions are only in US units
   }

   const Float64 a = is_SI() ? 61.0 - 0.58 * to_MPa(fci) : 61.0 - 4.0 * to_ksi(fci);
   return t / (a + t);
}

Float64 CreepShrinkageFactors::TimeDevelopmentFactor2015(Float64 t, Float64 fci)
{
   const Float64 fc = to_ksi(fci);
   return t / (12 * (100.0 - 4.0 * fc) / (fc + 20.0) + t);
}

Float64 CreepShrinkageFactors::LoadingAgeFactor(Float64 ti)
{
   return pow(ti, -0.118);
}
