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
#include <Reporter\RcSectionScalar.h>
#include <Reporter\RcVisitor.h>
#include <System\EngNotation.h>
#include <MathEx.h>

rptRcSectionScalar::rptRcSectionScalar(const WBFL::System::SectionValue& scalar) :
rptReportContent(),
m_Value( scalar )
{
}

rptReportContent* rptRcSectionScalar::CreateClone() const
{
   return new rptRcSectionScalar( *this );
}

void rptRcSectionScalar::Accept( rptRcVisitor& rVisitor )
{
   rVisitor.VisitRcSectionScalar( this );
}

bool rptRcSectionScalar::IsDualValued() const
{
   return !IsEqual(GetLeftValue(),GetRightValue());
}

std::_tstring rptRcSectionScalar::AsString(int idx) const
{
   return FormatNumber( idx == 0 ? GetLeftValue() : GetRightValue() );
}

rptReportContent& rptRcSectionScalar::SetValue( const WBFL::System::SectionValue& value )
{
   m_Value = value;
   return *this;
}

const WBFL::System::SectionValue& rptRcSectionScalar::GetValue() const
{
   return m_Value;
}

Float64 rptRcSectionScalar::GetLeftValue() const
{
   return m_Value.Left();
}

Float64 rptRcSectionScalar::GetRightValue() const
{
   return m_Value.Right();
}

