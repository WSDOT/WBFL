///////////////////////////////////////////////////////////////////////
// WBFL - Washington Bridge Foundation Libraries
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// 4500 3rd Ave SE, P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#pragma once

/// \file WBFLDebug.h
/// Debugging set-up that every WBFL client gets through WbflAll.h, and the checking macros (System/Checks.h,
/// through System/Debug.h). The System library's own build (`BUILDSYSLIB`) doesn't include it.
///
/// **The switches that change WBFL's checking.** WBFL has no switches of its own: the checks follow the
/// compiler's standard Debug and Release settings, so every library and application sees the same behaviour.
///
/// | Switch | Set by | Effect |
/// |---|---|---|
/// | `_DEBUG` | the compiler, for Debug builds (`/MDd`) | `CHECK` and `CHECKX` are on: a failed check is logged at Error and breaks into an attached debugger. A failed `PRECONDITION` also breaks into an attached debugger before it throws (or shows the precondition dialog, if a UI host turned it on). The CRT debug heap reports leaks with file and line (`_CRTDBG_MAP_ALLOC`). The standard library's iterator checks must be on. |
/// | (no `_DEBUG`) | Release builds | `CHECK` and `CHECKX` compile to nothing; their arguments aren't evaluated. |
/// | `_CRTDBG_MAP_ALLOC` | this header | see below |
/// | `_ITERATOR_DEBUG_LEVEL` | the compiler (`_DEBUG` sets 2) | must not be 0 in a Debug build: this header stops the compile |
///
/// `PRECONDITION` and its typed forms are always on, in Debug and Release; no switch turns them off.
/// For diagnostic output, use `WBFL_LOG` (System/Logger.h), whose categories and levels are set at run time
/// (the `WBFL_LOG` environment variable, `/v:` on an application's command line), not with switches.
///
/// The switches that used to be here (`WBFL_DEBUG`, `__ASSERTVALID`, `__CHECK`, `__PRECONDITION`, `__CONFIRM`,
/// `SIMERR` and `_UNITTEST`) were removed in December 2026; `ASSERTVALID` became `CHECK(AssertValid())`.

/// Makes the CRT debug heap record the file and line of each `malloc`, `calloc`, `realloc` and `free`, so that
/// the leak report at exit (Debug builds) says where a leaked block was allocated. It has no effect in Release
/// builds. It must be defined before `crtdbg.h` is included.
#define _CRTDBG_MAP_ALLOC
#include <stdlib.h>
#include <crtdbg.h>
#include <cstddef> // defines _ITERATOR_DEBUG_LEVEL

// WBFL's containers and their clients must agree on iterator checking, and Debug builds rely on it
#if defined _DEBUG && defined _ITERATOR_DEBUG_LEVEL
#if _ITERATOR_DEBUG_LEVEL == 0
#error Debug builds of WBFL clients need the standard library's iterator checks: don't set _ITERATOR_DEBUG_LEVEL to 0
#endif
#endif

#include <System\Debug.h>

/// \def Reminder(msg)
/// A reminder that the compiler prints, with file and line, as a build message:
/// `#pragma Reminder("Remove this once the file format changes")`. Double-clicking it in the Output window goes
/// to the line. Don't use the words Warning or Error in the text: the IDE would count it as one and might stop
/// the build. (From Windows Developer's Journal, September 1997, p. 45.)
#define Stringize(L) #L
#define MakeString(M,L) M(L)
#define $LINE MakeString( Stringize, __LINE__ )
#define ReminderMsg __FILE__ "(" $LINE ") : Reminder: "
#define Reminder(msg) message( ReminderMsg msg )
