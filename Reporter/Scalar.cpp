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
#include <Reporter\Scalar.h>
#include <Reporter\ContentVisitor.h>
#include <sstream>
#include <math.h>

using namespace WBFL::Reporter;

Scalar::Scalar() :
ReportContent(),
m_Value( 0.0 )
{
}

Scalar::Scalar(Float64 value) :
ReportContent(),
m_Value( value )
{
}

void Scalar::Accept( ContentVisitor& rVisitor )
{
   rVisitor.VisitScalar( this );
}

ReportContent* Scalar::CreateClone() const
{
   return new Scalar( *this );
}

void Scalar::SetTolerance(Float64 tol)
{
   PRECONDITION(tol>=0.0);
   m_Tolerance = tol;
}

Float64 Scalar::GetTolerance() const
{
   return m_Tolerance;
}

Float64 Scalar::GetValue() const
{
   if (fabs(m_Value)>m_Tolerance)
      return m_Value;
   else
      return 0.0;
}

ReportContent& Scalar::SetValue(Float64 value)
{
   m_Value = value;
   return *this;
}

std::_tstring Scalar::AsString() const
{
   return FormatNumber( GetValue() );
}

