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

#include <string>
#include <Reporter\ReporterExp.h>
#include <Reporter\ReportContent.h>
#include <Reporter\ContentVisitor.h>

namespace WBFL::Reporter
{

/// Creates a new foreground color object
#define color(a)  new WBFL::Reporter::TextColor(WBFL::Reporter::Style::a)

/// A class to change the color of the report content stream.
///
/// This class is derived from ReportContent and is to be used for manipulating the foreground color of the current report content stream.
class REPORTERCLASS TextColor : public ReportContent
{
public:
   TextColor(
      Style::FontColor MyColor ///< The color specification
   );

   /// Creates a clone
   ReportContent* CreateClone() const;

   /// Accepts a visitor and calls VisitTextColor(this)
   void Accept( ContentVisitor& MyVisitor );

   /// Get the color
   Style::FontColor GetFontColor() const;

   /// Set the color
   void SetFontColor(Style::FontColor MyColor);

private:
   Style::FontColor m_Color;

   TextColor() = delete;
};

} // namespace WBFL::Reporter

