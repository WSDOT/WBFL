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
#include <Reporter\SectionScalar.h>
#include <Reporter\ContentVisitor.h>
#include <System\EngNotation.h>
#include <MathEx.h>

using namespace WBFL::Reporter;

SectionScalar::SectionScalar(const WBFL::System::SectionValue& scalar) :
ReportContent(),
m_Value( scalar )
{
}

ReportContent* SectionScalar::CreateClone() const
{
   return new SectionScalar( *this );
}

void SectionScalar::Accept( ContentVisitor& rVisitor )
{
   rVisitor.VisitSectionScalar( this );
}

bool SectionScalar::IsDualValued() const
{
   return !IsEqual(GetLeftValue(),GetRightValue());
}

std::_tstring SectionScalar::AsString(int idx) const
{
   return FormatNumber( idx == 0 ? GetLeftValue() : GetRightValue() );
}

ReportContent& SectionScalar::SetValue( const WBFL::System::SectionValue& value )
{
   m_Value = value;
   return *this;
}

const WBFL::System::SectionValue& SectionScalar::GetValue() const
{
   return m_Value;
}

Float64 SectionScalar::GetLeftValue() const
{
   return m_Value.Left();
}

Float64 SectionScalar::GetRightValue() const
{
   return m_Value.Right();
}

