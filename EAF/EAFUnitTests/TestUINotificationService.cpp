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
#include <EAF\EAFUINotificationService.h>
#include <EAF\EAFCommandLineBoundary.h>
#include <System\LogSinks.h>
#include <System\XProgrammingError.h>
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;

namespace
{
   // The UI notification service during a command-line run (an interactive session shows message boxes, which a
   // unit test can't answer). A folder of its own for the run's .err file; the command-line state is reset before
   // and after.
   struct BatchRun
   {
      std::filesystem::path Folder;
      std::shared_ptr<WBFL::System::CaptureLogSink> Log;

      BatchRun()
      {
         Reset();
         Folder = std::filesystem::temp_directory_path() / (_T("EAFUnitTests_UINotification_") + std::to_wstring(::GetCurrentProcessId()) + _T("_") + std::to_wstring(++s_Count));
         std::filesystem::remove_all(Folder);
         std::filesystem::create_directories(Folder);
         Log = std::make_shared<WBFL::System::CaptureLogSink>();
         WBFL::System::Logger::AddSink(Log);
         CommandLine::BeginRun(ErrorFile(), _T("Error running the command line: test"), _T("C:\\Logs\\BridgeLink.log"), false);
      }

      ~BatchRun()
      {
         Reset();
         std::error_code ec;
         std::filesystem::remove_all(Folder, ec);
      }

      static void Reset()
      {
         CommandLine::EndRun();
         WBFL::System::Logger::Reset();
      }

      std::_tstring ErrorFile() const { return (Folder / _T("input.err")).native(); }

      std::string ReadErrorFile() const
      {
         std::ifstream is(ErrorFile());
         std::stringstream ss;
         ss << is.rdbuf();
         return ss.str();
      }

      bool Logged(WBFL::System::LogSeverity severity, LPCTSTR text) const
      {
         return Log->Contains(severity, _T(""), text);
      }

      static inline int s_Count = 0;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestUINotificationService)
   {
   public:
      TEST_METHOD(Notify_Error_InACommandLineRun_WritesTheErrFile_AndFailsTheRun)
      {
         BatchRun run;
         UI::NotificationService service;

         service.Notify(NotificationSeverity::Error, _T("An error occurred while opening bridge.pgs"));

         Assert::IsTrue(CommandLine::HasFailed());
         Assert::IsTrue(run.ReadErrorFile().find("An error occurred while opening bridge.pgs") != std::string::npos);
         Assert::IsTrue(run.Logged(WBFL::System::LogSeverity::Error, _T("An error occurred while opening bridge.pgs")));
      }

      TEST_METHOD(Notify_WarningOrInformation_InACommandLineRun_IsOnlyLogged)
      {
         BatchRun run;
         UI::NotificationService service;

         service.Notify(NotificationSeverity::Warning, _T("Some girders weren't designed"));
         service.Notify(NotificationSeverity::Information, _T("The file was converted"));

         Assert::IsFalse(CommandLine::HasFailed());
         Assert::IsFalse(std::filesystem::exists(run.ErrorFile()));
         Assert::IsTrue(run.Logged(WBFL::System::LogSeverity::Warning, _T("Some girders weren't designed")));
         Assert::IsTrue(run.Logged(WBFL::System::LogSeverity::Info, _T("The file was converted")));
      }

      TEST_METHOD(Ask_InACommandLineRun_TakesTheDefault_AndDoesNotFailTheRun)
      {
         BatchRun run;
         UI::NotificationService service;

         IndexType answer = service.Ask(_T("Save changes to bridge.pgs?"), { _T("Yes"), _T("No"), _T("Cancel") }, 1);

         Assert::AreEqual((IndexType)1, answer);
         Assert::IsFalse(CommandLine::HasFailed());
         Assert::IsTrue(run.Logged(WBFL::System::LogSeverity::Info, _T("Save changes to bridge.pgs?")));
      }

      TEST_METHOD(Ask_BadDefault_IsAProgrammingError)
      {
         BatchRun run;
         UI::NotificationService service;

         Assert::ExpectException<WBFL::System::XProgrammingError>([&] { service.Ask(_T("Save?"), { _T("Yes"), _T("No") }, 2); });
      }
   };
}
