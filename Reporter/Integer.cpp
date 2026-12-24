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
#include <Reporter\Integer.h>

using namespace WBFL::Reporter;

Integer::Integer(Int64 MyInt, Int32 MyWidth) :
ReportContent()
{
   m_Value = MyInt;
   m_Width  = MyWidth;
}

Integer::Integer(Int64 MyInt, const std::_tstring& HyperTarget) :
ReportContent()
{
   m_Value = MyInt;
   m_Width  = 0;

   SetHyperLink(HyperTarget);
}


ReportContent* Integer::CreateClone() const 
{ 
   return new Integer(*this); 
}

void Integer::Accept( ContentVisitor& MyVisitor )
{
   MyVisitor.VisitInteger(this);
}

Integer* Integer::Sv(Int64 MyInt)
{
   std::unique_ptr<Integer> tmp( std::make_unique<Integer>(MyInt,m_Width) );
   return tmp.release();
}

Int64 Integer::GetValue() const
{
   return m_Value;
}

void Integer::SetValue(Int64 MyInt)
{
   m_Value = MyInt;
}

Int32 Integer::GetWidth()
{
   return m_Width;
}

void Integer::SetWidth(Int32 MyWidth)
{
   m_Width = MyWidth;
}

