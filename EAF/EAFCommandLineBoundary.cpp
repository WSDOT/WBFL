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
#include <EAF\EAFCommandLineBoundary.h>
#include <System\CrashDump.h>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <vector>

using namespace WBFL::EAF;
using WBFL::System::Logger;

namespace
{
   struct ErrorFile
   {
      ErrorFile() = default;
      ErrorFile(std::_tstring path, std::_tstring header) : Path(std::move(path)), Header(std::move(header))
      {
         // What the file was like when it was named: if it's still exactly like that when the first failure is
         // written, it was left by an earlier run. (Timestamps can't be compared with the time the run began:
         // Windows sets them from a clock that ticks about every 15 ms, so a file written just after the run
         // began can look older.)
         std::error_code ec;
         if (!Path.empty() && std::filesystem::exists(Path, ec))
         {
            bExistedWhenNamed = true;
            SizeWhenNamed = std::filesystem::file_size(Path, ec);
            TimeWhenNamed = std::filesystem::last_write_time(Path, ec);
         }
      }

      std::_tstring Path;
      std::_tstring Header;
      bool bExistedWhenNamed = false;
      std::uintmax_t SizeWhenNamed = 0;
      std::filesystem::file_time_type TimeWhenNamed;
      bool bStarted = false; // the header has been written in this run
   };

   std::recursive_mutex g_Mutex;      // guards everything below
   std::atomic<bool> g_bActive{ false };
   std::atomic<bool> g_bFailed{ false };
   ErrorFile g_Default;
   std::vector<ErrorFile> g_Scopes;   // the ErrorFileScopes, innermost last
   std::_tstring g_LogFile;
   bool g_bEchoToConsole = false;

   // The file a failure goes to now (the innermost scope that names one, otherwise the run's default), or
   // nullptr when there is none
   ErrorFile* GetCurrentFile()
   {
      for (auto iter = g_Scopes.rbegin(); iter != g_Scopes.rend(); ++iter)
      {
         if (!iter->Path.empty())
         {
            return &(*iter);
         }
      }
      return (g_bActive && !g_Default.Path.empty()) ? &g_Default : nullptr;
   }

   thread_local HHOOK t_hMessageBoxHook = nullptr;

   // A message box's dialog procedure is in user32.dll; an application's dialogs (MFC's AfxDlgProc, the common
   // dialogs) have theirs elsewhere
   bool IsMessageBox(HWND hWnd)
   {
      TCHAR szClass[16];
      if (::GetClassName(hWnd, szClass, _countof(szClass)) == 0 || _tcscmp(szClass, _T("#32770")) != 0)
      {
         return false;
      }

      auto dlgProc = ::GetWindowLongPtr(hWnd, DWLP_DLGPROC);
      HMODULE hModule = nullptr;
      if (dlgProc == 0 || !::GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCTSTR)dlgProc, &hModule))
      {
         return false;
      }
      return hModule == ::GetModuleHandle(_T("user32.dll"));
   }

   // Answers a message box: the cautious answer among the buttons it has (as GetCautiousAnswer)
   void AnswerMessageBox(HWND hWnd)
   {
      int answer = IDOK;
      for (int id : { IDCANCEL, IDNO, IDABORT })
      {
         if (::GetDlgItem(hWnd, id))
         {
            answer = id;
            break;
         }
      }
      ::PostMessage(hWnd, WM_COMMAND, MAKEWPARAM(answer, BN_CLICKED), (LPARAM)::GetDlgItem(hWnd, answer));
   }

   constexpr UINT_PTR AnswerTimerID = 0x5742;
   constexpr UINT AnswerInterval = 100; // milliseconds

   void CALLBACK AnswerTimer(HWND hWnd, UINT, UINT_PTR, DWORD)
   {
      AnswerMessageBox(hWnd);
   }

   LRESULT CALLBACK MessageBoxHook(int nCode, WPARAM wParam, LPARAM lParam)
   {
      if (nCode == HCBT_ACTIVATE && CommandLine::IsActive())
      {
         HWND hWnd = (HWND)wParam;
         if (IsMessageBox(hWnd))
         {
            // the message box's text is in its static control 0xFFFF; otherwise use its title
            TCHAR szText[2048] = _T("");
            if (::GetDlgItemText(hWnd, 0xFFFF, szText, _countof(szText)) == 0)
            {
               ::GetWindowText(hWnd, szText, _countof(szText));
            }
            CommandLine::ReportError(szText);

            // The message box is still opening, and an answer it gets now can be lost. The timer repeats the answer
            // until the message box closes, which ends the timer, too.
            AnswerMessageBox(hWnd);
            ::SetTimer(hWnd, AnswerTimerID, AnswerInterval, &AnswerTimer);
         }
      }
      return ::CallNextHookEx(t_hMessageBoxHook, nCode, wParam, lParam);
   }

   // Appends message to the file. A handler may already have written its own lines to it during this run
   // (PGSuper's test report does), so those are kept; the first time, a file that is empty, or unchanged since it
   // was named (left by an earlier run), is started afresh with the header and the log's path.
   void Write(ErrorFile& file, std::_tstring_view message)
   {
      std::ios::openmode mode = std::ios::out | std::ios::app;
      bool bHeader = false;
      if (!file.bStarted)
      {
         std::error_code ec;
         std::filesystem::path path(file.Path);
         bool bExists = std::filesystem::exists(path, ec);
         std::uintmax_t size = bExists ? std::filesystem::file_size(path, ec) : 0;
         bool bUnchanged = bExists && file.bExistedWhenNamed && size == file.SizeWhenNamed && std::filesystem::last_write_time(path, ec) == file.TimeWhenNamed;
         if (!bExists || size == 0 || bUnchanged)
         {
            mode = std::ios::out | std::ios::trunc;
            bHeader = true;
         }
      }

      std::_tofstream os(file.Path.c_str(), mode);
      if (!os)
      {
         WBFL_LOG(CommandLine::LogCategory, Error, _T("The error file {} could not be written"), file.Path);
         return;
      }

      if (bHeader)
      {
         os << (file.Header.empty() ? g_Default.Header : file.Header) << std::endl;
         if (!g_LogFile.empty())
         {
            os << _T("Details are in the log: ") << g_LogFile << std::endl;
         }
      }
      os << message << std::endl;
      file.bStarted = true;
   }

   // Adds a message to the current .err file. The caller holds the mutex.
   void Record(std::_tstring_view message)
   {
      g_bFailed = true;

      if (g_bEchoToConsole)
      {
         std::_tcout << message << std::endl;
      }

      if (auto* file = GetCurrentFile())
      {
         Write(*file, message);
      }
   }
}

void CommandLine::BeginRun(std::_tstring defaultErrorFile, std::_tstring defaultHeader, std::_tstring logFile, bool bEchoToConsole)
{
   std::lock_guard<std::recursive_mutex> lock(g_Mutex);
   g_Default = ErrorFile(std::move(defaultErrorFile), std::move(defaultHeader));
   g_Scopes.clear();
   g_LogFile = std::move(logFile);
   g_bEchoToConsole = bEchoToConsole;
   g_bFailed = false;
   g_bActive = true;
}

void CommandLine::EndRun() noexcept
{
   std::lock_guard<std::recursive_mutex> lock(g_Mutex);
   g_bActive = false;
   g_bFailed = false;
   g_Default = ErrorFile{};
   g_Scopes.clear();
   g_LogFile.clear();
   g_bEchoToConsole = false;
}

bool CommandLine::IsActive() noexcept
{
   return g_bActive;
}

bool CommandLine::HasFailed() noexcept
{
   return g_bFailed;
}

void CommandLine::ReportError(std::_tstring_view message) noexcept
{
   try
   {
      if (message.empty())
      {
         message = _T("An error was reported without a message");
      }
      WBFL_LOG(LogCategory, Error, _T("{}"), message);
      std::lock_guard<std::recursive_mutex> lock(g_Mutex);
      Record(message);
   }
   catch (...) // conformance: a boundary must not throw (out of memory: the run is still marked failed)
   {
      g_bFailed = true;
   }
}

void CommandLine::ReportFailure(const Failure& failure) noexcept
{
   try
   {
      std::_tstring message = failure.UserMessage.empty() ? WBFL::System::XBase::DescribeException(failure.Exception) : failure.UserMessage;
      if (!failure.DumpFile.empty())
      {
         message += _T("\nDiagnostic file: ") + failure.DumpFile._tstring();
      }
      std::lock_guard<std::recursive_mutex> lock(g_Mutex);
      Record(message);
   }
   catch (...) // conformance: a boundary must not throw (out of memory: the run is still marked failed)
   {
      g_bFailed = true;
   }
}

void CommandLine::ReportMfcException(CException* pException) noexcept
{
   try
   {
      TCHAR szCause[512] = _T("");
      if (pException)
      {
         pException->GetErrorMessage(szCause, _countof(szCause));
      }
      ReportError(szCause[0] == _T('\0') ? std::_tstring_view(_T("An MFC exception occurred")) : std::_tstring_view(szCause));
   }
   catch (...) // conformance: a boundary must not throw
   {
      g_bFailed = true;
   }

   if (pException)
   {
      pException->Delete();
   }
}

void CommandLine::OnTerminate() noexcept
{
   // The terminate handler may run while this thread holds the mutex: never wait for it
   std::unique_lock<std::recursive_mutex> lock(g_Mutex, std::try_to_lock);
   if (!lock.owns_lock())
   {
      return;
   }

   try
   {
      std::_tstring message(_T("The program ended because of an error it can't recover from"));
      auto dumpFile = WBFL::System::CrashDump::GetLastDump(); // the terminate handler writes it first
      if (!dumpFile.empty())
      {
         message += _T("\nDiagnostic file: ") + dumpFile._tstring();
      }
      Record(message);
   }
   catch (...) // conformance: nothing more can be done
   {
   }
}

int CommandLine::GetCautiousAnswer(UINT nType) noexcept
{
   switch (nType & MB_TYPEMASK)
   {
   case MB_YESNO:              return IDNO;
   case MB_OKCANCEL:
   case MB_YESNOCANCEL:
   case MB_RETRYCANCEL:
   case MB_CANCELTRYCONTINUE:  return IDCANCEL;
   case MB_ABORTRETRYIGNORE:   return IDABORT;
   default:                    return IDOK;
   }
}

void CommandLine::InstallMessageBoxHook() noexcept
{
   if (t_hMessageBoxHook == nullptr)
   {
      t_hMessageBoxHook = ::SetWindowsHookEx(WH_CBT, &MessageBoxHook, nullptr, ::GetCurrentThreadId());
      if (t_hMessageBoxHook == nullptr)
      {
         WBFL_LOG(LogCategory, Warning, _T("The message box hook could not be installed (error {}): a message box would wait for an answer"), ::GetLastError());
      }
   }
}

void CommandLine::RemoveMessageBoxHook() noexcept
{
   if (t_hMessageBoxHook)
   {
      ::UnhookWindowsHookEx(t_hMessageBoxHook);
      t_hMessageBoxHook = nullptr;
   }
}

CommandLine::ErrorFileScope::ErrorFileScope(std::_tstring errorFile, std::_tstring header)
{
   std::lock_guard<std::recursive_mutex> lock(g_Mutex);
   g_Scopes.emplace_back(std::move(errorFile), std::move(header));
}

CommandLine::ErrorFileScope::~ErrorFileScope()
{
   std::lock_guard<std::recursive_mutex> lock(g_Mutex);
   if (!g_Scopes.empty())
   {
      g_Scopes.pop_back();
   }
}
