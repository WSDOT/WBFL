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
#include <System\CrashDump.h>
#include <System\SessionFiles.h>
#include <System\Logger.h>
#include <System\LeakReport.h>
#include <format>
#include <mutex>
#include <optional>

#include <DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")

using namespace WBFL::System;

namespace
{
   constexpr LPCTSTR Category = _T("WBFL.System.CrashDump");

   struct CrashDumpState
   {
      std::mutex Mutex; // guards the settings below and serializes the writing of dumps (DbgHelp isn't thread-safe)
      std::optional<SessionFiles> Files;
      IndexType Keep = 3;
      bool bFullMemory = false;
      IndexType Count = 0; // dumps written this session
      std::filesystem::path LastDump;
   };

   // Deliberately never freed (not a leak): if the program crashes while the DLLs unload and destroy their
   // globals, the unhandled-exception filter still finds the settings and writes the dump where it belongs.
   // Everything it holds is allocated untracked, so leak reports don't list it.
   CrashDumpState& GetState()
   {
      static CrashDumpState* pState = [] {
         WBFL::Debug::UntrackedAllocations untracked;
         return new CrashDumpState;
      }();
      return *pState;
   }

   struct DumpRequest
   {
      std::filesystem::path File;
      _EXCEPTION_POINTERS* pExceptionPointers = nullptr;
      DWORD ThreadId = 0;
      bool bFullMemory = false;
      bool bSucceeded = false;
   };

   // Runs on a thread of its own: the thread that failed may have little stack left (a stack overflow),
   // and a dump is best taken from outside the thread it describes.
   DWORD WINAPI WriteDumpThread(LPVOID pParam)
   {
      auto* request = static_cast<DumpRequest*>(pParam);

      HANDLE hFile = ::CreateFileW(request->File.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (hFile == INVALID_HANDLE_VALUE) return 0;

      MINIDUMP_EXCEPTION_INFORMATION exceptionInfo{};
      exceptionInfo.ThreadId = request->ThreadId;
      exceptionInfo.ExceptionPointers = request->pExceptionPointers;
      exceptionInfo.ClientPointers = FALSE;

      auto type = request->bFullMemory ?
         static_cast<MINIDUMP_TYPE>(MiniDumpWithFullMemory | MiniDumpWithHandleData | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules) :
         static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules);

      request->bSucceeded = ::MiniDumpWriteDump(::GetCurrentProcess(), ::GetCurrentProcessId(), hFile, type,
         request->pExceptionPointers ? &exceptionInfo : nullptr, nullptr, nullptr) != FALSE;

      ::CloseHandle(hFile);
      if (!request->bSucceeded) ::DeleteFileW(request->File.c_str());
      return 0;
   }

   // Writes a dump without logging. Returns the file, or an empty path.
   std::filesystem::path WriteDump(_EXCEPTION_POINTERS* pExceptionPointers) noexcept
   {
      try
      {
         auto& state = GetState();
         std::lock_guard<std::mutex> lock(state.Mutex);
         if (!state.Files.has_value()) return {};

         DumpRequest request;
         request.pExceptionPointers = pExceptionPointers;
         request.ThreadId = ::GetCurrentThreadId();
         request.bFullMemory = state.bFullMemory;

         // keep - 1 older dumps, to make room for this one
         auto& files = *state.Files;
         files.Prune(_T(".dmp"), 0 < state.Keep ? state.Keep - 1 : 0);
         auto stem = state.Count == 0 ? files.GetStem() : std::format(_T("{}_{}"), files.GetStem(), state.Count + 1);
         request.File = files.GetFolder() / (stem + _T(".dmp"));

         HANDLE hThread = ::CreateThread(nullptr, 0, WriteDumpThread, &request, 0, nullptr);
         if (hThread)
         {
            ::WaitForSingleObject(hThread, INFINITE);
            ::CloseHandle(hThread);
         }
         else
         {
            WriteDumpThread(&request); // no thread: write it from here // coverage: only if Windows can't start a thread
         }

         if (!request.bSucceeded) return {};
         state.Count++;
         {
            WBFL::Debug::UntrackedAllocations untracked;
            state.LastDump = request.File;
         }
         return request.File;
      }
      catch (...) // conformance: noexcept; no dump is the outcome when anything fails
      { // coverage: only if memory runs out
         return {}; // coverage: only if memory runs out
      }
   }

   LONG WINAPI CrashFilter(_EXCEPTION_POINTERS* pExceptionPointers)
   {
      // The dump first: logging takes the Logger's lock, which the crashed thread may be holding.
      auto file = WriteDump(pExceptionPointers);

      DWORD code = pExceptionPointers && pExceptionPointers->ExceptionRecord ? pExceptionPointers->ExceptionRecord->ExceptionCode : 0;
      void* address = pExceptionPointers && pExceptionPointers->ExceptionRecord ? pExceptionPointers->ExceptionRecord->ExceptionAddress : nullptr;
      try
      {
         WBFL_LOG(Category, Critical, _T("The program crashed: exception 0x{:08X} at {}. Diagnostic file: {}"),
            code, address, file.empty() ? std::_tstring(_T("(none)")) : file._tstring());
         Logger::Flush();
      }
      catch (...) // conformance: the unhandled-exception filter must return to Windows
      { // coverage: only if logging fails
      }

      return EXCEPTION_CONTINUE_SEARCH; // Windows handles the crash as before
   }
}

void CrashDump::Configure(const SessionFiles& files, IndexType keep)
{
   auto& state = GetState();
   std::lock_guard<std::mutex> lock(state.Mutex);
   WBFL::Debug::UntrackedAllocations untracked;
   state.Files.emplace(files);
   state.Keep = keep;
   state.Count = 0;
   state.LastDump.clear();
}

void CrashDump::Disable() noexcept
{
   auto& state = GetState();
   std::lock_guard<std::mutex> lock(state.Mutex);
   state.Files.reset();
   state.Count = 0;
   state.LastDump.clear();
}

bool CrashDump::IsEnabled() noexcept
{
   auto& state = GetState();
   std::lock_guard<std::mutex> lock(state.Mutex);
   return state.Files.has_value();
}

void CrashDump::SetFullMemory(bool bFullMemory) noexcept
{
   auto& state = GetState();
   std::lock_guard<std::mutex> lock(state.Mutex);
   state.bFullMemory = bFullMemory;
}

std::filesystem::path CrashDump::Write(_EXCEPTION_POINTERS* pExceptionPointers) noexcept
{
   auto file = WriteDump(pExceptionPointers);
   if (!file.empty())
   {
      try
      {
         WBFL_LOG(Category, Info, _T("Diagnostic file written: {}"), file._tstring());
      }
      catch (...) // conformance: noexcept; the dump is written even if it can't be logged
      { // coverage: only if logging fails
      }
   }
   return file;
}

std::filesystem::path CrashDump::GetLastDump()
{
   auto& state = GetState();
   std::lock_guard<std::mutex> lock(state.Mutex);
   return state.LastDump;
}

void CrashDump::InstallUnhandledExceptionFilter()
{
   // Stack the filter can use after a stack overflow on this thread
   ULONG guarantee = 64 * 1024;
   ::SetThreadStackGuarantee(&guarantee);

   ::SetUnhandledExceptionFilter(CrashFilter);
}
