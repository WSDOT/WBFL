///////////////////////////////////////////////////////////////////////
// Stability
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

#include <Stability/StabilityLib.h>
#include <Stability/HaulingTensionStressLimit.h>
#include "RequiredConcreteStrength.h"
#include <Stability/HaulingCheckArtifact.h>
#include <Units\Units.h>

using namespace WBFL::Reporter;

using namespace WBFL::Stability;
using WBFL::GenericBridgeTools::ConcreteTensionStressLimit;

CCHaulingTensionStressLimit::CCHaulingTensionStressLimit()
{
   Lambda = 0.0;

   for (int s = 0; s < 2; s++)
   {
      HaulingSlope slope = (HaulingSlope)s;
      TensionCoefficient[+slope] = 0;
      bMaxTension[+slope] = false;
      MaxTension[+slope] = 0;
      TensionCoefficientWithRebar[+slope] = 0;
      AllowableTension[+slope] = 0;
      AllowableTensionWithRebar[+slope] = 0;
      bWithRebarLimit[+slope] = false;
   }
}

#if defined REBAR_FOR_DIRECT_TENSION
Float64 CCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact) const
{
   if (sectionResult.altTensionRequirements[+slope][+impact].CanUseHigherTensionStressLimit())
   {
      return AllowableTensionWithRebar[+slope];
   }
   else
   {
      return AllowableTension[+slope];
   }
}
#else
Float64 CCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact, WindDirection wind) const
{
   if (sectionResult.altTensionRequirements[+slope][+impact][+wind].CanUseHigherTensionStressLimit())
   {
      return AllowableTensionWithRebar[+slope];
   } // coverage: the block always returns
   else
   {
      return AllowableTension[+slope];
   }
}
#endif

Float64 CCHaulingTensionStressLimit::GetRequiredFcTension(HaulingSlope slope, const HaulingCheckArtifact* pArtifact) const
{
   // The strength for the tension stress limit that applies at each section, so it agrees with the check of the stresses. One section that can't be
   // satisfied is enough: then there isn't a strength that works.
   const ConcreteTensionStressLimit limit{ Lambda * TensionCoefficient[+slope], bMaxTension[+slope] ? std::optional(MaxTension[+slope]) : std::nullopt };
   const ConcreteTensionStressLimit higherLimit{ Lambda * TensionCoefficientWithRebar[+slope], std::nullopt };
   Float64 fcReqd = 0;
   for (const auto& section : pArtifact->GetHaulingResults().vSectionResults)
   {
      const Float64 fc = CalculateRequiredStrengthForTension(section.f[+slope], section.altTensionRequirements[+slope], limit, higherLimit);
      if (fc < 0) return fc;
      fcReqd = Max(fcReqd, fc);
   }
   return fcReqd;
}

void CCHaulingTensionStressLimit::ReportTensionLimit(HaulingSlope slope, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(SqrtPressureSectionValue, tension_coeff, pDisplayUnits->SqrtPressure, false);
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);

   bool bLambda = (WBFL::LRFD::BDSManager::Edition::SeventhEditionWith2016Interims <= WBFL::LRFD::BDSManager::GetEdition() ? true : false);

   *pPara << _T("Tension stress limit = ") << tension_coeff.SetValue(TensionCoefficient[+slope]);
   if (bLambda)
   {
      *pPara << symbol(lambda);
   }
   *pPara << RPT_SQRT_FC;
   if (bMaxTension[+slope])
   {
      *pPara << _T(" but not more than ") << stress.SetValue(MaxTension[+slope]);
   }
   *pPara << _T(" = ") << stress.SetValue(AllowableTension[+slope]) << rptNewLine;

   if (bWithRebarLimit[+slope])
   {
      *pPara << _T("Tension stress limit = ") << tension_coeff.SetValue(TensionCoefficientWithRebar[+slope]);
      if (bLambda)
      {
         *pPara << symbol(lambda);
      }
      *pPara << RPT_SQRT_FC;
      *pPara << _T(" if bonded reinforcement sufficient to resist the tensile force in the concrete is provided = ") << stress.SetValue(AllowableTensionWithRebar[+slope]) << rptNewLine;
   }
   else
   {
      *pPara << Italic(_T("Tensile stress limit with bonded reinforcement sufficient to resist tension force in concrete was not evaluated because reinforcement is not modeled.")) << rptNewLine;
   }
}

void CCHaulingTensionStressLimit::ReportRequiredConcreteStrength(HaulingSlope slope,const HaulingCheckArtifact* pArtifact, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);

   Float64 fcReqd = GetRequiredFcTensionWithoutRebar(slope,pArtifact);
   *pPara << RPT_FC << _T(" required for tensile stress = ");
   if (fcReqd < 0)
   {
      CHECK(fcReqd == -99999);
      *pPara << _T("Regardless of the concrete strength, the stress requirements will not be satisfied.") << rptNewLine;
   }
   else
   {
      *pPara << stress.SetValue(fcReqd) << rptNewLine;
   }

   if (bWithRebarLimit[+slope])
   {
      fcReqd = GetRequiredFcTensionWithRebar(slope, pArtifact);
      *pPara << RPT_FC << _T(" required for tensile stress with bonded reinforcement sufficient to resist the tensile force in the concrete = ");
      *pPara << stress.SetValue(fcReqd) << rptNewLine;
   }
}

Float64 CCHaulingTensionStressLimit::GetRequiredFcTensionWithoutRebar(HaulingSlope slope, const HaulingCheckArtifact* pArtifact) const
{
   Float64 maxStress = pArtifact->GetHaulingResults().MaxStress[+slope];
   Float64 fcReqd = 0;
   if (0 < maxStress)
   {
      fcReqd = pow(maxStress / (Lambda * TensionCoefficient[+slope]), 2);
   }

   if (bMaxTension[+slope] && MaxTension[+slope] < maxStress)
   {
      fcReqd = -99999; // doesn't matter what f'c is, tension will never be satisfied
   }

   return fcReqd;
}

Float64 CCHaulingTensionStressLimit::GetRequiredFcTensionWithRebar(HaulingSlope slope, const HaulingCheckArtifact* pArtifact) const
{
   Float64 maxStress = pArtifact->GetHaulingResults().MaxStress[+slope];
   Float64 fcReqd = 0;
   if (0 < maxStress)
   {
      fcReqd = pow(maxStress / (Lambda * TensionCoefficientWithRebar[+slope]), 2);
   }

   return fcReqd;
}

////////////////////////////////////////////////////
////////////////////////////////////////////////////
////////////////////////////////////////////////////

PCIUHPCHaulingTensionStressLimit::PCIUHPCHaulingTensionStressLimit()
{
   ffc = 0;
   fc28 = 0;
   AllowableTension[+HaulingSlope::CrownSlope] = 0;
   AllowableTension[+HaulingSlope::Superelevation] = 0;
}

#if defined REBAR_FOR_DIRECT_TENSION
Float64 PCIUHPCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact) const
{
   return AllowableTension[+slope];
}
#else
Float64 PCIUHPCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact, WindDirection wind) const
{
   return AllowableTension[+slope];
}
#endif

Float64 PCIUHPCHaulingTensionStressLimit::GetRequiredFcTension(HaulingSlope slope, const HaulingCheckArtifact* pArtifact) const
{
   Float64 maxStress = pArtifact->GetHaulingResults().MaxStress[+slope];
   // The limit is (2/3)ffc. It doesn't depend on f'c (the limit at lifting does: (2/3)ffc*sqrt(f'ci/f'c)). If the stress is within the limit nothing
   // is required, and if it isn't, a greater f'c doesn't help. The stress must be less, or ffc must be greater.
   return IsLE(maxStress, AllowableTension[+slope]) ? 0.0 : ConcreteTensionStressLimit::NoStrengthIsEnough;
}

void PCIUHPCHaulingTensionStressLimit::ReportTensionLimit(HaulingSlope slope, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);
   *pPara << _T("Tension stress limit = (2/3)(") << RPT_STRESS(_T("fc")) << _T(")") << _T(" = ") << stress.SetValue(AllowableTension[+slope]) << rptNewLine;
}

void PCIUHPCHaulingTensionStressLimit::ReportRequiredConcreteStrength(HaulingSlope slope, const HaulingCheckArtifact* pArtifact, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);

   Float64 fcReqd = GetRequiredFcTension(slope,pArtifact);
   *pPara << RPT_FC << _T(" required for tensile stress = ");
   if (fcReqd < 0)
   {
      *pPara << _T("Regardless of the concrete strength, the stress requirements will not be satisfied.") << rptNewLine;
   }
   else
   {
      *pPara << stress.SetValue(fcReqd) << rptNewLine;
   }
}

////////////////////////////////////////////////////
////////////////////////////////////////////////////
////////////////////////////////////////////////////

UHPCHaulingTensionStressLimit::UHPCHaulingTensionStressLimit()
{
   gamma_u = 0;
   ft_cr = 0;
   AllowableTension[+HaulingSlope::CrownSlope] = 0;
   AllowableTension[+HaulingSlope::Superelevation] = 0;
}

#if defined REBAR_FOR_DIRECT_TENSION
Float64 UHPCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact) const
{
   return AllowableTension[+slope];
}
#else
Float64 UHPCHaulingTensionStressLimit::GetTensionLimit(HaulingSlope slope, const HaulingSectionResult& sectionResult, ImpactDirection impact, WindDirection wind) const
{
   return AllowableTension[+slope];
}
#endif

Float64 UHPCHaulingTensionStressLimit::GetRequiredFcTension(HaulingSlope slope, const HaulingCheckArtifact* pArtifact) const
{
   Float64 maxStress = pArtifact->GetHaulingResults().MaxStress[+slope];
   Float64 ft_cr_reqd = Max(0.0, maxStress) / gamma_u; // nothing is required if the stress is compression
   return ft_cr_reqd;
}

void UHPCHaulingTensionStressLimit::ReportTensionLimit(HaulingSlope slope, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);
   *pPara << _T("Tension stress limit = ") << Sub2(symbol(gamma), _T("u")) << RPT_STRESS(_T("t,cr")) << _T(" = ") << stress.SetValue(AllowableTension[+slope]) << rptNewLine;
}

void UHPCHaulingTensionStressLimit::ReportRequiredConcreteStrength(HaulingSlope slope, const HaulingCheckArtifact* pArtifact, Paragraph* pPara, const WBFL::Units::IndirectMeasure* pDisplayUnits) const
{
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);

   Float64 ft_cr_Reqd = GetRequiredFcTension(slope,pArtifact);
   *pPara << RPT_STRESS(_T("t,cr")) << _T(" required for tensile stress = ");
   *pPara << stress.SetValue(ft_cr_Reqd) << rptNewLine;
}
