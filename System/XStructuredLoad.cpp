///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysLib.h>
#include <System\XStructuredLoad.h>
#include <System\IStructuredLoad.h>

using namespace WBFL::System;

std::_tstring XStructuredLoad::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::InvalidFileFormat:       return _T("File format was invalid");
   case Reason::EndOfFile:               return _T("Unexpected end of file");
   case Reason::BadRead:                 return _T("Unexpected error trying to read file");
   case Reason::BadVersion:              return _T("Unexpected version number reading structured data");
   case Reason::MemoryError:             return _T("Memory allocation error during structured read");
   case Reason::CantInitializeTheParser: return _T("Could not initialize the parser. Perhaps the parser component is not installed");
   case Reason::UserDefined:             return _T("User defined error reading structured data");
   case Reason::Unspecified:             return _T("Unspecified error reading structured data");
   case Reason::MissingProperty:         return _T("A required property is missing");
   case Reason::BadValue:                return _T("A property's value is not valid");
   default:                              return _T("Unknown error reading structured data");
   } // coverage: not reached: every path above returns or throws
}

void XStructuredLoad::SetExtendedMessage(LPCTSTR msg)
{
   AddContext(_T("detail"), std::_tstring(msg ? msg : _T("")));
}

ContextFields XStructuredLoad::GetLocation(const IStructuredLoad* pLoad) noexcept
{
   ContextFields fields;
   if (pLoad == nullptr)
      return fields;

   try
   {
      auto path = pLoad->GetUnitPath();
      if (!path.empty())
      {
         std::_tstring units;
         for (const auto& unit : path)
         {
            if (!units.empty())
               units += _T(" > ");
            units += unit;
         }
         fields.emplace_back(_T("units"), units);
         fields.emplace_back(_T("version"), const_cast<IStructuredLoad*>(pLoad)->GetVersion());
      }
   }
   catch (...) // conformance: the location is best effort; it must not replace the load error being thrown
   { // coverage: only if memory runs out
   }

   return fields;
}
