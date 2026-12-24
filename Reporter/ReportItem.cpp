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
#include <Reporter\ReportItem.h>
#include <System\Checks.h>

using namespace WBFL::Reporter;

void ReportItem::SetParent( ReportItem* pParent)
{
   CHECKX(m_pParent==nullptr,_T("Bad style to set parent while another exists"));
   CHECKX(pParent,_T("Don't set parent to null pointer - use Clear instead"));
   m_pParent = pParent;
}

ReportItem::ReportItem(const StyleName& rStyleName) :
   m_StyleName(rStyleName)
{
}

void ReportItem::SetStyleName(const StyleName& rStyleName)
{
   m_StyleName = rStyleName;
}

void ReportItem::ClearStyle()
{
   m_StyleName.reset();
}

StyleName ReportItem::GetStyleName() const
{
   if (m_StyleName)
      return *m_StyleName;

   // no style locally - ask parent.
   PRECONDITIONX(m_pParent, _T("Child must have parent to get style"));
   return m_pParent->GetStyleName();
}
