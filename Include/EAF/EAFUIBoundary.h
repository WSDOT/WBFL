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

/// \file EAFUIBoundary.h
/// The UI host's boundary (devdocs "Error Handling", "The UI host"). MFC's message loop, CEAFApp::PumpMessage
/// and CEAFApp::OnIdle, catch what a request throws. But Windows calls some window procedures from inside the
/// kernel (painting, sizing, creating a window, focus, keyboard accelerators, menus opening), and an exception
/// can't unwind through the kernel: it ends the program in std::terminate. So EAF's window classes also guard
/// their window procedures (GuardWindowProc): a failure is caught there, logged, and queued, and the
/// application presents it on the main thread once the callback has returned (CEAFApp::OnFailure).
///
/// What a guard catches is everything except MFC's CException*, which MFC's AfxCallWndProc, just outside every
/// window procedure, already passes to CWinApp::ProcessWndProcException.
///
/// A window in a library that doesn't link EAF (DManip's CDisplayView) guards its window procedure too, and hands
/// the failure to its top-level window with the registered message GetWindowProcExceptionMessage names.
///
/// Windows EAF doesn't own (an application's dialogs, form views and controls) aren't guarded until Part 4 (G7).
/// For them, and for any failure nothing catches, the terminate handler (InstallTerminateHandler) is the last
/// resort: it logs the failure, tells the user the program must close, and ends the program.

#include <EAF\EAFExp.h>
#include <EAF\Boundary.h>
#include <exception>
#include <string>
#include <vector>

namespace WBFL
{
   namespace EAF
   {
      namespace UI
      {
         /// The category UI failures are logged in.
         constexpr LPCTSTR LogCategory = _T("EAF.UI");

         /// The exit code of a program ended by the terminate handler.
         constexpr UINT TerminateExitCode = 3;

         /// Handles an exception caught at a UI boundary on any thread: logs it once (Boundary::Handle, inside a
         /// log scope named where) and queues the failure for the main thread to present, then wakes the main
         /// thread. Never throws; if the failure can't be queued (out of memory), the program is ended through
         /// the terminate handler, because a failure nobody presents would leave the user unaware of it.
         EAFFUNC void ReportException(const std::exception_ptr& ex, std::_tstring_view where) noexcept;

         /// Takes every queued failure (in the order they happened). The main thread calls it.
         EAFFUNC std::vector<Failure> TakePendingFailures() noexcept;

         /// Returns the failure to present when there are several: the first one after which the program must close, or else the
         /// first unexpected one of an edit that was put back, or else the first. So a failure that closes the program is never
         /// hidden by one that doesn't. There must be at least one.
         EAFFUNC const Failure& GetWorstFailure(const std::vector<Failure>& failures);

         /// Says where a failure is announced: the main window, or, while there isn't one, the main thread
         /// (a WM_NULL message is posted, so the main thread's message loop returns and presents the failure).
         EAFFUNC void SetPresenter(HWND hMainWnd, DWORD mainThreadId) noexcept;

         /// Handles an exception a window procedure caught for message: ReportException, in a log scope naming the message.
         EAFFUNC void ReportWindowProcException(const std::exception_ptr& ex, UINT message) noexcept;

         /// Returns the registered window message ("WBFL.WindowProcException") that a window outside EAF sends to its
         /// top-level window (GetAncestor(hWnd, GA_ROOT)) to hand over an exception its window procedure caught:
         /// wParam is the message that failed and lParam points to the std::exception_ptr. EAF's main frame reports
         /// it (ReportWindowProcException) and returns TRUE. When the result is FALSE, nothing took the exception,
         /// and the sender rethrows it.
         EAFFUNC UINT GetWindowProcExceptionMessage() noexcept;

         /// For GuardWindowProc: handles the exception being caught (std::current_exception) for message, and
         /// returns what the window procedure returns instead: -1 for WM_CREATE (the window isn't created),
         /// FALSE for WM_NCCREATE, and 0 otherwise. A WM_PAINT window is validated, so it isn't repainted (and
         /// the failure repeated) again and again.
         EAFFUNC LRESULT OnWindowProcException(HWND hWnd, UINT message) noexcept;

         /// Calls windowProc (the base class's WindowProc) and catches what it throws, except MFC's CException*.
         ///
         ///    LRESULT CMyView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
         ///    {
         ///       return WBFL::EAF::UI::GuardWindowProc(m_hWnd, message, [&] { return CView::WindowProc(message, wParam, lParam); });
         ///    }
         template <class F>
         LRESULT GuardWindowProc(HWND hWnd, UINT message, F&& windowProc)
         {
            try
            {
               return windowProc();
            }
            catch (CException*)
            {
               throw; // MFC's AfxCallWndProc handles these (CWinApp::ProcessWndProcException)
            }
            catch (...)
            {
               return OnWindowProcException(hWnd, message);
            }
         }

         /// Installs the terminate handler on the calling thread. The C++ run time keeps a terminate handler for
         /// each thread, so every thread EAF starts installs it too.
         EAFFUNC void InstallTerminateHandler() noexcept;

         /// Sets what the terminate handler tells the user (the main thread sets it before starting other threads).
         /// The handler writes a crash dump (WBFL::System::CrashDump) and, if one was written, adds dumpNote and the
         /// dump's path to the message. When bShow is false (a command-line run) the handler only logs.
         EAFFUNC void SetTerminateMessage(std::_tstring title, std::_tstring message, std::_tstring dumpNote, bool bShow);
      };
   };
};
