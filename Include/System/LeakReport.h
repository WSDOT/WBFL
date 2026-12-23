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

// Leak reports for Debug builds, from the C run time's debug heap.
//
// A unit test DLL turns the report on with one line, in its pch.cpp:
//
//    #include <System/LeakReport.h>
//    WBFL_TEST_LEAK_REPORT();
//
// When the test process exits, the C run time lists every block allocated with malloc or new that was never freed,
// in <test DLL name>.leaks.txt next to the DLL (and in the debugger's Output window). The file is rewritten by each
// run. It gets only what is reported after the tests finish: messages written as the DLLs unload, then the leaks,
// under "Detected memory leaks!". Without that line, nothing leaked. Each block shows its allocation number, {1234}: to find where it was
// allocated, rerun the tests under the debugger with _CrtSetBreakAlloc(1234) at the start of the module.
// Release and AddressSanitizer builds do nothing.
//
// Objects that are created once and deliberately never freed (state that must survive static destruction)
// are allocated inside an UntrackedAllocations scope, so they aren't reported.

#include <crtdbg.h>
#include <cstdlib>
#include <cwchar>
#include <Windows.h>
#include <System/Logger.h>

namespace WBFL
{
   namespace Debug
   {
#if defined _DEBUG && !defined __SANITIZE_ADDRESS__ // ASan replaces the debug heap, so there is no leak report under it
      /// Turns on the C run time's leak check at process exit. Returns the report file, created empty, or INVALID_HANDLE_VALUE.
      inline HANDLE EnableLeakReport(const wchar_t* path) noexcept
      {
         HANDLE hFile = ::CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
         if (hFile != INVALID_HANDLE_VALUE)
         {
            _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
         }
         return hFile;
      }

      /// Sends the C run time's reports from now on, which include the leak dump, to the file as well as the debugger.
      /// Called once the tests are done, so the file doesn't fill with the trace messages written while they run.
      inline void WriteReportsTo(HANDLE hFile) noexcept
      {
         if (hFile == INVALID_HANDLE_VALUE) return;
         _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
         _CrtSetReportFile(_CRT_WARN, hFile); // left open: the leaks are written as the process exits
      }

      /// While it exists, new allocations aren't tracked by the debug heap and never appear in a leak report.
      /// For objects that are deliberately never freed. The setting is process-wide: allocations made by
      /// other threads at the same time aren't tracked either.
      class UntrackedAllocations
      {
      public:
         UntrackedAllocations() noexcept : m_OldFlags(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG))
         {
            _CrtSetDbgFlag(m_OldFlags & ~_CRTDBG_ALLOC_MEM_DF);
         }
         ~UntrackedAllocations() { _CrtSetDbgFlag(m_OldFlags); }
         UntrackedAllocations(const UntrackedAllocations&) = delete;
         UntrackedAllocations& operator=(const UntrackedAllocations&) = delete;
      private:
         int m_OldFlags;
      };

      /// Turns on the leak report for the module that contains it, writing <module name>.leaks.txt next to the module.
      /// Use WBFL_TEST_LEAK_REPORT() rather than this class.
      ///
      /// When the module unloads (the tests are done), it frees the logger's flight recorder, which lives until the
      /// process ends, and starts writing reports to the file. A module that uses MFC gets MFC's leak dump, written when
      /// MFC unloads; other modules get the C run time's, written last.
      class ModuleLeakReport
      {
      public:
         ~ModuleLeakReport()
         {
            WBFL::System::Logger::ReleaseMemory();
            if (0 < ChangeModuleCount(-1))
            {
               // another test DLL in this process unloads later and writes the report, which covers the whole process
               if (m_hFile != INVALID_HANDLE_VALUE) // coverage: runs while the module unloads, after coverage is measured
               {
                  const char note[] = "This test DLL shared its process with other test DLLs. The leak report covers the whole process\r\n" // coverage: runs while the module unloads, after coverage is measured
                                      "and is in the .leaks.txt file of the last of them to unload. Run each test DLL in its own process\r\n"
                                      "(as vstest.console does) for a report of this DLL alone.\r\n";
                  DWORD written = 0; // coverage: runs while the module unloads, after coverage is measured
                  ::WriteFile(m_hFile, note, sizeof(note) - 1, &written, nullptr); // coverage: runs while the module unloads, after coverage is measured
                  ::CloseHandle(m_hFile); // coverage: runs while the module unloads, after coverage is measured
               }
               return; // coverage: runs while the module unloads, after coverage is measured
            }
            WriteReportsTo(m_hFile);
         }

         ModuleLeakReport() noexcept
         {
            HMODULE hModule = nullptr;
            if (!::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(this), &hModule)) return;
            wchar_t path[MAX_PATH + 16];
            DWORD n = ::GetModuleFileNameW(hModule, path, MAX_PATH);
            if (n == 0 || MAX_PATH <= n) return;
            wchar_t* dot = wcsrchr(path, L'.');
            if (dot == nullptr) dot = path + n;
            wcscpy_s(dot, path + _countof(path) - dot, L".leaks.txt");
            m_hFile = EnableLeakReport(path);
            ChangeModuleCount(+1);
         }

      private:
         HANDLE m_hFile = INVALID_HANDLE_VALUE;

         // The number of test DLLs in this process with a leak report, kept in a process environment variable
         // because each DLL has its own copy of this header's code. DLLs load and unload one at a time, under the loader lock.
         static int ChangeModuleCount(int change) noexcept
         {
            const wchar_t* name = L"WBFL_LEAK_REPORT_MODULES";
            wchar_t text[16] = L"0";
            ::GetEnvironmentVariableW(name, text, _countof(text));
            int count = _wtoi(text) + change;
            swprintf_s(text, L"%d", count);
            ::SetEnvironmentVariableW(name, text);
            return count;
         }
      };
#else
      inline void* EnableLeakReport(const wchar_t*) noexcept { return nullptr; }
      inline void WriteReportsTo(void*) noexcept {}
      // does nothing outside a Debug build; the constructor and destructor keep an unused-variable warning away
      class UntrackedAllocations
      {
      public:
         UntrackedAllocations() noexcept {}
         ~UntrackedAllocations() {}
         UntrackedAllocations(const UntrackedAllocations&) = delete;
         UntrackedAllocations& operator=(const UntrackedAllocations&) = delete;
      };
      class ModuleLeakReport {};
#endif
   };
};

/// Turns on the leak report for a unit test DLL. Put it once in the DLL's pch.cpp.
#define WBFL_TEST_LEAK_REPORT() static ::WBFL::Debug::ModuleLeakReport wbflModuleLeakReport
