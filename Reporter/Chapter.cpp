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
#include <Reporter\Chapter.h>
#include <System\Checks.h>

using namespace WBFL::Reporter;

/****************************************************************************
CLASS
   Chapter
****************************************************************************/


////////////////////////// PUBLIC     ///////////////////////////////////////

//======================== LIFECYCLE  =======================================


Chapter::Chapter() :
m_Name( _T("") ),
m_bEjectPageBefore(false)
{}

Chapter::Chapter(const std::_tstring& name) :
m_Name( name ),
m_bEjectPageBefore(false)
{}


Chapter::Chapter(const std::_tstring& name,const StyleName& rStyleName, 
                       const PageLayout& rLayout):
LayoutItem(rStyleName, rLayout),
m_Name( name ),
m_bEjectPageBefore(false)
{
}

Chapter& Chapter::operator << (const Paragraph& rParagraph )
{
   Insert( rParagraph );
   return *this;
}


Chapter& Chapter::operator << (Paragraph* pParagraph )
{
   Insert( pParagraph );
   return *this;
}

void Chapter::Insert(const Paragraph& rPara)
{
   Insert( rPara.CreateClone() );
}

void Chapter::Insert(Paragraph* pPara)
{
   PRECONDITION_NOT_NULL(pPara);
   std::shared_ptr<Paragraph> pp(pPara);
   pp->SetParent( this );
   m_ParagraphVec.push_back( pp );
}

void Chapter::Accept( ChapterVisitor& MyVisitor )
{
   MyVisitor.VisitChapter(this);
}

bool Chapter::GetEjectPageBreakBefore() const
{
   return m_bEjectPageBefore;
}

void Chapter::SetEjectPageBreakBefore(bool doBreak)
{
   m_bEjectPageBefore = doBreak;
}

Chapter::ConstChapterParagraphIterator Chapter::ConstBegin() const
{
   return m_ParagraphVec.begin();
}

Chapter::ConstChapterParagraphIterator Chapter::ConstEnd() const
{
   return m_ParagraphVec.end();
}

Chapter::ChapterParagraphIterator Chapter::Begin()
{
   return m_ParagraphVec.begin();
}

Chapter::ChapterParagraphIterator Chapter::End()
{
   return m_ParagraphVec.end();
}

LPCTSTR Chapter::GetName() const
{
   if (!m_Name.empty())
      return m_Name.c_str();
   else
      return nullptr;
}

void Chapter::SetName(LPCTSTR name)
{
   m_Name.assign( name ? name : _T("") );
}

Chapter::Chapter(const Chapter& rOther):
LayoutItem(rOther)
{
   m_ParagraphVec.clear();

   for(const auto para : rOther.m_ParagraphVec)
   {
      Insert( *para );
      // Using the reference version of Insert because we want a clone
      // to be made.  We can't own the same paragraph as rOther
   }

   m_Name = rOther.m_Name;
   m_bEjectPageBefore = rOther.m_bEjectPageBefore;
}

Chapter& Chapter::operator<<(std::unique_ptr<Paragraph> pItem)
{
   return *this << pItem.release();
}
