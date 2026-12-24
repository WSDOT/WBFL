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
#include <Reporter\Scalar.h>
#include <System\NumericFormatTool.h>
#include <string>

namespace WBFL::Reporter
{

/// Report content for a percentage value.
class REPORTERCLASS Percentage : public Scalar
{
public:
   Percentage() = default;

   Percentage(Float64 value);

   /// Accepts a visitor and calls VisitPercentage(this)
   virtual void Accept( ContentVisitor& rVisitor ) override;

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;

   /// Returns the value as a text string
   ///
   /// The value is multiplied by 100 and "%" is appended to the string
   virtual std::_tstring AsString() const override;
};

} // namespace WBFL::Reporter
