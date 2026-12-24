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
#include <System\NumericFormatTool.h>
#include <string>

namespace WBFL::Reporter
{

/// The format of the numbers in report content
class REPORTERCLASS NumberFormat
{
public:
   using FormatType = WBFL::System::NumericFormatTool::Format;

   /// Sets the output format
   void SetFormat(FormatType format) { m_Format = format; }

   /// Returns the output format
   FormatType GetFormat() const { return m_Format; }

   /// Sets the output precision
   void SetPrecision(Uint16 precision) { m_Precision = precision; }

   /// Returns the output precision
   Uint16 GetPrecision() const { return m_Precision; }

   /// Sets the width of the output
   void SetWidth(Uint16 width) { m_Width = width; }

   /// Returns the width of the output
   Uint16 GetWidth() const { return m_Width; }

protected:
   // only for report content to derive from
   NumberFormat() = default;
   ~NumberFormat() = default;

   /// Returns the text of a number
   std::_tstring FormatNumber(Float64 value) const;

private:
   FormatType m_Format = FormatType::Automatic;
   Uint16 m_Precision = 0;
   Uint16 m_Width = 0;
};

} // namespace WBFL::Reporter
