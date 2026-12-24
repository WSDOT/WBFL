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

#include <memory>
#include <vector>
#include <Reporter\ReporterExp.h>
#include <Reporter\ParagraphVisitor.h>
#include <Reporter\ReportContent.h>

namespace WBFL::Reporter
{

/// A paragraph in a report
///
/// This class defines a paragraph in a report. For the purposes of the Reporter, 
/// a paragraph is merely a collection of report content. A paragraph may also store some
/// style information for its report content. Paragraphs also always define a line break.
class REPORTERCLASS Paragraph : public ReportItem
{
public:

   using ContentVec = std::vector<std::shared_ptr<ReportContent>>;
   using ParagraphContentIterator = ContentVec::iterator;
   using ConstParagraphContentIterator = ContentVec::const_iterator;

   /// Creates an unnamed paragraph that inherits the style of the parent chapter
   Paragraph() = default;

   /// Creates an unnamed paragraph with a named style
   Paragraph( const StyleName& rMyStyle);

   Paragraph(const Paragraph& rParagraph);


   Paragraph& operator=(const Paragraph& rParagraph);

   /// less than operator to keep the stl vector happy.
   bool operator< (const Paragraph&) const {return true;}

   /// == operator to keep the stl vector happy.
   bool operator==(const Paragraph&) const {return true;}

   /// Insertion operator for report content. The report content is cloned on insertion
   virtual Paragraph& operator << (const ReportContent& rContent );

   /// Insertion operator for report content. The paragraph takes ownership of the content and will delete it when it is no longer used.
   virtual Paragraph& operator << (ReportContent* pContent );

   /// Takes ownership from the unique_ptr
   Paragraph& operator<<(std::unique_ptr<ReportContent> pItem);
   
   virtual Paragraph& operator << (std::shared_ptr<ReportContent>& pContent);

   Paragraph& operator << (const std::_tstring& str);
   Paragraph& operator << (LPCTSTR str);
   Paragraph& operator << (Int8 value);
   Paragraph& operator<< (Int16 value);
   Paragraph& operator<< (Int32 value);
   Paragraph& operator<< (Int64 value);
   Paragraph& operator<< (Uint8 value);
   Paragraph& operator<< (Uint16 value);
   Paragraph& operator<< (Uint32 value);
   Paragraph& operator<< (Uint64 value);
   Paragraph& operator<< (Float32 value);
   Paragraph& operator<< (Float64 value);

   /// Inserts content before the content at the specified location in the paragraph, or at the end if location is the number of contents. The paragraph takes ownership of the content and will delete it when it is no longer used.
   Paragraph& InsertContent(
      IndexType location, ///< Index of report content in the paragraph before which the new content will be inserted
      ReportContent* pContent ///< Report content to be inserted into the paragraph
   );

   /// Returns true if the paragraph does not have any content
   bool IsEmpty() const {return m_ContentVec.empty();}

   /// Accepts a pargraph visitor and calls VisitParagraph(this)
   virtual void Accept( ParagraphVisitor& MyVisitor );

   /// Creates a clone
   virtual Paragraph* CreateClone() const;

   /// Returns the paragraph name
   LPCTSTR GetName() const;

   /// Sets the paragraph name
   ///
   /// The paragraph name is used when creating a table of contents
   void SetName(LPCTSTR name);

   /// Return STL iterator to const report content contained inside of paragraph pointing to beginning.
   ConstParagraphContentIterator ConstBegin();

   /// Return STL iterator to const report content contained inside of paragraph pointing to ending.
   ConstParagraphContentIterator ConstEnd();

   /// Return STL iterator to report content contained inside of paragraph pointing to beginning.
   ParagraphContentIterator Begin();

   /// Return STL iterator to report content contained inside of paragraph pointing to ending.
   ParagraphContentIterator End();

protected:
   /// Copies the content from rParagraph to this paragraph
   void MakeCopy(const Paragraph& rParagraph);
   

private:
   // Vector of report content.
   // This vector is responsible for deleting what the
   // ReportContent pointers point to. 
   ContentVec     m_ContentVec;

   std::_tstring m_Name;
};

} // namespace WBFL::Reporter

