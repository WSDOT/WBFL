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
#include <Reporter\ReportLayoutItem.h>
#include <Reporter\PageLayout.h>
#include <System\Checks.h>

rptReportLayoutItem::rptReportLayoutItem(const rptStyleName& rStyleName, const rptPageLayout& rLayout) :
   rptReportItem(rStyleName),
   m_pPageLayout(std::make_unique<rptPageLayout>(rLayout))
{
}

rptReportLayoutItem::rptReportLayoutItem(const rptReportLayoutItem& rOther) :
   rptReportItem(rOther),
   m_pPageLayout(rOther.m_pPageLayout ? std::make_unique<rptPageLayout>(*rOther.m_pPageLayout) : nullptr)
{
}

rptReportLayoutItem::rptReportLayoutItem() = default;
rptReportLayoutItem::~rptReportLayoutItem() = default;

rptReportLayoutItem& rptReportLayoutItem::operator=(const rptReportLayoutItem& rOther)
{
   if (this != &rOther)
   {
      rptReportItem::operator=(rOther);
      m_pPageLayout = rOther.m_pPageLayout ? std::make_unique<rptPageLayout>(*rOther.m_pPageLayout) : nullptr;
   }
   return *this;
}

void rptReportLayoutItem::SetPageLayout(const rptPageLayout& rPageLayout)
{
   m_pPageLayout = std::make_unique<rptPageLayout>(rPageLayout);
}

rptPageLayout* rptReportLayoutItem::GetPageLayout()
{
   if (m_pPageLayout)
      return m_pPageLayout.get();

   // no PageLayout locally - ask parent.
   auto* parent = dynamic_cast<rptReportLayoutItem*>(GetpParent());
   PRECONDITIONX(parent, _T("Child must have parent of type ReportLayoutItem to get PageLayout"));
   return parent->GetPageLayout();
}
