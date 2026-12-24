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

namespace WBFL::Reporter
{

class REPORTERCLASS Table;
class REPORTERCLASS Text;
class REPORTERCLASS TextLiteral;
class REPORTERCLASS FlowControl;
class REPORTERCLASS Integer;
class REPORTERCLASS UnsignedInteger;
class REPORTERCLASS FontToggle;
class REPORTERCLASS TextColor;
class REPORTERCLASS BackgroundColor;
class REPORTERCLASS Paragraph;
class REPORTERCLASS DateTime;
class REPORTERCLASS LinkTarget;
class REPORTERCLASS Image;
class REPORTERCLASS Equation;
class REPORTERCLASS Symbol;
class REPORTERCLASS Scalar;
class REPORTERCLASS Percentage;
class REPORTERCLASS UnitTag;
class REPORTERCLASS UnitValue;
class REPORTERCLASS SectionUnitValue;
class REPORTERCLASS SectionScalar;
class REPORTERCLASS Station;
class REPORTERCLASS Composite;

/// Abstract class to visit all ReportContent objects in a report. 
class REPORTERCLASS ContentVisitor
{
public:
   ContentVisitor() = default;

   virtual ~ContentVisitor() = default;

   virtual void VisitTable(Table*) = 0;
   virtual void VisitText(Text*) = 0;
   virtual void VisitTextLiteral(TextLiteral*) = 0;
   virtual void VisitInteger(Integer*) = 0;
   virtual void VisitUnsignedInteger(UnsignedInteger*) = 0;
   virtual void VisitFlowControl(FlowControl*) = 0;
   virtual void VisitFontToggle(FontToggle*) = 0;
   virtual void VisitTextColor(TextColor*) = 0;
   virtual void VisitBackgroundColor(BackgroundColor*) = 0;
   virtual void VisitDateTime(DateTime*) = 0;
   virtual void VisitLinkTarget(LinkTarget*) = 0;
   virtual void VisitImage(Image*) = 0;
   virtual void VisitEquation(Equation*) = 0;
   virtual void VisitSymbol(Symbol*) = 0;
   virtual void VisitScalar(Scalar*) = 0;
   virtual void VisitPercentage(Percentage*) = 0;
   virtual void VisitUnitTag(UnitTag*) = 0;
   virtual void VisitUnitValue(UnitValue*) = 0;
   virtual void VisitSectionUnitValue(SectionUnitValue*) = 0;
   virtual void VisitSectionScalar(SectionScalar*) = 0;
   virtual void VisitStation(Station*) = 0;
   virtual void VisitComposite(Composite*) = 0;

private:
   ContentVisitor(const ContentVisitor&) = delete;
   ContentVisitor& operator=(const ContentVisitor&) = delete;
};

} // namespace WBFL::Reporter

