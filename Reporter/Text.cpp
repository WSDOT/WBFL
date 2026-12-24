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
#include <Reporter\Text.h>

using namespace WBFL::Reporter;

Text::Text(LPCTSTR  YourStr,bool bNoWrap) :
m_TheString( YourStr ),
m_bNoWrap(bNoWrap)
{
}

Text::Text(const std::_tstring& YourString,bool bNoWrap) :
m_TheString( YourString ),
m_bNoWrap(bNoWrap)
{
}

Text::Text(LPCTSTR  YourStr, LPCTSTR HyperTarget,bool bNoWrap) :
m_TheString( YourStr ),
m_bNoWrap(bNoWrap)
{
   SetHyperLink(HyperTarget);
}

Text::Text(const std::_tstring& YourString, const std::_tstring& HyperTarget,bool bNoWrap) :
m_TheString( YourString ),
m_bNoWrap(bNoWrap)
{
   SetHyperLink(HyperTarget);
}

ReportContent* Text::CreateClone() const 
{ 
   return new Text(*this); 
}

void Text::Accept( ContentVisitor& MyVisitor )
{
   MyVisitor.VisitText(this);
}

void Text::NoWrap(bool bNoWrap)
{
   m_bNoWrap = bNoWrap;
}

bool Text::NoWrap() const
{
   return m_bNoWrap;
}

ReportContent&  Text::SetValue(LPCTSTR str)
{
   m_TheString = str;
   return *this;
}

