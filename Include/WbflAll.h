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

/// \file WbflAll.h
/// The header every WBFL library and client includes first (through its library's export header, such as
/// System/SysExp.h). It stops the compile if the compiler settings WBFL needs are missing, links the
/// Common Controls 6 manifest, and includes WBFLTypes.h, WBFLVersion.h and, except in the System library's own
/// build (`BUILDSYSLIB`), WBFLDebug.h, which sets up debugging and the checking macros (see its switch table).

// Make sure compiler settings are correct.
#if !defined(_DLL)
	#error Please use the /MD switch (/MDd for Debug): WBFL is built against the DLL version of the C runtime
#endif

#if !defined(_CPPRTTI)
   #error Please use the /GR switch to enable Run Time Type Information
#endif

#if !defined(_CPPUNWIND)
   #error Please use the /EHsc switch to enable C++ exception handling
#endif

#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <string>
#include <tchar.h>
#include <WBFLTypes.h>
#include <WBFLVersion.h>

#if !defined BUILDSYSLIB
#include <WBFLDebug.h>
#endif

