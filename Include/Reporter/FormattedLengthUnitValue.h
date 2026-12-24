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
#include <Reporter\UnitValueT.h>

namespace WBFL::Reporter
{

/// Unit value formating class that reports length values as feet, inches and fractions e.g. 125.27083333 ft = 125'-3 1/4".
class REPORTERCLASS FormattedLengthUnitValue : public LengthUnitValue
{
public:
   /// Specifies how values are rounded to a fraction of an inch. A value within 0.01 mm of a fraction is that fraction.
   /// Rounding up and down apply to the size of the length: -2.3" to 1/8" is -2 3/8" rounded up and -2 1/4" rounded down.
   enum Rounding
   {
      RoundOff, ///< rounds to the nearest value
      RoundUp,  ///< rounds up
      RoundDown ///< rounds down
   };

   FormattedLengthUnitValue(Float64 value,               ///< unit value in system units
                                 const WBFL::Units::Length* pUnitOfMeasure, ///< Unit of measure
                                 Float64 zeroTolerance,  ///< tolerance for zeroness
                                 bool bShowUnitTag, ///< Indicates if the unit tag is shown
                                 bool bEnglish,               ///< true if this is an english unit (if not, just use base class formatting)
                                 Uint16 fraPrecision,         ///< precision of fraction (denominator for fraction of an inch, e.g. use 8 for a precision of 1/8")
                                 bool bFractionOnly, ///< if true, reports the number as a fraction only
                                 Rounding rounding ///< indicates how the value is to be rounded to the specified precision
                                 ) :  
   LengthUnitValue( value, pUnitOfMeasure, zeroTolerance, bShowUnitTag )
   {
      m_bEnglish = bEnglish;
      m_Denominator = fraPrecision;
      m_bFractionOnly = bFractionOnly;
      m_Rounding = rounding;
   }

   FormattedLengthUnitValue(  const WBFL::Units::Length* pUnitOfMeasure, ///< Unit of measure
                                 Float64 zeroTolerance,  ///< tolerance for zeroness
                                 bool bShowUnitTag, ///< Indicates if the unit tag is shown
                                 bool bEnglish,///< true if this is an english unit (if not, just use base class formatting)
                                 Uint16 fraPrecision,  ///< precision of fraction (denominator for fraction of an inch, e.g. use 8 for a precision of 1/8")
                                 bool bFractionOnly,///< if true, reports the number as a fraction only
                                 Rounding rounding///< indicates how the value is to be rounded to the specified precision
                               ) :  
   LengthUnitValue( pUnitOfMeasure, zeroTolerance, bShowUnitTag )
   {
      m_bEnglish = bEnglish;
      m_Denominator = fraPrecision;
      m_bFractionOnly = bFractionOnly;
      m_Rounding = rounding;
   }

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;

   /// Returns the value as a formatted string
   virtual std::_tstring AsString() const override;

private:
   /// A length in feet, inches and a fraction of an inch, all positive
   struct FeetInches
   {
      bool bNegative;
      int feet;
      int inches;
      int numerator;
      int denominator;
   };

   /// Rounds the value to the fraction of an inch
   FeetInches GetFeetInches() const;

   /// Returns text such as 1'-2 1/4", with ^ and _ around the parts of the fraction for HtmlUnitTagFormat
   static std::_tstring AsString(const FeetInches& length);

   bool m_bEnglish;
   Uint16 m_Denominator;
   bool m_bFractionOnly; // if true and if m_bEnglish is true, show only the fraction equivalent
   Rounding m_Rounding;
};

} // namespace WBFL::Reporter
