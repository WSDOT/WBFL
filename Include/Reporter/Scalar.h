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
#include <Reporter\NumberFormat.h>
#include <string>

namespace WBFL::Reporter
{

/// Report content for a scalar.
class REPORTERCLASS Scalar : public ReportContent, public NumberFormat
{
public:
   Scalar();
   Scalar(Float64 value);

   /// Accepts a visitor and calls VisitScalar(this)
   virtual void Accept( ContentVisitor& rVisitor ) override;

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;
 

   /// Sets the zero-tolerance value.
   ///
   /// Any value with absolute value of less than this tolerance will be returned through GetValue as zero and AsString will also return a zero value.
   void SetTolerance(Float64 tol);

   /// Returns the zero-tolerance.
   Float64 GetTolerance() const;

   /// Returns the value
   Float64 GetValue() const;
   
   /// Sets the value to be reported and returns a reference to this
   virtual ReportContent& SetValue(Float64 v);

   /// Returns the value formatted as a string
   virtual std::_tstring AsString() const;

protected:
   Float64 m_Value = 0.0;
   Float64 m_Tolerance = 0.0; ///< Absolute values less than this are taken as zero

};

} // namespace WBFL::Reporter

