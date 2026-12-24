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
#include <Reporter\Composite.h>
#include <string.h>

using namespace WBFL::Reporter;

Composite::Composite(int count, ...)
{
   va_list args;
   va_start(args, count);
   for (int i = 0; i < count; i++)
   {
      ReportContent* pRptContent = va_arg(args, ReportContent*);
      AddContent(pRptContent);
   }
   va_end(args);
}

Composite::Composite(const Composite& rRcComposite) :
   ReportContent(rRcComposite)
{
   MakeCopy(rRcComposite);

}

Composite::ConstContentIterator Composite::ConstBegin() const
{
   return m_ContentVec.cbegin();
}

Composite::ConstContentIterator Composite::ConstEnd() const
{
   return m_ContentVec.cend();
}

Composite::ContentIterator Composite::Begin()
{
   return m_ContentVec.begin();
}

Composite::ContentIterator Composite::End()
{
   return m_ContentVec.end();
}

Composite& Composite::operator=(const Composite& rRcComposite)
{
   if (this != &rRcComposite)
   {
      ReportContent::operator=(rRcComposite);
      MakeCopy(rRcComposite);
   }
   return *this;
} // operator =


ReportContent* Composite::CreateClone() const 
{ 
   return new Composite(*this); 
}

void Composite::Accept( ContentVisitor& MyVisitor )
{
   MyVisitor.VisitComposite(this);
}

void Composite::AddContent(const ReportContent & rContent)
{
   m_ContentVec.emplace_back(rContent.CreateClone());
}

void Composite::AddContent(ReportContent * pContent)
{
   m_ContentVec.emplace_back(pContent);
}

void Composite::AddContent(std::shared_ptr<ReportContent>& pContent)
{
   m_ContentVec.emplace_back(pContent);
}

bool Composite::Empty()
{
   return m_ContentVec.empty();
}

size_t Composite::Count()
{
   return m_ContentVec.size();
}

void Composite::ClearContents()
{
   m_ContentVec.clear();
}

void Composite::MakeCopy(const Composite& rRcComposite)
{
   // deep copy
   m_ContentVec.clear();

   ConstContentIterator it = rRcComposite.ConstBegin();
   auto end = rRcComposite.ConstEnd();
   while (it != end)
   {
      AddContent(**it);
      it++;
   }
}

