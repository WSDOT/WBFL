///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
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

#include <Reporter\ReporterLib.h>
#include <Reporter\SectionUnitValue.h>
#include <Reporter\ContentVisitor.h>
#include <System\SectionValue.h>
#include <System\NumericFormatTool.h>
#include <MathEx.h>

using namespace WBFL::Reporter;

SectionUnitValue::SectionUnitValue(bool bShowUnitTag) :
ReportContent(),
m_bShowUnitTag( bShowUnitTag )
{
}

void SectionUnitValue::Accept( ContentVisitor& rVisitor )
{
   rVisitor.VisitSectionUnitValue( this );
}

bool SectionUnitValue::IsDualValued() const
{
   return !IsEqual(GetLeftValue(false),GetRightValue(false));
}

std::_tstring SectionUnitValue::AsString(int idx) const
{
   Float64 value = (idx == 0 ? GetLeftValue(true) : GetRightValue(true));
   std::_tstring str = FormatNumber( value );
   if ( m_bShowUnitTag )
      str += ( _T(" ") + GetUnitTag() );

   return str;   
}

bool SectionUnitValue::ShowUnitTag() const
{
   return m_bShowUnitTag;
}

void SectionUnitValue::ShowUnitTag(bool bShowUnitTag)
{
   m_bShowUnitTag = bShowUnitTag;
}

