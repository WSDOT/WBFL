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

#if !defined INCLUDED_REPORTER_REPORTCONTENT_H_
#define INCLUDED_REPORTER_REPORTCONTENT_H_

#pragma once

#include <Reporter\ReporterExp.h>
#include <Reporter\ReportItem.h>

namespace WBFL::Reporter
{

class REPORTERCLASS ContentVisitor;

/// This abstract class represents the content of a report. 
///
/// This class is an abstract base class representing the low-level content that makes up a report (e.g., strings, paragraphs, font control, numbers...)
class REPORTERCLASS ReportContent : public ReportItem
{
public:
   ReportContent() = default;
   /// The copy has the hyperlink of rOther, but not its parent and style
   ReportContent(const ReportContent& rOther);

   ReportContent& operator=(const ReportContent& rOther) = default;

   /// Returns true if this report content a hyperlink
   bool IsHyperLink() const;

   /// Returns the hyperlink target
   const std::_tstring& GetHyperTarget() const;

   /// Makes this report content a hyperlink and point it to HyperTarget
   void SetHyperLink(const std::_tstring& HyperTarget);

   /// Accepts a visitor and calls the visitor's function for this type of content
   virtual void Accept( ContentVisitor& MyVisitor ) = 0;

   /// Creates a clone
   virtual ReportContent* CreateClone() const = 0;
 
private:
   std::optional<std::_tstring> m_HyperTarget; // the target name if the content is a hyperlink

};


} // namespace WBFL::Reporter
#endif // INCLUDED_REPORTER_REPORTCONTENT_H_
