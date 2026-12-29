///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipluating the Generic Bridge Modeling
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////


#include "StdAfx.h"
#include <WBFLGenericBridgeTools\GeneralSectionDetailsTable.h>
#include <Reporter\Reporter.h>

using namespace WBFL::Reporter;


Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat, const WBFL::Units::ForceData& GeneralForce, const WBFL::Units::LengthData& ComponentDim, const WBFL::Units::PressureData& Stress, const WBFL::Units::Length2Data& Area);

Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat, std::shared_ptr<IEAFDisplayUnits> pDisplayUnits)
{
   return CreateGeneralSectionDetailsTable(pSolution, Ytg, bSimpleFormat, pDisplayUnits->GetGeneralForceUnit(), pDisplayUnits->GetComponentDimUnit(), pDisplayUnits->GetStressUnit(), pDisplayUnits->GetAreaUnit());
}

Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat, const WBFL::Units::IndirectMeasure* pDisplayUnits)
{
   return CreateGeneralSectionDetailsTable(pSolution, Ytg, bSimpleFormat, pDisplayUnits->GeneralForce, pDisplayUnits->ComponentDim, pDisplayUnits->Stress, pDisplayUnits->Area);
}

Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat, const WBFL::Units::ForceData& GeneralForce,const WBFL::Units::LengthData& ComponentDim, const WBFL::Units::PressureData& Stress, const WBFL::Units::Length2Data& Area)
{
   INIT_UV_PROTOTYPE(ForceUnitValue, force, GeneralForce, false);
   INIT_UV_PROTOTYPE(LengthUnitValue, shortLength, ComponentDim, false);
   INIT_UV_PROTOTYPE(StressUnitValue, stress, Stress, false);
   INIT_UV_PROTOTYPE(AreaUnitValue, area, Area, false);

   ColumnIndexType nColumns = (bSimpleFormat ? 7 : 8);
   Table* pTable = StyleManager::CreateDefaultTable(nColumns);

   ColumnIndexType col = 0;


   if (bSimpleFormat)
   {
      (*pTable)(0, col++) << _T("Slice");
      (*pTable)(0, col++) << COLHDR(Sub2(_T("y"), _T("top")), LengthUnitTag, ComponentDim);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("y"), _T("bot")), LengthUnitTag, ComponentDim);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("y"), _T("cg")), LengthUnitTag, ComponentDim);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("slice")), AreaUnitTag, Area);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("f"), _T("slice")), StressUnitTag, Stress);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("T"), _T("slice")), ForceUnitTag, GeneralForce);
   }
   else
   {
      pTable->SetNumberOfHeaderRows(2);

      pTable->SetRowSpan(0, col, 2);
      (*pTable)(0, col++) << _T("Slice");

      pTable->SetColumnSpan(0, col, 2);
      (*pTable)(0, col) << _T("Points");
      (*pTable)(1, col++) << COLHDR(_T("x"), LengthUnitTag, ComponentDim);
      (*pTable)(1, col++) << COLHDR(_T("y"), LengthUnitTag, ComponentDim);

      pTable->SetColumnSpan(0, col, 2);
      (*pTable)(0, col) << _T("Centroid");
      (*pTable)(1, col++) << COLHDR(Sub2(_T("x"), _T("cg")), LengthUnitTag, ComponentDim);
      (*pTable)(1, col++) << COLHDR(Sub2(_T("y"), _T("cg")), LengthUnitTag, ComponentDim);

      pTable->SetRowSpan(0, col, 2);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("A"), _T("slice")), AreaUnitTag, Area);

      pTable->SetRowSpan(0, col, 2);
      (*pTable)(0, col++) << COLHDR(RPT_STRESS(_T("slice")), StressUnitTag, Stress);

      pTable->SetRowSpan(0, col, 2);
      (*pTable)(0, col++) << COLHDR(Sub2(_T("T"), _T("slice")), ForceUnitTag, GeneralForce);
   }


   // the shapes of the slices are aligned with the neutral axis
   const Float64 neutral_axis_angle = pSolution->GetNeutralAxisDirection();

   RowIndexType row = pTable->GetNumberOfHeaderRows();
   const IndexType nSlices = pSolution->GetSliceCount();
   for (IndexType sliceIdx = 0; sliceIdx < nSlices; sliceIdx++)
   {
      col = 0;

      RowIndexType rowIncrement = 1;

      const auto* slice = pSolution->GetSlice(sliceIdx);

      // rotate the shape to the coordinate system of the section, then move the origin to the top of the section
      auto slice_shape = slice->GetShape()->CreateClone();
      slice_shape->Rotate(0.0, 0.0, neutral_axis_angle);
      slice_shape->Offset(0.0, -Ytg);

      auto cg = slice->GetCentroid();
      cg.Offset(0.0, -Ytg);

      if (bSimpleFormat)
      {
         (*pTable)(row, col++) << sliceIdx + 1;

         const auto bbox = slice_shape->GetBoundingBox();
         (*pTable)(row, col++) << shortLength.SetValue(bbox.Top());
         (*pTable)(row, col++) << shortLength.SetValue(bbox.Bottom());
         (*pTable)(row, col++) << shortLength.SetValue(cg.Y());
      }
      else
      {
         // in the more complex format, we list the polygon points
         // that make up each slice
         const auto points = slice_shape->GetPolyPoints();
         const auto nPoints = (RowIndexType)points.size();

         pTable->SetRowSpan(row, col, nPoints);
         (*pTable)(row, col++) << sliceIdx + 1;

         RowIndexType pointRow = row;
         for (const auto& point : points)
         {
            (*pTable)(pointRow, col) << shortLength.SetValue(point.X());
            (*pTable)(pointRow, col + 1) << shortLength.SetValue(point.Y());
            pointRow++;
         }
         col += 2;

         pTable->SetRowSpan(row, col, nPoints);
         (*pTable)(row, col++) << shortLength.SetValue(cg.X());
         pTable->SetRowSpan(row, col, nPoints);
         (*pTable)(row, col++) << shortLength.SetValue(cg.Y());

         pTable->SetRowSpan(row, col, nPoints); // Ai
         pTable->SetRowSpan(row, col+1, nPoints); // fi
         pTable->SetRowSpan(row, col+2, nPoints); // Ti

         rowIncrement = nPoints;
      }

      const Float64 slice_area = slice->GetArea();
      const Float64 avg_stress = slice->GetForegroundStress();

      (*pTable)(row, col++) << area.SetValue(slice_area);
      (*pTable)(row, col++) << stress.SetValue(avg_stress);
      (*pTable)(row, col++) << force.SetValue(slice_area * avg_stress);

      row += rowIncrement;
   }

   return pTable;
}
