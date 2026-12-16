///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

// conformance-file: boundary

#pragma once

/// \file EAFCommandLineBoundary.h
/// The command-line host's boundary (devdocs "Error Handling", "Hosts and boundaries"). A command-line run is the
/// full program started with options (BridgeLink /TestR file.pgs output.test, /Configuration=..., ...): it does one
/// thing, unattended, and quits. Nobody is there to read a message box, so a failure is written to the run's
/// .err file and the log, and the program quits with a non-zero exit code:
///
///    0  the command succeeded
///    1  a fatal error (XShutDown)
///    2  an unexpected error (a bug)
///    3  the terminate handler ended the program
///    4  the command failed (CommandFailedExitCode): a file that won't open, a bad option, a failed step
///
/// CEAFApp runs the whole command line inside this boundary (BeginRun, then Run). While the run is active no
/// message box is shown: the message goes to the .err file and the log, the run is marked failed, and the
/// cautious answer is returned (GetCautiousAnswer). CEAFApp::DoMessageBox does this for AfxMessageBox; a message
/// box that doesn't go through it (AfxMessageBox in a regular MFC DLL, whose AfxGetApp() is the DLL's own
/// CWinApp, or ::MessageBox) is closed by a hook on the main thread (InstallMessageBoxHook). So no failure, and
/// no message box, can hang an unattended run.
///
/// A command handler names its own .err file and first line with Run (or an ErrorFileScope); until a handler
/// has named one, failures go to the run's default .err file (next to the input file).
///
/// The .err file is text: the header line, the log's full path, then one line (or more) per failure. A handler may
/// write its own lines to the same file (PGSuper's test report does); they're kept, because failures are appended.
/// The regression runner deletes empty .err files and treats any other as a failed test.
///
/// This boundary exists because BridgeLink has no true headless mode: a command-line run is the GUI program
/// with its window hidden or not (COM Migration Plan, "A true headless mode").

#include <EAF\EAFExp.h>
#include <EAF\Boundary.h>
#include <exception>
#include <functional>
#include <string>

namespace WBFL
{
   namespace EAF
   {
      namespace CommandLine
      {
         /// The category command-line failures are logged in.
         constexpr LPCTSTR LogCategory = _T("EAF.CommandLine");

         /// The exit code of a command-line run whose command failed.
         constexpr int CommandFailedExitCode = 4;

         /// Starts a command-line run: failures are written to defaultErrorFile, headed by defaultHeader, until a
         /// handler names its own file; logFile is the path the .err file refers to for the details; when
         /// bEchoToConsole is true (/NoUI) each failure is also written to the console. CEAFApp calls it.
         EAFFUNC void BeginRun(std::_tstring defaultErrorFile, std::_tstring defaultHeader, std::_tstring logFile, bool bEchoToConsole);

         /// Ends the command-line mode: failures are only logged again. The unit tests call it.
         EAFFUNC void EndRun() noexcept;

         /// Returns true from BeginRun until EndRun: message boxes aren't shown.
         EAFFUNC bool IsActive() noexcept;

         /// Returns true when a failure was reported since BeginRun.
         EAFFUNC bool HasFailed() noexcept;

         /// Reports a failure: logs message once (Error) and writes it to the current .err file (the innermost
         /// ErrorFileScope's, otherwise the run's default; none outside a run), and marks the run failed. Never throws.
         EAFFUNC void ReportError(std::_tstring_view message) noexcept;

         /// Writes a failure a boundary has already logged to the current .err file and marks the run failed. The
         /// text is the application's message, or else a description of the exception, then the crash dump's path
         /// if one was written. Never throws.
         EAFFUNC void ReportFailure(const Failure& failure) noexcept;

         /// Reports an MFC exception (logs it and writes its message to the .err file) and deletes it. Never throws.
         EAFFUNC void ReportMfcException(CException* pException) noexcept;

         /// Called by the terminate handler: writes to the .err file that the program ended, with the crash dump's
         /// path if one was written. Never throws or waits for the boundary's lock.
         EAFFUNC void OnTerminate() noexcept;

         /// Returns what a message box of type nType (MB_OK, MB_YESNO, ...) answers when nobody can answer it:
         /// No, Cancel or Abort when there's a choice, otherwise OK.
         EAFFUNC int GetCautiousAnswer(UINT nType) noexcept;

         /// Installs, on the calling thread, a hook that closes every message box while the run is active: its text
         /// is reported (ReportError) and it's answered as GetCautiousAnswer would. Only message boxes (their dialog
         /// procedure is in user32.dll) are closed; other dialogs are left alone. RemoveMessageBoxHook removes it.
         EAFFUNC void InstallMessageBoxHook() noexcept;
         EAFFUNC void RemoveMessageBoxHook() noexcept;

         /// Names the .err file (and its first line) failures are written to while the scope exists. Scopes nest;
         /// the innermost one is used. A header that's empty uses the run's default.
         class EAFCLASS ErrorFileScope
         {
         public:
            ErrorFileScope(std::_tstring errorFile, std::_tstring header);
            ~ErrorFileScope();

            ErrorFileScope(const ErrorFileScope&) = delete;
            ErrorFileScope& operator=(const ErrorFileScope&) = delete;
         };

         /// Runs one command at the command-line boundary: names errorFile and its header (ErrorFileScope), opens an
         /// OperationScope named operation, and calls f. Anything f throws is logged once and written to the .err
         /// file, and the run is marked failed. Returns true when f succeeds. Never throws.
         ///
         ///    WBFL::EAF::CommandLine::Run(errFile, _T("Error running Test report for input file: ") + file, _T("Test report"), [&] { ... });
         template <class F>
         bool Run(std::_tstring errorFile, std::_tstring header, std::_tstring operation, F&& f) noexcept
         {
            try
            {
               ErrorFileScope file(std::move(errorFile), std::move(header));
               OperationScope scope(std::move(operation));
               try
               {
                  std::invoke(std::forward<F>(f));
                  return true;
               }
               catch (CException* pException)
               {
                  ReportMfcException(pException);
                  return false;
               }
               catch (...)
               {
                  ReportFailure(Boundary::Handle(LogCategory, std::current_exception()));
                  return false;
               }
            }
            catch (...) // the scopes couldn't be made (out of memory)
            {
               ReportFailure(Boundary::Handle(LogCategory, std::current_exception()));
               return false;
            }
         }
      };
   };
};
