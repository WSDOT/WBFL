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

#include <Lrfd\LrfdLib.h>
#include <Lrfd\LRFDTimeDependentConcrete.h>
#include <LRFD/ConcreteUtil.h>
#include <Lrfd/BDSManager.h>
#include <Lrfd\ConcreteUtil.h>
#include <Lrfd\CreepShrinkageFactors.h>
#include <LRFD\XCreepCoefficient.h>
#include <System\XProgrammingError.h>

using namespace WBFL::LRFD;

void LRFDTimeDependentConcrete::GetModelParameters(WBFL::Materials::CuringType cure,WBFL::Materials::CementType cement,Float64* pA,Float64* pB)
{
   static Float64 a[2][2] = { {WBFL::Units::ConvertToSysUnits(4.0,WBFL::Units::Measure::Day),    // Moist, Type I
                               WBFL::Units::ConvertToSysUnits(2.3,WBFL::Units::Measure::Day)} ,  // Moist, Type III
                              {WBFL::Units::ConvertToSysUnits(1.0,WBFL::Units::Measure::Day),    // Steam, Type I
                               WBFL::Units::ConvertToSysUnits(0.7,WBFL::Units::Measure::Day)} }; // Steam, Type III
   static Float64 b[2][2] = { {0.85,  // Moist, Type I
                               0.92}, // Moist, Type III
                              {0.95, // Steam, Type I
                               0.98} }; // Steam, Type III

   *pA = a[+cure][+cement];
   *pB = b[+cure][+cement];
}

LRFDTimeDependentConcrete::LRFDTimeDependentConcrete(LPCTSTR name) :
   LRFDConcreteBase(name),
m_A(WBFL::Units::ConvertToSysUnits(1.0,WBFL::Units::Measure::Day)),
m_Beta(0.95),
m_Fc28(0),
m_Ec28(0),
m_bUserEc(false),
m_bInitialEc(false),
m_bIsValid(false),
m_Eshu(-0.48E-3),
m_Cu(1.9),
m_ShearFrCoefficient(WBFL::Units::ConvertToSysUnits(0.24,WBFL::Units::Measure::SqrtKSI)),
m_FlexureFrCoefficient(WBFL::Units::ConvertToSysUnits(0.24,WBFL::Units::Measure::SqrtKSI)),
m_AutogenousShrinkage(0),
m_alpha_u(0.85),
m_ecu(0),
m_bExperimental_ecu(false),
m_etcr(0),
m_ftcri(0),
m_ftcr(0),
m_ftloc(0),
m_etloc(0),
m_gamma_u(1.0)
{
   Float64 fcMin, fpeak;
   ConcreteUtil::GetPCIUHPCMinProperties(&fcMin, &m_ffc, &fpeak, &m_frr);
}

void LRFDTimeDependentConcrete::SetA(Float64 a)
{
   if ( !IsEqual(m_A,a) )
   {
      m_A = a;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::GetA() const
{
   return m_A;
}

void LRFDTimeDependentConcrete::SetBeta(Float64 b)
{
   if ( !IsEqual(m_Beta,b) )
   {
      m_Beta = b;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::GetBeta() const
{
   return m_Beta;
}

void LRFDTimeDependentConcrete::SetFc28(Float64 fc)
{
   if ( !IsEqual(m_Fc28,fc) )
   {
      m_Fc28 = fc;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::ComputeFc28(Float64 fc,Float64 age,Float64 a,Float64 b)
{
   // solving ACI209 equation 2-1 for (f'c)28
   Float64 fc28 = (WBFL::Units::ConvertFromSysUnits(a,WBFL::Units::Measure::Day) + b*age)*fc/age;
   return fc28;
}

Float64 LRFDTimeDependentConcrete::ComputeEc28(Float64 Ec,Float64 age,Float64 a,Float64 b)
{
   // Input is a modulus, not a strength. AASHTO LRFD doesn't have an equation for the change of Ec with time, so ACI 209 is used.
   //
   //    ACI 209, strength:  f'c(t) = f'c28 * t/(a + b*t)
   //    ACI 209, modulus:   Ec is proportional to f'c^0.5
   //    therefore           Ec28 = Ec(t) * sqrt((a + b*t)/t)
   //
   // The exponent is 0.5 for all editions of the LRFD. It is intentionally not the 0.33 of the LRFD Ec equation (2015 interims and later).
   // GetEc uses 0.5 too when it starts from this value. See the comments there.
   Float64 Ec28 = sqrt((WBFL::Units::ConvertFromSysUnits(a,WBFL::Units::Measure::Day) + b*age)/age)*Ec;
   return Ec28;
}

void LRFDTimeDependentConcrete::ComputeParameters(Float64 fc1,Float64 t1,Float64 fc2,Float64 t2,Float64* pA,Float64* pB)
{
   // solving ACI209 equation 2-1 for Alpha and Beta
   *pB = (t1*fc2 - t2*fc1)/(fc1*(t1-t2));
   *pA = t2*(1.0 - (*pB));
}

void LRFDTimeDependentConcrete::SetFc28(Float64 fc,Float64 t)
{
   Float64 age = GetAge(t);
   CHECK(!IsZero(age));
   m_Fc28 = ComputeFc28(fc,age,m_A,m_Beta);
   m_bIsValid = false;
}

Float64 LRFDTimeDependentConcrete::GetFc28() const
{
   return m_Fc28;
}

void LRFDTimeDependentConcrete::UserEc28(bool bUserEc)
{
   if ( m_bUserEc != bUserEc )
   {
      m_bUserEc = bUserEc;
      m_bIsValid = false;
   }
}

bool LRFDTimeDependentConcrete::UserEc28() const
{
   return m_bUserEc;
}

void LRFDTimeDependentConcrete::SetEc28(Float64 Ec)
{
   m_bInitialEc = false;
   if ( !IsEqual(m_Ec28,Ec) )
   {
      m_Ec28 = Ec;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::GetEc28() const
{
   return m_Ec28;
}

void LRFDTimeDependentConcrete::SetEc28(Float64 Ec,Float64 t)
{
   Float64 age = GetAge(t);
   CHECK(!IsZero(age));
   m_Ec28 = ComputeEc28(Ec,age,m_A,m_Beta);
   m_bInitialEc = true;
   m_bIsValid = false;
}

Float64 LRFDTimeDependentConcrete::GetFc(Float64 t) const
{
   Validate();

   // ACI209 Eqn 2-1
   Float64 age = GetAge(t);
   if ( age < 0 )
   {
      return 0;
   }

   Float64 fc = age*m_Fc28/(m_Alpha + m_Beta*age);
   return fc;
}

Float64 LRFDTimeDependentConcrete::GetEc(Float64 t) const
{
   Validate();

   Float64 age = GetAge(t);
   if ( age < 0 )
   {
      return 0;
   }

   // AASHTO LRFD gives Ec from f'c, but doesn't say how either of them changes with time. The change of strength with time is
   // always that of ACI 209, f'c(t)/f'c28 = t/(a + b*t). How Ec follows from the strength depends on where the 28 day modulus came from:
   //
   // 1) Computed from f'c28, or given by the user as a 28 day value: use the LRFD equation. Ec is proportional to f'c^0.33
   //    for the 2015 interims and later, and to f'c^0.5 before. For UHPC use the equation of the UHPC guide. It has f'c^0.33
   //    and doesn't depend on the edition of the LRFD.
   //
   // 2) The user gave Ec at an early age (Eci) and SetEc28(Ec,t) found the 28 day value with ACI 209, where Ec is proportional
   //    to f'c^0.5: use 0.5 here as well, for all editions. Going to 28 days with 0.5 and back with 0.33 doesn't return the
   //    modulus that the user gave.
   //
   //    Example: a = 0.7 day, b = 0.98, Eci = 4877 ksi at 1 day. f'c(1)/f'c28 = 1/(0.7 + 0.98*1) = 0.595
   //       Ec28 = 4877/0.595^0.5 = 6321 ksi
   //       Ec(1 day) = 6321*0.595^0.5  = 4877 ksi, the given value
   //       Ec(1 day) = 6321*0.595^0.33 = 5326 ksi, 9% too high
   const bool bUseACI209 = m_bUserEc && m_bInitialEc;

   Float64 Ec;
   const bool bIsUHPC = GetType() == WBFL::Materials::ConcreteType::UHPC || GetType() == WBFL::Materials::ConcreteType::PCI_UHPC;
   if ( !bUseACI209 && (bIsUHPC || BDSManager::Edition::SeventhEditionWith2015Interims <= BDSManager::GetEdition()) )
   {
      Ec = GetModulus28()*pow(age/(m_Alpha + m_Beta*age),0.33);
   }
   else
   {
      Ec = GetModulus28()*sqrt(age/(m_Alpha + m_Beta*age));
   }

   return Ec;
}

Float64 LRFDTimeDependentConcrete::GetModulus28() const
{
   Validate();
   Float64 Ec28 = m_Ec;

   // K1 and K2 are part of the LRFD equation that estimates Ec from the strength and unit weight (5.4.2.4-1, since the 2005 interims).
   // K1 adjusts that estimate for the source of the aggregate and K2 makes it an upper or lower bound.
   // A modulus that the user gave, at 28 days or at an early age, isn't an estimate. It is used as given.
   // PGSuper does the same for LRFDConcrete, see CConcreteManager::CreateConcrete
   if ( !m_bUserEc )
   {
      Float64 k1, k2;
      GetEcCorrectionFactors(&k1, &k2);
      Ec28 *= ConcreteUtil::GetEcCorrectionFactor(k1, k2);
   }

   return Ec28;
}

Float64 LRFDTimeDependentConcrete::GetFlexureFr(Float64 t) const
{
   Float64 fc = GetFc(t);
   Float64 fr = ConcreteUtil::ModRupture(fc,m_FlexureFrCoefficient);
   fr *= GetLambda();
   return fr;
}

Float64 LRFDTimeDependentConcrete::GetShearFr(Float64 t) const
{
   Float64 fc = GetFc(t);
   Float64 fr = ConcreteUtil::ModRupture(fc,m_ShearFrCoefficient);
   fr *= GetLambda();
   return fr;
}

Float64 LRFDTimeDependentConcrete::GetFreeShrinkageStrain(Float64 t) const
{
   return GetFreeShrinkageStrainDetails(t)->esh;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> LRFDTimeDependentConcrete::GetFreeShrinkageStrainDetails(Float64 t) const
{
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      return GetFreeShrinkageStrainBefore2005(t);
   }
   else if ( BDSManager::Edition::SeventhEditionWith2015Interims <= BDSManager::GetEdition() )
   {
      return GetFreeShrinkageStrain2015(t);
   }
   else
   {
      return GetFreeShrinkageStrain2005(t);
   }
}

Float64 LRFDTimeDependentConcrete::GetCreepCoefficient(Float64 t,Float64 tla) const
{
   return GetCreepCoefficientDetails(t,tla)->Ct;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> LRFDTimeDependentConcrete::GetCreepCoefficientDetails(Float64 t,Float64 tla) const
{
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      return GetCreepCoefficientBefore2005(t,tla);
   }
   else if ( BDSManager::Edition::SeventhEditionWith2015Interims <= BDSManager::GetEdition() )
   {
      return GetCreepCoefficient2015(t,tla);
   }
   else
   {
      return GetCreepCoefficient2005(t,tla);
   }
}

std::unique_ptr<WBFL::Materials::ConcreteBase> LRFDTimeDependentConcrete::CreateClone() const
{
   return std::make_unique<LRFDTimeDependentConcrete>(*this);
}

void LRFDTimeDependentConcrete::SetUltimateShrinkageStrain(Float64 eu)
{
   if ( m_Eshu != eu )
   {
      m_Eshu = eu;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::GetUltimateShrinkageStrain() const
{
   return m_Eshu;
}

void LRFDTimeDependentConcrete::SetUltimateCreepCoefficient(Float64 cu)
{
   if ( m_Cu != cu )
   {
      m_Cu = cu;
      m_bIsValid = false;
   }
}

Float64 LRFDTimeDependentConcrete::GetUltimateCreepCoefficient() const
{
   return m_Cu;
}

void LRFDTimeDependentConcrete::SetShearModulusOfRuptureCoefficient(Float64 k)
{
   m_ShearFrCoefficient = k;
}

Float64 LRFDTimeDependentConcrete::GetShearModulusOfRuptureCoefficient() const
{
   return m_ShearFrCoefficient;
}

void LRFDTimeDependentConcrete::SetFlexureModulusOfRuptureCoefficient(Float64 k)
{
   m_FlexureFrCoefficient = k;
}

Float64 LRFDTimeDependentConcrete::GetFlexureModulusOfRuptureCoefficient() const
{
   return m_FlexureFrCoefficient;
}

Float64 LRFDTimeDependentConcrete::GetRelativeHumidityFactorCreep() const
{
   Validate();
   return m_khc;
}

Float64 LRFDTimeDependentConcrete::GetRelativeHumidityFactorShrinkage() const
{
   Validate();
   return m_khs;
}

Float64 LRFDTimeDependentConcrete::GetSizeFactorCreep(Float64 t,Float64 tla) const
{
   CHECK(0 < m_VS); // did you forget to set V/S ratio?
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      return CreepShrinkageFactors::CreepSizeFactorBefore2005(m_VS,GetAge(t) - GetAge(tla));
   }

   // LRFD 2005 and later, size factor for creep and shrinkage are the same
   return CreepShrinkageFactors::SizeFactor(m_VS);
}

Float64 LRFDTimeDependentConcrete::GetSizeFactorShrinkage(Float64 t) const
{
   CHECK(0 < m_VS); // did you forget to set V/S ratio?
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      return CreepShrinkageFactors::ShrinkageSizeFactorBefore2005(m_VS,t - (m_CureTime + m_TimeAtCasting));
   }

   return CreepShrinkageFactors::SizeFactor(m_VS); // doesn't rely on time for 2005 and later
}

Float64 LRFDTimeDependentConcrete::GetConcreteStrengthFactor() const
{
   // this method is only valid for pre-2005 loss methods
   // 2005 and later, kf is a function of the concrete strength at time of loading
   if (BDSManager::Edition::ThirdEditionWith2005Interims <= BDSManager::GetEdition())
   {
      WBFL_THROW(XCreepCoefficient, Specification);
   }

   Validate();
   return m_kf;
}

void LRFDTimeDependentConcrete::SetFirstCrackingStrength(Float64 ffc)
{
   m_ffc = ffc;
}

Float64 LRFDTimeDependentConcrete::GetFirstCrackingStrength() const
{
   return m_ffc;
}

void LRFDTimeDependentConcrete::SetPostCrackingTensileStrength(Float64 frr)
{
   m_frr = frr;
}

Float64 LRFDTimeDependentConcrete::GetPostCrackingTensileStrength() const
{
   return m_frr;
}

void LRFDTimeDependentConcrete::SetAutogenousShrinkage(Float64 as)
{
   m_AutogenousShrinkage = as;
}

Float64 LRFDTimeDependentConcrete::GetAutogenousShrinkage() const
{
   return m_AutogenousShrinkage;
}

void LRFDTimeDependentConcrete::SetCompressionResponseReductionFactor(Float64 alpha_u)
{
   m_alpha_u = alpha_u;
}

Float64 LRFDTimeDependentConcrete::GetCompressionResponseReductionFactor() const
{
   return m_alpha_u;
}

void LRFDTimeDependentConcrete::SetCompressiveStrainLimit(Float64 ecu)
{
   // if this value is explicitly set, assume it is an experimentally derived value
   // from ASTM C1856 per GS 1.4.2.4.2
   m_ecu = ecu;
   m_bExperimental_ecu = true; 
}

void LRFDTimeDependentConcrete::SetElasticTensileStrainLimit(Float64 etcr)
{
   m_etcr = etcr;
}

Float64 LRFDTimeDependentConcrete::GetElasticTensileStrainLimit() const
{
   return m_etcr;
}

void LRFDTimeDependentConcrete::SetInitialEffectiveCrackingStrength(Float64 ft_cri)
{
   m_ftcri = ft_cri;
}

Float64 LRFDTimeDependentConcrete::GetInitialEffectiveCrackingStrength() const
{
   return m_ftcri;
}

void LRFDTimeDependentConcrete::SetDesignEffectiveCrackingStrength(Float64 ft_cr)
{
   m_ftcr = ft_cr;
}

Float64 LRFDTimeDependentConcrete::GetDesignEffectiveCrackingStrength() const
{
   return m_ftcr;
}

void LRFDTimeDependentConcrete::SetCrackLocalizationStrength(Float64 ft_loc)
{
   m_ftloc = ft_loc;
}

Float64 LRFDTimeDependentConcrete::GetCrackLocalizationStrength() const
{
   return m_ftloc;
}

void LRFDTimeDependentConcrete::SetCrackLocalizationStrain(Float64 et_loc)
{
   m_etloc = et_loc;
}

Float64 LRFDTimeDependentConcrete::GetCrackLocalizationStrain() const
{
   return m_etloc;
}

void LRFDTimeDependentConcrete::SetFiberOrientationReductionFactor(Float64 gamma_u)
{
   m_gamma_u = gamma_u;
}

Float64 LRFDTimeDependentConcrete::GetFiberOrientationReductionFactor() const
{
   return m_gamma_u;
}

Float64 LRFDTimeDependentConcrete::GetElasticCompressiveStrainLimit() const
{
   Float64 fc = GetFc28();
   // The modulus that is in use. GetEc28() is the value that was given. It can be zero, or a value that isn't used because Ec is estimated.
   Float64 Ec = GetModulus28();
   Float64 ecp = -1.0 * m_alpha_u * fc / Ec;
   return ecp;
}

Float64 LRFDTimeDependentConcrete::GetCompressiveStrainLimit(bool* pbIsExperimental) const
{
   if (pbIsExperimental)
   {
      *pbIsExperimental = m_bExperimental_ecu;
   }

   if (m_bExperimental_ecu)
   {
      return m_ecu;
   }
   else
   {
      Float64 ecp = GetElasticCompressiveStrainLimit();
      return Min(ecp, -0.0035); // See GS 1.4.2.4.2
   }
}

void LRFDTimeDependentConcrete::OnChanged()
{
   m_bIsValid = false;
}

void LRFDTimeDependentConcrete::Validate() const
{
   // The cached values depend on the specification too. BDSManager is global and can change without this object knowing it.
   const auto edition = BDSManager::GetEdition();
   const auto units = BDSManager::GetUnits();
   if ( m_bIsValid && m_ValidEdition == edition && m_ValidUnits == units )
   {
      return;
   }
   m_ValidEdition = edition;
   m_ValidUnits = units;

   m_Alpha = WBFL::Units::ConvertFromSysUnits(m_A,WBFL::Units::Measure::Day);

   if ( m_bUserEc )
   {
      m_Ec = m_Ec28;
   }
   else
   {
      // LRFD 5.4.2.4-1 for the edition and units of the specification. ConcreteUtil has the only copy of the equation, so all loss methods
      // get the same Ec for the same concrete. The SI equation has a rounded constant: Ec is 0.6% more than with the US equation.
      // For UHPC and PCI-UHPC it is Eq. 4.2.3-1 of the AASHTO UHPC Guide Specifications, Ec = 2500 K1 f'c^0.33. It doesn't have the unit
      // weight. At 0.155 kcf the LRFD equation would give 15% more.
      // Each part of the bridge has its own concrete object, so a UHPC joint between conventional girders gets the UHPC equation
      // and the girders get the LRFD equation.
      m_Ec = ConcreteUtil::ModE(GetType(),m_Fc28,GetStrengthDensity(),false /* ignore LRFD range checks */);
   }

   // Relative Humidity correction factors
   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      m_khc = CreepShrinkageFactors::CreepHumidityFactorBefore2005(m_RelativeHumidity);
      m_khs = CreepShrinkageFactors::ShrinkageHumidityFactorBefore2005(m_RelativeHumidity);
   }
   else
   {
      m_khc = CreepShrinkageFactors::CreepHumidityFactor(m_RelativeHumidity);
      m_khs = CreepShrinkageFactors::ShrinkageHumidityFactor(m_RelativeHumidity);
   }

   // Size correction factor
   // ks is a function of time for some versions of the LRFD so
   // it is computed in its own methods

   m_bIsValid = true; // the call to GetFc below is going to call Validate
   // and we'll get into a recursive loop. Mark validation complete here so that doesn't
   // happen. When GetFc returns we will finish the validation.

   if ( BDSManager::GetEdition() < BDSManager::Edition::ThirdEditionWith2005Interims )
   {
      m_kf = CreepShrinkageFactors::StrengthFactorBefore2005(GetFc(m_TimeAtCasting + 28));
   }
}

Float64 LRFDTimeDependentConcrete::GetInitialStrength() const
{
   // LRFD 5.4.2.3.2: f'ci is the strength at the time of prestressing for pretensioned members and at the time of initial loading for
   // nonprestressed members. Both are the age at initial loading. That isn't always the end of curing: a deck can be cured for 7 days and
   // get its first load at 14 days. With f'c = 4 ksi (Type I cement, moist cured) f'ci is 3.52 ksi. The strength at the end of curing,
   // 2.81 ksi, would give 19% more shrinkage.
   return GetFc(m_TimeAtCasting + m_AgeAtInitialLoading);
}

std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> LRFDTimeDependentConcrete::GetFreeShrinkageStrainBefore2005(Float64 t) const
{
   Validate(); // m_khs is used before anything else validates

   std::unique_ptr<LRFDTimeDependentConcreteShrinkageDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteShrinkageDetails>());
   InitializeShrinkageDetails(t,pDetails.get());

   pDetails->khs = m_khs;

   // age of the concrete at time t (duration of time after casting)
   Float64 concrete_age = GetAge(t);
   if ( concrete_age < 0 )
   {
      return pDetails;
   }

   // duration of time after initial curing (time since curing stopped, this is when shrinkage begins)
   Float64 shrinkage_time = concrete_age - m_CureTime; // same as drying time
   if ( shrinkage_time <= 0 )
   {
      // if this occurs, t is in the curing period so no shrinkage occurs
      return pDetails;
   }

   Float64 ks = GetSizeFactorShrinkage(t);
   pDetails->kvs = ks;
   Float64 K = (GetCuringType() == WBFL::Materials::CuringType::Moist ? 35.0 : 55.0);
   Float64 eshu = (GetCuringType() == WBFL::Materials::CuringType::Moist ? 0.51e-3 : 0.56e-3);
   Float64 esh = -ks*m_khs*eshu*(shrinkage_time)/(K + shrinkage_time);

   pDetails->esh = esh;
   return pDetails;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> LRFDTimeDependentConcrete::GetFreeShrinkageStrain2005(Float64 t) const
{
   Validate();

   std::unique_ptr<LRFDTimeDependentConcreteShrinkageDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteShrinkageDetails>());
   InitializeShrinkageDetails(t,pDetails.get());

   // age of the concrete at time t (duration of time after casting)
   Float64 concrete_age = GetAge(t);
   if ( concrete_age < 0 )
   {
      return pDetails;
   }

   // duration of time after initial curing (time since curing stopped, this is when shrinkage begins)
   Float64 shrinkage_time = concrete_age - m_CureTime;
   if ( shrinkage_time < 0 )
   {
      // if this occurs, t is in the curing period so no shrinkage occurs
      return pDetails;
   }


   Float64 kf = CreepShrinkageFactors::StrengthFactor(GetInitialStrength());

   Float64 ktd = CreepShrinkageFactors::TimeDevelopmentFactor(shrinkage_time,GetInitialStrength());

   Float64 ks = GetSizeFactorShrinkage(t);

   Float64 k1, k2;
   GetShrinkageCorrectionFactors(&k1, &k2);
   Float64 esh = k1*k2*ks*m_khs*kf*ktd*m_Eshu;

   pDetails->kvs = ks;
   pDetails->khs = m_khs;
   pDetails->kf = kf;
   pDetails->ktd = ktd;
   pDetails->esh = esh;
   return pDetails;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> LRFDTimeDependentConcrete::GetFreeShrinkageStrain2015(Float64 t) const
{
   std::unique_ptr<LRFDTimeDependentConcreteShrinkageDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteShrinkageDetails>());
   InitializeShrinkageDetails(t,pDetails.get());

   // age of the concrete at time t (duration of time after casting)
   Float64 concrete_age = GetAge(t);
   if ( concrete_age < 0 )
   {
      return pDetails;
   }

   // duration of time after initial curing (time since curing stopped, this is when shrinkage begins)
   Float64 shrinkage_time = concrete_age - m_CureTime;
   if ( shrinkage_time < 0 )
   {
      // if this occurs, t is in the curing period so no shrinkage occurs
      return pDetails;
   }

   Float64 ks = CreepShrinkageFactors::SizeFactor(m_VS);

   Float64 khs = CreepShrinkageFactors::ShrinkageHumidityFactor(m_RelativeHumidity);
   
   Float64 kf = CreepShrinkageFactors::StrengthFactor(GetInitialStrength());

   Float64 ktd = CreepShrinkageFactors::TimeDevelopmentFactor(shrinkage_time,GetInitialStrength());

   Float64 k1, k2;
   GetShrinkageCorrectionFactors(&k1, &k2);
   Float64 esh = -k1*k2*ks*khs*kf*ktd*0.48E-3;

   pDetails->kvs = ks;
   pDetails->khs = khs;
   pDetails->kf = kf;
   pDetails->ktd = ktd;
   pDetails->esh = esh;
   return pDetails;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> LRFDTimeDependentConcrete::GetCreepCoefficientBefore2005(Float64 t,Float64 tla) const
{
   std::unique_ptr<LRFDTimeDependentConcreteCreepDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteCreepDetails>());
   InitializeCreepDetails(t,tla,pDetails.get());

   Float64 age = pDetails->age;
   Float64 age_at_loading = pDetails->age_at_loading;
   Float64 maturity = age - age_at_loading;
   if ( ::IsLE(age,0.0) || ::IsLE(age_at_loading,0.0) || ::IsLE(maturity,0.0) )
   {
      return pDetails;
   }

   Float64 kc = GetSizeFactorCreep(t,tla);

   Float64 kla = CreepShrinkageFactors::LoadingAgeFactor(age_at_loading);
   Float64 kt = CreepShrinkageFactors::CreepTimeFactorBefore2005(maturity);

   Float64 Y = 3.5*kc*m_kf*m_khc*kla*kt;

   pDetails->fci = GetFc(m_TimeAtCasting + 28); // before 2005 kf is for the strength at 28 days
   pDetails->kc = kc;
   pDetails->kf = m_kf;
   pDetails->Ct = Y;

   return pDetails;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> LRFDTimeDependentConcrete::GetCreepCoefficient2005(Float64 t,Float64 tla) const
{
   Validate();

   std::unique_ptr<LRFDTimeDependentConcreteCreepDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteCreepDetails>());
   InitializeCreepDetails(t,tla,pDetails.get());

   Float64 age = pDetails->age;
   Float64 age_at_loading = pDetails->age_at_loading;
   Float64 maturity = age - age_at_loading;
   if ( ::IsLE(age,0.0) || ::IsLE(age_at_loading,0.0) || ::IsLT(maturity,0.0) )
   {
      return pDetails;
   }

   Float64 kf = CreepShrinkageFactors::StrengthFactor(GetInitialStrength());

   Float64 fci = GetInitialStrength();
   pDetails->fci = fci;

   Float64 ktd = CreepShrinkageFactors::TimeDevelopmentFactor(maturity,fci);

   Float64 ks = GetSizeFactorCreep(t,tla);
   Float64 ti = age_at_loading;
   Float64 k1, k2;
   GetCreepCorrectionFactors(&k1, &k2);
   Float64 Y = k1*k2*m_Cu*ks*m_khc*kf*ktd*CreepShrinkageFactors::LoadingAgeFactor(ti);

   pDetails->kvs = ks;
   pDetails->khc = m_khc;
   pDetails->kf = kf;
   pDetails->ktd = ktd;
   pDetails->Ct = Y;

   return pDetails;
}

std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> LRFDTimeDependentConcrete::GetCreepCoefficient2015(Float64 t,Float64 tla) const
{
   std::unique_ptr<LRFDTimeDependentConcreteCreepDetails> pDetails(std::make_unique<LRFDTimeDependentConcreteCreepDetails>());
   InitializeCreepDetails(t,tla,pDetails.get());

   Float64 age = pDetails->age;
   Float64 age_at_loading = pDetails->age_at_loading;
   Float64 maturity = age - age_at_loading;
   if ( ::IsLE(age,0.0) || ::IsLE(age_at_loading,0.0) || ::IsLT(maturity,0.0) )
   {
      return pDetails;
   }

   Float64 ks = CreepShrinkageFactors::SizeFactor(m_VS);

   Float64 khc = CreepShrinkageFactors::CreepHumidityFactor(m_RelativeHumidity);
   
   Float64 kf = CreepShrinkageFactors::StrengthFactor(GetInitialStrength());

   Float64 fci = GetInitialStrength();
   pDetails->fci = fci;

   Float64 ktd = CreepShrinkageFactors::TimeDevelopmentFactor(maturity,fci);

   Float64 ti = age_at_loading;
   Float64 k1, k2;
   GetCreepCorrectionFactors(&k1, &k2);
   Float64 Y = 1.9*k1*k2*ks*khc*kf*ktd*CreepShrinkageFactors::LoadingAgeFactor(ti);

   pDetails->kvs = ks;
   pDetails->khc = m_khc;
   pDetails->kf = kf;
   pDetails->ktd = ktd;
   pDetails->Ct = Y;

   return pDetails;
}
