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
#include <Reporter\FontToggle.h>

using namespace WBFL::Reporter;

FontToggle::FontToggle(Style::FontModifier MyFm, StateType MyState):
ReportContent()
{
   CHECK(MyFm!=Style::FMSIZE);

   m_FontModifier = MyFm;
   m_State        = MyState;
}

ReportContent* FontToggle::CreateClone() const 
{ 
   return new FontToggle(*this); 
}

void FontToggle::Accept( ContentVisitor& MyVisitor )
{
   MyVisitor.VisitFontToggle(this);
}

Style::FontModifier FontToggle::GetFontModifier()
{
   return m_FontModifier;
}

void FontToggle::SetFontModifier(Style::FontModifier MyFont)
{
   m_FontModifier = MyFont;
}

FontToggle::StateType FontToggle::GetState()
{
   return m_State;
}

void FontToggle::SetState(FontToggle::StateType MyState)
{
   m_State = MyState;
}
