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
#include <Reporter\UnsignedInteger.h>        // class implementation

using namespace WBFL::Reporter;


/****************************************************************************
CLASS
   UnsignedInteger
****************************************************************************/


////////////////////////// PUBLIC     ///////////////////////////////////////

//======================== LIFECYCLE  =======================================
UnsignedInteger::UnsignedInteger(Uint64 MyUs) :
ReportContent()
{
   m_Value = MyUs;
   m_Width  = 0;
}


UnsignedInteger::UnsignedInteger(Uint64 MyUs, const std::_tstring& HyperTarget) :
ReportContent()
{
   m_Value = MyUs;
   m_Width  = 0;

   SetHyperLink(HyperTarget);
}


ReportContent* UnsignedInteger::CreateClone() const 
{ 
   return new UnsignedInteger(*this); 
}

void UnsignedInteger::Accept( ContentVisitor& MyVisitor )
{
   MyVisitor.VisitUnsignedInteger(this);
}

UnsignedInteger* UnsignedInteger::Sv(Uint64 MyUs)
{
   auto tmp = std::make_unique<UnsignedInteger>(MyUs);
   tmp->m_Width= m_Width;
   return tmp.release();
}

Uint64 UnsignedInteger::GetValue() const
{
   return m_Value;
}

void UnsignedInteger::SetValue(Uint64 MyUs)
{
   m_Value = MyUs;
}

Int32 UnsignedInteger::GetWidth()
{
   return m_Width;
}

void UnsignedInteger::SetWidth(Int32 MyWidth)
{
   m_Width = MyWidth;
}

