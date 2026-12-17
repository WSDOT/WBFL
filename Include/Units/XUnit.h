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

#pragma once

#include <Units\UnitsExp.h>
#include <System\Exception.h>

namespace WBFL
{
   namespace Units
   {
      /// Reasons for XUnit. Each is bad data (a units file, a COM client, text typed by a user): a caller's
      /// mistake, such as an index out of range, is a precondition failure instead.
      enum class XUnitReason
      {
         BadStationFormat,        ///< StationFormat::FromString was given text that isn't a station; context: station
         DimensionMismatch,       ///< A conversion between units of different dimensions; context: from, to (the unit tags)
         UnitTypeAlreadyDefined,  ///< DynamicUnitTypeManager::AddUnitType with a name already in use; context: unit type
         UnitTypeNotFound,        ///< A DynamicUnitTypeManager unit type name that hasn't been defined; context: unit type
         UnitAlreadyDefined,      ///< DynamicUnitTypeManager::AddUnit with a tag already in use in the unit type; context: unit type, unit
         UnitNotFound             ///< A DynamicUnitTypeManager unit tag that hasn't been defined in the unit type; context: unit type, unit
      };

      /// A unit of measure, unit type or station can't be used as given.
      class UNITSCLASS XUnit : public WBFL::System::XBaseT<XUnit, XUnitReason>
      {
      public:
         using Reason = XUnitReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};

/// Throws XUnit, e.g. THROW_UNIT(UnitTypeNotFound, {{_T("unit type"), name}});
#define THROW_UNIT(reason, ...) WBFL_THROW(WBFL::Units::XUnit, reason, __VA_ARGS__)
