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
#include <Stability/LiftingStabilityReporter.h>
#include <Stability/ReportingConstants.h>
#include <array>

#include <Stability/TensionAreaTable.h>
#include <algorithm>

using namespace WBFL::Reporter;

using namespace WBFL::Stability;

namespace
{
   // The reason for the instability, if it is the horizontal force of the inclined lifting cables
   void ReportBuckling(Paragraph* pPara, const LiftingResults& results, const WBFL::Units::IndirectMeasure* pDisplayUnits)
   {
      if (std::none_of(results.bIsBuckled.begin(), results.bIsBuckled.end(), [](bool bBuckled) { return bBuckled; })) return;
      INIT_UV_PROTOTYPE(ForceUnitValue, force, pDisplayUnits->GeneralForce, true);
      *pPara << color(Red) << _T("The girder buckles laterally. The horizontal force of the inclined lifting cables, ") << Sub2(_T("P"), _T("lift")) << _T(" = ") << force.SetValue(-results.Plift)
         << _T(" without impact, is too large for the critical compression load, ") << Sub2(_T("P"), _T("crit")) << _T(" = ") << force.SetValue(results.Pcrit) << _T(". Increase the angle of the cables.") << color(Black) << rptNewLine;
   }
}

LiftingStabilityReporter::LiftingStabilityReporter()
{
}

void LiftingStabilityReporter::BuildSpecCheckChapter(const IGirder* pGirder, const ILiftingStabilityProblem* pStabilityProblem, const LiftingCheckArtifact* pArtifact, Chapter* pChapter, const WBFL::Units::IndirectMeasure* pDisplayUnits, LPCTSTR lpszLocColumnLabel, Float64 offset)
{
   Paragraph* pPara = new Paragraph(StyleManager::GetHeadingStyle());
   *pChapter << pPara;
   *pPara << _T("Check for Lifting in Casting Yard [5.5.4.3]") << rptNewLine;
   *pPara << _T("Lifting Stresses and Factor of Safety Against Cracking") << rptNewLine;

   pPara = new Paragraph;
   *pChapter << pPara;

   INIT_SCALAR_PROTOTYPE(Scalar, scalar, pDisplayUnits->Scalar);
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);
   INIT_UV_PROTOTYPE(LengthUnitValue, location, pDisplayUnits->SpanLength, false);
   INIT_UV_PROTOTYPE(SqrtPressureSectionValue, tension_coeff, pDisplayUnits->SqrtPressure, false);

   const LiftingResults& results = pArtifact->GetLiftingResults();
   const LiftingCriteria& criteria = pArtifact->GetCriteria();

   std::shared_ptr<IAlternateTensStressDataProvider> pAlternateTensStressDataProvider = pGirder->GetAlternateTensStressDataProvider();

   CDRatio cdRatio;

   LPCTSTR strCorner[] = { _T("Top Left"),_T("Top Right"),_T("Bottom Left"),_T("Bottom Right") };
   LPCTSTR strFace[] = { _T("Top"), _T("Bottom") };

   std::array<LPCTSTR, 3> strImpact;
   std::array<ImpactDirection, 3> impactDir;
   std::array<IndexType, 3> impactIndex;

   Float64 impactUp, impactDown;
   pStabilityProblem->GetImpact(&impactUp,&impactDown);
   IndexType nImpactCases = 0;
   strImpact[nImpactCases] = _T("No impact");
   impactDir[nImpactCases] = ImpactDirection::NoImpact;
   impactIndex[+ImpactDirection::NoImpact] = nImpactCases;

   if (!IsZero(impactUp))
   {
      nImpactCases++;
      strImpact[nImpactCases] = _T("Impact Up");
      impactDir[nImpactCases] = ImpactDirection::ImpactUp;
      impactIndex[+ImpactDirection::ImpactUp] = nImpactCases;
   }

   if (!IsZero(impactDown))
   {
      nImpactCases++;
      strImpact[nImpactCases] = _T("Impact Down");
      impactDir[nImpactCases] = ImpactDirection::ImpactDown;
      impactIndex[+ImpactDirection::ImpactDown] = nImpactCases;
   }

   WindLoadType windLoadType;
   Float64 windLoad;
   pStabilityProblem->GetWindLoading(&windLoadType,&windLoad);
   IndexType nWindCases = IsZero(windLoad) ? 0 : 1;
   LPCTSTR strWindDir[] = { _T("Left"), _T("Right") };

   bool bLabelImpact = (0 < nImpactCases ? true : false);
   bool bLabelWind   = (0 < nWindCases ? true : false);

   bool bUnstable = false;
   for ( IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++ )
   {
      if (IsZero(results.Wwind))
      {
         if (!results.bIsStable[+impactDir[impactCase]][+WindDirection::Left])
         {
            bUnstable = true;
            if (0 < nImpactCases)
            {
               *pPara << color(Red) << _T("WARNING: Lifting instability for the ") << strImpact[impactCase] << _T(" case.") << color(Black) << rptNewLine;
            }
            else
            {
               *pPara << color(Red) << _T("WARNING: Lifting instability.") << color(Black) << rptNewLine;
            }
         }
      }
      else
      {
         for (int w = 0; w < 2; w++)
         {
            WindDirection wind = (WindDirection)w;
            if (!results.bIsStable[+impactDir[impactCase]][+wind])
            {
               bUnstable = true;
               if (0 < nImpactCases)
               {
                  *pPara << color(Red) << _T("WARNING: Lifting instability for the ") << strImpact[impactCase] << _T(" case with wind towards the ") << strWindDir[+wind] << _T(".") << color(Black) << rptNewLine;
               }
               else
               {
                  *pPara << color(Red) << _T("WARNING: Lifting instability with wind towards the ") << strWindDir[+wind] << _T(".") << color(Black) << rptNewLine;
               }
            }
         }
      }
   }

   if (bUnstable)
   {
      ReportBuckling(pPara, results, pDisplayUnits);
      // results are useless... get the heck outta here
      return;
   }

   *pPara << _T("Compression stress limit (general) = -") << criteria.CompressionCoefficient_GlobalStress << RPT_FCI << _T(" = ") << stress.SetValue(criteria.AllowableCompression_GlobalStress) << rptNewLine;
   *pPara << _T("Compression stress limit (with lateral bending) = -") << criteria.CompressionCoefficient_PeakStress << RPT_FCI << _T(" = ") << stress.SetValue(criteria.AllowableCompression_PeakStress) << rptNewLine;

   criteria.TensionStressLimit->ReportTensionLimit(pPara, pDisplayUnits);
   

   *pPara << _T("Minimum factor of safety against cracking = ") << scalar.SetValue(criteria.MinFScr) << rptNewLine;
   
   Float64 fcReqd = pArtifact->RequiredFcCompression();
   *pPara << RPT_FCI << _T(" required for compression stress = ");
   *pPara << stress.SetValue(fcReqd) << rptNewLine;

   criteria.TensionStressLimit->ReportRequiredConcreteStrength(pArtifact, pPara, pDisplayUnits);

   *pPara << _T("The tensile stress case with the minimum C/D ratio governs") << rptNewLine;

   stress.ShowUnitTag(false);

   ColumnIndexType nColumns = 11;
   ColumnIndexType nColSpan = 2;
   if ( bLabelImpact )
   {
      nColumns += 3;
      nColSpan++;
   }

   if ( bLabelWind )
   {
      nColumns += 3;
      nColSpan++;
   }



   Table* pStressTable = StyleManager::CreateDefaultTable(nColumns,_T(""));
   *pPara << pStressTable << rptNewLine;

   pPara = new Paragraph(StyleManager::GetFootnoteStyle());
   *pChapter << pPara;
   *pPara << _T("* = upper row is stress with lateral bending, lower row is stress without lateral bending") << rptNewLine;

   ColumnIndexType col = 0;
   pStressTable->SetRowSpan(0,col,2);

   if ( lpszLocColumnLabel )
   {
      (*pStressTable)(0,col++) << COLHDR(TextLiteral(lpszLocColumnLabel),LengthUnitTag,pDisplayUnits->SpanLength);
   }
   else
   {
      (*pStressTable)(0,col++) << COLHDR(_T("Dist from left") << rptNewLine << _T("end of girder"), LengthUnitTag, pDisplayUnits->SpanLength );
   }

   pStressTable->SetColumnSpan(0,col,nColSpan);
   (*pStressTable)(0,col) << _T("Maximum Stress");
   (*pStressTable)(1,col++) << COLHDR(RPT_STRESS(_T("")), StressUnitTag, pDisplayUnits->Stress );
   (*pStressTable)(1,col++) << _T("Location");
   if ( bLabelImpact )
   {
      (*pStressTable)(1,col++) << _T("Impact") << rptNewLine << _T("Direction");
   }
   if ( bLabelWind )
   {
      (*pStressTable)(1,col++) << _T("Wind") << rptNewLine << _T("Direction");
   }

   pStressTable->SetRowSpan(0,col,2);
   (*pStressTable)(0,col++) << COLHDR(RPT_STRESS(_T("Limit")), StressUnitTag, pDisplayUnits->Stress );

   pStressTable->SetRowSpan(0,col,2);
   (*pStressTable)(0,col++) << _T("Tension") << rptNewLine << _T("Status") << rptNewLine << _T("(C/D)");

   pStressTable->SetColumnSpan(0,col,nColSpan);
   (*pStressTable)(0,col) << _T("Minimum Stress *");
   (*pStressTable)(1,col++) << COLHDR(RPT_STRESS(_T("")), StressUnitTag, pDisplayUnits->Stress );
   (*pStressTable)(1,col++) << _T("Location");
   if ( bLabelImpact )
   {
      (*pStressTable)(1,col++) << _T("Impact") << rptNewLine << _T("Direction");
   }
   if ( bLabelWind )
   {
      (*pStressTable)(1,col++) << _T("Wind") << rptNewLine << _T("Direction");
   }

   pStressTable->SetRowSpan(0,col,2);
   (*pStressTable)(0,col++) << _T("Compression") << rptNewLine << _T("Status") << rptNewLine << _T("(C/D)");

   pStressTable->SetColumnSpan(0, col, nColSpan);
   (*pStressTable)(0, col) << _T("Cracking");

   (*pStressTable)(1, col++) << _T("Location");
   if (bLabelImpact)
   {
      (*pStressTable)(1, col++) << _T("Impact") << rptNewLine << _T("Direction");
   }
   if (bLabelWind)
   {
      (*pStressTable)(1, col++) << _T("Wind") << rptNewLine << _T("Direction");
   }
   (*pStressTable)(1, col++) << FS_CR;

   pStressTable->SetRowSpan(0,col,2);
   (*pStressTable)(0,col++) << _T("FS") << rptNewLine << _T("Status");

   pStressTable->SetNumberOfHeaderRows(2);

   RowIndexType row = pStressTable->GetNumberOfHeaderRows();
   for( const auto& sectionResult : results.vSectionResults)
   {
      col = 0;
      const auto& pAnalysisPoint = pStabilityProblem->GetAnalysisPoint(sectionResult.AnalysisPointIndex);
      (*pStressTable)(row,col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength,offset,false));

      auto controlling_case = pArtifact->GetControllingTensionCase(sectionResult);
      auto& [impact, wind, corner, fAllow, bPassed, cd] = controlling_case;

      Float64 f = sectionResult.f[+impact][+wind][+corner];
      (*pStressTable)(row,col++) << stress.SetValue(f);
      (*pStressTable)(row,col++) << strCorner[+corner];

      if ( bLabelImpact )
      {
         (*pStressTable)(row,col++) << strImpact[impactIndex[+impact]];
      }
      if ( bLabelWind )
      {
         (*pStressTable)(row,col++) << strWindDir[+wind];
      }

      if ( f < 0 )
      {
         (*pStressTable)(row,col++) << _T("-");
      }
      else
      {
         (*pStressTable)(row,col++) << stress.SetValue(fAllow);
      }

      if ( bPassed )
      {
         (*pStressTable)(row,col++) << CD_PASS_SINGLE_LINE(cdRatio,cd);
      }
      else
      {
         (*pStressTable)(row,col++) << CD_FAIL_SINGLE_LINE(cdRatio,cd);
      }

      // compression status
      ColumnIndexType col_at_start = col;
      for (int i = 0; i < 2; i++)
      {
         col = col_at_start;

         LPCTSTR strLocation;
         if (i == 0)
         {
            auto controlling_case = pArtifact->GetControllingPeakCompressionCase(sectionResult);
            f = sectionResult.f[+controlling_case.impact][+controlling_case.wind][+controlling_case.corner];
            strLocation = strCorner[+controlling_case.corner];
            cd = controlling_case.CD;
            bPassed = controlling_case.bPassed;
         }
         else
         {
            auto controlling_case = pArtifact->GetControllingGlobalCompressionCase(sectionResult);
            f = sectionResult.fDirect[+controlling_case.impact][+controlling_case.corner];
            strLocation = strFace[+GetFace(controlling_case.corner)];
            cd = controlling_case.CD;
            bPassed = controlling_case.bPassed;
         }

         if (i == 1) (*pStressTable)(row, col) << rptNewLine;
         (*pStressTable)(row, col++) << stress.SetValue(f);

         if (i == 1) (*pStressTable)(row, col) << rptNewLine;
         (*pStressTable)(row, col++) << strLocation;

         if (bLabelImpact)
         {
            if (i == 1) (*pStressTable)(row, col) << rptNewLine;
            (*pStressTable)(row, col++) << strImpact[impactIndex[+impact]];
         }

         if (bLabelWind)
         {
            if (i == 1) (*pStressTable)(row, col) << rptNewLine;
            (*pStressTable)(row, col++) << strWindDir[+wind];
         }

         if (i == 1) (*pStressTable)(row, col) << rptNewLine;
         if (bPassed)
         {
            (*pStressTable)(row, col++) << CD_PASS_SINGLE_LINE(cdRatio, cd);
         }
         else
         {
            (*pStressTable)(row, col++) << CD_FAIL_SINGLE_LINE(cdRatio, cd);
         }
      }

      // FS cracking
      Float64 FScr = sectionResult.FScrMin;
      (*pStressTable)(row, col++) << strCorner[+sectionResult.FScrMinCorner];

      if (bLabelImpact)
      {
         (*pStressTable)(row, col++) << strImpact[impactIndex[+sectionResult.FScrMinImpactDirection]];
      }
      if (bLabelWind)
      {
         (*pStressTable)(row, col++) << strWindDir[+sectionResult.FScrMinWindDirection];
      }

      (*pStressTable)(row, col++) << FactorOfSafety(scalar, FScr);

      if (!pArtifact->PassedCrackingCheck(sectionResult))
      {
         (*pStressTable)(row,col++) << RPT_FAIL;
      }
      else
      {
         (*pStressTable)(row,col++) << RPT_PASS;
      }

      row++;
   }

   pPara = new Paragraph;
   *pChapter << pPara;

   Table* pTable = StyleManager::CreateTableNoHeading(2,_T("Factor of Safety Against Failure"));
   *pPara << pTable << rptNewLine;

   row = pTable->GetNumberOfHeaderRows();
   (*pTable)(row,0) << _T("Factor of Safety Against Failure (") << FS_F << _T(")");
   (*pTable)(row,1) << FactorOfSafety(scalar, results.MinAdjFsFailure);
   if (bLabelImpact)
   {
      (*pTable)(row, 1) << rptNewLine << strImpact[impactIndex[+results.FSfImpactDirection]];
   }
   if (bLabelWind)
   {
      (*pTable)(row, 1) << rptNewLine << _T("Wind ") << strWindDir[+results.FSfWindDirection];
   }
   row++;

   (*pTable)(row,0) << _T("Minimum Factor of Safety Against Failure");
   (*pTable)(row,1) << scalar.SetValue(criteria.MinFSf);
   row++;

   (*pTable)(row,0) << _T("Status");
   if ( pArtifact->PassedFailureCheck() )
   {
      (*pTable)(row,1) << RPT_PASS;
   }
   else
   {
      (*pTable)(row,1) << RPT_FAIL;
   }
}

void LiftingStabilityReporter::BuildDetailsChapter(const IGirder* pGirder, const ILiftingStabilityProblem* pStabilityProblem, const LiftingResults* pResults, Chapter* pChapter, const WBFL::Units::IndirectMeasure* pDisplayUnits,LPCTSTR lpszLocColumnLabel, Float64 offset, bool bReportTensileForceDetails)
{
   std::shared_ptr<IAlternateTensStressDataProvider> pAlternateTensStressDataProvider = pGirder->GetAlternateTensStressDataProvider();

   std::array<std::_tstring, 4> strFlange = { _T("Top Left"),_T("Top Right"),_T("Bottom Left"),_T("Bottom Right") };
   std::array<std::_tstring, 2> strTiltRotation = { _T("counter clockwise"), _T("clockwise") };
   std::array<std::_tstring, 2> strTiltDirection = { _T("left"), _T("right") };

   std::array<LPCTSTR, 3> strImpact;
   std::array<ImpactDirection, 3> impactDir;
   std::array<IndexType, 3> impactIndex = { INVALID_INDEX,INVALID_INDEX,INVALID_INDEX };

   Float64 impactUp, impactDown;
   pStabilityProblem->GetImpact(&impactUp, &impactDown);
   IndexType nImpactCases = 0;
   strImpact[nImpactCases] = _T("No impact");
   impactDir[nImpactCases] = ImpactDirection::NoImpact;
   impactIndex[+ImpactDirection::NoImpact] = nImpactCases;

   if (!IsZero(impactUp))
   {
      nImpactCases++;
      strImpact[nImpactCases] = _T("Impact Up");
      impactDir[nImpactCases] = ImpactDirection::ImpactUp;
      impactIndex[+ImpactDirection::ImpactUp] = nImpactCases;
   }

   if (!IsZero(impactDown))
   {
      nImpactCases++;
      strImpact[nImpactCases] = _T("Impact Down");
      impactDir[nImpactCases] = ImpactDirection::ImpactDown;
      impactIndex[+ImpactDirection::ImpactDown] = nImpactCases;
   }

   WindLoadType windLoadType;
   Float64 windLoad;
   pStabilityProblem->GetWindLoading(&windLoadType, &windLoad);
   IndexType nWindCases = IsZero(windLoad) ? 0 : 1;
   std::array<LPCTSTR, 2> strWindDir = {_T("Left"), _T("Right")};
   std::array<LPCTSTR, 2> strWindDirEx = { _T("Decreases Rotation"), _T("Increases Rotation") };

   bool bLabelImpact = (0 < nImpactCases ? true : false);
   bool bLabelWind = (0 < nWindCases ? true : false);

#if defined REBAR_FOR_DIRECT_TENSION
   // If epxs = 0, lateral camber = 0, Ixy = 0, and Xleft = Max(Wtf,Wbf)/2, then use a simple formatting
   // otherwise do the full formatting
   bool bSimpleFormat = false;

   // this is the first check to see if epxs and lateral camber meet the criteria for simple formatting
   // we have to deal with the section properties later
   bool bSimpleFormatTest1 = /*IsZero(pStabilityProblem->GetFpeLateralEccentricity()) &&*/ (!pStabilityProblem->IncludeLateralRollAxisOffset() || (pStabilityProblem->IncludeLateralRollAxisOffset() && IsZero(pStabilityProblem->GetLateralCamber())));

   Float64 Ag, Ixx, Iyy, Ixy, Xcg, Ycg, Hg, Wtop, Wbot;
   pGirder->GetSectionProperties(0, Section::Start, &Ag, &Ixx, &Iyy, &Ixy, &Xcg, &Ycg, &Hg, &Wtop, &Wbot);
   if (bSimpleFormatTest1)
   {
      // we might be able to use simple formatting... check the section properties
      if (IsZero(Ixy) && IsEqual(Xcg, Max(Wtop, Wbot) / 2))
      {
         // we can use simple formatting
         bSimpleFormat = true;
      }
   }
#else
   constexpr bool bSimpleFormat = false; // the simple format needs REBAR_FOR_DIRECT_TENSION
#endif

   INIT_SCALAR_PROTOTYPE(Scalar, scalar, pDisplayUnits->Scalar);
   INIT_UV_PROTOTYPE(ForceUnitValue, force, pDisplayUnits->GeneralForce, true);
   INIT_UV_PROTOTYPE(ForcePerLengthUnitValue, force_per_length, pDisplayUnits->ForcePerLength, true);
   INIT_UV_PROTOTYPE(LengthUnitValue, longLength, pDisplayUnits->SpanLength, true);
   INIT_UV_PROTOTYPE(LengthUnitValue, shortLength, pDisplayUnits->ComponentDim, true);
   INIT_UV_PROTOTYPE(MomentUnitValue, moment, pDisplayUnits->Moment, false);
   INIT_UV_PROTOTYPE(StressUnitValue, stress, pDisplayUnits->Stress, true);
   INIT_UV_PROTOTYPE(StressUnitValue, modE, pDisplayUnits->ModE, true);
   INIT_UV_PROTOTYPE(AngleUnitValue, tiltAngle, pDisplayUnits->RadAngle, true);
   INIT_UV_PROTOTYPE(AngleUnitValue, crackAngle, pDisplayUnits->RadAngle, false);
   INIT_UV_PROTOTYPE(AngleUnitValue, angle, pDisplayUnits->Angle, true);
   INIT_UV_PROTOTYPE(AreaUnitValue, area, pDisplayUnits->Area, false);
   INIT_UV_PROTOTYPE(Length4UnitValue, inertia, pDisplayUnits->MomentOfInertia, false);
   INIT_UV_PROTOTYPE(PressureUnitValue, pressure, pDisplayUnits->WindPressure, true);
   INIT_UV_PROTOTYPE(VelocityUnitValue, velocity, pDisplayUnits->Velocity, true);

   Paragraph* pPara = new Paragraph(StyleManager::GetHeadingStyle());
   *pChapter << pPara;
   *pPara << _T("Lifting Analysis Details") << rptNewLine;
   *pPara << _T("Details for Lifting in Casting Yard [5.5.4.3]") << rptNewLine;

   pPara = new Paragraph(StyleManager::GetSubheadingStyle());
   *pChapter << pPara;
   *pPara << _T("General Parameters") << rptNewLine;
   pPara = new Paragraph;
   *pChapter << pPara;

   Float64 eb, Wb;
   pStabilityProblem->GetAppurtenanceLoading(&eb, &Wb);
   *pPara << _T("Girder Length, ") << Sub2(_T("L"), _T("g")) << _T(" = ") << longLength.SetValue(pGirder->GetGirderLength()) << rptNewLine;

   if (!IsZero(eb) || !IsZero(Wb))
   {
      *pPara << _T("Girder Weight, ") << Sub2(_T("W"),_T("girder")) << _T(" = ") << force.SetValue(pResults->Wgirder) << rptNewLine;
      *pPara << _T("Overhang Bracket Weight, ") << Sub2(_T("W"), _T("b")) << _T(" = ") << force_per_length.SetValue(Wb) << rptNewLine;
      *pPara << _T("Girder Weight with Overhang Brackets, ") << Sub2(_T("W"), _T("g")) << _T(" = ") << force.SetValue(pResults->Wg) << rptNewLine;
      *pPara << _T("Overhang Bracket Eccentricity, ") << Sub2(_T("e"), _T("b")) << _T(" = ") << shortLength.SetValue(eb) << rptNewLine;
      *pPara << _T("Lateral eccentricity of girder weight with overhang brackets, ") << Sub2(_T("e"), _T("a")) << _T(" = ") Sub2(_T("W"),_T("b")) << _T("*") << Sub2(_T("e"),_T("b")) << _T("/(") << Sub2(_T("W"),_T("girder")) << _T("+") << Sub2(_T("W"),_T("b")) << _T(") = ") << shortLength.SetValue(pResults->ea) << rptNewLine;
      *pPara << _T("Left reaction due to girder weight and overhang brackets, ") << force.SetValue(pResults->Rl) << rptNewLine;
      *pPara << _T("Right reaction due to girder weight and overhang brackets, ") << force.SetValue(pResults->Rr) << rptNewLine;
   }
   else
   {
      *pPara << _T("Girder Weight, ") << Sub2(_T("W"), _T("g")) << _T(" = ") << force.SetValue(pResults->Wg) << rptNewLine;
      *pPara << _T("Left reaction due to girder weight, ") << force.SetValue(pResults->Rl) << rptNewLine;
      *pPara << _T("Right reaction due to girder weight, ") << force.SetValue(pResults->Rr) << rptNewLine;
   }


   Float64 Ll, Lr;
   pStabilityProblem->GetSupportLocations(&Ll, &Lr);
   *pPara << _T("Left support overhang, ") << Sub2(_T("L"),_T("l")) << _T(" = ") << longLength.SetValue(Ll) << rptNewLine;
   *pPara << _T("Right support overhang ") << Sub2(_T("L"), _T("r")) << _T(" = ") << longLength.SetValue(Lr) << rptNewLine;
   *pPara << _T("Clear span between lift points, ") << Sub2(_T("L"), _T("s")) << _T(" = ") << longLength.SetValue(pResults->Ls) << rptNewLine;

   *pPara << _T("Location of Roll Axis above top of girder, ") << Sub2(_T("y"), _T("rc")) << _T(" = ") << shortLength.SetValue(pStabilityProblem->GetYRollAxis()) << rptNewLine;

   pStabilityProblem->GetImpact(&impactUp, &impactDown);
   *pPara << _T("Upward Impact = ") << 100 * impactUp << _T("%") << rptNewLine;
   *pPara << _T("Downward Impact = ") << 100 * impactDown << _T("%") << rptNewLine;

   if (pDisplayUnits->ComponentDim.UnitOfMeasure.UnitTag() == WBFL::Units::Measure::Inch.UnitTag())
   {
      Float64 sweepTolerance = pStabilityProblem->GetSweepTolerance();
      INT x = (INT)::RoundOff((1.0 / (sweepTolerance*120.0)), 1.0);
      *pPara << _T("Sweep Tolerance, ") << Sub2(_T("t"), _T("sweep")) << _T(" = ") << Super(_T("1")) << _T("/") << Sub(x) << _T(" in per 10 ft");
   }
   else
   {
      *pPara << _T("Sweep Tolerance, ") << Sub2(_T("t"), _T("sweep")) << _T(" = ") << 1000 * pStabilityProblem->GetSweepTolerance() << _T("mm/m");
   }

   Float64 sweepGrowth = pStabilityProblem->GetSweepGrowth();
   if (!IsZero(sweepGrowth))
   {
      *pPara << _T(" + ") << shortLength.SetValue(sweepGrowth);
   }
   *pPara << rptNewLine; // finishes sweep tolerance line
   *pPara << _T("Lifting Device Placement Tolerance, ") << E_LIFT << _T(" = ") << shortLength.SetValue(pStabilityProblem->GetSupportPlacementTolerance()) << rptNewLine;

   const auto& concrete = pStabilityProblem->GetConcrete();
   *pPara << RPT_FCI << _T(" = ") << stress.SetValue(concrete.GetFc()) << rptNewLine;
   *pPara << Sub2(_T("E"), _T("ci")) << _T(" = Modulus of Elasticity = ") << modE.SetValue(concrete.GetE()) << rptNewLine;
   *pPara << symbol(lambda) << _T(" = ") << scalar.SetValue(concrete.GetLambda()) << rptNewLine;
   *pPara << RPT_STRESS(_T("r")) << _T(" = Modulus of Rupture = ") << stress.SetValue(concrete.GetFlexureFr()) << rptNewLine;

   IndexType nSections = pGirder->GetSectionCount();
   bool bPrismaticBeam = false;
   if (nSections == 1)
   {
      Float64 Ag1, Ixx1, Iyy1, Ixy1, Xcg1, Ycg1, Hg1, Wtop1, Wbot1;
      pGirder->GetSectionProperties(0, Section::Start, &Ag1, &Ixx1, &Iyy1, &Ixy1, &Xcg1, &Ycg1, &Hg1, &Wtop1, &Wbot1);
      Float64 Ag2, Ixx2, Iyy2, Ixy2, Xcg2, Ycg2, Hg2, Wtop2, Wbot2;
      pGirder->GetSectionProperties(0, Section::End, &Ag2, &Ixx2, &Iyy2, &Ixy2, &Xcg2, &Ycg2, &Hg2, &Wtop2, &Wbot2);
      if (IsEqual(Ag1, Ag2) && IsEqual(Ixx1, Ixx2) && IsEqual(Iyy1, Iyy2) && IsEqual(Ixy1, Ixy2) && IsEqual(Xcg1, Xcg2) && IsEqual(Ycg1, Ycg2) && IsEqual(Hg1, Hg2) && IsEqual(Wtop1, Wtop2) && IsEqual(Wbot1, Wbot2))
      {
         bPrismaticBeam = true;

         pPara = new Paragraph(StyleManager::GetSubheadingStyle());
         *pChapter << pPara;
         *pPara << _T("Section Properties") << rptNewLine;
         pPara = new Paragraph;
         *pChapter << pPara;

         area.ShowUnitTag(true);
         inertia.ShowUnitTag(true);
         shortLength.ShowUnitTag(true);

         *pPara << Sub2(_T("A"), _T("g")) << _T(" = ") << area.SetValue(Ag1) << rptNewLine;
         *pPara << Sub2(_T("I"), _T("xx")) << _T(" = ") << inertia.SetValue(Ixx1) << rptNewLine;
         *pPara << Sub2(_T("I"), _T("yy")) << _T(" = ") << inertia.SetValue(Iyy1) << rptNewLine;
         *pPara << Sub2(_T("I"), _T("xy")) << _T(" = ") << inertia.SetValue(Ixy1) << rptNewLine;
         if (pStabilityProblem->IncludeLateralRollAxisOffset())
         {
            *pPara << Sub2(_T("X"), _T("left")) << _T(" = ") << shortLength.SetValue(Xcg1) << rptNewLine;
         }
         *pPara << Sub2(_T("Y"), _T("top")) << _T(" = ") << shortLength.SetValue(-Ycg1) << rptNewLine;
         *pPara << Sub2(_T("H"), _T("g")) << _T(" = ") << shortLength.SetValue(Hg1) << rptNewLine;
         *pPara << Sub2(_T("W"), _T("top")) << _T(" = ") << shortLength.SetValue(Wtop1) << rptNewLine;
         *pPara << Sub2(_T("W"), _T("bot")) << _T(" = ") << shortLength.SetValue(Wbot1) << rptNewLine;

         if (!bSimpleFormat)
         {
            pPara = new Paragraph(StyleManager::GetSubheadingStyle());
            *pChapter << pPara;
            *pPara << _T("Stress Points") << rptNewLine;
            pPara = new Paragraph;
            *pChapter << pPara;

            Point pntTL, pntTR, pntBL, pntBR;
            pGirder->GetStressPoints(0, Section::Start, &pntTL, &pntTR, &pntBL, &pntBR);
            *pPara << _T("Top Left") << rptNewLine;
            *pPara << _T("X = ") << shortLength.SetValue(pntTL.X()) << rptNewLine;
            *pPara << _T("Y = ") << shortLength.SetValue(pntTL.Y()) << rptNewLine << rptNewLine;

            *pPara << _T("Top Right") << rptNewLine;
            *pPara << _T("X = ") << shortLength.SetValue(pntTR.X()) << rptNewLine;
            *pPara << _T("Y = ") << shortLength.SetValue(pntTR.Y()) << rptNewLine << rptNewLine;

            *pPara << _T("Bottom Left") << rptNewLine;
            *pPara << _T("X = ") << shortLength.SetValue(pntBL.X()) << rptNewLine;
            *pPara << _T("Y = ") << shortLength.SetValue(pntBL.Y()) << rptNewLine << rptNewLine;

            *pPara << _T("Bottom Right") << rptNewLine;
            *pPara << _T("X = ") << shortLength.SetValue(pntBR.X()) << rptNewLine;
            *pPara << _T("Y = ") << shortLength.SetValue(pntBR.Y()) << rptNewLine << rptNewLine;
         }
      }
   }

   if (!bPrismaticBeam)
   {
      ColumnIndexType nCol = 17;
      if (pStabilityProblem->IncludeLateralRollAxisOffset())
      {
         nCol += 2;
      }

      Table* pSectPropTable = StyleManager::CreateDefaultTable(nCol, _T("Section Properties"));
      *pPara << pSectPropTable << rptNewLine;

      ColumnIndexType col = 0;
      pSectPropTable->SetNumberOfHeaderRows(2);

      pSectPropTable->SetRowSpan(0, col, 2);
      (*pSectPropTable)(0, col++) << COLHDR(_T("Section") << rptNewLine << _T("Length"), LengthUnitTag, pDisplayUnits->SpanLength);

      ColumnIndexType nColSpan = 8;
      if (pStabilityProblem->IncludeLateralRollAxisOffset())
      {
         nColSpan++;
      }
      pSectPropTable->SetColumnSpan(0, col, nColSpan);
      (*pSectPropTable)(0, col) << _T("Start of Section");
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("A"), _T("g")), AreaUnitTag, pDisplayUnits->Area);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("xx")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("yy")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("xy")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      if (pStabilityProblem->IncludeLateralRollAxisOffset())
      {
         (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("X"), _T("left")), LengthUnitTag, pDisplayUnits->ComponentDim);
      }
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("Y"), _T("top")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("H"), _T("g")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("W"), _T("top")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("W"), _T("bot")), LengthUnitTag, pDisplayUnits->ComponentDim);

      pSectPropTable->SetColumnSpan(0, col, nColSpan);
      (*pSectPropTable)(0, col) << _T("End of Section");
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("A"), _T("g")), AreaUnitTag, pDisplayUnits->Area);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("xx")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("yy")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("I"), _T("xy")), Length4UnitTag, pDisplayUnits->MomentOfInertia);
      if (pStabilityProblem->IncludeLateralRollAxisOffset())
      {
         (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("X"), _T("left")), LengthUnitTag, pDisplayUnits->ComponentDim);
      }
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("Y"), _T("top")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("H"), _T("g")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("W"), _T("top")), LengthUnitTag, pDisplayUnits->ComponentDim);
      (*pSectPropTable)(1, col++) << COLHDR(Sub2(_T("W"), _T("bot")), LengthUnitTag, pDisplayUnits->ComponentDim);


      Table* pStressPointTable = nullptr;
      if (!bSimpleFormat)
      {
         pStressPointTable = StyleManager::CreateDefaultTable(17, _T("Stress Points"));
         *pPara << pStressPointTable << rptNewLine;

         pStressPointTable->SetNumberOfHeaderRows(3);
         col = 0;
         pStressPointTable->SetRowSpan(0, col, 3);
         (*pStressPointTable)(0, col++) << COLHDR(_T("Section") << rptNewLine << _T("Length"), LengthUnitTag, pDisplayUnits->SpanLength);

         pStressPointTable->SetColumnSpan(0, col, 8);
         (*pStressPointTable)(0, col) << _T("Start of Section");

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Top Left");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Top Right");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Bottom Left");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Bottom Right");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(0, col, 8);
         (*pStressPointTable)(0, col) << _T("End of Section");

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Top Left");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Top Right");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Bottom Left");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);

         pStressPointTable->SetColumnSpan(1, col, 2);
         (*pStressPointTable)(1, col) << _T("Bottom Right");
         (*pStressPointTable)(2, col++) << COLHDR(_T("X"), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pStressPointTable)(2, col++) << COLHDR(_T("Y"), LengthUnitTag, pDisplayUnits->ComponentDim);
      }

      RowIndexType row = pSectPropTable->GetNumberOfHeaderRows();
      longLength.ShowUnitTag(false);
      shortLength.ShowUnitTag(false);
      for (IndexType sectIdx = 0; sectIdx < nSections; sectIdx++, row++)
      {
         col = 0;
         Float64 L = pGirder->GetSectionLength(sectIdx);
         (*pSectPropTable)(row, col++) << longLength.SetValue(L);

         Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtop, Wbot;
         pGirder->GetSectionProperties(sectIdx, Section::Start, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtop, &Wbot);
         (*pSectPropTable)(row, col++) << area.SetValue(Ag);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Ixx);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Iyy);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Ixy);
         if (pStabilityProblem->IncludeLateralRollAxisOffset())
         {
            (*pSectPropTable)(row, col++) << shortLength.SetValue(Xleft);
         }
         (*pSectPropTable)(row, col++) << shortLength.SetValue(-Ytop);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Hg);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Wtop);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Wbot);

         pGirder->GetSectionProperties(sectIdx, Section::End, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtop, &Wbot);
         (*pSectPropTable)(row, col++) << area.SetValue(Ag);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Ixx);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Iyy);
         (*pSectPropTable)(row, col++) << inertia.SetValue(Ixy);
         if (pStabilityProblem->IncludeLateralRollAxisOffset())
         {
            (*pSectPropTable)(row, col++) << shortLength.SetValue(Xleft);
         }
         (*pSectPropTable)(row, col++) << shortLength.SetValue(-Ytop);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Hg);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Wtop);
         (*pSectPropTable)(row, col++) << shortLength.SetValue(Wbot);

         if (!bSimpleFormat)
         {
            col = 0;
            row++;
            (*pStressPointTable)(row, col++) << longLength.SetValue(L);

            Point pntTL, pntTR, pntBL, pntBR;
            pGirder->GetStressPoints(sectIdx, Section::Start, &pntTL, &pntTR, &pntBL, &pntBR);
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTL.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTL.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTR.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTR.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBL.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBL.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBR.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBR.Y());

            pGirder->GetStressPoints(sectIdx, Section::End, &pntTL, &pntTR, &pntBL, &pntBR);
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTL.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTL.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTR.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntTR.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBL.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBL.Y());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBR.X());
            (*pStressPointTable)(row, col++) << shortLength.SetValue(pntBR.Y());
         }
      }

      *pPara << rptNewLine;
   }

   longLength.ShowUnitTag(true);
   shortLength.ShowUnitTag(true);

   // Inclined Lifting Cable Parameters
   pPara = new Paragraph(StyleManager::GetSubheadingStyle());
   *pChapter << pPara;
   *pPara << _T("Inclined Lifting Cable Parameters") << rptNewLine;
   pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("Lift Cable Angle, ") << Sub2(symbol(theta), _T("lift")) << _T(" = ") << angle.SetValue(pStabilityProblem->GetLiftAngle()) << rptNewLine;
   *pPara << _T("Horizontal component of lifting force, without impact, ") << Sub2(_T("P"), _T("lift")) << _T(" = ") << force.SetValue(-pResults->Plift) << rptNewLine;

   IF_SIMPLE_FORMAT
   {
      *pPara << _T("Critical compression load, ") << Sub2(_T("P"), _T("crit")) << _T(" = ") << Super2(symbol(pi), _T("2")) << Sub2(_T("E"), _T("ci")) << Sub2(_T("I"), _T("yy")) << _T("/") << Super2(_T("L"), _T("2")) << _T(" = ") << force.SetValue(pResults->Pcrit) << rptNewLine;
   }
   else
   {
      *pPara << _T("Critical compression load, ") << Sub2(_T("P"), _T("crit")) << _T(" = ") << Super2(symbol(pi), _T("2")) << Sub2(_T("E"), _T("ci")) << _T("(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")/(") << Sub2(_T("I"), _T("xx")) << Super2(_T("L"), _T("2")) << _T(") = ") << force.SetValue(pResults->Pcrit) << rptNewLine;
   }

   *pPara << _T("Lateral deflection magnification factor, ") << Sub2(_T("m"), _T("e")) << _T(" = ") << _T("1/(1 - ((IM)") << Sub2(_T("P"), _T("lift")) << _T(")/") << Sub2(_T("P"), _T("crit")) << _T(")") << rptNewLine;
   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << Sub2(_T("m"),_T("e")) << _T(" = ");
      if (pResults->bIsBuckled[+impactDir[impactCase]])
         *pPara << _T("not applicable, the girder buckles");
      else
         *pPara << scalar.SetValue(pResults->emag[+impactDir[impactCase]]);
      *pPara << _T(" (") << strImpact[impactCase] << _T(")");
   }

   *pPara << rptNewLine;

   // Vertical location of center of gravity
   pPara = new Paragraph(StyleManager::GetSubheadingStyle());
   *pChapter << pPara;
   *pPara << _T("Vertical Location of Center of Gravity") << rptNewLine;
   pPara = new Paragraph;
   *pChapter << pPara;

   if (IsEqual(Ll, Lr))
   {
      *pPara << _T("Offset Factor, ") << Equation(std::_tstring(StyleManager::GetImagePath())+_T("WBFLStability/OffsetFactor_EqualOverhangs.png"), _T("F_o = \\left(\\dfrac{L_s}{L_g}\\right)^2 - \\dfrac{1}{3}")) << _T(" = ") << scalar.SetValue(pResults->OffsetFactor) << rptNewLine;
   }
   else
   {
      *pPara << _T("Offset Factor, ") << Equation(std::_tstring(StyleManager::GetImagePath()) + _T("WBFLStability/OffsetFactor_UnequalOverhangs.png"), _T("F_o = \\left(\\dfrac{L_a}{L_g} \\right)^2 \\left[1-\\dfrac{2(b-a)}{L_a}\\right] - \\dfrac{1}{3}, a = min(L_t,L_l), b = max(L_t,L_l), L_a =L_g - 2a")) << _T(" = ") << scalar.SetValue(pResults->OffsetFactor) << rptNewLine;
   }

   Float64 camber = pStabilityProblem->GetCamber();
   Float64 precamber = pGirder->GetPrecamber();
   *pPara << _T("Camber Multiplier, m = ") << pStabilityProblem->GetCamberMultiplier() << rptNewLine;
   *pPara << _T("Camber, ") << Sub2(symbol(DELTA), _T("camber")) << _T(" = ") << shortLength.SetValue(camber) << rptNewLine;
   *pPara << _T("Precamber, ") << Sub2(symbol(DELTA), _T("precamber")) << _T(" = ") << shortLength.SetValue(precamber) << rptNewLine;
   *pPara << _T("Location of center of gravity below roll axis, ") << YR << _T(" = ") << Sub2(_T("Y"), _T("top")) << _T(" - ") << FO << _T("(") << _T("m") << Sub2(symbol(DELTA), _T("camber")) << /*_T(" + ") << _T("(IM)") << Sub2(symbol(DELTA), _T("lift")) <<*/ _T(" + ") << Sub2(symbol(DELTA), _T("precamber")) << _T(")") << _T(" + ") << Sub2(_T("y"), _T("rc")) << rptNewLine;
   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }

      *pPara << YR << _T(" = ") << shortLength.SetValue(pResults->Dra[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;

   *pPara << rptNewLine;

   // Lateral Deflection Parameters
   pPara = new Paragraph(StyleManager::GetSubheadingStyle());
   *pChapter << pPara;
   *pPara << _T("Lateral Deflection Parameters") << rptNewLine;
   if (pStabilityProblem->IncludeLateralRollAxisOffset())
   {
      pPara = new Paragraph;
      *pChapter << pPara;

      *pPara << _T("Lateral Camber, ") << Sub2(symbol(DELTA), _T("lc")) << _T(" = ") << shortLength.SetValue(pStabilityProblem->GetLateralCamber()) << rptNewLine;

      if (pResults->XcgMethod == CalculationMethod::Exact)
      {
         Float64 Ag1, Ixx1, Iyy1, Ixy1, Xcg1, Ycg1, Hg1, Wtop1, Wbot1;
         pGirder->GetSectionProperties(0, Section::Start, &Ag1, &Ixx1, &Iyy1, &Ixy1, &Xcg1, &Ycg1, &Hg1, &Wtop1, &Wbot1);
         if (Wbot1 < Wtop1)
         {
            *pPara << _T("Eccentricity of CG from roll axis, ") << Sub2(_T("e"), _T("cg")) << _T(" = ") << _T("|") << Sub2(_T("X"), _T("left")) << _T(" - ") << Sub2(_T("W"), _T("top")) << _T("/2| = ") << shortLength.SetValue(pResults->Xleft) << rptNewLine;
         }
         else
         {
            *pPara << _T("Eccentricity of CG from roll axis, ") << Sub2(_T("e"), _T("cg")) << _T(" = ") << _T("|") << Sub2(_T("X"), _T("left")) << _T(" - ") << Sub2(_T("W"), _T("bot")) << _T("/2| = ") << shortLength.SetValue(pResults->Xleft) << rptNewLine;
         }
      }
      else
      {
         *pPara << _T("Eccentricity of CG from roll axis, ") << Sub2(_T("e"), _T("cg")) << _T(" = ") << symbol(SUM) << _T("(0.5(") << Sub2(_T("A"),_T("g i")) << Super2(Sub2(_T("X"), _T("left")), _T("i")) << _T(" + ") << Sub2(_T("A"), _T("g i+1")) << Super2(Sub2(_T("X"), _T("left")), _T("i+1")) << _T("))") << Sub2(_T("w"),_T("c")) << _T(")(Section Length)") << _T(")/") << Sub2(_T("W"), _T("g")) << _T(" = ") << shortLength.SetValue(pResults->Xleft) << rptNewLine;
      }
   }

   pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("Lateral Sweep, ") << D_SWEEP << _T(" = ") << Sub2(_T("L"), _T("g")) << Sub2(_T("t"), _T("sweep"));
   if (!IsZero(sweepGrowth))
   {
      *pPara << _T(" + ") << shortLength.SetValue(sweepGrowth);
   }
   *pPara << _T(" = ") << shortLength.SetValue(pResults->LateralSweep) << rptNewLine;


   *pPara << _T("Initial lateral eccentricity of center of gravity of girder due to lateral sweep and eccentricity of lifting devices from centerline of girder, ") << rptNewLine;
   if (pStabilityProblem->IncludeLateralRollAxisOffset())
   {
      if (!IsZero(eb) || !IsZero(Wb))
      {
         *pPara << EI << _T(" = ") << Sub2(_T("m"), _T("e")) << _T("[") << FO << _T("(") << D_SWEEP << _T(" + ") << Sub2(symbol(DELTA), _T("lc")) << _T(")") << _T(" + ") << Sub2(_T("e"), _T("lift")) << _T(" + ") << Sub2(_T("e"), _T("cg")) << _T(" + ") << Sub2(_T("e"), _T("a")) << _T("]") << rptNewLine;
      }
      else
      {
         *pPara << EI << _T(" = ") << Sub2(_T("m"), _T("e")) << _T("[") << FO << _T("(") << D_SWEEP << _T(" + ") << Sub2(symbol(DELTA), _T("lc")) << _T(")") << _T(" + ") << Sub2(_T("e"), _T("lift")) << _T(" + ") << Sub2(_T("e"), _T("cg")) << _T("]") << rptNewLine;
      }
   }
   else
   {
      if (!IsZero(eb) || !IsZero(Wb))
      {
         *pPara << EI << _T(" = ") << Sub2(_T("m"), _T("e")) << _T("(") << FO << D_SWEEP << _T(" + ") << Sub2(_T("e"), _T("lift")) << _T(" + ") << Sub2(_T("e"), _T("a")) << _T(")") << rptNewLine;
      }
      else
      {
         *pPara << EI << _T(" = ") << Sub2(_T("m"), _T("e")) << _T("(") << FO << D_SWEEP << _T(" + ") << Sub2(_T("e"), _T("lift")) << _T(")") << rptNewLine;
      }
   }

   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << EI << _T(" = ") << shortLength.SetValue(pResults->EccLateralSweep[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;

   *pPara << _T("Lateral Deflection of center of gravity due to total girder weight applied to weak axis, ") << ZO << rptNewLine;
   if (pResults->ZoMethod == CalculationMethod::Exact)
   {
      IF_SIMPLE_FORMAT
      {
         if (IsEqual(Ll, Lr))
         {
            *pPara << ZO << _T(" = (") << Sub2(_T("(IM)W"), _T("g")) << _T("/12E") << Sub2(_T("I"), _T("yy")) << Sub2(_T("L"), _T("g")) << Super(_T("2")) << _T(")(")
               << Sub2(_T("L"), _T("s")) << Super(_T("5")) << _T("/10") << _T(" - ")
               << Super2(_T("a"), _T("2")) << Sub2(_T("L"), _T("s")) << Super(_T("3")) << _T(" + ")
               << _T("3") << Super2(_T("a"), _T("4")) << Sub2(_T("L"), _T("s")) << _T(" + ")
               << _T("6") << Super2(_T("a"), _T("5")) << _T("/5") << _T(")") << rptNewLine;
         }
         else
         {
            *pPara << ZO << _T(" = (") << Sub2(_T("(IM)W"), _T("g")) << _T("/24E") << Sub2(_T("I"), _T("yy")) << Sub2(_T("L"), _T("g")) << Super(_T("2")) << _T(")(")
               << _T("l") << Super(_T("5")) << _T("/5") << _T(" - (")
               << Super2(_T("a"), _T("2")) << _T(" + ") << Super2(_T("b"),_T("2")) << _T(")") << Super2(_T("l"),_T("3")) << _T(" + 2(")
               << Super2(_T("a"), _T("4")) << _T(" + ") << Super2(_T("a"),_T("2")) << Super2(_T("b"),_T("2")) << _T(" + ") << Super2(_T("b"),_T("4")) << _T(")") << _T("l") << _T(" + ")
               << _T("6(") << Super2(_T("a"), _T("5")) << _T(" + ") << Super2(_T("b"),_T("5")) << _T(")/5") << _T(")") << rptNewLine;
            *pPara << _T("where a = Min(Ll,Lr), b = Max(Ll,Lr), l = ") << Sub2(_T("L"), _T("g")) << _T(" - a - b") << rptNewLine;
         }
      }
      else
      {
         if (IsEqual(Ll, Lr))
         {
            *pPara << ZO << _T(" = (") << Sub2(_T("(IM)W"), _T("g")) << Sub2(_T("I"), _T("xx")) << _T("/(12E(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T("-") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")") << Sub2(_T("L"), _T("g")) << Super(_T("2")) << _T(")(")
               << Sub2(_T("L"), _T("s")) << Super(_T("5")) << _T("/10") << _T(" - ")
               << Super2(_T("a"), _T("2")) << Sub2(_T("L"), _T("s")) << Super(_T("3")) << _T(" + ")
               << _T("3") << Super2(_T("a"), _T("4")) << Sub2(_T("L"), _T("s")) << _T(" + ")
               << _T("6") << Super2(_T("a"), _T("5")) << _T("/5") << _T(")") << rptNewLine;
         }
         else
         {
            *pPara << ZO << _T(" = (") << Sub2(_T("(IM)W"), _T("g")) << Sub2(_T("I"),_T("xx")) << _T("/24E(") << Sub2(_T("I"),_T("xx")) << Sub2(_T("I"), _T("yy")) << _T("-") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")") << Sub2(_T("L"), _T("g")) << Super(_T("2")) << _T(")(")
               << _T("l") << Super(_T("5")) << _T("/5") << _T(" - (")
               << Super2(_T("a"), _T("2")) << _T(" + ") << Super2(_T("b"), _T("2")) << _T(")") << Super2(_T("l"), _T("3")) << _T(" + 2(")
               << Super2(_T("a"), _T("4")) << _T(" + ") << Super2(_T("a"), _T("2")) << Super2(_T("b"), _T("2")) << _T(" + ") << Super2(_T("b"), _T("4")) << _T(")") << _T("l") << _T(" + ")
               << _T("6(") << Super2(_T("a"), _T("5")) << _T(" + ") << Super2(_T("b"), _T("5")) << _T(")/5") << _T(")") << rptNewLine;
            *pPara << _T("where a = Min(Ll,Lr), b = Max(Ll,Lr), l = ") << Sub2(_T("L"), _T("g")) << _T(" - a - b") << rptNewLine;
         }
      }
   }

   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << ZO << _T(" = ") << shortLength.SetValue(pResults->Zo[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;

   // Wind Load Parameters
   pPara = new Paragraph(StyleManager::GetSubheadingStyle());
   *pChapter << pPara;
   *pPara << _T("Wind Load Parameters") << rptNewLine;
   pPara = new Paragraph;
   *pChapter << pPara;
   if (windLoadType == WindLoadType::Speed)
   {
      *pPara << _T("Wind Speed, V = ") << velocity.SetValue(windLoad) << rptNewLine;
      *pPara << _T("Pressure exposure and elevation coefficient, ") << Sub2(_T("K"), _T("z")) << _T(" = 1.0 for Service I (LRFD 3.8.1.2)") << rptNewLine;
      *pPara << _T("Gust effect factor, G = 1.0 for Service I (LRFD 3.8.1.2)") << rptNewLine;
      *pPara << _T("Drag Coefficient, ") << Sub2(_T("C"), _T("d")) << _T(" = ") << scalar.SetValue(pGirder->GetDragCoefficient()) << rptNewLine;
      *pPara << _T("Wind Pressure, ") << Sub2(_T("P"), _T("z")) << _T(" = ") << Sub2(_T("w"), _T("wind")) << _T(" = 2.56x") << Super2(_T("10"), _T("-6")) << Super2(_T("V"), _T("2")) << Sub2(_T("K"), _T("z")) << _T("G") << Sub2(_T("C"), _T("d")) << _T(" = ") << pressure.SetValue(pResults->WindPressure) << rptNewLine;
   }
   else
   {
      *pPara << _T("Lateral wind pressure, ") << Sub2(_T("w"), _T("wind")) << _T(" = ") << pressure.SetValue(pResults->WindPressure) << rptNewLine;
   }
   *pPara << _T("Total Wind Load, ") << W_WIND << _T(" = ") << force.SetValue(pResults->Wwind) << rptNewLine;
   *pPara << _T("Location of resultant wind force below roll axis, ") << Y_WIND << rptNewLine;
   *pPara << Y_WIND << _T(" = ") << Sub2(_T("H"), _T("g")) << _T("/2 + ") << Sub2(_T("y"), _T("rc")) << _T(" - ") << FO << _T("(") << _T("(m)") << Sub2(symbol(DELTA), _T("camber")) << _T(" + ") << Sub2(symbol(DELTA),_T("precamber"))/* << _T(" + (IM)") << Sub2(symbol(DELTA), _T("lift"))*/ << _T(")") << rptNewLine;

   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << Y_WIND << _T(" = ") << shortLength.SetValue(pResults->Ywind[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;

   *pPara << _T("Lateral Deflection due to wind applied toward the left, ") << Z_WIND << rptNewLine;
   *pPara << Z_WIND << _T(" = ") << W_WIND << ZO << _T("/[") << Sub2(_T("(IM)W"), _T("g")) << _T("]") << rptNewLine;
   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << Z_WIND << _T(" = ") << shortLength.SetValue(pResults->ZoWind[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;

   *pPara << _T("Lateral eccentricity of Girder Self Weight due to Wind Load towards the left, ") << E_WIND << rptNewLine;
   *pPara << E_WIND << _T(" = ") << W_WIND << Y_WIND << _T("/[") << Sub2(_T("(IM)W"), _T("g")) << _T("]") << rptNewLine;
   for (IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++)
   {
      if (0 < impactCase)
      {
         *pPara << _T(", ");
      }
      *pPara << E_WIND << _T(" = ") << shortLength.SetValue(pResults->EccWind[+impactDir[impactCase]]) << _T(" (") << strImpact[impactCase] << _T(")");
   }
   *pPara << rptNewLine;


   auto vNames = pStabilityProblem->GetPrestressNames();

   // nColumns
   // 1 for location
   // 2/4 for stress (top & bottom for simple format otherwise all 4 corners)
   // 2/3 * number of prestress types (2 for Fpe and Yps, 3 for Fpe, Xps, and Yps)
   ColumnIndexType nColumns = 1 + (bSimpleFormat ? 2 : 4) + (bSimpleFormat ? 2 : 3)*vNames.size();
   Table* pPrestressTable = StyleManager::CreateDefaultTable(nColumns, _T("Stress due to Effective Prestress"));
   *pPara << pPrestressTable << rptNewLine;

   ColumnIndexType col = 0;
   pPrestressTable->SetNumberOfHeaderRows(2);
   pPrestressTable->SetRowSpan(0, col, 2);
   if (lpszLocColumnLabel)
   {
      (*pPrestressTable)(0, col++) << COLHDR(TextLiteral(lpszLocColumnLabel), LengthUnitTag, pDisplayUnits->SpanLength);
   }
   else
   {
      (*pPrestressTable)(0, col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"), LengthUnitTag, pDisplayUnits->SpanLength);
   }

   for (const auto strName : vNames)
   {
      ColumnIndexType nColSpan = (bSimpleFormat ? 2 : 3);
      pPrestressTable->SetColumnSpan(0, col, nColSpan);
      (*pPrestressTable)(0, col) << strName;
      (*pPrestressTable)(1, col++) << COLHDR(Sub2(_T("F"), _T("pe")), ForceUnitTag, pDisplayUnits->GeneralForce);
      IF_SIMPLE_FORMAT
      {
         (*pPrestressTable)(1, col++) << COLHDR(Sub2(_T("e"), _T("ps")), LengthUnitTag, pDisplayUnits->ComponentDim);
      }
      else
      {
         (*pPrestressTable)(1, col++) << COLHDR(Sub2(_T("e"), _T("psx")), LengthUnitTag, pDisplayUnits->ComponentDim);
         (*pPrestressTable)(1, col++) << COLHDR(Sub2(_T("e"), _T("psy")), LengthUnitTag, pDisplayUnits->ComponentDim);
      }
   }

   ColumnIndexType nColSpan = (bSimpleFormat ? 2 : 4);
   pPrestressTable->SetColumnSpan(0, col, nColSpan);
   (*pPrestressTable)(0, col) << RPT_STRESS(_T("ps"));

   IF_SIMPLE_FORMAT
   {
      (*pPrestressTable)(1, col++) << COLHDR(_T("Top"), StressUnitTag, pDisplayUnits->Stress);
      (*pPrestressTable)(1, col++) << COLHDR(_T("Bottom"), StressUnitTag, pDisplayUnits->Stress);
   }
   else
   {
      (*pPrestressTable)(1, col++) << COLHDR(_T("Top Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pPrestressTable)(1, col++) << COLHDR(_T("Top Right"), StressUnitTag, pDisplayUnits->Stress);
      (*pPrestressTable)(1, col++) << COLHDR(_T("Bottom Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pPrestressTable)(1, col++) << COLHDR(_T("Bottom Right"), StressUnitTag, pDisplayUnits->Stress);
   }

   longLength.ShowUnitTag(false);
   shortLength.ShowUnitTag(false);
   force.ShowUnitTag(false);
   stress.ShowUnitTag(false);
   area.ShowUnitTag(false);

   RowIndexType row = pPrestressTable->GetNumberOfHeaderRows();
   for (const auto& sectionResult : pResults->vSectionResults)
   {
      col = 0;

      const auto& pAnalysisPoint = pStabilityProblem->GetAnalysisPoint(sectionResult.AnalysisPointIndex);

      (*pPrestressTable)(row, col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength, offset, false));

      CHECK(sectionResult.vPrestress.size() == vNames.size());
      for (const auto& prestress : sectionResult.vPrestress)
      {
         (*pPrestressTable)(row, col++) << force.SetValue(prestress.Fpe);
         if (!bSimpleFormat)
         {
            (*pPrestressTable)(row, col++) << shortLength.SetValue(prestress.ex);
         }
         (*pPrestressTable)(row, col++) << shortLength.SetValue(prestress.ey);
      }

      IF_SIMPLE_FORMAT
      {
         CHECK(IsEqual(sectionResult.fps[+Corner::TopLeft], sectionResult.fps[+Corner::TopRight], 0.001));
         CHECK(IsEqual(sectionResult.fps[+Corner::BottomLeft], sectionResult.fps[+Corner::BottomRight], 0.001));
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::TopLeft]);
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::BottomLeft]);
      }
      else
      {
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::TopLeft]);
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::TopRight]);
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::BottomLeft]);
         (*pPrestressTable)(row, col++) << stress.SetValue(sectionResult.fps[+Corner::BottomRight]);
      }

      row++;
   }

   *pPara << Sub2(_T("F"), _T("pe")) << _T(" = effective prestress force") << rptNewLine;
   IF_SIMPLE_FORMAT
   {
      *pPara << Sub2(_T("e"), _T("ps")) << _T(" = eccentricity of the prestress force. Positive values are for ") << Sub2(_T("F"), _T("pe")) << _T(" below the centroidal axis") << rptNewLine;
      *pPara << RPT_STRESS(_T("ps")) << _T(" = ") << _T("stress due to prestressing") << rptNewLine;
      *pPara << _T("Top ") << RPT_STRESS(_T("ps")) << _T(" = -") << Sub2(_T("F"), _T("pe")) << _T("(1/") << Sub2(_T("A"), _T("g")) << _T(" - ") << Sub2(_T("e"), _T("ps")) << Sub2(_T("Y"), _T("top")) << _T("/") << Sub2(_T("I"), _T("x")) << _T(")") << rptNewLine;
      *pPara << _T("Bottom " ) << RPT_STRESS(_T("ps")) << _T(" = -") << Sub2(_T("F"), _T("pe")) << _T("(1/") << Sub2(_T("A"), _T("g")) << _T(" + ") << Sub2(_T("e"), _T("ps")) << _T("(") << Sub2(_T("H"), _T("g")) << _T(" - ") << Sub2(_T("Y"), _T("top")) << _T(")/") << Sub2(_T("I"), _T("x")) << _T(")") << rptNewLine;
   }
   else
   {
      *pPara << Sub2(_T("e"), _T("psx")) << _T(" = eccentricity of the prestress force. Positive values are for ") << Sub2(_T("F"), _T("pe")) << _T(" to the left of the centroidal axis") << rptNewLine;
      *pPara << Sub2(_T("e"), _T("psy")) << _T(" = eccentricity of the prestress force. Positive values are for ") << Sub2(_T("F"), _T("pe")) << _T(" below the centroidal axis") << rptNewLine;
      *pPara << Sub2(_T("M"), _T("psx")) << _T(" = ") << Sub2(_T("F"), _T("pe")) << Sub2(_T("e"), _T("psy")) << rptNewLine;
      *pPara << Sub2(_T("M"), _T("psy")) << _T(" = ") << Sub2(_T("F"), _T("pe")) << Sub2(_T("e"), _T("psx")) << rptNewLine;
      *pPara << RPT_STRESS(_T("ps")) << _T("(x,y) = ")
         << _T("(") << Sub2(_T("M"), _T("psy")) << Sub2(_T("I"), _T("xx")) << _T("+") << Sub2(_T("M"), _T("psx")) << Sub2(_T("I"), _T("xy")) << _T(")(x)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << _T("(") << Sub2(_T("M"), _T("psx")) << Sub2(_T("I"), _T("yy")) << _T("+") << Sub2(_T("M"), _T("psy")) << Sub2(_T("I"), _T("xy")) << _T(")(y)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << Sub2(_T("F"), _T("pe")) << _T("/") << Sub2(_T("A"), _T("g")) << rptNewLine;
   }

   Table* pStressTable = StyleManager::CreateDefaultTable(bSimpleFormat ? 11 : 15, _T("Stress due to External Loads"));
   *pPara << pStressTable << rptNewLine;

   col = 0;
   pStressTable->SetNumberOfHeaderRows(2);
   pStressTable->SetRowSpan(0, col, 2);
   if (lpszLocColumnLabel)
   {
      (*pStressTable)(0, col++) << COLHDR(TextLiteral(lpszLocColumnLabel), LengthUnitTag, pDisplayUnits->SpanLength);
   }
   else
   {
      (*pStressTable)(0, col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"), LengthUnitTag, pDisplayUnits->SpanLength);
   }

   pStressTable->SetRowSpan(0, col, 2);
   (*pStressTable)(0, col++) << COLHDR(Sub2(_T("M"), _T("girder")), MomentUnitTag, pDisplayUnits->Moment);

   nColSpan = (bSimpleFormat ? 2 : 4);
   pStressTable->SetColumnSpan(0, col, nColSpan);
   (*pStressTable)(0, col) << RPT_STRESS(_T("g"));
   IF_SIMPLE_FORMAT
   {
      (*pStressTable)(1, col++) << COLHDR(_T("Top"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom"), StressUnitTag, pDisplayUnits->Stress);
   }
   else
   {
      (*pStressTable)(1, col++) << COLHDR(_T("Top Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Top Right"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom Right"), StressUnitTag, pDisplayUnits->Stress);
   }

   pStressTable->SetRowSpan(0, col, 2);
   (*pStressTable)(0, col++) << COLHDR(Sub2(_T("M"), _T("wind")), MomentUnitTag, pDisplayUnits->Moment);

   pStressTable->SetColumnSpan(0, col, 4);
   (*pStressTable)(0, col) << RPT_STRESS(_T("w"));
   (*pStressTable)(1, col++) << COLHDR(_T("Top Left"), StressUnitTag, pDisplayUnits->Stress);
   (*pStressTable)(1, col++) << COLHDR(_T("Top Right"), StressUnitTag, pDisplayUnits->Stress);
   (*pStressTable)(1, col++) << COLHDR(_T("Bottom Left"), StressUnitTag, pDisplayUnits->Stress);
   (*pStressTable)(1, col++) << COLHDR(_T("Bottom Right"), StressUnitTag, pDisplayUnits->Stress);

   nColSpan = (bSimpleFormat ? 2 : 4);
   pStressTable->SetColumnSpan(0, col, nColSpan);
   (*pStressTable)(0, col) << RPT_STRESS(_T("h"));
   IF_SIMPLE_FORMAT
   {
      (*pStressTable)(1, col++) << COLHDR(_T("Top"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom"), StressUnitTag, pDisplayUnits->Stress);
   }
   else
   {
      (*pStressTable)(1, col++) << COLHDR(_T("Top Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Top Right"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom Left"), StressUnitTag, pDisplayUnits->Stress);
      (*pStressTable)(1, col++) << COLHDR(_T("Bottom Right"), StressUnitTag, pDisplayUnits->Stress);
   }

   longLength.ShowUnitTag(false);
   shortLength.ShowUnitTag(false);
   force.ShowUnitTag(false);
   stress.ShowUnitTag(false);
   area.ShowUnitTag(false);

   row = pStressTable->GetNumberOfHeaderRows();
   for (const auto& sectionResult : pResults->vSectionResults)
   {
      col = 0;

      const auto& pAnalysisPoint = pStabilityProblem->GetAnalysisPoint(sectionResult.AnalysisPointIndex);

      (*pStressTable)(row, col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength, offset, false));

      (*pStressTable)(row, col++) << moment.SetValue(sectionResult.Mg);

      IF_SIMPLE_FORMAT
      {
         CHECK(IsEqual(sectionResult.fg[+Corner::TopLeft], sectionResult.fg[+Corner::TopRight]));
         CHECK(IsEqual(sectionResult.fg[+Corner::BottomLeft], sectionResult.fg[+Corner::BottomRight]));
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::TopLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::BottomLeft]);
      }
      else
      {
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::TopLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::TopRight]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::BottomLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fg[+Corner::BottomRight]);
      }

      (*pStressTable)(row, col++) << moment.SetValue(sectionResult.Mw);

      (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fw[+Corner::TopLeft]);
      (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fw[+Corner::TopRight]);
      (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fw[+Corner::BottomLeft]);
      (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fw[+Corner::BottomRight]);

      IF_SIMPLE_FORMAT
      {
         CHECK(IsEqual(sectionResult.fcable[+Corner::TopLeft], sectionResult.fcable[+Corner::TopRight]));
         CHECK(IsEqual(sectionResult.fcable[+Corner::BottomLeft], sectionResult.fcable[+Corner::BottomRight]));
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::TopLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::BottomLeft]);
      }
      else
      {
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::TopLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::TopRight]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::BottomLeft]);
         (*pStressTable)(row, col++) << stress.SetValue(sectionResult.fcable[+Corner::BottomRight]);
      }

      row++;
   }

   *pPara << RPT_STRESS(_T("g")) << _T(" = ") << _T("stress due to girder self weight applied without tilt or impact") << rptNewLine;
   IF_SIMPLE_FORMAT
   {
      *pPara << _T("Top ") << RPT_STRESS(_T("g")) << _T(" = -") << Sub2(_T("M"), _T("girder")) << Sub2(_T("Y"), _T("top")) << _T("/") << Sub2(_T("I"), _T("xx")) << rptNewLine;
      *pPara << _T("Bottom ") << RPT_STRESS(_T("g")) << _T(" = ") << Sub2(_T("M"), _T("girder")) << _T("(") << Sub2(_T("H"), _T("g")) << _T(" - ") << Sub2(_T("Y"), _T("top")) << _T(")/") << Sub2(_T("I"), _T("xx")) << rptNewLine;
   }
   else
   {
      *pPara << RPT_STRESS(_T("g")) << _T("(x,y)") << _T(" = ")
         << Sub2(_T("M"), _T("girder")) << Sub2(_T("I"), _T("xy")) << _T("(x)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << Sub2(_T("M"), _T("girder")) << Sub2(_T("I"), _T("yy")) << _T("(y)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")") << rptNewLine;
   }

   *pPara << RPT_STRESS(_T("w")) << _T(" = ") << _T("stress due to wind toward the left") << rptNewLine;
   IF_SIMPLE_FORMAT
   {
      *pPara << _T("Top Left ") << RPT_STRESS(_T("w")) << _T(" = ") << Sub2(_T("M"), _T("wind")) << Sub2(_T("W"), _T("top")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
      *pPara << _T("Top Right ") << RPT_STRESS(_T("w")) << _T(" = -") << Sub2(_T("M"), _T("wind")) << Sub2(_T("W"), _T("top")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
      *pPara << _T("Bottom Left ") << RPT_STRESS(_T("w")) << _T(" = ") << Sub2(_T("M"), _T("wind")) << Sub2(_T("W"), _T("bot")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
      *pPara << _T("Bottom Right ") << RPT_STRESS(_T("w")) << _T(" = -") << Sub2(_T("M"), _T("wind")) << Sub2(_T("W"), _T("bot")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
   }
   else
   {
      *pPara << RPT_STRESS(_T("w")) << _T("(x,y)") << _T(" = ")
         << Sub2(_T("M"), _T("wind")) << Sub2(_T("I"), _T("xy")) << _T("(x)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << Sub2(_T("M"), _T("wind")) << Sub2(_T("I"), _T("yy")) << _T("(y)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")") << rptNewLine;
   }

   *pPara << RPT_STRESS(_T("h")) << _T(" = ") << _T("stress due to horizontal component of lifting cable force without impact") << rptNewLine;
   // PCI CB-02-26, 2nd edition, Eq. 3.5.2-5 divided by the cable force
   *pPara << E_CABLE << _T(" = vertical eccentricity of the lifting cable force at the section = ") << Sub2(_T("Y"), _T("top")) << _T(" + ") << Y_LIFT << _T(" - ") << Sub2(_T("F"), _T("so")) << _T("(m") << Sub2(symbol(DELTA), _T("camber")) << _T(" + ") << Sub2(symbol(DELTA), _T("precamber"))
      << _T("), ") << Sub2(_T("F"), _T("so")) << _T(" = ") << _T("(") << LS << _T("/") << LG << Super2(_T(")"), _T("2")) << _T(" - ") << _T("((") << LG << _T(" - 2X)") << _T("/") << LG << Super2(_T(")"), _T("2")) << rptNewLine;
   IF_SIMPLE_FORMAT
   {
      *pPara << _T("Top ") << RPT_STRESS(_T("h")) << _T(" = -") << Sub2(_T("P"), _T("lift")) << _T("(1/") << Sub2(_T("A"), _T("g")) << _T(" + ") << E_CABLE << Sub2(_T("Y"), _T("top")) << _T("/") << Sub2(_T("I"), _T("xx")) << _T(")") << rptNewLine;
      *pPara << _T("Bottom ") << RPT_STRESS(_T("h")) << _T(" = -") << Sub2(_T("P"), _T("lift")) << _T("(1/") << Sub2(_T("A"), _T("g")) << _T(" - ") << E_CABLE << _T("(") << Sub2(_T("H"), _T("g")) << _T(" - ") << Sub2(_T("Y"), _T("top")) << _T(")/") << Sub2(_T("I"), _T("xx")) << _T(")") << rptNewLine;
   }
   else
   {
      *pPara << Sub2(_T("M"), _T("lift")) << _T(" = ") << Sub2(_T("P"), _T("lift")) << E_CABLE << rptNewLine;
      *pPara << RPT_STRESS(_T("h")) << _T("(x,y) = ")
         << _T("(") << Sub2(_T("M"), _T("lift")) << Sub2(_T("I"), _T("xy")) << _T(")(x)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << _T("(") << Sub2(_T("M"), _T("lift")) << Sub2(_T("I"), _T("yy")) << _T(")(y)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
         << _T(" - ")
         << Sub2(_T("P"), _T("lift")) << _T("/") << Sub2(_T("A"), _T("g")) << rptNewLine;
   }

   bool bIsStable = true;
   for ( IndexType impactCase = 0; impactCase <= nImpactCases; impactCase++ )
   {
      for ( IndexType windCase = 0; windCase <= nWindCases; windCase++ )
      {
         WindDirection wind = (WindDirection)windCase;

         std::_tostringstream os;

         if ( bLabelImpact && !bLabelWind )
         {
            // more than one impact case but no wind
            os << strImpact[impactCase];
         }
         else if ( !bLabelImpact && bLabelWind )
         {
            // only one impact case and wind cases
            os << _T("Wind towards the ") << strWindDir[+wind] << _T("(") << strWindDirEx[+wind] << _T(")");
         }
         else if ( bLabelImpact && bLabelWind )
         {
            // more than one impact case and wind cases
            os << strImpact[impactCase] << _T(", Wind towards the ") << strWindDir[+wind] << _T("(") << strWindDirEx[+wind] << _T(")");
         }
         else
         {
            os << _T("");
         }

         auto strTitle = os.str();

         Float64 windSign = (wind == WindDirection::Left ? 1 : -1);
         std::_tstring strWindSign(wind == WindDirection::Left ? _T("+") : _T("-"));
         std::_tstring strOppWindSign(wind == WindDirection::Left ? _T("-") : _T("+"));

         if (strTitle != _T(""))
         {
            pPara = new Paragraph(StyleManager::GetHeadingStyle());
            *pChapter << pPara;
            pPara->SetName(strTitle.c_str());
            *pPara << strTitle << rptNewLine;
         }

         if (!pResults->bIsStable[+impactDir[impactCase]][+wind])
         {
            pPara = new Paragraph;
            *pChapter << pPara;
            if (0 < nImpactCases)
            {
               *pPara << color(Red) << _T("WARNING: Lifting instability for the ") << strImpact[impactCase] << _T(" case.") << color(Black) << rptNewLine;
            }
            else
            {
               *pPara << color(Red) << _T("WARNING: Lifting instability.") << color(Black) << rptNewLine;
            }
            if (pResults->bIsBuckled[+impactDir[impactCase]]) ReportBuckling(pPara, *pResults, pDisplayUnits);
            bIsStable = false;
            continue; // go to next impact case
         }

         if (strTitle == _T(""))
         {
            pPara = new Paragraph(StyleManager::GetSubheadingStyle());
            *pChapter << pPara;
            *pPara << _T("Equilibrium Tilt Angle") << rptNewLine;
            pPara = new Paragraph;
            *pChapter << pPara;
            *pPara << THETA_EQ << _T(" = (") << EI;
         }
         else
         {
            pPara = new Paragraph;
            *pChapter << pPara;
            *pPara << _T("Equilibrium Tilt Angle, ") << THETA_EQ << _T(" = (") << EI;
         }

         *pPara << _T(" ") << strWindSign.c_str() << _T(" ") << Z_WIND << _T(" ") << strOppWindSign.c_str() << _T(" ") << E_WIND << _T(")/(") << YR << _T(" - ") << ZO << _T(") = ");
         *pPara << tiltAngle.SetValue(pResults->ThetaEq[+impactDir[impactCase]][+wind]) << rptNewLine;
         *pPara << _T("Assumed direction of tilt is ") << strTiltRotation[+pResults->AssumedTiltDirection] << _T(" (bottom of girder tilts towards the ") << strTiltDirection[+pResults->AssumedTiltDirection] << _T(").") << rptNewLine;
         if (pResults->ThetaEq[+impactDir[impactCase]][+wind] < 0)
         {
            *pPara << _T("NOTE: ") << E_WIND << _T(" > ") << EI << _T(" + ") << Z_WIND << _T(", Wind loading is sufficient to reverse the direction of girder tilt.") << rptNewLine;
         }
         *pPara << rptNewLine;

         if ( 0 < nImpactCases )
         {
            *pPara << _T("IM = ") << scalar.SetValue(pResults->ImpactFactor[+impactDir[impactCase]]) << rptNewLine;

            *pPara << rptNewLine;
         }

         const bool bWindDeflection = !IsZero(pResults->Wwind);
         Table* pTotalStressTable = StyleManager::CreateDefaultTable(bWindDeflection ? 18 : 17,_T("Stresses"));
         (*pPara) << pTotalStressTable << rptNewLine;
         (*pPara) << Sub2(_T("F"),_T("so")) << _T(" = Section Offset Factor = ") << _T("(") << Sub2(_T("L"),_T("s")) << _T("/") << Sub2(_T("L"),_T("g")) << Super2(_T(")"),_T("2")) << _T(" - ") << _T("((") << Sub2(_T("L"),_T("g")) << _T(" - 2X)") << _T("/") << Sub2(_T("L"),_T("g")) << Super2(_T(")"),_T("2")) << rptNewLine;
         // PCI CB-02-26, 2nd edition, Eq. 3.5.2-7 divided by the cable force, and the wind deflection
         (*pPara) << Sub2(_T("e"),_T("h")) << _T(" = eccentricity of the horizontal component of the lift cable force = ") << Sub2(_T("m"),_T("e")) << _T("[") << Sub2(_T("e"),_T("lift"));
         if (pStabilityProblem->IncludeLateralRollAxisOffset())
            (*pPara) << _T(" + ") << Sub2(_T("e"),_T("cg")) << _T(" + ") << Sub2(_T("F"),_T("so")) << _T("(") << D_SWEEP << _T(" + ") << Sub2(symbol(DELTA),_T("lc")) << _T(")");
         else
            (*pPara) << _T(" + ") << Sub2(_T("F"),_T("so")) << D_SWEEP;
         (*pPara) << _T("] ") << strWindSign.c_str() << _T(" ") << D_WIND << rptNewLine;
         (*pPara) << D_GIRDER << _T(" = lateral deflection at the section due to total girder weight applied to weak axis, relative to the lift points, including impact and ") << Sub2(_T("m"),_T("e")) << rptNewLine;
         if (bWindDeflection) (*pPara) << D_WIND << _T(" = lateral deflection at the section due to wind, relative to the lift points, including ") << Sub2(_T("m"),_T("e")) << rptNewLine;
         (*pPara) << Sub2(_T("M"),_T("h")) << _T(" = lateral moment due to horizontal component of the lift cable force = (IM)") << Sub2(_T("P"),_T("lift")) << Sub2(_T("e"),_T("h")) << rptNewLine;
         (*pPara) << RPT_STRESS(_T("direct")) << _T(" = ") << RPT_STRESS(_T("ps")) << _T(" + (IM)(") << RPT_STRESS(_T("g")) << _T(" + ") << RPT_STRESS(_T("h")) << _T(")") << rptNewLine;
         (*pPara) << RPT_STRESS(_T("tilt")) << _T(" = stress induced by girder rotation to equilibrium position") << rptNewLine;
         IF_SIMPLE_FORMAT
         {
            (*pPara) << _T("Top Left ") << RPT_STRESS(_T("tilt")) << _T(" = ((IM)") << _T("(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")") << THETA_EQ << _T(" + ") << Sub2(_T("M"), _T("h")) << _T(")") << Sub2(_T("W"), _T("top")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
            (*pPara) << _T("Top Right ") << RPT_STRESS(_T("tilt")) << _T(" = -((IM)") << _T("(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")") << THETA_EQ << _T(" + ") << Sub2(_T("M"), _T("h")) << _T(")") << Sub2(_T("W"), _T("top")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
            (*pPara) << _T("Bottom Left ") << RPT_STRESS(_T("tilt")) << _T(" = ((IM)") << _T("(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")") << THETA_EQ << _T(" + ") << Sub2(_T("M"), _T("h")) << _T(")") << Sub2(_T("W"), _T("bot")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
            (*pPara) << _T("Bottom Right ") << RPT_STRESS(_T("tilt")) << _T(" = -((IM)") << _T("(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")") << THETA_EQ << _T(" + ") << Sub2(_T("M"), _T("h")) << _T(")") << Sub2(_T("W"), _T("bot")) << _T("/(2") << Sub2(_T("I"), _T("yy")) << _T(")") << rptNewLine;
         }
         else
         {
            // This is My in StabilityEngineer::AnalyzeLifting. The moment is negative, so the left side (x < 0) of a girder tilted to the left is in tension.
            (*pPara) << RPT_STRESS(_T("tilt")) << _T("(x,y) = -") << _T("[(IM)(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")") << THETA_EQ << _T(" + ") << Sub2(_T("M"), _T("h")) << _T("]") << _T("(") << Sub2(_T("I"), _T("xx")) << _T("x - ") << Sub2(_T("I"), _T("xy")) << _T("y)/(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T("), x is negative on the left side of the girder") << rptNewLine;
         }
         (*pPara) << RPT_STRESS(_T("total")) << _T(" = ") << RPT_STRESS(_T("direct")) << strWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w")) << _T(" + ") << RPT_STRESS(_T("tilt")) << rptNewLine;

         col = 0;
         pTotalStressTable->SetNumberOfHeaderRows(2);
         pTotalStressTable->SetRowSpan(0,col,2);
         if ( lpszLocColumnLabel )
         {
            (*pTotalStressTable)(0,col++) << COLHDR(TextLiteral(lpszLocColumnLabel),LengthUnitTag,pDisplayUnits->SpanLength);
         }
         else
         {
            (*pTotalStressTable)(0,col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"),LengthUnitTag,pDisplayUnits->SpanLength);
         }

         pTotalStressTable->SetRowSpan(0,col,2);
         (*pTotalStressTable)(0,col++) << Sub2(_T("F"),_T("so"));

         pTotalStressTable->SetRowSpan(0,col,2);
         (*pTotalStressTable)(0,col++) << COLHDR(D_GIRDER, LengthUnitTag, pDisplayUnits->ComponentDim);

         if (bWindDeflection)
         {
            pTotalStressTable->SetRowSpan(0,col,2);
            (*pTotalStressTable)(0,col++) << COLHDR(D_WIND, LengthUnitTag, pDisplayUnits->ComponentDim);
         }

         pTotalStressTable->SetRowSpan(0,col,2);
         (*pTotalStressTable)(0,col++) << COLHDR(Sub2(_T("e"),_T("h")), LengthUnitTag, pDisplayUnits->ComponentDim);

         pTotalStressTable->SetRowSpan(0,col,2);
         (*pTotalStressTable)(0,col++) << COLHDR(Sub2(_T("M"),_T("h")), MomentUnitTag, pDisplayUnits->Moment);

         pTotalStressTable->SetColumnSpan(0,col,4);
         (*pTotalStressTable)(0,col)   << RPT_STRESS(_T("direct"));
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Right"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Right"),StressUnitTag,pDisplayUnits->Stress);

         pTotalStressTable->SetColumnSpan(0,col,4);
         (*pTotalStressTable)(0,col)   << RPT_STRESS(_T("tilt"));
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Right"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Right"),StressUnitTag,pDisplayUnits->Stress);

         pTotalStressTable->SetColumnSpan(0,col,4);
         (*pTotalStressTable)(0,col)   << RPT_STRESS(_T("total"));
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Top Right"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Left"),StressUnitTag,pDisplayUnits->Stress);
         (*pTotalStressTable)(1,col++) << COLHDR(_T("Bottom Right"),StressUnitTag,pDisplayUnits->Stress);


         // Cracking
         pPara = new Paragraph(StyleManager::GetSubheadingStyle());
         *pChapter << pPara;
         *pPara << _T("Factor of Safety against Cracking") << rptNewLine;
         pPara = new Paragraph;
         *pChapter << pPara;

         (*pPara) << M_CR << _T(" = Cracking Moment") << rptNewLine;
         IF_SIMPLE_FORMAT
         {
            // x is negative on the left side of the girder, so the sign depends on the side only
            (*pPara) << _T("Top Left ") << M_CR << _T(" = (") << RPT_STRESS(_T("r")) << _T(" - ") << RPT_STRESS(_T("direct")) << _T(" ") << strOppWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w")) << _T(")2") << Sub2(_T("I"), _T("yy")) << _T("/") << Sub2(_T("W"), _T("top")) << _T(" - ") << Sub2(_T("M"), _T("h")) << rptNewLine;
            (*pPara) << _T("Top Right ") << M_CR << _T(" = -(") << RPT_STRESS(_T("r")) << _T(" - ") << RPT_STRESS(_T("direct")) << _T(" ") << strOppWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w")) << _T(")2") << Sub2(_T("I"), _T("yy")) << _T("/") << Sub2(_T("W"), _T("top")) << _T(" - ") << Sub2(_T("M"), _T("h")) << rptNewLine;
            (*pPara) << _T("Bottom Left ") << M_CR << _T(" = (") << RPT_STRESS(_T("r")) << _T(" - ") << RPT_STRESS(_T("direct")) << _T(" ") << strOppWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w")) << _T(")2") << Sub2(_T("I"), _T("yy")) << _T("/") << Sub2(_T("W"), _T("bot")) << _T(" - ") << Sub2(_T("M"), _T("h")) << rptNewLine;
            (*pPara) << _T("Bottom Right ") << M_CR << _T(" = -(") << RPT_STRESS(_T("r")) << _T(" - ") << RPT_STRESS(_T("direct")) << _T(" ") << strOppWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w")) << _T(")2") << Sub2(_T("I"), _T("yy")) << _T("/") << Sub2(_T("W"), _T("bot")) << _T(" - ") << Sub2(_T("M"), _T("h")) << rptNewLine;
         }
         else
         {
            (*pPara) << M_CR << _T(" = (") << RPT_STRESS(_T("direct")) << _T(" ") << strWindSign.c_str() << _T(" ") << RPT_STRESS(_T("w"))
               << _T(" - ") << RPT_STRESS(_T("r")) << _T(")")
               << _T("(") << Sub2(_T("I"), _T("xx")) << Sub2(_T("I"), _T("yy")) << _T(" - ") << Super2(Sub2(_T("I"), _T("xy")), _T("2")) << _T(")")
               << _T("/(") << Sub2(_T("I"), _T("xx")) << _T("(x)") << _T(" - ") << Sub2(_T("I"), _T("xy")) << _T("(y)") << _T(")") << _T(" - ") << Sub2(_T("M"), _T("h")) << rptNewLine;
         }
         (*pPara) << _T("Cracked Flange, indicates the flange that is first to crack") << rptNewLine;
         (*pPara) << THETA_CRACK << _T(" = tilt angle at cracking") << rptNewLine;
         (*pPara) << THETA_CRACK << _T(" = ") << M_CR << _T("/[(IM)(") << Sub2(_T("M"), _T("girder")) << _T(" + ") << Sub2(_T("P"), _T("lift")) << D_GIRDER << _T(")]") << rptNewLine;
         (*pPara) << _T("-0.4 radian") << _T(" ") << symbol(LTE) << _T(" ") << THETA_CRACK << _T(" ") << symbol(LTE) << _T(" ") << _T("0.4 radian") << rptNewLine;
         *pPara << _T("Assumed direction of tilt is ") << strTiltRotation[+pResults->AssumedTiltDirection] << _T(" (bottom of girder tilts towards the ") << strTiltDirection[+pResults->AssumedTiltDirection] << _T(").") << rptNewLine;

         (*pPara) << FS_CR << _T(" = Factor of Safety Against Cracking") << rptNewLine;
         if (pResults->ThetaEq[+impactDir[impactCase]][+wind] < 0)
         {
            (*pPara) << FS_CR << _T(" = (") << EI << _T(" + ") << Z_WIND << _T(" + (") << ZO << _T(" - ") << YR << _T(")") << THETA_CRACK <<_T(")/") << E_WIND << rptNewLine;
         }
         else
         {
            (*pPara) << FS_CR << _T(" = (") << YR << THETA_CRACK << _T(") / (") << EI << _T(" + ") << ZO << THETA_CRACK << _T(" ") << strWindSign.c_str() << _T(" ") << Z_WIND << _T(" ") << strOppWindSign.c_str() << _T(" ") << E_WIND << _T(")") << rptNewLine;
         }

#if defined SHOW_FULL_CRACKING_TABLE
         Table* pFullCrackingTable = StyleManager::CreateDefaultTable(13, _T("Factor of Safety Against Cracking"));
         (*pPara) << pFullCrackingTable << rptNewLine;
#endif

         Table* pCrackingTable = StyleManager::CreateDefaultTable(5, _T("Factor of Safety Against Cracking Summary"));
         (*pPara) << pCrackingTable << rptNewLine;

#if defined SHOW_FULL_CRACKING_TABLE
         col = 0;
         pFullCrackingTable->SetNumberOfHeaderRows(2);
         pFullCrackingTable->SetRowSpan(0, col, 2);
         if ( lpszLocColumnLabel )
         {
            (*pFullCrackingTable)(0,col++) << COLHDR(TextLiteral(lpszLocColumnLabel),LengthUnitTag,pDisplayUnits->SpanLength);
         }
         else
         {
            (*pFullCrackingTable)(0,col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"),LengthUnitTag,pDisplayUnits->SpanLength);
        }

         pFullCrackingTable->SetColumnSpan(0, col, 3);
         (*pFullCrackingTable)(0, col) << _T("Top Left");
         (*pFullCrackingTable)(1, col++) << COLHDR(M_CR, MomentUnitTag, pDisplayUnits->Moment);
         (*pFullCrackingTable)(1, col++) << COLHDR(THETA_CRACK, AngleUnitTag, pDisplayUnits->RadAngle);
         (*pFullCrackingTable)(1, col++) << FS_CR;

         pFullCrackingTable->SetColumnSpan(0, col, 3);
         (*pFullCrackingTable)(0, col) << _T("Top Right");
         (*pFullCrackingTable)(1, col++) << COLHDR(M_CR, MomentUnitTag, pDisplayUnits->Moment);
         (*pFullCrackingTable)(1, col++) << COLHDR(THETA_CRACK, AngleUnitTag, pDisplayUnits->RadAngle);
         (*pFullCrackingTable)(1, col++) << FS_CR;

         pFullCrackingTable->SetColumnSpan(0, col, 3);
         (*pFullCrackingTable)(0, col) << _T("Bottom Left");
         (*pFullCrackingTable)(1, col++) << COLHDR(M_CR, MomentUnitTag, pDisplayUnits->Moment);
         (*pFullCrackingTable)(1, col++) << COLHDR(THETA_CRACK, AngleUnitTag, pDisplayUnits->RadAngle);
         (*pFullCrackingTable)(1, col++) << FS_CR;

         pFullCrackingTable->SetColumnSpan(0, col, 3);
         (*pFullCrackingTable)(0, col) << _T("Bottom Right");
         (*pFullCrackingTable)(1, col++) << COLHDR(M_CR, MomentUnitTag, pDisplayUnits->Moment);
         (*pFullCrackingTable)(1, col++) << COLHDR(THETA_CRACK, AngleUnitTag, pDisplayUnits->RadAngle);
         (*pFullCrackingTable)(1, col++) << FS_CR;
#endif

         col = 0;
         if (lpszLocColumnLabel)
         {
            (*pCrackingTable)(0, col++) << COLHDR(TextLiteral(lpszLocColumnLabel), LengthUnitTag, pDisplayUnits->SpanLength);
         }
         else
         {
            (*pCrackingTable)(0, col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"), LengthUnitTag, pDisplayUnits->SpanLength);
         }
         (*pCrackingTable)(0,col++) << COLHDR(M_CR,MomentUnitTag,pDisplayUnits->Moment);
         (*pCrackingTable)(0,col++) << _T("Cracked Flange");
         (*pCrackingTable)(0,col++) << COLHDR(THETA_CRACK,AngleUnitTag,pDisplayUnits->RadAngle);
         (*pCrackingTable)(0,col++) << FS_CR;


#if !defined REBAR_FOR_DIRECT_TENSION
         Table* pRebarTable = nullptr;
         if (pAlternateTensStressDataProvider && concrete.GetType() != WBFL::Materials::ConcreteType::UHPC)
         {
            if (concrete.GetType() != WBFL::Materials::ConcreteType::UHPC)
            {
               std::_tstring strTitle(_T("Bonded reinforcement requirements [") + std::_tstring(WBFL::LRFD::LrfdCw8th(_T("C5.9.4.1.2"), _T("C5.9.2.3.1b"))) + std::_tstring(_T("]")));

               pPara = new Paragraph(StyleManager::GetSubheadingStyle());
               *pChapter << pPara;
               *pPara << strTitle << rptNewLine;
               pPara = new Paragraph;
               *pChapter << pPara;

               ColumnIndexType nColumns = (bSimpleFormat ? 4 : 5);
               if (bReportTensileForceDetails)
               {
                  nColumns++; // adds the Tension Forces Details column which includes At and T as summaries
               }
               else
               {
                  nColumns += 2; // adds At and T columns if details not given
               }
               pRebarTable = StyleManager::CreateDefaultTable(nColumns, _T("Bonded Reinforcement Requirements"));


               (*pPara) << _T("The neutral axis is defined by its location with respect to the top center of the girder (") << Sub2(_T("Y"), _T("na")) << _T(")");
               if (!bSimpleFormat)
               {
                  (*pPara) << _T(" and its slope (m)");
               }
               (*pPara) << rptNewLine;

               (*pPara) << Super(_T("*")) << _T(" to be considered sufficient, reinforcement must be fully developed and lie within the tension area of the section") << rptNewLine;
               (*pPara) << _T("** minimum area of sufficiently bonded reinforcement needed to use the alternative tensile stress limit") << rptNewLine;

               (*pPara) << pRebarTable << rptNewLine;
               *pPara << rptNewLine;

               // neutral axis column, left justify
               pRebarTable->SetColumnStyle(1, StyleManager::GetTableCellStyle(CB_NONE | CJ_LEFT));
               pRebarTable->SetStripeRowColumnStyle(1, StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_LEFT));

               // beam stress column, left justify
               pRebarTable->SetColumnStyle(2, StyleManager::GetTableCellStyle(CB_NONE | CJ_LEFT));
               pRebarTable->SetStripeRowColumnStyle(2, StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_LEFT));

               // tension force details, center justify
               pRebarTable->SetColumnStyle(3, StyleManager::GetTableCellStyle(CB_NONE | CJ_CENTER));
               pRebarTable->SetStripeRowColumnStyle(3, StyleManager::GetTableStripeRowCellStyle(CB_NONE | CJ_CENTER));

               col = 0;
               if (lpszLocColumnLabel)
               {
                  (*pRebarTable)(0, col++) << COLHDR(TextLiteral(lpszLocColumnLabel), LengthUnitTag, pDisplayUnits->SpanLength);
               }
               else
               {
                  (*pRebarTable)(0, col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"), LengthUnitTag, pDisplayUnits->SpanLength);
               }

               IF_SIMPLE_FORMAT
               {
                  (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("Y"), _T("na")), LengthUnitTag, pDisplayUnits->ComponentDim);
               }
               else
               {
                  (*pRebarTable)(0, col++) << _T("Neutral") << rptNewLine << _T("Axis");
               }
               (*pRebarTable)(0, col++) << _T("Beam") << rptNewLine << _T("Stresses");


               if (bReportTensileForceDetails)
               {
                  (*pRebarTable)(0, col++) << _T("Tension Force Details");
               }
               else
               {
                  (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("t")), AreaUnitTag, pDisplayUnits->Area);
                  (*pRebarTable)(0, col++) << COLHDR(_T("T"), ForceUnitTag, pDisplayUnits->GeneralForce);
               }
               (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("s")) << rptNewLine << _T("Provided") << Super(_T("*")), AreaUnitTag, pDisplayUnits->Area);
               (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("s")) << rptNewLine << _T("Required") << Super(_T("**")), AreaUnitTag, pDisplayUnits->Area);
            }
         }
#endif // REBAR_FOR_DIRECT_TENSION

         
         RowIndexType srow = pTotalStressTable->GetNumberOfHeaderRows();

#if defined SHOW_FULL_CRACKING_TABLE
         RowIndexType fcrow = pFullCrackingTable->GetNumberOfHeaderRows();
#endif

         RowIndexType crow = pCrackingTable->GetNumberOfHeaderRows();

#if !defined REBAR_FOR_DIRECT_TENSION
         RowIndexType rrow = (pRebarTable ? pRebarTable->GetNumberOfHeaderRows() : 0);
#endif

         for( const auto& sectionResult : pResults->vSectionResults)
         {
            col = 0;

            const auto& pAnalysisPoint = pStabilityProblem->GetAnalysisPoint(sectionResult.AnalysisPointIndex);

            Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtop, Wbot;
            pGirder->GetSectionProperties(pAnalysisPoint->GetLocation(), &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtop, &Wbot);

            shortLength.ShowUnitTag(false);
            stress.ShowUnitTag(false);

            (*pTotalStressTable)(srow,col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength,offset,false));

            (*pTotalStressTable)(srow,col++) << scalar.SetValue(sectionResult.OffsetFactor);
            (*pTotalStressTable)(srow,col++) << shortLength.SetValue(sectionResult.GirderDeflection[+impactDir[impactCase]]);
            if (bWindDeflection) (*pTotalStressTable)(srow,col++) << shortLength.SetValue(sectionResult.WindDeflection[+impactDir[impactCase]]);
            (*pTotalStressTable)(srow,col++) << shortLength.SetValue(sectionResult.eh[+impactDir[impactCase]][+wind]);
            (*pTotalStressTable)(srow,col++) << moment.SetValue(sectionResult.Mh[+impactDir[impactCase]][+wind]);

            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fDirect[+impactDir[impactCase]][+Corner::TopLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fDirect[+impactDir[impactCase]][+Corner::TopRight]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fDirect[+impactDir[impactCase]][+Corner::BottomLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fDirect[+impactDir[impactCase]][+Corner::BottomRight]);

            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fTilt[+impactDir[impactCase]][+wind][+Corner::TopLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fTilt[+impactDir[impactCase]][+wind][+Corner::TopRight]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fTilt[+impactDir[impactCase]][+wind][+Corner::BottomLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.fTilt[+impactDir[impactCase]][+wind][+Corner::BottomRight]);

            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.f[+impactDir[impactCase]][+wind][+Corner::TopLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.f[+impactDir[impactCase]][+wind][+Corner::TopRight]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.f[+impactDir[impactCase]][+wind][+Corner::BottomLeft]);
            (*pTotalStressTable)(srow,col++) << stress.SetValue(sectionResult.f[+impactDir[impactCase]][+wind][+Corner::BottomRight]);

            srow++;

#if defined SHOW_FULL_CRACKING_TABLE
            col = 0;
            (*pFullCrackingTable)(fcrow,col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength,offset,false));
            for (int c = 0; c < 4; c++)
            {
               Corner corner = (Corner)c;
               (*pFullCrackingTable)(fcrow, col++) << moment.SetValue(sectionResult.Mcr[+impactDir[impactCase]][+wind][+corner]);
               (*pFullCrackingTable)(fcrow, col++) << crackAngle.SetValue(sectionResult.ThetaCrack[+impactDir[impactCase]][+wind][+corner]);
               (*pFullCrackingTable)(fcrow, col++) << FactorOfSafety(scalar, sectionResult.FScr[+impactDir[impactCase]][+wind][+corner]);
            }

            fcrow++;
#endif

            col = 0;
            (*pCrackingTable)(crow,col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength,offset,false));
            Corner corner = sectionResult.MinFScrCorner[+impactDir[impactCase]][+wind];
            (*pCrackingTable)(crow,col++) << moment.SetValue(sectionResult.Mcr[+impactDir[impactCase]][+wind][+corner]);
            (*pCrackingTable)(crow,col++) << strFlange[+corner].c_str();
            (*pCrackingTable)(crow,col++) << crackAngle.SetValue(sectionResult.ThetaCrack[+impactDir[impactCase]][+wind][+corner]);
            (*pCrackingTable)(crow, col++) << FactorOfSafety(scalar, sectionResult.FScr[+impactDir[impactCase]][+wind][+corner]);

            crow++;


#if !defined REBAR_FOR_DIRECT_TENSION
            if (pAlternateTensStressDataProvider && concrete.GetType() != WBFL::Materials::ConcreteType::UHPC)
            {
               shortLength.ShowUnitTag(true);
               stress.ShowUnitTag(true);

               col = 0;
               (*pRebarTable)(rrow, col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength, offset, false));
               IF_SIMPLE_FORMAT
               {
                  (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].Yna);

                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("t")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopLeft.Z()) << rptNewLine;
                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("b")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomLeft.Z());
                  col++;
               }
               else
               {
                  (*pRebarTable)(rrow, col) << Sub2(_T("Y"),_T("na")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].Yna) << rptNewLine;
                  (*pRebarTable)(rrow, col) << _T("m = ") << scalar.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].NAslope);
                  col++;

                  (*pRebarTable)(rrow, col) << Bold(_T("Top Left")) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("x"),_T("tl")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopLeft.X()) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("y"),_T("tl")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopLeft.Y() + Ytop) << rptNewLine;
                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("tl")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopLeft.Z());

                  (*pRebarTable)(rrow, col) << rptNewLine;

                  (*pRebarTable)(rrow, col) << Bold(_T("Top Right")) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("x"),_T("tr")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopRight.X()) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("y"),_T("tr")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopRight.Y() + Ytop) << rptNewLine;
                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("tr")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntTopRight.Z());

                  (*pRebarTable)(rrow, col) << rptNewLine;

                  (*pRebarTable)(rrow, col) << Bold(_T("Bottom Left")) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("x"),_T("bl")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomLeft.X()) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("y"),_T("bl")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomLeft.Y() + Ytop) << rptNewLine;
                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("bl")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomLeft.Z());

                  (*pRebarTable)(rrow, col) << rptNewLine;

                  (*pRebarTable)(rrow, col) << Bold(_T("Bottom Right")) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("x"),_T("br")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomRight.X()) << rptNewLine;
                  (*pRebarTable)(rrow, col) << Sub2(_T("y"),_T("br")) << _T(" = ") << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomRight.Y() + Ytop) << rptNewLine;
                  (*pRebarTable)(rrow, col) << RPT_STRESS(_T("br")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].pntBottomRight.Z());
                  col++;
               }


               if (bReportTensileForceDetails)
               {
                  if (sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].tensionForceSolution)
                  {
                     Table* pDetailsTable = CreateTensionAreaTable(*sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].tensionForceSolution, sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].Ytg, bSimpleFormat, *pDisplayUnits);
                     (*pRebarTable)(rrow, col) << pDetailsTable;

                     force.ShowUnitTag(true);
                     (*pRebarTable)(rrow, col) << _T("T = ") << symbol(SUM) << Sub2(_T("T"),_T("slice")) << _T(" = ") << force.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].T) << rptNewLine;
                     force.ShowUnitTag(false);

                     stress.ShowUnitTag(true);
                     (*pRebarTable)(rrow, col) << RPT_STRESS(_T("s")) << _T(" = ") << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].GetAllowableBarStress());
                     stress.ShowUnitTag(false);

                     (*pRebarTable)(rrow, col) << _T(", ") << Sub2(_T("A"), _T("s")) << _T(" ") << Super2(_T("Required"),_T("**")) << _T(" = ") << _T("T / ") << RPT_STRESS(_T("s"));
                     col++;
                  }
                  else
                  {
                     (*pRebarTable)(rrow, col++) << _T("N/A");
                  }
               }
               else
               {
                  (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].AreaTension);
                  (*pRebarTable)(rrow, col++) << force.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].T);
               }
               (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].AsProvided);
               if (sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].AsRequired < 0)
               {
                  (*pRebarTable)(rrow, col++) << _T("N/A");
               }
               else
               {
                  (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]][+wind].AsRequired);
               }

               rrow++;
            }
#endif // REBAR_FOR_DIRECT_TENSION
         } // next section


         pPara = new Paragraph(StyleManager::GetSubheadingStyle());
         *pChapter << pPara;
         *pPara << _T("Factor of Safety Against Failure") << rptNewLine;
         pPara = new Paragraph;
         *pChapter << pPara;

         *pPara << THETA_FAILURE << _T(" = maximum tilt angle") << rptNewLine;
         if (pResults->ThetaEq[+impactDir[impactCase]][+wind] < 0)
         {
            *pPara << THETA_FAILURE << _T(" = ") << _T("(") << ZO << _T(" - ") << YR << _T(" - 2.5") << Z_WIND << _T(")") << _T("/(5") << ZO << _T(")") << symbol(LTE) << _T(" 0.4 radian") << rptNewLine;
         }
         else
         {
            *pPara << THETA_FAILURE << _T(" = ") << symbol(ROOT) << overline(ON) << _T("((") << EI << _T(" ") << strWindSign.c_str() << _T(" ") << Z_WIND << _T(" ") << strOppWindSign.c_str() << _T(" ") << E_WIND << _T(") / (2.5") << ZO << _T(")) ") << overline(OFF) << symbol(LTE) << _T(" 0.4 radian") << rptNewLine;
         }
         *pPara << THETA_FAILURE << _T(" = ") << tiltAngle.SetValue(pResults->ThetaMax[+impactDir[impactCase]][+wind]) << rptNewLine;
         *pPara << _T("Assumed direction of tilt is ") << strTiltRotation[+pResults->AssumedTiltDirection] << _T(" (bottom of girder tilts towards the ") << strTiltDirection[+pResults->AssumedTiltDirection] << _T(").") << rptNewLine;
         *pPara << FS_F << _T(" = Factor of Safety Against Failure") << rptNewLine;
         if (pResults->ThetaEq[+impactDir[impactCase]][+wind] < 0)
         {
            *pPara << FS_F << _T(" = (") << EI << _T(" - ") << YR << THETA_FAILURE << _T(" + (") << Z_WIND << _T(" + ") << ZO << _T(")(1 - 2.5") << THETA_FAILURE << _T("))/") << E_WIND << _T("") << _T(" = ") << FactorOfSafety(scalar, pResults->FsFailure[+impactDir[impactCase]][+wind]) << rptNewLine;
         }
         else
         {
            *pPara << Sub2(_T("FS"), _T("f")) << _T(" = ") << _T("(") << YR << THETA_FAILURE << _T(") / (") << EI << _T(" ") << strOppWindSign.c_str() << _T(" ") << E_WIND << _T(" + (1 + 2.5") << THETA_FAILURE << _T(")(") << ZO << THETA_FAILURE << _T(" ") << strWindSign.c_str() << _T(" ") << Z_WIND  << _T(")) = ") << FactorOfSafety(scalar, pResults->FsFailure[+impactDir[impactCase]][+wind]) << rptNewLine;
         }
         *pPara << _T("If ") << FS_F << _T(" is less than ") << FS_CR << _T(" then ") << FS_F << _T(" = ") << FS_CR << _T(". ");
         *pPara << FS_F << _T(" = ") << FactorOfSafety(scalar, pResults->FsFailure[+impactDir[impactCase]][+wind]) << _T(", ") << FS_CR << _T(" = ") << FactorOfSafety(scalar, pResults->MinFScr[+impactDir[impactCase]][+wind]) << _T(", therefore ") << FS_F << _T(" = ") << FactorOfSafety(scalar, pResults->AdjFsFailure[+impactDir[impactCase]][+wind]) << rptNewLine;

         *pPara << rptNewLine;
      } // next wind direction

#if defined REBAR_FOR_DIRECT_TENSION
      if (pAlternateTensStressDataProvider && concrete.GetType() != WBFL::Materials::ConcreteType::UHPC)
      {
         Table* pRebarTable = nullptr;
         std::_tstring strTitle(_T("Bonded reinforcement requirements [") + std::_tstring(WBFL::LRFD::LrfdCw8th(_T("C5.9.4.1.2"), _T("C5.9.2.3.1b"))) + std::_tstring(_T("]")));
         ColumnIndexType nColumns = (bSimpleFormat ? 8 : 19);
         if (bReportTensileForceDetails)
         {
            nColumns++;
         }
         pRebarTable = StyleManager::CreateDefaultTable(nColumns, strTitle);

         (*pPara) << pRebarTable << rptNewLine;
         (*pPara) << _T("The neutral axis is defined by its location with respect to the top center of the girder (") << Sub2(_T("Y"), _T("na")) << _T(")");
         if (!bSimpleFormat)
         {
            (*pPara) << _T(" and its slope(Slope NA)");
         }
         (*pPara) << rptNewLine;
         (*pPara) << Super(_T("*")) << _T(" to be considered sufficient, reinforcement must be fully developed and lie within the tension area of the section") << rptNewLine;
         (*pPara) << _T("** minimum area of sufficiently bonded reinforcement needed to use the alternative tensile stress limit") << rptNewLine;

         if (bReportTensileForceDetails)
         {
            *pPara << rptNewLine;
            (*pPara) << _T("Tension Force, T = ") << symbol(SUM) << Sub2(_T("T"), _T("slice")) << _T(" = ") << symbol(SUM) << _T("(") << Sub2(_T("A"), _T("slice")) << _T(")(") << Sub2(_T("f"), _T("slice")) << _T(")") << rptNewLine;
         }

         *pPara << rptNewLine;

         col = 0;
         if (lpszLocColumnLabel)
         {
            (*pRebarTable)(0, col++) << COLHDR(TextLiteral(lpszLocColumnLabel), LengthUnitTag, pDisplayUnits->SpanLength);
         }
         else
         {
            (*pRebarTable)(0, col++) << COLHDR(_T("Dist from") << rptNewLine << _T("left end"), LengthUnitTag, pDisplayUnits->SpanLength);
         }
         (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("Y"), _T("na")), LengthUnitTag, pDisplayUnits->ComponentDim);

         IF_SIMPLE_FORMAT
         {
            (*pRebarTable)(0, col++) << COLHDR(RPT_STRESS(_T("t")), StressUnitTag, pDisplayUnits->Stress);
            (*pRebarTable)(0, col++) << COLHDR(RPT_STRESS(_T("b")), StressUnitTag, pDisplayUnits->Stress);
         }
         else
         {
            pRebarTable->SetNumberOfHeaderRows(2);
            col = 0;

            // location
            pRebarTable->SetRowSpan(0, col++, 2);

            // Yna
            pRebarTable->SetRowSpan(0, col++, 2);

            pRebarTable->SetRowSpan(0, col, 2);
            (*pRebarTable)(0, col++) << _T("Slope NA");

            pRebarTable->SetColumnSpan(0, col, 3);
            (*pRebarTable)(0, col) << _T("Top Left");
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("x"), _T("tl")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("y"), _T("tl")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(RPT_STRESS(_T("tl")), StressUnitTag, pDisplayUnits->Stress);

            pRebarTable->SetColumnSpan(0, col, 3);
            (*pRebarTable)(0, col) << _T("Top Right");
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("x"), _T("tr")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("y"), _T("tr")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(RPT_STRESS(_T("tr")), StressUnitTag, pDisplayUnits->Stress);

            pRebarTable->SetColumnSpan(0, col, 3);
            (*pRebarTable)(0, col) << _T("Bottom Left");
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("x"), _T("bl")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("y"), _T("bl")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(RPT_STRESS(_T("bl")), StressUnitTag, pDisplayUnits->Stress);

            pRebarTable->SetColumnSpan(0, col, 3);
            (*pRebarTable)(0, col) << _T("Bottom Right");
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("x"), _T("br")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(Sub2(_T("y"), _T("br")), LengthUnitTag, pDisplayUnits->ComponentDim);
            (*pRebarTable)(1, col++) << COLHDR(RPT_STRESS(_T("br")), StressUnitTag, pDisplayUnits->Stress);

            ColumnIndexType colOffset = 0;
            if (bReportTensileForceDetails)
            {
               pRebarTable->SetRowSpan(0, col + colOffset, 2); colOffset++; // Tension Force Details
            }
            pRebarTable->SetRowSpan(0, col + colOffset, 2); colOffset++; // At
            pRebarTable->SetRowSpan(0, col + colOffset, 2); colOffset++; // T
            pRebarTable->SetRowSpan(0, col + colOffset, 2); colOffset++; // As Provided
            pRebarTable->SetRowSpan(0, col + colOffset, 2); colOffset++; // As Required
         }

         if (bReportTensileForceDetails)
         {
            (*pRebarTable)(0, col++) << _T("Tension Force Details");
         }

         (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("t")), AreaUnitTag, pDisplayUnits->Area);
         (*pRebarTable)(0, col++) << COLHDR(_T("T"), ForceUnitTag, pDisplayUnits->GeneralForce);
         (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("s")) << rptNewLine << _T("Provided") << Super(_T("*")), AreaUnitTag, pDisplayUnits->Area);
         (*pRebarTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("s")) << rptNewLine << _T("Required") << Super(_T("**")), AreaUnitTag, pDisplayUnits->Area);

         RowIndexType rrow = pRebarTable->GetNumberOfHeaderRows();

         for (const auto& sectionResult : pResults->vSectionResults)
         {
            col = 0;

            const auto& pAnalysisPoint = pStabilityProblem->GetAnalysisPoint(sectionResult.AnalysisPointIndex);
            (*pRebarTable)(rrow, col++) << TextLiteral(pAnalysisPoint->AsString(pDisplayUnits->SpanLength, offset, false));
            (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].Yna);
            IF_SIMPLE_FORMAT
            {
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopLeft.Z());
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomLeft.Z());
            }
            else
            {
               (*pRebarTable)(rrow, col++) << scalar.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].NAslope);

               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopLeft.X());
               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopLeft.Y());
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopLeft.Z());

               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopRight.X());
               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopRight.Y());
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntTopRight.Z());

               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomLeft.X());
               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomLeft.Y());
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomLeft.Z());

               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomRight.X());
               (*pRebarTable)(rrow, col++) << shortLength.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomRight.Y());
               (*pRebarTable)(rrow, col++) << stress.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].pntBottomRight.Z());
            }
            
            if (bReportTensileForceDetails)
            {
               if (sectionResult.altTensionRequirements[+impactDir[impactCase]].tensionForceSolution)
               {
                  Table* pDetailsTable = CreateTensionAreaTable(*sectionResult.altTensionRequirements[+impactDir[impactCase]].tensionForceSolution, sectionResult.altTensionRequirements[+impactDir[impactCase]].Ytg, bSimpleFormat, *pDisplayUnits);
                  (*pRebarTable)(rrow, col++) << pDetailsTable;
               }
               else
               {
                  (*pRebarTable)(rrow, col++) << _T("N/A");
               }
            }


            (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].AreaTension);
            (*pRebarTable)(rrow, col++) << force.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].T);
            (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].AsProvided);
            if (sectionResult.altTensionRequirements[+impactDir[impactCase]].AsRequired < 0)
            {
               (*pRebarTable)(rrow, col++) << _T("N/A");
            }
            else
            {
               (*pRebarTable)(rrow, col++) << area.SetValue(sectionResult.altTensionRequirements[+impactDir[impactCase]].AsRequired);
            }

            rrow++;
         }
      }
#endif // REBAR_FOR_DIRECT_TENSION
   } // next impact direction

   if (bIsStable)
   {
      pPara = new Paragraph(StyleManager::GetSubheadingStyle());
      *pChapter << pPara;
      *pPara << _T("Controlling Factors of Safety") << rptNewLine;
      pPara = new Paragraph;
      *pChapter << pPara;

      std::_tostringstream os;

      if (bLabelImpact && !bLabelWind)
      {
         // more than one impact case but no wind
         os << strImpact[impactIndex[+pResults->FScrMinImpactDirection]];
      }
      else if (!bLabelImpact && bLabelWind)
      {
         // only one impact case and wind cases
         os << _T("Wind towards the ") << strWindDir[+pResults->FScrMinWindDirection];
      }
      else if (bLabelImpact && bLabelWind)
      {
         // more than one impact case and wind cases
         os << strImpact[impactIndex[+pResults->FScrMinImpactDirection]] << _T(", Wind towards the ") << strWindDir[+pResults->FScrMinWindDirection];
      }
      else
      {
         os << _T("");
      }

      auto strTitle = os.str();

      longLength.ShowUnitTag(true);
      *pPara << _T("The minimum factor of safety against cracking, ") << TextLiteral(pStabilityProblem->GetAnalysisPoint(pResults->vSectionResults[pResults->FScrMinAnalysisPointIndex].AnalysisPointIndex)->AsString(pDisplayUnits->SpanLength, offset, true)) << _T(" ");
      *pPara << strFlange[+pResults->FScrMinCorner].c_str() << _T(" flange tip");
      if (strTitle.empty())
      {
         *pPara << rptNewLine;
      }
      else
      {
         *pPara << _T(" with ") << strTitle << rptNewLine;
      }
      *pPara << FS_CR << _T(" Min = ") << FactorOfSafety(scalar, pResults->FScrMin) << rptNewLine;

      *pPara << rptNewLine;

      os.flush();
      if (bLabelImpact && !bLabelWind)
      {
         // more than one impact case but no wind
         os << strImpact[impactIndex[+pResults->FSfImpactDirection]];
      }
      else if (!bLabelImpact && bLabelWind)
      {
         // only one impact case and wind cases
         os << _T("Wind towards the ") << strWindDir[+pResults->FSfWindDirection];
      }
      else if (bLabelImpact && bLabelWind)
      {
         // more than one impact case and wind cases
         os << strImpact[impactIndex[+pResults->FSfImpactDirection]] << _T(", Wind towards the ") << strWindDir[+pResults->FSfWindDirection];
      }
      else
      {
         os << _T("");
      }

      strTitle = os.str();
      *pPara << _T("The minimum factor of safety against failure, ") << strTitle << rptNewLine;
      *pPara << FS_F << _T(" Min = ") << FactorOfSafety(scalar, pResults->MinAdjFsFailure) << rptNewLine;
   }
}
