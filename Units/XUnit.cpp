///////////////////////////////////////////////////////////////////////
// Units - Unit conversion and system unit management service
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

#include <Units\UnitsLib.h>
#include <Units\XUnit.h>


using namespace WBFL::Units;

std::_tstring XUnit::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::BadStationFormat)       return _T("The text isn't a station");
   if (reason == Reason::DimensionMismatch)      return _T("The units of measure have different dimensions");
   if (reason == Reason::UnitTypeAlreadyDefined) return _T("A unit type with this name is already defined");
   if (reason == Reason::UnitTypeNotFound)       return _T("There is no unit type with this name");
   if (reason == Reason::UnitAlreadyDefined)     return _T("A unit of measure with this tag is already defined in the unit type");
   if (reason == Reason::UnitNotFound)           return _T("There is no unit of measure with this tag in the unit type");

   return XBaseT::GetReasonText();
}
