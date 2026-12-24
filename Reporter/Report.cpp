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
#include <Reporter\Report.h>        // class implementation
#include <Reporter\PageLayout.h>

using namespace WBFL::Reporter;

Report::Report(const std::_tstring& rReportName):
LayoutItem(_T("Default"), PageLayout())
{
   m_ReportName = rReportName;
}

Report::Report(const std::_tstring& rReportName,
                     const StyleName& rStyleName,
                     const PageLayout& rLayout):
LayoutItem(rStyleName, rLayout)
{
   m_ReportName = rReportName;
}

Report& Report::operator<<(Chapter* pChapter)
{
   PRECONDITION_NOT_NULL(pChapter);
   std::shared_ptr<Chapter> pc ( pChapter );
   pc->SetParent( this );
   m_ChapterVec.push_back( pc );
   return *this;
}

void Report::InsertChapterAt(IndexType location, Chapter* pChapter)
{
   PRECONDITION_NOT_NULL(pChapter);
   std::shared_ptr<Chapter> pc( pChapter ); // owns the chapter even if the location is wrong
   PRECONDITION(location <= m_ChapterVec.size());
   pc->SetParent( this );
   m_ChapterVec.insert(m_ChapterVec.begin() + location, pc);
}

IndexType Report::GetChapterCount() const
{
   return m_ChapterVec.size();
}

void Report::Accept( ReportVisitor& MyVisitor )
{
   MyVisitor.VisitReport(this);
}

Report::ConstChapterListIterator Report::ConstBegin()
{
   return m_ChapterVec.begin();
}

Report::ConstChapterListIterator Report::ConstEnd()
{
   return m_ChapterVec.end();
}

Report::ChapterListIterator Report::Begin()
{
   return m_ChapterVec.begin();
}

Report::ChapterListIterator Report::End()
{
   return m_ChapterVec.end();
}

Report& Report::operator<<(std::unique_ptr<Chapter> pItem)
{
   return *this << pItem.release();
}
