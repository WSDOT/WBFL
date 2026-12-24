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
#include <Reporter\ReportingUtils.h>
#include <string>

namespace WBFL::Reporter
{

/// Report Content that changes the flow of a report such as newlines, newpages and tabs.
///
/// The class inherits from report content and its insertion in the report stream signals 
/// a change in the report flow. Currently supported functions are line breaks, page breaks, and tabs.
class REPORTERCLASS FlowControl : public ReportContent
{
public:

   /// types for changing document flow
   enum FlowModifier  
   { 
      NEW_LINE,  ///< Insert a new line
      NEW_PAGE,  ///< Insert a page break
      TAB ///< Insert a tab
   };

   FlowControl(
      FlowModifier ModifierType,  ///< The flow modifier type
      Uint16 nRepeat=1 ///< Number of times to repeat the flow modifier
   );

   /// Returns the modifier type
   FlowModifier GetModifierType() const {return m_ModifierType;}

   /// Returns the repeat count
   Uint16 GetRepeatCount() const {return m_nRepeat;}

   /// Creates a clone
   ReportContent* CreateClone() const;

   /// Accept a visitor and calls VisitFlowControl(this)
   void Accept( ContentVisitor& MyVisitor )
   {
      MyVisitor.VisitFlowControl(this);
   }

protected:

   // GROUP: ACCESS
   // GROUP: INQUIRY

private:
   FlowModifier m_ModifierType;
   Uint16     m_nRepeat;
};

/// Line break factory that creates FlowControl initialized to create a line break
class REPORTERCLASS LineBreakFactory
{
public:
   /// Creates the FlowControl
   operator std::shared_ptr<ReportContent>&();
   static std::shared_ptr<ReportContent>& GetLineBreak() { return LineBreakFactory::ms_NewLine; }

private:
   static std::shared_ptr<ReportContent> ms_NewLine;
};

/// Adds a line break to a report
///
///    *pPara << _T("Some Text") << rptNewLine;
#define rptNewLine WBFL::Reporter::LineBreakFactory()

/// Page break factory that creates FlowControl initialized to create a page break
class REPORTERCLASS PageBreakFactory
{
public:
   /// Creates the FlowControl
   operator ReportContent*();
};

/// Adds a page break to a report
///
///    *pPara << rptNewPage;
#define rptNewPage WBFL::Reporter::PageBreakFactory()

/// Tab factory that creates FlowControl initialized to create a tab
class REPORTERCLASS HardTabFactory
{
public:
   /// Creates the FlowControl
   operator ReportContent*();
};

/// Adds a tab break to a report
///
///    *pPara << rptTab << rptTab << _T("Some Text") << rptNewLine;
#define rptTab WBFL::Reporter::HardTabFactory()

} // namespace WBFL::Reporter

