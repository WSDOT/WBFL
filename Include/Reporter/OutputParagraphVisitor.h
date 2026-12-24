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

#include <ostream>
#include <Reporter\ReporterExp.h>
#include <Reporter\ParagraphVisitor.h>
#include <Reporter\Heading.h>
#include <Reporter\Paragraph.h>

namespace WBFL::Reporter
{

/// A abstract paragraph visitor specialized to render content to an output stream
class REPORTERCLASS OutputParagraphVisitor : public ParagraphVisitor
{
public:
   /// Constructor
   OutputParagraphVisitor(
      std::_tostream* pMyOstream ///< output stream to receive the paragraph data
   )
   {
      m_pOstream = pMyOstream;
   }


   /// Visits a paragraph
   virtual void VisitParagraph(Paragraph* pParagraph) = 0;

   /// visit a heading
   virtual void VisitHeading(Heading* pHeading) = 0;

protected:
   std::_tostream* m_pOstream;

private:
   OutputParagraphVisitor() = delete;
   OutputParagraphVisitor(const OutputParagraphVisitor&) = delete;
   OutputParagraphVisitor& operator=(const OutputParagraphVisitor&) = delete;

};

} // namespace WBFL::Reporter

