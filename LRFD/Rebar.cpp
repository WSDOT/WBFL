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
#include <Lrfd\Rebar.h>
#include <Lrfd/BDSManager.h>
#include <Lrfd\XCodeVersion.h>
#include <Lrfd\RebarPool.h>
#include <Lrfd\ConcreteUtil.h>

using namespace WBFL::LRFD;

Float64 Rebar::GetMaxBurstingStress(Float64 fy)
{
   PRECONDITION(0.0 < fy);
   bool is_si = ( BDSManager::GetUnits() == BDSManager::Units::SI );
   if(BDSManager::Edition::FirstEditionWith1996Interims <= BDSManager::GetEdition() )
   {
      Float64 fym = is_si ? WBFL::Units::ConvertToSysUnits(140.0, WBFL::Units::Measure::MPa) : WBFL::Units::ConvertToSysUnits(20.0, WBFL::Units::Measure::KSI);

      fy = min(fy, fym);
   }

   return fy;
}

Float64 Rebar::GetBurstingZoneLength(Float64 h)
{
   // 1994 d/4
   // 1996 d/5
   // 2002 d/4

   if (BDSManager::GetEdition() < BDSManager::Edition::FirstEditionWith1996Interims || BDSManager::Edition::SecondEditionWith2002Interims <= BDSManager::GetEdition())
      return h / 4;
   else
      return h / 5;
}

WBFL::Materials::Rebar::Size Rebar::GetMinConfinementBarSize()
{
   return WBFL::Materials::Rebar::Size::bs3;
}

Float64 Rebar::GetMaxConfinementBarSpacing()
{
   bool is_si = ( BDSManager::GetUnits() == BDSManager::Units::SI );
   Float64 bss = is_si ? WBFL::Units::ConvertToSysUnits(150, WBFL::Units::Measure::Millimeter) : WBFL::Units::ConvertToSysUnits(6, WBFL::Units::Measure::Inch);
   return bss;
}

Float64 Rebar::GetMinConfinementAvS()
{
   // #3 bars at 6" max spacing
   const RebarPool* rp = RebarPool::GetInstance();
   CHECK(rp);
   const WBFL::Materials::Rebar* pr = rp->GetRebar(WBFL::Materials::Rebar::Type::A615,WBFL::Materials::Rebar::Grade::Grade60,WBFL::Materials::Rebar::Size::bs3);
   CHECK(pr);

   Float64 s  = Rebar::GetMaxConfinementBarSpacing();
   CHECK(0.0 < s);
   Float64 av = pr->GetNominalArea();
   return av/s;
}

Float64 Rebar::GetAvOverSMin(Float64 fc, Float64 bv, Float64 fy)
{
   PRECONDITION(0 < fc);
   PRECONDITION(0 < bv);
   PRECONDITION(0 < fy);

   Float64 avs = -999999999;
   if (BDSManager::GetUnits() == BDSManager::Units::SI)
   {
      Float64 bv_u = WBFL::Units::ConvertFromSysUnits(bv, WBFL::Units::Measure::Millimeter);
      Float64 fy_u = WBFL::Units::ConvertFromSysUnits(fy, WBFL::Units::Measure::MPa);
      Float64 fc_u = WBFL::Units::ConvertFromSysUnits(fc, WBFL::Units::Measure::MPa);
      Float64 avs_u = 0.083*sqrt(fc_u)*bv_u/fy_u;
      avs = ConvertToSysUnits(avs_u, WBFL::Units::Measure::Millimeter2PerMillimeter);
   }
   else
   {
      Float64 bv_u = WBFL::Units::ConvertFromSysUnits(bv, WBFL::Units::Measure::Inch);
      Float64 fy_u = WBFL::Units::ConvertFromSysUnits(fy, WBFL::Units::Measure::KSI);
      Float64 fc_u = WBFL::Units::ConvertFromSysUnits(fc, WBFL::Units::Measure::KSI);
      Float64 avs_u = 0.0316*sqrt(fc_u)*bv_u/fy_u;
      avs = ConvertToSysUnits(avs_u, WBFL::Units::Measure::Inch2PerInch);
   }

   return avs;

}

void Rebar::GetMaxStirrupSpacing(Float64* sUnderLimit, Float64* sOverLimit)
{
   if (BDSManager::GetUnits() == BDSManager::Units::SI)
   {
      *sUnderLimit = WBFL::Units::ConvertToSysUnits(600, WBFL::Units::Measure::Millimeter);
      *sOverLimit  = WBFL::Units::ConvertToSysUnits(300, WBFL::Units::Measure::Millimeter);
   }
   else
   {
      *sUnderLimit = WBFL::Units::ConvertToSysUnits(24, WBFL::Units::Measure::Inch);
      *sOverLimit  = WBFL::Units::ConvertToSysUnits(12, WBFL::Units::Measure::Inch);
   }
}

bool Rebar::IsValidHook(WBFL::Materials::Rebar::Size size,Usage usage,Hook hook)
{
   if (hook == Hook::hookNone)
      return true;

   if (usage == Usage::Longitudinal)
      return hook == Hook::hook90 || hook == Hook::hook180;

   if (usage == Usage::Transverse)
      return (hook == Hook::hook90 || hook == Hook::hook135) && size <= WBFL::Materials::Rebar::Size::bs8;

   CHECK(usage == Usage::Seismic);
   return hook == Hook::hook135;
}

Float64 Rebar::GetHookExtension(WBFL::Materials::Rebar::Size size,Float64 db,Usage usage,Hook hook)
{
#pragma Reminder("WORKING HERE - Revise this method... the db should be implied from Size - maybe just pass in a Rebar object")
   PRECONDITION(IsValidHook(size, usage, hook));

   if (hook == Hook::hookNone)
      return 0.0; // no hook, no extension

   if (usage == Usage::Longitudinal)
      return hook == Hook::hook90 ? 12*db : Max(WBFL::Units::ConvertToSysUnits(2.5,WBFL::Units::Measure::Inch),4*db);

   if (usage == Usage::Transverse)
      return hook == Hook::hook90 && WBFL::Materials::Rebar::Size::bs5 < size ? 12*db : 6*db;

   return Max(WBFL::Units::ConvertToSysUnits(3.0,WBFL::Units::Measure::Inch),6*db); // seismic
}

Float64 Rebar::GetBendDiameter(WBFL::Materials::Rebar::Size size,Float64 db,Usage usage,bool bFractional)
{
#pragma Reminder("WORKING HERE - Revise this method... the db should be implied from Size - maybe just pass in a Rebar object")
   Float64 K = 0;
   switch(size)
   {
   case WBFL::Materials::Rebar::Size::bs3:
   case WBFL::Materials::Rebar::Size::bs4:
   case WBFL::Materials::Rebar::Size::bs5:
      if ( usage == Usage::Longitudinal )
      {
         K = 6; // general
      }
      else
      {
         K = 4; // stirrups and ties
      }
      break;

   case WBFL::Materials::Rebar::Size::bs6:
   case WBFL::Materials::Rebar::Size::bs7:
   case WBFL::Materials::Rebar::Size::bs8:
      K = 6;
      break;


   case WBFL::Materials::Rebar::Size::bs9:
   case WBFL::Materials::Rebar::Size::bs10:
   case WBFL::Materials::Rebar::Size::bs11:
      K = 8;
      break;

   case WBFL::Materials::Rebar::Size::bs14:
   case WBFL::Materials::Rebar::Size::bs18:
      K = 10;
      break;

   default:
      CHECK(false); // new bar size?
   }

   if ( bFractional )
   {
      return K;
   }

   Float64 D = K*db;
   return D;
}

Float64 Rebar::GetCompressionControlledStrainLimit(WBFL::Materials::Rebar::Grade grade)
{
   Float64 ecl;
   if ( grade <= WBFL::Materials::Rebar::Grade::Grade60 )
   {
      ecl = 0.002;
   }
   else if ( WBFL::Materials::Rebar::Grade::Grade100 <= grade )
   {
      ecl = 0.004;
   }
   else
   {
      CHECK(grade == WBFL::Materials::Rebar::Grade::Grade75 || grade == WBFL::Materials::Rebar::Grade::Grade80);
      Float64 fy = (grade == WBFL::Materials::Rebar::Grade::Grade75 ? 75 : 80);
      ecl = ::LinInterp(fy-60.,0.002,0.004,100.-60.);
   }

   return ecl;
}

Float64 Rebar::GetTensionControlledStrainLimit(WBFL::Materials::Rebar::Grade grade)
{
   Float64 etl;
   if ( grade <= WBFL::Materials::Rebar::Grade::Grade75 )
   {
      etl = 0.005;
   }
   else if ( WBFL::Materials::Rebar::Grade::Grade100 <= grade )
   {
      etl = 0.008;
   }
   else
   {
      CHECK(grade == WBFL::Materials::Rebar::Grade::Grade80);
      Float64 fy = 80;
      etl = ::LinInterp(fy-75,0.005,0.008,100.-75.);
   }

   return etl;
}

REBARDEVLENGTHDETAILS Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size size, Float64 Ab, Float64 db, Float64 fy, const WBFL::Materials::SimpleConcrete& concrete, Float64 distFromBottom, bool bEpoxyCoated, bool bMeetsCoverRequirements)
{
   return Rebar::GetRebarDevelopmentLengthDetails(size,Ab,db,fy,concrete.GetType(),concrete.GetFc(),concrete.HasAggSplittingStrength(),concrete.GetAggSplittingStrength(),concrete.GetDensity(), distFromBottom, bEpoxyCoated, bMeetsCoverRequirements);
}

REBARDEVLENGTHDETAILS Rebar::GetRebarDevelopmentLengthDetails(WBFL::Materials::Rebar::Size size, Float64 Ab, Float64 db, Float64 fy, WBFL::Materials::ConcreteType type, Float64 fc, bool isFct, Float64 Fct,Float64 density, Float64 distFromBottom, bool bEpoxyCoated, bool bMeetsCoverRequirements)
{
   REBARDEVLENGTHDETAILS details;
   details.Ab = Ab;
   details.db = db;
   details.fy = fy;
   details.fc = fc;
   details.distFromBottom = distFromBottom;

   details.lambdaRl = 1.0; // initialize lambdas even though only used for 2015+
   details.lambdaLw = 1.0;

   if ( BDSManager::Edition::SeventhEditionWith2015Interims <= BDSManager::GetEdition())
   {
      Float64 Ab = WBFL::Units::ConvertFromSysUnits(details.Ab,WBFL::Units::Measure::Inch2);
      Float64 db = WBFL::Units::ConvertFromSysUnits(details.db,WBFL::Units::Measure::Inch);
      Float64 fc = WBFL::Units::ConvertFromSysUnits(details.fc,WBFL::Units::Measure::KSI);
      Float64 fy = WBFL::Units::ConvertFromSysUnits(details.fy,WBFL::Units::Measure::KSI);

      // lightweight concrete factor
      if (BDSManager::Edition::SeventhEditionWith2016Interims <= BDSManager::GetEdition())
      {
         if (type == WBFL::Materials::ConcreteType::UHPC)
            details.lambdaLw = 1.0; // GS 1.10.8.2.1
         else
            details.lambdaLw = ConcreteUtil::ComputeConcreteDensityModificationFactor(type, density, isFct, Fct, details.fc); // system units. The local variable fc is in ksi
      }
      else
      {
         if (type == WBFL::Materials::ConcreteType::Normal || type == WBFL::Materials::ConcreteType::PCI_UHPC || type == WBFL::Materials::ConcreteType::UHPC)
         {
            details.lambdaLw = 1.0;
         }
         else if (type == WBFL::Materials::ConcreteType::AllLightweight || type == WBFL::Materials::ConcreteType::SandLightweight)
         {
            details.lambdaLw = 1.3;
         }
         else
         {
            CHECK(false); // new type?
            details.lambdaLw = 1.0;
         }
      }
  
      // Compute ldb
      Float64 ldb_min = WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch);
      if (type == WBFL::Materials::ConcreteType::PCI_UHPC)
      {
         details.ldb1 = 8.0 * db * fy / 60.0;
         details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1, WBFL::Units::Measure::Inch);
         ldb_min = 0.0; // no minimum requirement
      }
      else if (type == WBFL::Materials::ConcreteType::UHPC && size <= WBFL::Materials::Rebar::Size::bs8 && ::IsGE(14.0, fc, 0.001))
      {
         // UHPC GS 10.8.2.1 (GS 1.10.8.2.1), No. 8 bars and smaller with a minimum f'ci of 14.0 ksi. 14.0 ksi is included and it is a common
         // value, the tolerance is for round off when the strength is converted to ksi.
         // This also requires a cover of at least 2db. The cover isn't known here, it is assumed to be adequate.
         fy = Min(fy, 100.0); // fy cannot be taken greater than 100 ksi
         Float64 Nd = (fy <= 75.0 ? 10.0 : 12.0);
         details.ldb1 = Nd * db;
         details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1, WBFL::Units::Measure::Inch);
         ldb_min = 0.0; // no minimum requirement
      }
      else
      {
         if (type == WBFL::Materials::ConcreteType::UHPC)
         {
            // GS 1.10.8.2.1 - f'c shall not be taken greater than 15 ksi in LRFD Eq. 5.10.8.2.1a-2
            fc = Min(fc, 15.0); // the local variable fc is in ksi
         }

         if (BDSManager::Edition::TenthEdition2024 <= BDSManager::GetEdition())
         {
            // This equation changed drastically in the 10th edition
            details.ldb1 = 0.17 * db * pow(fy / (1.97 * details.lambdaLw * pow(fc, 0.25)), 2.0);
         }
         else
         {
            details.ldb1 = 2.4 * db * fy / sqrt(fc);
         }

         details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1, WBFL::Units::Measure::Inch);
      }

      details.ldb2 = 0.0;

      details.ldb = Max(details.ldb1,details.ldb2,ldb_min);
   
      if (type == WBFL::Materials::ConcreteType::UHPC)
      {
         // lambda Rl is always 1.0 for UHPC - GS 1.10.8.2
         details.lambdaRl = 1.0;
      }
      else if (BDSManager::Edition::TenthEdition2024 <= BDSManager::GetEdition())
      {
         // If this is a top bar (there is more than 12" of fresh concrete is cast below reinforcement)
         // use 1.3, other 1.0 LRFD 5.10.8.2.1b
         Float64 inch12 = WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch);
         bool bIsTopBar = distFromBottom > inch12;

         details.lambdaRl = bIsTopBar ? 1.3 : 1.0;
      }
      else
      {
         // If this is a top bar (there is more than 12" of fresh concrete is cast below reinforcement)
         // or this is not a top bar (not more than 12" of fresh concrete cast below reinforcement) and f'c > 10.ksi
         // use 1.3, other 1.0 LRFD 5.10.8.2.1b
         Float64 inch12 = WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch);
         bool bIsTopBar = distFromBottom > inch12;

         details.lambdaRl = (bIsTopBar || (!bIsTopBar && 10.0 < fc)) ? 1.3 : 1.0;
      }

      // lambda cf is for epoxy coated bars - we don't current support epoxy coated bars so lambda.cf is 1.0
      // also, lambda.Rl * lambda.cf need not be greater than 1.7... since lambda.cf is always 1.0 and lambda.Rl
      // is never greater than 1.0, the 1.7 limit is always satisfied
      details.lambdaCf = 1.0;
      if (bEpoxyCoated)
      {
         details.lambdaCf = (bMeetsCoverRequirements ? 1.2 : 1.5);
      }

      Float64 rl_cf = details.lambdaRl * details.lambdaCf;
      if (1.7 < rl_cf)
      {
         rl_cf = 1.7;
         details.bRlCfLimit = true;
      }
      else
      {
         details.bRlCfLimit = false;
      }

      if (BDSManager::Edition::TenthEdition2024 <= BDSManager::GetEdition())
      {
         details.factor = rl_cf;
      }
      else if (BDSManager::Edition::SeventhEditionWith2016Interims <= BDSManager::GetEdition())
      {
         // Eqn 5.11.2.1.1-1 was modified in LRFD 2016. lambdaLw is lambda, the concrete density modification factor. It isn't more
         // than 1.0 for lightweight concrete and the development length is divided by it.
         details.factor = rl_cf / details.lambdaLw;
      }
      else
      {
         // LRFD 2015 only. lambdaLw is the lightweight concrete factor of 1.3 and the development length is multiplied by it.
         details.factor = rl_cf * details.lambdaLw;
      }
   }
   else
   {
      // UHPCs depend on LRFD 2020 or later so we should never get here with UHPC concrete
      PRECONDITION(type != WBFL::Materials::ConcreteType::PCI_UHPC);
      PRECONDITION(type != WBFL::Materials::ConcreteType::UHPC);

      if ( BDSManager::GetUnits() == BDSManager::Units::US )
      {
         Float64 Ab = WBFL::Units::ConvertFromSysUnits(details.Ab,WBFL::Units::Measure::Inch2);
         Float64 db = WBFL::Units::ConvertFromSysUnits(details.db,WBFL::Units::Measure::Inch);
         Float64 fc = WBFL::Units::ConvertFromSysUnits(details.fc,WBFL::Units::Measure::KSI);
         Float64 fy = WBFL::Units::ConvertFromSysUnits(details.fy,WBFL::Units::Measure::KSI);

         if (size == WBFL::Materials::Rebar::Size::bs14)
         {
            details.ldb1 = 2.70*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Inch);
         
            details.ldb2 = 0.0;
         }
         else if (size == WBFL::Materials::Rebar::Size::bs18)
         {
            details.ldb1 = 3.5*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Inch);
         
            details.ldb2 = 0.0;
         }
         else
         {
            details.ldb1 = 1.25*Ab*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Inch);

            details.ldb2 = 0.4*db*fy;
            details.ldb2 = WBFL::Units::ConvertToSysUnits(details.ldb2,WBFL::Units::Measure::Inch);
         }

         Float64 ldb_min = WBFL::Units::ConvertToSysUnits(12.0,WBFL::Units::Measure::Inch);

         details.ldb = Max(details.ldb1,details.ldb2,ldb_min);
      }
      else
      {
         Float64 Ab = WBFL::Units::ConvertFromSysUnits(details.Ab,WBFL::Units::Measure::Millimeter2);
         Float64 db = WBFL::Units::ConvertFromSysUnits(details.db,WBFL::Units::Measure::Millimeter);
         Float64 fc = WBFL::Units::ConvertFromSysUnits(details.fc,WBFL::Units::Measure::MPa);
         Float64 fy = WBFL::Units::ConvertFromSysUnits(details.fy,WBFL::Units::Measure::MPa);
      
         if (size == WBFL::Materials::Rebar::Size::bs14)
         {
            details.ldb1 = 25*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Millimeter);
         
            details.ldb2 = 0.0;
         }
         else if (size == WBFL::Materials::Rebar::Size::bs18)
         {
            details.ldb1 = 34*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Millimeter);
         
            details.ldb2 = 0.0;
         }
         else
         {
            details.ldb1 = 0.02*Ab*fy/sqrt(fc);
            details.ldb1 = WBFL::Units::ConvertToSysUnits(details.ldb1,WBFL::Units::Measure::Millimeter);
         
            details.ldb2 = 0.06*db*fy;
            details.ldb2 = WBFL::Units::ConvertToSysUnits(details.ldb2,WBFL::Units::Measure::Millimeter);
         }

         Float64 ldb_min = WBFL::Units::ConvertToSysUnits(300.0,WBFL::Units::Measure::Millimeter); // 12 in. in the US edition

         details.ldb = Max(details.ldb1,details.ldb2,ldb_min);
      }

      // Modification factors that increase the development length, LRFD 5.11.2.1.2
      // The factors that decrease the length (5.11.2.1.3) aren't used, which is conservative.

      // Lightweight concrete
      details.lambdaLw = 1.0;
      if (type != WBFL::Materials::ConcreteType::Normal)
      {
         if (isFct)
         {
            // This factor can't be less than 1.0. Lightweight concrete never has a shorter development length than normal weight concrete.
            Float64 fck  = WBFL::Units::ConvertFromSysUnits(fc,WBFL::Units::Measure::KSI);
            Float64 fctk = WBFL::Units::ConvertFromSysUnits(Fct,WBFL::Units::Measure::KSI);
            details.lambdaLw = Max(0.22 * sqrt(fck) / fctk, 1.0);
         }
         else if (type == WBFL::Materials::ConcreteType::AllLightweight)
         {
            details.lambdaLw = 1.3;
         }
         else if (type == WBFL::Materials::ConcreteType::SandLightweight)
         {
            details.lambdaLw = 1.2;
         }
         else
         {
            CHECK(false); // new type?
         }
      }

      // Top bars, more than 12 in (300 mm) of fresh concrete is cast below the reinforcement. This was changed to 1.3 in 2015
      const Float64 topBarLimit = (BDSManager::GetUnits() == BDSManager::Units::US ? WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::Inch) : WBFL::Units::ConvertToSysUnits(300.0, WBFL::Units::Measure::Millimeter));
      details.lambdaRl = (topBarLimit < distFromBottom ? 1.4 : 1.0);

      // Epoxy coated bars
      details.lambdaCf = (bEpoxyCoated ? (bMeetsCoverRequirements ? 1.2 : 1.5) : 1.0);

      // The product of the factors for top bars and epoxy coated bars need not be more than 1.7. The lightweight factor isn't part of the limit
      const Float64 rl_cf = details.lambdaRl * details.lambdaCf;
      details.bRlCfLimit = (1.7 < rl_cf);
      details.factor = Min(rl_cf, 1.7) * details.lambdaLw;
   }

   details.ld = details.ldb * details.factor;

   return details;
}
