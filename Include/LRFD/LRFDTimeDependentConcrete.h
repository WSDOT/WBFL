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

#include <LRFD/BDSManager.h>
#include <Lrfd\LrfdExp.h>
#include <Lrfd\LRFDConcreteBase.h>

namespace WBFL
{
   namespace LRFD
   {
      struct LRFDCLASS LRFDTimeDependentConcreteShrinkageDetails : public WBFL::Materials::ConcreteBaseShrinkageDetails
      {
         Float64 kvs = 0.0;
         Float64 khs = 0.0;
         Float64 kf = 0.0;
         Float64 ktd = 0.0;
      };

      struct LRFDCLASS LRFDTimeDependentConcreteCreepDetails : public WBFL::Materials::ConcreteBaseCreepDetails
      {
         Float64 kf = 0.0;
         Float64 kc = 0.0;
         Float64 kvs = 0.0;
         Float64 khc = 0.0;
         Float64 ktd = 0.0;
      };

      /// @brief Time-dependent concrete model based on the LRFD specifications. Since
      /// the LRFD specifications don't have a time-dependent model for f'c and Ec
      /// we will use the ACI 209 model
      class LRFDCLASS LRFDTimeDependentConcrete : public LRFDConcreteBase
      {
      public:
         static void GetModelParameters(WBFL::Materials::CuringType cure,WBFL::Materials::CementType cement,Float64* pA,Float64* pBeta);

         LRFDTimeDependentConcrete(LPCTSTR name = _T("Unknown"));
         LRFDTimeDependentConcrete(const LRFDTimeDependentConcrete&) = default;
         virtual ~LRFDTimeDependentConcrete() override = default;
         LRFDTimeDependentConcrete& operator=(const LRFDTimeDependentConcrete&) = default;

         // Set/Get the a parameter (days)
         void SetA(Float64 a);
         Float64 GetA() const;

         // Set/Get the beta parameter
         void SetBeta(Float64 b);
         Float64 GetBeta() const;

         // Set/Get the 28 day concrete strength
         void SetFc28(Float64 fc);
         Float64 GetFc28() const;

         // Sets the 28 day strength by computing what it needs to be
         // based on the current values of alpha and beta for
         // a given concrete strength and the time that strength occurs
         void SetFc28(Float64 fc,Float64 t);

         // Indicates if a user value for Ec is used. If not, it is computed
         // from Fc28
         void UserEc28(bool bUserEc);
         bool UserEc28() const;

         // Set/Get the 28 day secant modulus
         void SetEc28(Float64 Ec);
         Float64 GetEc28() const;

         // Sets the 28 day secant modulus by compute what it needs to be
         // based on the current values of alpha and beta for the given
         // value of Ec and the time that the modulus occurs.
         // The ACI 209 relationship is used, Ec is proportional to the square root of f'c. If this value is used (see UserEc28)
         // GetEc uses the same relationship, for all editions of the specifications, so Ec is the given value at the given time.
         void SetEc28(Float64 Ec,Float64 t);

         // Computes what the 28 day strength needs to be for a concrete strength
         // fc occurring at concrete age with parameters a (alpha, days) and b (beta)
         static Float64 ComputeFc28(Float64 fc,Float64 age,Float64 a,Float64 b);
         static Float64 ComputeEc28(Float64 ec,Float64 age,Float64 a,Float64 b);

         // Computes the values for Alpha and Beta giving a concrete strength (fc1) at age of t1,
         // and a later strength (fc2) at age t2. (fc1,fc2 are in system units, t1 and t2 are in days,
         // Alpha is in system units, Beta is unit less
         static void ComputeParameters(Float64 fc1,Float64 t1,Float64 fc2,Float64 t2,Float64* pA,Float64* pB);

         // Returns the compressive strength of the concrete at time t. If
         // t occurs before the time at casting, zero is returned.
         virtual Float64 GetFc(Float64 t) const override;

         // Returns the secant modulus of the concrete at time t. If
         // t occurs before the time at casting, zero is returned.
         virtual Float64 GetEc(Float64 t) const override;

         // Returns the modulus of rupture for shear calculations at time t. If
         // t occurs before the time at casting, zero is returned.
         virtual Float64 GetShearFr(Float64 t) const override;

         // Returns the modulus of rupture for flexure calculations at time t. If
         // t occurs before the time at casting, zero is returned.
         virtual Float64 GetFlexureFr(Float64 t) const override;

         // Returns the total free shrinkage that has occurred from time at casting
         // to the time specified
         virtual Float64 GetFreeShrinkageStrain(Float64 t) const override;
         virtual std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> GetFreeShrinkageStrainDetails(Float64 t) const override;

         // Returns the creep coefficient at time t for a loading applied at time tla
         virtual Float64 GetCreepCoefficient(Float64 t,Float64 tla) const override;
         virtual std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> GetCreepCoefficientDetails(Float64 t,Float64 tla) const override;

         // Creates a clone of this object
         virtual std::unique_ptr<WBFL::Materials::ConcreteBase> CreateClone() const override;

         // Set/Get ultimate shrinkage strain
         void SetUltimateShrinkageStrain(Float64 eu);
         Float64 GetUltimateShrinkageStrain() const;

         // Set/Get ultimate creep coefficient
         void SetUltimateCreepCoefficient(Float64 cu);
         Float64 GetUltimateCreepCoefficient() const;

         // Set/Get modulus of rupture coefficient for shear (k*sqrt(f'c))
         void SetShearModulusOfRuptureCoefficient(Float64 k);
         Float64 GetShearModulusOfRuptureCoefficient() const;

         // Set/Get modulus of rupture coefficient for flexure (k*sqrt(f'c))
         void SetFlexureModulusOfRuptureCoefficient(Float64 k);
         Float64 GetFlexureModulusOfRuptureCoefficient() const;

         Float64 GetRelativeHumidityFactorCreep() const;
         Float64 GetRelativeHumidityFactorShrinkage() const;
         Float64 GetSizeFactorCreep(Float64 t,Float64 tla) const;
         Float64 GetSizeFactorShrinkage(Float64 t) const;
         Float64 GetConcreteStrengthFactor() const;

         // PCI UHPC parameters
         virtual void SetFirstCrackingStrength(Float64 ffc) override;
         virtual Float64 GetFirstCrackingStrength() const override;
         virtual void SetPostCrackingTensileStrength(Float64 frr) override;
         virtual Float64 GetPostCrackingTensileStrength() const override;
         virtual void SetAutogenousShrinkage(Float64 as) override;
         virtual Float64 GetAutogenousShrinkage() const override;

         // UHPC Parameters
         virtual void SetCompressionResponseReductionFactor(Float64 alpha_u) override;
         virtual Float64 GetCompressionResponseReductionFactor() const override;
         virtual void SetCompressiveStrainLimit(Float64 ecu) override;
         virtual void SetElasticTensileStrainLimit(Float64 etcr) override;
         virtual Float64 GetElasticTensileStrainLimit() const override;
         virtual void SetInitialEffectiveCrackingStrength(Float64 ft_cri) override;
         virtual Float64 GetInitialEffectiveCrackingStrength() const override;
         virtual void SetDesignEffectiveCrackingStrength(Float64 ft_cr) override;
         virtual Float64 GetDesignEffectiveCrackingStrength() const override;
         virtual void SetCrackLocalizationStrength(Float64 ft_loc) override;
         virtual Float64 GetCrackLocalizationStrength() const override;
         virtual void SetCrackLocalizationStrain(Float64 et_loc) override;
         virtual Float64 GetCrackLocalizationStrain() const override;
         virtual void SetFiberOrientationReductionFactor(Float64 gamma_u) override;
         virtual Float64 GetFiberOrientationReductionFactor() const override;

         virtual Float64 GetElasticCompressiveStrainLimit() const override;
         virtual Float64 GetCompressiveStrainLimit(bool* pbIsExperimental = nullptr) const override;

      protected:
         /// The humidity, type or another property of the base class changed, the cached values aren't good any more
         virtual void OnChanged() override;

      private:
         Float64 m_Eshu; // ultimate shrinkage strain
         Float64 m_Cu;   // ultimate creep coefficient
         Float64 m_Fc28;
         Float64 m_Ec28;
         Float64 m_A; // in system units
         mutable Float64 m_Alpha = 0; // convert to days
         Float64 m_Beta; // unitless
         bool m_bUserEc;
         bool m_bInitialEc; // m_Ec28 was found from a modulus at an earlier age

         Float64 m_ShearFrCoefficient;
         Float64 m_FlexureFrCoefficient;

         mutable Float64 m_Ec = 0; // this is the validated Ec28 (could be user input or could be computed)

         mutable Float64 m_khs = 0; // relative humidity factor for shrinkage
         mutable Float64 m_khc = 0; // relative humidity factor for creep
         mutable Float64 m_kf = 0;  // concrete strength factor (only valid for pre-2005 LRFD)

         // PCI UHPC parameters
         Float64 m_ffc; // first crack tensile strength
         Float64 m_frr; // post-crack residual tensile strength
         Float64 m_AutogenousShrinkage;

         // UHPC
         Float64 m_alpha_u;
         Float64 m_ecu;
         Float64 m_etcr;
         Float64 m_ftcri;
         Float64 m_ftcr;
         Float64 m_ftloc;
         Float64 m_etloc;
         Float64 m_gamma_u;
         bool m_bExperimental_ecu;

         // The cached values (Ec, khs, khc, kf) are for this edition and these units of the specification
         mutable bool m_bIsValid;
         mutable BDSManager::Edition m_ValidEdition = BDSManager::Edition::FirstEdition1994;
         mutable BDSManager::Units m_ValidUnits = BDSManager::Units::US;
         void Validate() const;

         /// Modulus of elasticity at 28 days that the concrete uses: the given value, or the estimate with K1 and K2.
         /// This isn't GetEc28(), which returns what was given even if it isn't used.
         Float64 GetModulus28() const;


         /// f'ci for the creep and shrinkage factors since 2005, the strength at initial loading
         Float64 GetInitialStrength() const;

         std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> GetFreeShrinkageStrainBefore2005(Float64 t) const;
         std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> GetFreeShrinkageStrain2005(Float64 t) const;
         std::unique_ptr<WBFL::Materials::ConcreteBaseShrinkageDetails> GetFreeShrinkageStrain2015(Float64 t) const;
         std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> GetCreepCoefficientBefore2005(Float64 t,Float64 tla) const;
         std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> GetCreepCoefficient2005(Float64 t,Float64 tla) const;
         std::unique_ptr<WBFL::Materials::ConcreteBaseCreepDetails> GetCreepCoefficient2015(Float64 t,Float64 tla) const;
      };
   };
};
