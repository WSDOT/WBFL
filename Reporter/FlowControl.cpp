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
#include <Reporter\FlowControl.h>

using namespace WBFL::Reporter;

std::shared_ptr<ReportContent> LineBreakFactory::ms_NewLine = std::make_shared<FlowControl>(FlowControl::NEW_LINE);

FlowControl::FlowControl(FlowModifier ModifierType, Uint16 nRepeat) :
ReportContent()
{
   m_ModifierType = ModifierType;
   m_nRepeat      = nRepeat;
}

ReportContent* FlowControl::CreateClone() const
{ 
   return new FlowControl(*this); 
}

LineBreakFactory::operator std::shared_ptr<ReportContent>&()
{
   return LineBreakFactory::ms_NewLine;
}

PageBreakFactory::operator ReportContent*()
{
   return new FlowControl(FlowControl::NEW_PAGE);
}

HardTabFactory::operator ReportContent*()
{
   return new FlowControl(FlowControl::TAB);
}
