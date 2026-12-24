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

#include <Reporter\ReporterLib.h>
#include <Reporter\FormattedLengthUnitValue.h>
#include <Reporter\ContentVisitor.h>

using namespace WBFL::Reporter;

ReportContent* FormattedLengthUnitValue::CreateClone() const
{
   return new FormattedLengthUnitValue( *this );
}

std::_tstring FormattedLengthUnitValue::AsString() const
{
   if (!m_bEnglish)
      return LengthUnitValue::AsString();

   const std::_tstring str = AsString(GetFeetInches());
   return m_bFractionOnly ? str : LengthUnitValue::AsString() + _T(" (") + str + _T(")");
}

FormattedLengthUnitValue::FeetInches FormattedLengthUnitValue::GetFeetInches() const
{
   Float64 value = WBFL::Units::ConvertFromSysUnits(GetValue(), WBFL::Units::Measure::Feet);
   if (IsZero(value, GetZeroTolerance()))
      value = 0.;

   FeetInches length;
   length.bNegative = value < 0;
   value = fabs(value);

   length.feet = int(value);
   value = 12*(value - length.feet); // inches

   length.inches = int(value);
   value -= length.inches; // fraction of an inch

   // A length this close to a fraction is that fraction (3" can be stored as 2.9999999"). 0.01 mm, as for slab offsets.
   static const Float64 tolerance = WBFL::Units::ConvertFromSysUnits(1.0e-5, WBFL::Units::Measure::Inch);

   // the length is positive here, so up and down apply to its size, whatever its sign
   length.denominator = m_Denominator;
   switch (m_Rounding)
   {
   case RoundUp:   length.numerator = int(std::ceil((value - tolerance)*m_Denominator)); break;
   case RoundDown: length.numerator = int(std::floor((value + tolerance)*m_Denominator)); break;
   default:        length.numerator = int(::RoundOff(value*m_Denominator, 1)); break;
   } // coverage: the compiler puts nothing that runs here

   while (length.numerator % 2 == 0 && length.denominator % 2 == 0)
   {
      length.numerator /= 2;
      length.denominator /= 2;
   }

   if (length.numerator == length.denominator)
   {
      length.inches++;
      length.numerator = 0;
   }

   if (length.inches == 12)
   {
      length.feet++;
      length.inches = 0;
   }

   return length;
}

std::_tstring FormattedLengthUnitValue::AsString(const FeetInches& length)
{
   const bool bZero = (length.feet == 0 && length.inches == 0 && length.numerator == 0);

   std::_tostringstream os;
   if (length.bNegative && !bZero)
      os << _T("-");

   if (length.feet != 0)
      os << length.feet << _T("'-");

   // a fraction without feet and whole inches doesn't have a leading zero
   if (length.feet != 0 || length.inches != 0 || length.numerator == 0)
      os << length.inches;

   if (length.numerator != 0)
      os << _T("^") << length.numerator << _T("_/_") << length.denominator << _T("^");

   os << _T("\"");
   return os.str();
}

