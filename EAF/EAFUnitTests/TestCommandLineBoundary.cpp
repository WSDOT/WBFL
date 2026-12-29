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

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EAFCommandLineBoundary.h>
#include <EAF\EAFExceptions.h>
#include <System\LogSinks.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   // A folder of its own for each test, removed afterwards; the command-line state is reset before and after
   struct CommandLineTest
   {
      std::filesystem::path Folder;

      CommandLineTest()
      {
         Reset();
         Folder = std::filesystem::temp_directory_path() / (_T("EAFUnitTests_CommandLine_") + std::to_wstring(::GetCurrentProcessId()) + _T("_") + std::to_wstring(++s_Count));
         std::filesystem::remove_all(Folder);
         std::filesystem::create_directories(Folder);
      }

      ~CommandLineTest()
      {
         Reset();
         std::error_code ec;
         std::filesystem::remove_all(Folder, ec);
      }

      static void Reset()
      {
         CommandLine::RemoveMessageBoxHook();
         CommandLine::EndRun();
         WBFL::System::Logger::Reset();
      }

      std::_tstring Path(LPCTSTR name) const { return (Folder / name).native(); }

      void Begin()
      {
         CommandLine::BeginRun(Path(_T("input.err")), _T("Error running the command line: test"), _T("C:\\Logs\\BridgeLink.log"), false);
      }

      static std::string Read(const std::_tstring& path)
      {
         std::ifstream is(path);
         std::stringstream ss;
         ss << is.rdbuf();
         return ss.str();
      }

      static inline int s_Count = 0;
   };

   bool Contains(const std::string& text, const char* part)
   {
      return text.find(part) != std::string::npos;
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestCommandLineBoundary)
   {
   public:
      TEST_METHOD(Run_ReturnsTrue_AndWritesNothing_WhenNothingIsThrown)
      {
         CommandLineTest test;
         test.Begin();
         bool bRan = false;

         Assert::IsTrue(CommandLine::Run(test.Path(_T("out.err")), _T("Error running Test report for input file: a.pgs"), _T("Test report"), [&] { bRan = true; }));

         Assert::IsTrue(bRan);
         Assert::IsFalse(CommandLine::HasFailed());
         Assert::IsFalse(std::filesystem::exists(test.Path(_T("out.err"))));
         Assert::IsFalse(std::filesystem::exists(test.Path(_T("input.err"))));
      }

      TEST_METHOD(Run_WritesTheHeader_TheLogPath_AndTheFailure)
      {
         CommandLineTest test;
         test.Begin();
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         bool bSucceeded = CommandLine::Run(test.Path(_T("out.err")), _T("Error running Test report for input file: a.pgs"), _T("Test report"), [] { throw std::runtime_error("the disk is full"); }); // conformance: a bug's exception, as the boundary sees it

         Assert::IsFalse(bSucceeded);
         Assert::IsTrue(CommandLine::HasFailed());
         auto text = CommandLineTest::Read(test.Path(_T("out.err")));
         Assert::IsTrue(text.rfind("Error running Test report for input file: a.pgs\n", 0) == 0); // the header comes first
         Assert::IsTrue(Contains(text, "Details are in the log: C:\\Logs\\BridgeLink.log"));
         Assert::IsTrue(Contains(text, "the disk is full"));
         Assert::IsFalse(std::filesystem::exists(test.Path(_T("input.err")))); // the handler's file, not the default

         // logged once, by the boundary
         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::AreEqual(CommandLine::LogCategory, records[0].Category.c_str());
      }

      TEST_METHOD(Run_WritesTheApplicationsMessage)
      {
         CommandLineTest test;
         test.Begin();

         CommandLine::Run(test.Path(_T("out.err")), _T("header"), _T("Test report"), []
            {
               XUnwind ex(XUnwind::Reason::General, _T("f.cpp"), 1);
               ex.SetUserMessage(_T("The girder index is out of range"));
               throw ex;
            });

         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("out.err"))), "The girder index is out of range"));
      }

      TEST_METHOD(Run_KeepsTheLinesAHandlerWrote)
      {
         CommandLineTest test;
         test.Begin();
         auto file = test.Path(_T("out.err"));

         CommandLine::Run(file, _T("header"), _T("Test report"), [&]
            {
               std::ofstream os(file); // PGSuper's test report writes its own lines to the same file
               os << "Design Failed for span 1 girder 2" << std::endl;
               os.close();
               throw std::runtime_error("design failed"); // conformance: a bug's exception, as the boundary sees it
            });

         auto text = CommandLineTest::Read(file);
         Assert::IsTrue(text.rfind("Design Failed for span 1 girder 2\n", 0) == 0);
         Assert::IsTrue(Contains(text, "design failed"));
      }

      TEST_METHOD(AStaleFileFromAnEarlierRun_IsReplaced)
      {
         CommandLineTest test;
         auto file = test.Path(_T("out.err"));
         {
            std::ofstream os(file);
            os << "an old failure" << std::endl;
         }
         std::filesystem::last_write_time(file, std::filesystem::file_time_type::clock::now() - std::chrono::hours(1));
         test.Begin();

         CommandLine::Run(file, _T("header"), _T("Test report"), [] { throw std::runtime_error("a new failure"); }); // conformance: a bug's exception, as the boundary sees it

         auto text = CommandLineTest::Read(file);
         Assert::IsFalse(Contains(text, "an old failure"));
         Assert::IsTrue(text.rfind("header\n", 0) == 0);
         Assert::IsTrue(Contains(text, "a new failure"));
      }

      TEST_METHOD(AStaleFileTheHandlerRewrote_IsKept)
      {
         CommandLineTest test;
         auto file = test.Path(_T("out.err"));
         {
            std::ofstream os(file);
            os << "an old failure" << std::endl;
         }
         test.Begin();

         CommandLine::Run(file, _T("header"), _T("Test report"), [&]
            {
               std::ofstream os(file); // the handler starts the file afresh (as PGSuper's test report does) and writes to it
               os << "Girder value is out of range for this bridge" << std::endl;
               os.close();
               throw std::runtime_error("the report failed"); // conformance: a bug's exception, as the boundary sees it
            });

         auto text = CommandLineTest::Read(file);
         Assert::IsTrue(text.rfind("Girder value is out of range for this bridge\n", 0) == 0);
         Assert::IsFalse(Contains(text, "an old failure"));
         Assert::IsTrue(Contains(text, "the report failed"));
      }

      TEST_METHOD(SeveralFailures_AreAppended_UnderOneHeader)
      {
         CommandLineTest test;
         test.Begin();

         CommandLine::ReportError(_T("first"));
         CommandLine::ReportError(_T("second"));

         auto text = CommandLineTest::Read(test.Path(_T("input.err")));
         Assert::AreEqual(std::string("Error running the command line: test\nDetails are in the log: C:\\Logs\\BridgeLink.log\nfirst\nsecond\n"), text);
      }

      TEST_METHOD(ReportError_BeforeAHandlerNamesAFile_GoesToTheDefaultFile)
      {
         CommandLineTest test;
         test.Begin();

         CommandLine::ReportError(_T("The file could not be opened"));

         Assert::IsTrue(CommandLine::HasFailed());
         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("input.err"))), "The file could not be opened"));
      }

      TEST_METHOD(ErrorFileScopes_Nest)
      {
         CommandLineTest test;
         test.Begin();
         {
            CommandLine::ErrorFileScope outer(test.Path(_T("outer.err")), _T("outer"));
            {
               CommandLine::ErrorFileScope inner(test.Path(_T("inner.err")), _T("inner"));
               CommandLine::ReportError(_T("in the inner scope"));
            }
            CommandLine::ReportError(_T("in the outer scope"));
         }

         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("inner.err"))), "in the inner scope"));
         Assert::IsFalse(Contains(CommandLineTest::Read(test.Path(_T("inner.err"))), "in the outer scope"));
         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("outer.err"))), "in the outer scope"));
      }

      TEST_METHOD(ReportError_OutsideARun_OnlyLogs)
      {
         CommandLineTest test;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         CommandLine::ReportError(_T("no run"));

         Assert::IsFalse(CommandLine::IsActive());
         Assert::IsFalse(std::filesystem::exists(test.Path(_T("input.err"))));
         Assert::AreEqual((size_t)1, capture->GetRecords().size());
      }

      TEST_METHOD(Run_ReportsAnMfcException_AndDeletesIt)
      {
         CommandLineTest test;
         test.Begin();

         bool bSucceeded = CommandLine::Run(test.Path(_T("out.err")), _T("header"), _T("Test report"), [] { AfxThrowUserException(); });

         Assert::IsFalse(bSucceeded);
         Assert::IsTrue(CommandLine::HasFailed());
         Assert::IsTrue(std::filesystem::exists(test.Path(_T("out.err"))));
      }

      TEST_METHOD(OnTerminate_SaysSoInTheErrFile)
      {
         CommandLineTest test;
         test.Begin();

         CommandLine::OnTerminate();

         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("input.err"))), "The program ended"));
      }

      TEST_METHOD(GetCautiousAnswer_PrefersNoCancelOrAbort)
      {
         Assert::AreEqual(IDOK, CommandLine::GetCautiousAnswer(MB_OK | MB_ICONSTOP));
         Assert::AreEqual(IDNO, CommandLine::GetCautiousAnswer(MB_YESNO | MB_ICONQUESTION));
         Assert::AreEqual(IDCANCEL, CommandLine::GetCautiousAnswer(MB_OKCANCEL));
         Assert::AreEqual(IDCANCEL, CommandLine::GetCautiousAnswer(MB_YESNOCANCEL));
         Assert::AreEqual(IDCANCEL, CommandLine::GetCautiousAnswer(MB_RETRYCANCEL));
         Assert::AreEqual(IDCANCEL, CommandLine::GetCautiousAnswer(MB_CANCELTRYCONTINUE));
         Assert::AreEqual(IDABORT, CommandLine::GetCautiousAnswer(MB_ABORTRETRYIGNORE));
      }

      TEST_METHOD(TheHook_AnswersAMessageBox_AndReportsItsText)
      {
         CommandLineTest test;
         test.Begin();
         CommandLine::InstallMessageBoxHook();

         // If the hook doesn't close the box, a watchdog does (answering Yes), so the test fails instead of hanging
         std::atomic<bool> bDone{ false };
         std::thread watchdog([&]
            {
               for (int i = 0; i < 100 && !bDone; i++)
               {
                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
               }
               if (!bDone)
               {
                  if (HWND hWnd = ::FindWindow(_T("#32770"), _T("EAFUnitTests command line")))
                  {
                     ::PostMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDYES, BN_CLICKED), 0);
                  }
               }
            });

         int answer = ::MessageBox(nullptr, _T("Save the changes?"), _T("EAFUnitTests command line"), MB_YESNO | MB_ICONQUESTION);
         bDone = true;
         watchdog.join();

         Assert::AreEqual(IDNO, answer);
         Assert::IsTrue(CommandLine::HasFailed());
         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("input.err"))), "Save the changes?"));
      }

      TEST_METHOD(TheHook_AnswersAgain_WhenTheFirstAnswerIsLost)
      {
         CommandLineTest test;
         test.Begin();

         // This hook is installed first, so it is called after the command line's hook. It removes the first answer only:
         // the box can be activated again, when the focus comes back to it from another program
         static int nLost;
         nLost = 0;
         HHOOK hLoseAnswer = ::SetWindowsHookEx(WH_CBT, [](int nCode, WPARAM wParam, LPARAM lParam) -> LRESULT
            {
               MSG msg;
               if (nCode == HCBT_ACTIVATE && nLost == 0 && ::PeekMessage(&msg, (HWND)wParam, WM_COMMAND, WM_COMMAND, PM_REMOVE)) nLost++;
               return ::CallNextHookEx(nullptr, nCode, wParam, lParam);
            }, nullptr, ::GetCurrentThreadId());
         CommandLine::InstallMessageBoxHook();

         // If the hook doesn't close the box, a watchdog does (answering Yes), so the test fails instead of hanging
         std::atomic<bool> bDone{ false };
         std::thread watchdog([&]
            {
               for (int i = 0; i < 100 && !bDone; i++)
               {
                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
               }
               if (!bDone)
               {
                  if (HWND hWnd = ::FindWindow(_T("#32770"), _T("EAFUnitTests command line")))
                  {
                     ::PostMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDYES, BN_CLICKED), 0);
                  }
               }
            });

         int answer = ::MessageBox(nullptr, _T("Save the changes?"), _T("EAFUnitTests command line"), MB_YESNO | MB_ICONQUESTION);
         bDone = true;
         watchdog.join();
         ::UnhookWindowsHookEx(hLoseAnswer);

         Assert::AreEqual(1, nLost);
         Assert::AreEqual(IDNO, answer);
         Assert::IsTrue(CommandLine::HasFailed());
         Assert::IsTrue(Contains(CommandLineTest::Read(test.Path(_T("input.err"))), "Save the changes?"));
      }
   };
}
