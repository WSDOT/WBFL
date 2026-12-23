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
#include <System\CheckedRead.h>
#include <filesystem>

using namespace WBFL::System;

void WBFL::System::ThrowLoadError(XStructuredLoadReason reason, const IStructuredLoad* pLoad, LPCTSTR property,
   const std::_tstring* text, LPCTSTR expected, const std::source_location& where)
{
   constexpr std::size_t MaxText = 80; // the most text of a bad value that goes into the exception

   std::_tstring file = std::filesystem::path(where.file_name()).native();
   XStructuredLoad e(reason, file, where.line(), XStructuredLoad::GetLocation(pLoad));
   if (property)
      e.AddContext(_T("property"), std::_tstring(property));
   if (text)
      e.AddContext(_T("text"), text->size() <= MaxText ? *text : text->substr(0, MaxText) + _T("..."));
   if (expected)
      e.AddContext(_T("expected"), std::_tstring(expected));
   throw e;
} // coverage: not reached: every path above returns or throws

IndexType WBFL::System::ReadCount(IStructuredLoad* pLoad, LPCTSTR name, IndexType max, const std::source_location& where)
{
   Int64 value = Read<Int64>(pLoad, name, where);
   if (value < 0 || static_cast<Int64>(max) < value)
   {
      std::_tstring text = std::to_tstring(value);
      std::_tstring expected = _T("a count from 0 to ") + std::to_tstring(max);
      ThrowLoadError(XStructuredLoadReason::BadValue, pLoad, name, &text, expected.c_str(), where);
   } // coverage: not reached: every path above returns or throws
   return static_cast<IndexType>(value);
}

IndexType WBFL::System::ReadIndex(IStructuredLoad* pLoad, LPCTSTR name, IndexType count, const std::source_location& where)
{
   Int64 value = Read<Int64>(pLoad, name, where);
   if (value < 0 || static_cast<Int64>(count) <= value)
   {
      std::_tstring text = std::to_tstring(value);
      std::_tstring expected = count == 0 ? std::_tstring(_T("no index (there is nothing to index)")) : _T("an index from 0 to ") + std::to_tstring(count - 1);
      ThrowLoadError(XStructuredLoadReason::BadValue, pLoad, name, &text, expected.c_str(), where);
   } // coverage: not reached: every path above returns or throws
   return static_cast<IndexType>(value);
}

Float64 WBFL::System::BeginRequiredUnit(IStructuredLoad* pLoad, LPCTSTR name, const std::source_location& where)
{
   PRECONDITION_NOT_NULL(pLoad);
   if (!pLoad->BeginUnit(name))
   {
      std::_tstring unit = std::_tstring(_T("unit ")) + name;
      ThrowLoadError(XStructuredLoadReason::MissingProperty, pLoad, unit.c_str(), nullptr, nullptr, where);
   } // coverage: not reached: every path above returns or throws
   return pLoad->GetVersion();
}
