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

/// \file SysExportMacros.h
/// The System library's export macros (SYSCLASS, SYSFUNC, SYSTPL) and its automatic linking, and nothing else.
/// The low-level headers that WbflAll.h itself reaches (Exception.h, XProgrammingError.h, Checks.h, TextConversion.h
/// and the headers of System/Debug.h) include this instead of SysExp.h: SysExp.h includes WbflAll.h, which would
/// include them back before they're complete. Every other header includes SysExp.h.
///
/// The build switches, set in the project's preprocessor definitions:
///
/// | Switch | Who defines it | Effect |
/// |---|---|---|
/// | `BUILDSYSLIB` | the System project only | the macros export (`__declspec(dllexport)`); also, WbflAll.h doesn't include WBFLDebug.h |
/// | `SYSLIB` | a client that links System statically (not used today) | the macros are empty |
/// | neither | every client of the DLL | the macros import (`__declspec(dllimport)`) and System/AutoLib.h links the import library |

#if defined (BUILDSYSLIB) && !defined(SYSLIB)
#define SYSCLASS __declspec(dllexport)
#define SYSFUNC  __declspec(dllexport)
#define SYSTPL   template class SYSCLASS
#elif defined(SYSLIB)
#define SYSCLASS
#define SYSFUNC
#define SYSTPL
#else
#define SYSCLASS __declspec(dllimport)
#define SYSFUNC  __declspec(dllimport)
#define SYSTPL   extern template class SYSCLASS
#endif

#include <System\AutoLib.h>
