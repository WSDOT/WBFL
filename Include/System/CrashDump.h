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

#include <System\SysExp.h>
#include <filesystem>

/// \file CrashDump.h
/// Crash dumps: a minidump for Critical outcomes and for crashes (\ref WBFL_Logging, "Files").

struct _EXCEPTION_POINTERS;

namespace WBFL
{
   namespace System
   {
      class SessionFiles;

      /// Writes minidumps of this process into the session's log folder, named like the session log
      /// ("PGSuper_20261216_093000_1234.dmp"; a second dump in one session gets "_2", and so on), and keeps
      /// the newest few. Nothing is sent anywhere: the user sends a dump with the log when reporting a problem.
      ///
      /// The host configures it at start-up. The boundaries write a dump for a Critical outcome (Write), and
      /// the unhandled-exception filter writes one for a crash (InstallUnhandledExceptionFilter).
      /// All members are static and thread-safe.
      class SYSCLASS CrashDump
      {
      public:
         /// Writes dumps for the session's files, keeping the newest keep dumps. Dumps are off until this is called.
         static void Configure(const SessionFiles& files, IndexType keep = 3);

         /// Stops writing dumps and ends the session: GetLastDump returns an empty path until the next dump.
         static void Disable() noexcept;

         /// Returns true if Configure has been called (and Disable hasn't).
         static bool IsEnabled() noexcept;

         /// Writes the process's whole memory instead of a small dump. A developer setting; small dumps
         /// (threads and their stacks, a few hundred KB) are the default.
         static void SetFullMemory(bool bFullMemory) noexcept;

         /// Writes a dump of this process now and returns its file, or an empty path if dumps are off or the
         /// dump couldn't be written. Called inside a catch block, the dump shows the stack where the exception
         /// was thrown (the stack isn't unwound until the catch block ends). Logs the file at Info. Never throws.
         static std::filesystem::path Write(_EXCEPTION_POINTERS* pExceptionPointers = nullptr) noexcept;

         /// Returns the last dump written in this session, or an empty path.
         static std::filesystem::path GetLastDump();

         /// Installs a filter for crashes nothing handles (access violations, stack overflows): it writes a dump,
         /// logs the crash at Critical and lets Windows handle the crash as before. Under a debugger, Windows
         /// doesn't call the filter. Also reserves stack on the calling thread so a stack overflow there can
         /// still be reported. Call it once, from the main thread.
         static void InstallUnhandledExceptionFilter();
      };
   };
};
