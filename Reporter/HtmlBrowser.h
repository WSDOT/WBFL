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

#include <Reporter\HtmlHelper.h>
#include <Reporter\Style.h>
#include <ostream>

namespace WBFL::Reporter
{

class Equation;
class ContentVisitor;

/// The HTML that is different for each browser. This class writes HTML that works in any browser; a derived class
/// overrides what its browser does better.
class HtmlBrowser
{
public:
   static const HtmlBrowser& Get(HtmlHelper::BrowserType type);

   virtual ~HtmlBrowser() = default;

   /// Returns the attribute of a table that makes its outside border
   virtual std::_tstring GetTableBorder(Style::BorderStyle style, Uint16 pixels) const;

   /// Starts the caption of a table with the element name of its style
   virtual void WriteCaptionStart(std::_tostream& os, const std::_tstring& elementName) const;
   virtual void WriteCaptionEnd(std::_tostream& os) const;

   /// Writes an equation. The visitor writes the image if the browser can't show LaTeX.
   virtual void WriteEquation(std::_tostream& os, const Equation& equation, ContentVisitor& visitor) const;

   /// Writes the scripts and styles that go at the end of the head of the report
   virtual void WriteHeadScripts(std::_tostream& /*os*/) const {}

   /// Writes the scripts that go after the body of the report
   virtual void WriteBodyScripts(std::_tostream& /*os*/) const {}
};

} // namespace WBFL::Reporter
