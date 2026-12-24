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

/// Creates a new background color object
#define bgcolor(a)  new WBFL::Reporter::BackgroundColor(WBFL::Reporter::Style::a)

/// A class to change the background color of the report content stream.
///
/// This class is derived from ReportContent and is to be used for manipulating the background color of the current report content stream.
class REPORTERCLASS BackgroundColor : public ReportContent
{
public:
   BackgroundColor(
      Style::FontColor MyColor ///< Color specification
   );

   /// Creates a clone of this object
   ReportContent* CreateClone() const;

   /// Accepts a report content visitor and calls VisitBackgroundColor(this)
   void Accept( ContentVisitor& MyVisitor );

   /// Get the color
   Style::FontColor GetColor() const;

   /// Set the color
   void SetColor(Style::FontColor MyColor);

private:
   Style::FontColor m_Color;

   BackgroundColor() = delete;
};

} // namespace WBFL::Reporter

