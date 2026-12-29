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

#include <LRFD\LrfdExp.h>
#include <LRFD\BDSManager.h>

namespace WBFL
{
   namespace LRFD
   {
      /// @brief The factors of the LRFD creep and shrinkage equations, 5.4.2.3.2 and 5.4.2.3.3
      ///
      /// This is the only place for these equations. CreepCoefficient, CreepCoefficient2005, LRFDConcrete, LRFDTimeDependentConcrete and
      /// RefinedLosses2005 use them. Each of them used to have its own copy, and the copies became different from each other.
      ///
      /// The equations changed in the 2005 interims. Functions with "Before2005" in the name are for the older specifications, the
      /// others are for the 2005 interims and later.
      ///
      /// Volume to surface ratios and strengths are in system units. Relative humidity is in percent. Times are in days.
      /// AASHTO published US and SI editions with constants that are rounded differently. The last SI edition was the 4th Edition of 2007.
      /// When BDSManager::GetUnits() is SI, the equations of the SI edition are used. BDSManager only permits that for editions before 2007.
      /// For later editions the values are converted to US units, the US equations are used and the results are converted back.
      class LRFDCLASS CreepShrinkageFactors
      {
      public:
         CreepShrinkageFactors() = delete;

         /// @name Specifications before the 2005 interims
         /// The size factors use V/S = 6 in (150 mm) for larger ratios, as the commentary says
         /// @{

         /// @brief ks, size factor for shrinkage, LRFD C5.4.2.3.3-1
         /// @param dryingTime days since the end of curing
         static Float64 ShrinkageSizeFactorBefore2005(Float64 VS, Float64 dryingTime);

         /// @brief kh, humidity factor for shrinkage, LRFD C5.4.2.3.3-2 and -3. Not less than zero
         static Float64 ShrinkageHumidityFactorBefore2005(Float64 H);

         /// @brief kc, size factor for creep, LRFD C5.4.2.3.2-1
         static Float64 CreepSizeFactorBefore2005(Float64 VS, Float64 maturity);

         /// @brief Humidity term of the creep equation, 1.58 - H/120
         static Float64 CreepHumidityFactorBefore2005(Float64 H);

         /// @brief kf, factor for the effect of concrete strength on creep, LRFD 5.4.2.3.2-2
         /// @param fc concrete strength at 28 days
         static Float64 StrengthFactorBefore2005(Float64 fc);

         /// @brief Development of creep with time, t^0.6/(10 + t^0.6)
         static Float64 CreepTimeFactorBefore2005(Float64 maturity);
         /// @}

         /// @name Specifications with the 2005 interims and later
         /// @{

         /// @brief kvs (ks since 2007), size factor for creep and shrinkage, LRFD 5.4.2.3.2-2
         ///
         /// The lower limit is 1.0 in the 2005 interims, 0.0 in the 2006 interims and 1.0 again since 2007.
         static Float64 SizeFactor(Float64 VS);

         /// @brief khs, humidity factor for shrinkage, LRFD 5.4.2.3.3-2
         static Float64 ShrinkageHumidityFactor(Float64 H);

         /// @brief khc, humidity factor for creep, LRFD 5.4.2.3.2-3
         static Float64 CreepHumidityFactor(Float64 H);

         /// @brief kf, factor for the effect of concrete strength on creep and shrinkage, LRFD 5.4.2.3.2-4
         /// @param fci concrete strength at prestressing, or at initial loading for nonprestressed members
         static Float64 StrengthFactor(Float64 fci);

         /// @brief ktd, time development factor, LRFD 5.4.2.3.2-5. The equation changed in the 2015 interims
         /// @param t maturity of the concrete: days since loading for creep, days since the end of curing for shrinkage
         static Float64 TimeDevelopmentFactor(Float64 t, Float64 fci);

         /// @brief ktd of the 2015 interims and later. PCI-UHPC uses it for all editions
         static Float64 TimeDevelopmentFactor2015(Float64 t, Float64 fci);
         /// @}

         /// @brief Factor for the age at loading in the creep equation, ti^-0.118. It is the same in all editions
         static Float64 LoadingAgeFactor(Float64 ti);
      };
   };
};
