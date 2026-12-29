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

#include "stdafx.h"
#include <EAF\EAFUIBoundary.h>
#include <EAF\EAFCommandLineBoundary.h>
#include <System\CrashDump.h>
#include <algorithm>
#include <atomic>
#include <format>
#include <mutex>

using namespace WBFL::EAF;
using WBFL::System::Logger;
using WBFL::System::LogSeverity;

namespace
{
   std::mutex g_Mutex;              // guards everything below
   std::vector<Failure> g_Pending;
   HWND g_hPresenter = nullptr;
   DWORD g_PresenterThreadId = 0;

   // Failures beyond this many, while none has been presented, are only logged; an unexpected or fatal
   // failure still replaces the last queued one, so it's never lost.
   constexpr std::size_t MaxPending = 16;

   std::atomic<bool> g_bTerminating{ false };
   std::_tstring g_TerminateTitle;
   std::_tstring g_TerminateMessage;
   std::_tstring g_TerminateDumpNote;
   bool g_bShowTerminateMessage = false;

   // 2: the program must close. 1: unexpected, but the edit was put back, so it can go on. 0: a request that failed
   int GetRank(const Failure& failure) noexcept
   {
      if (failure.Kind == FailureKind::Fatal) return 2;
      return failure.IsUnexpected() ? (failure.EditPutBack ? 1 : 2) : 0;
   }

   void Queue(Failure&& failure)
   {
      HWND hPresenter;
      DWORD threadId;
      {
         std::lock_guard<std::mutex> lock(g_Mutex);
         if (g_Pending.size() < MaxPending)
         {
            g_Pending.push_back(std::move(failure));
         }
         else if (GetRank(g_Pending.back()) < GetRank(failure))
         {
            g_Pending.back() = std::move(failure);
         }
         hPresenter = g_hPresenter;
         threadId = g_PresenterThreadId;
      }

      if (hPresenter && ::IsWindow(hPresenter))
      {
         ::PostMessage(hPresenter, WM_NULL, 0, 0);
      }
      else if (threadId != 0)
      {
         ::PostThreadMessage(threadId, WM_NULL, 0, 0);
      }
   }

   [[noreturn]] void TerminateHandler() noexcept
   {
      if (!g_bTerminating.exchange(true))
      {
         // The dump first, while the stack still shows where the program failed
         auto dumpFile = WBFL::System::CrashDump::Write(); // never throws; empty when dumps are off

         try
         {
            if (auto ex = std::current_exception())
            {
               Logger::Exception(UI::LogCategory, ex, LogSeverity::Critical);
            }
            else
            {
               WBFL_LOG(UI::LogCategory, Critical, _T("std::terminate was called with no exception being handled (for example, a thread was destroyed while still running)"));
            }
            WBFL_LOG(UI::LogCategory, Critical, _T("The program is ending: a failure reached a place where it can't be handled"));
            Logger::Flush();
         }
         catch (...)
         {
            // nothing more can be done
         }

         // a command-line run says so in its .err file
         WBFL::EAF::CommandLine::OnTerminate();

         if (g_bShowTerminateMessage)
         {
            const TCHAR* message = g_TerminateMessage.c_str();
            std::_tstring withDump;
            try
            {
               if (!dumpFile.empty())
               {
                  withDump = g_TerminateMessage + _T("\n\n") + g_TerminateDumpNote + _T("\n") + dumpFile._tstring();
                  message = withDump.c_str();
               }
            }
            catch (...) // out of memory: the message without the dump's path
            {
            }
            ::MessageBox(nullptr, message, g_TerminateTitle.c_str(), MB_OK | MB_ICONSTOP | MB_TASKMODAL | MB_SETFOREGROUND);
         }
      }

      // Not abort: in a Debug build it shows its own dialog, and it would run nothing useful here.
      ::TerminateProcess(::GetCurrentProcess(), UI::TerminateExitCode);
      for (;;) {} // TerminateProcess doesn't return for the current process
   }
}

void UI::ReportException(const std::exception_ptr& ex, std::_tstring_view where) noexcept
{
   Failure failure;
   try
   {
      WBFL::System::LogScope scope{ std::_tstring(where) };
      failure = Boundary::Handle(LogCategory, ex);
   }
   catch (...) // the scope couldn't be made (out of memory): log without it
   {
      failure = Boundary::Handle(LogCategory, ex);
   }

   try
   {
      Queue(std::move(failure));
   }
   catch (...)
   {
      // The failure is logged but can't be queued, so nobody would tell the user. End the program instead.
      std::terminate();
   }
}

std::vector<Failure> UI::TakePendingFailures() noexcept
{
   std::lock_guard<std::mutex> lock(g_Mutex);
   std::vector<Failure> failures;
   failures.swap(g_Pending);
   return failures;
}

const Failure& UI::GetWorstFailure(const std::vector<Failure>& failures)
{
   PRECONDITION(!failures.empty());
   return *std::max_element(failures.begin(), failures.end(), [](const auto& a, const auto& b) { return GetRank(a) < GetRank(b); }); // the first, if there are several
}

void UI::SetPresenter(HWND hMainWnd, DWORD mainThreadId) noexcept
{
   std::lock_guard<std::mutex> lock(g_Mutex);
   g_hPresenter = hMainWnd;
   g_PresenterThreadId = mainThreadId;
}

LRESULT UI::OnWindowProcException(HWND hWnd, UINT message) noexcept
{
   ReportWindowProcException(std::current_exception(), message);

   if (message == WM_PAINT && hWnd)
   {
      ::ValidateRect(hWnd, nullptr);
   }

   switch (message)
   {
   case WM_CREATE:   return -1;
   case WM_NCCREATE: return FALSE;
   case WM_COMMAND:  return TRUE; // handled. For 0, the main frame would run the command of the active MDI child a second time
   default:          return 0;
   }
}

void UI::ReportWindowProcException(const std::exception_ptr& ex, UINT message) noexcept
{
   try
   {
      ReportException(ex, std::format(_T("Window message 0x{:04X}"), message));
   }
   catch (...) // the description couldn't be formatted (out of memory)
   {
      ReportException(ex, _T("Window message"));
   }
}

UINT UI::GetWindowProcExceptionMessage() noexcept
{
   // The name is also in DManip's DisplayView.cpp, which doesn't link EAF
   static const UINT message = ::RegisterWindowMessage(_T("WBFL.WindowProcException"));
   return message;
}

void UI::InstallTerminateHandler() noexcept
{
   std::set_terminate(&TerminateHandler);
}

void UI::SetTerminateMessage(std::_tstring title, std::_tstring message, std::_tstring dumpNote, bool bShow)
{
   g_TerminateTitle = std::move(title);
   g_TerminateMessage = std::move(message);
   g_TerminateDumpNote = std::move(dumpNote);
   g_bShowTerminateMessage = bShow;
}
