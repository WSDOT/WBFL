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
#include <System\SectionValue.h>
#include <Reporter\NumberFormat.h>

namespace WBFL::Reporter
{

class WBFL::System::SectionValue;

/// Report content for scalar section values.
class REPORTERCLASS SectionScalar : public ReportContent, public NumberFormat
{
public:
   SectionScalar() = default;
   SectionScalar(const WBFL::System::SectionValue& scalar);

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;

   /// Accept a visitor and calls VisitSectionScalar(this)
   virtual void Accept( ContentVisitor& rVisitor ) override;

   /// Returns if the section value has two different values
   bool IsDualValued() const;

   /// Returns the report content as a string.
   std::_tstring AsString
   (
      int idx ///< Section value index (use 0 for the left value and 1 for the right value)
   ) const;

   /// Assigns a section value and returns a reference to this
   ReportContent& SetValue(const WBFL::System::SectionValue& value);

   /// Returns the section value
   const WBFL::System::SectionValue& GetValue() const;

   /// Returns the left section value
   Float64 GetLeftValue() const;

   /// Returns the right section value
   Float64 GetRightValue() const;

private:
   WBFL::System::SectionValue m_Value;

};

} // namespace WBFL::Reporter

