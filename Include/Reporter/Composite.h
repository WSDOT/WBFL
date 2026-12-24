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

#pragma once

#include <Reporter\ReporterExp.h>
#include <Reporter\ReportContent.h>
#include <Reporter\ContentVisitor.h>
#include <string>

namespace WBFL::Reporter
{

class REPORTERCLASS ContentVisitor;

/// Composite collection of report content
class REPORTERCLASS Composite : public ReportContent
{
public:
   using ContentVec = std::vector<std::shared_ptr<ReportContent>>;
   using ContentIterator = ContentVec::iterator;
   using ConstContentIterator = ContentVec::const_iterator;

   Composite() = default;

   /// constructor that takes count ReportContent* arguments
   ///
   /// Example 
   ///
   ///     *pPara << new Composite(3,color(Blue), new Text(_T("Some Blue Text")), color(Black)) << rptNewLine;
   Composite(int count, ...);

   Composite(const Composite& rRcComposite);


   Composite& operator=(const Composite& rRcComposite);

   /// Creates a clone
   ReportContent* CreateClone() const;

   /// Accepts a visitor and calls VisitComposite(this)
   virtual void Accept( ContentVisitor& MyVisitor ) override;

   /// Appends report content. The content object is cloned on insertion.
   virtual void AddContent(const ReportContent& rContent);

   // Appends report content. Takes ownership of the content and will delete it when it is no longer used.
   virtual void AddContent(ReportContent* PContent);

   virtual void AddContent(std::shared_ptr<ReportContent>& pContent);

   /// Returns true if the composite is empty
   bool Empty();

   /// Returns the number of items in the composite
   size_t Count();

   /// Clears the contents of the composite, deleting stored objects
   void ClearContents();

   /// Return STL iterator to const report content contained inside of this composite pointing to beginning.
   ConstContentIterator ConstBegin() const;
   
   /// Return STL iterator to const report content contained inside of this composite pointing to ending.
   ConstContentIterator ConstEnd() const;
   
   /// Return STL iterator to report content contained inside of this composite pointing to beginning.
   ContentIterator Begin();
   
   /// Return STL iterator to report content contained inside of this composite pointing to ending.
   ContentIterator End();

protected:
   /// Copies the content from rRcComposite to this paragraph
   void MakeCopy(const Composite& rRcComposite);

private:
   //------------------------------------------------------------------------
   // Vector of report content.
   // This vector is responsible for deleting what the
   // ReportContent pointers pointed to. 
   ContentVec     m_ContentVec;
};

} // namespace WBFL::Reporter

