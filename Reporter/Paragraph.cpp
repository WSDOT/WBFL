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
#include <Reporter\Paragraph.h>
#include <Reporter\Text.h>
#include <Reporter\Integer.h>
#include <Reporter\UnsignedInteger.h>
#include <Reporter\DateTime.h>
#include <Reporter\LinkTarget.h>
#include <Reporter\Symbol.h>
#include <Reporter\Scalar.h>
#include <System\Checks.h>

using namespace WBFL::Reporter;

Paragraph::Paragraph(const StyleName& rStyleName):
ReportItem(rStyleName)
{
}

Paragraph::Paragraph(const Paragraph& rParagraph):
ReportItem(rParagraph)
{
   MakeCopy(rParagraph);
}


Paragraph& Paragraph::operator = (const Paragraph& rParagraph)
{
   if(this != &rParagraph)
   {
      ReportItem::operator=(rParagraph);
      MakeCopy(rParagraph);
   }

   return *this;
}

Paragraph& Paragraph::operator << (const ReportContent& rContent )
{
   // create a clone and set its parent
   std::shared_ptr<ReportContent> rcp( rContent.CreateClone() );
   rcp->SetParent(this);
   m_ContentVec.push_back(rcp);
   return *this;
}

Paragraph& Paragraph::operator << (ReportContent* pContent )
{
   PRECONDITION_NOT_NULL(pContent);
   std::shared_ptr<ReportContent> pc(pContent);
   pc->SetParent(this);
   m_ContentVec.push_back( pc );
   return *this;
}

Paragraph& Paragraph::operator << (std::shared_ptr<ReportContent>& pContent)
{
   m_ContentVec.emplace_back(pContent);
   return *this;
}

Paragraph& Paragraph::operator << (const std::_tstring& str)
{
   std::shared_ptr<ReportContent> rcp( std::make_shared<Text>(str) );
   rcp->SetParent(this);
   m_ContentVec.push_back( rcp );
   return *this;
}

Paragraph& Paragraph::operator << (LPCTSTR str)
{
   std::shared_ptr<ReportContent> rcp(std::make_shared<Text>(str) );
   rcp->SetParent(this);
   m_ContentVec.push_back( rcp );
   return *this;
}

Paragraph& Paragraph::operator<< (Int8 value)
{
   std::shared_ptr<ReportContent> rcp(std::make_shared<Text>(std::_tstring(1,value)));
   rcp->SetParent(this);
   m_ContentVec.push_back( rcp );
   return *this;
}

Paragraph& Paragraph::operator<< (Int16 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<Integer>( (Int64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Int32 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<Integer>( (Int64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Int64 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<Integer>( (Int64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Uint8 value)
{
   std::shared_ptr<ReportContent> p_rc(std::make_shared<UnsignedInteger>( (Uint64)value ));
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Uint16 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<UnsignedInteger>( (Uint64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Uint32 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<UnsignedInteger>( (Uint64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Uint64 value)
{
   std::shared_ptr<ReportContent> p_rc( std::make_shared<UnsignedInteger>( (Uint64)value ) );
   p_rc->SetParent( this );
   m_ContentVec.push_back( p_rc );
   return *this;
}

Paragraph& Paragraph::operator<< (Float32 value)
{
   std::shared_ptr<ReportContent> rcp( std::make_shared<Scalar>( (Float64)value ) );
   rcp->SetParent(this);
   m_ContentVec.push_back( rcp );
   return *this;
}

Paragraph& Paragraph::operator<< (Float64 value)
{
   std::shared_ptr<ReportContent> rcp( std::make_shared<Scalar>( (Float64)value ));
   rcp->SetParent(this);
   m_ContentVec.push_back( rcp );
   return *this;
}

Paragraph& Paragraph::InsertContent(IndexType location,ReportContent* pContent)
{
   PRECONDITION_NOT_NULL(pContent);
   std::shared_ptr<ReportContent> pc(pContent); // owns the content even if the location is wrong
   PRECONDITION(location <= m_ContentVec.size());
   pc->SetParent(this);
   m_ContentVec.insert(m_ContentVec.begin()+location,pc);
   return *this;
}

//======================== OPERATIONS =======================================

void Paragraph::Accept( ParagraphVisitor& MyVisitor )
{
   MyVisitor.VisitParagraph(this);
}

Paragraph* Paragraph::CreateClone() const
{
   std::unique_ptr<Paragraph> tmp( std::make_unique<Paragraph>() );
   *tmp = *this;
   return tmp.release();
}


void Paragraph::MakeCopy( const Paragraph& rParagraph) 
{
   m_Name = rParagraph.m_Name;

   m_ContentVec.clear();

   // Clone the paragraph's content.... both paragraphs can't own, and later try to delete, the same content
   for (auto rc : rParagraph.m_ContentVec)
   {
      std::shared_ptr<ReportContent> clone(rc->CreateClone());
      clone->ClearParent();
      clone->SetParent(this);
      m_ContentVec.push_back(clone);
   }
}

//======================== ACCESS     =======================================
LPCTSTR Paragraph::GetName() const
{
   if (!m_Name.empty())
      return m_Name.c_str();
   else
      return nullptr;
}

void Paragraph::SetName(LPCTSTR name)
{
   m_Name.assign( name ? name : _T("") );
}


Paragraph::ConstParagraphContentIterator Paragraph::ConstBegin()
{
   return m_ContentVec.begin();
}

Paragraph::ConstParagraphContentIterator Paragraph::ConstEnd()
{
   return m_ContentVec.end();
}

Paragraph::ParagraphContentIterator Paragraph::Begin()
{
   return m_ContentVec.begin();
}

Paragraph::ParagraphContentIterator Paragraph::End()
{
   return m_ContentVec.end();
}

Paragraph& Paragraph::operator<<(std::unique_ptr<ReportContent> pItem)
{
   return *this << pItem.release();
}
