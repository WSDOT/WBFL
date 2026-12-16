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

#pragma once

#include <System\SysExportMacros.h> // not SysExp.h: Exception.h, which WbflAll.h reaches, uses this header (see SysExportMacros.h)
#include <WBFLTypes.h>
#include <string>
#include <tchar.h>

namespace WBFL
{
   namespace System
   {
      /// Converts text to UTF-8.
      SYSFUNC std::string ToUtf8(const std::_tstring& text);

      /// Converts UTF-8 text. Text that isn't valid UTF-8 is read with the ANSI code page instead,
      /// so text written by older code, which used that code page, still reads correctly.
      SYSFUNC std::_tstring FromUtf8(const std::string& text);
   };
};
