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
#include <EAF\NotificationService.h>
#include <System\LogSinks.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   struct LoggerReset
   {
      LoggerReset() { WBFL::System::Logger::Reset(); }
      ~LoggerReset() { WBFL::System::Logger::Reset(); }
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestNotificationService)
   {
   public:
      TEST_METHOD(Notify_LogsAtTheMatchingSeverity)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         LoggingNotificationService service;
         service.Notify(NotificationSeverity::Information, _T("The file was converted."));
         service.Notify(NotificationSeverity::Warning, _T("A library entry was replaced."));
         service.Notify(NotificationSeverity::Error, _T("The file couldn't be opened."));

         Assert::AreEqual((IndexType)3, capture->GetCount());
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("EAF.Notifications"), _T("The file was converted.")));
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("EAF.Notifications"), _T("A library entry was replaced.")));
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T("EAF.Notifications"), _T("The file couldn't be opened.")));
      }

      TEST_METHOD(Ask_TakesTheDefaultAndLogsIt)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         LoggingNotificationService service(_T("PGS.Notifications"));
         auto answer = service.Ask(_T("Disable the plug-in?"), { _T("Yes"), _T("No") }, 1);

         Assert::AreEqual((IndexType)1, answer);
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("PGS.Notifications"), _T("Disable the plug-in? Answered \"No\" (no one to ask)")));
      }

      TEST_METHOD(Ask_WithADefaultThatIsntAChoice_IsAProgrammingError)
      {
         LoggingNotificationService service;
         try
         {
            service.Ask(_T("Continue?"), { _T("Yes"), _T("No") }, 2);
            Assert::Fail(_T("the bad default was accepted"));
         }
         catch (const XProgrammingError& ex)
         {
            Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == ex.GetReasonCode());
         }
      }

      TEST_METHOD(AnAnswer_CanBeGivenBeforehand)
      {
         LoggingNotificationService service;
         Assert::IsFalse(service.GetAnswer(_T("Test.Color")).has_value());
         service.SetAnswer(_T("Test.Color"), _T("Red"));
         service.SetAnswer(_T("Test.Color"), _T("Blue"));
         Assert::AreEqual(std::_tstring(_T("Blue")), service.GetAnswer(_T("Test.Color")).value());
         Assert::IsFalse(service.GetAnswer(_T("Test.Size")).has_value());
         service.SetAnswer(_T("Test.Color"), std::nullopt);
         Assert::IsFalse(service.GetAnswer(_T("Test.Color")).has_value());
      }

      TEST_METHOD(AHostImplementsTheInterface)
      {
         // a host's own service (the UI's shows message boxes); callers use only the interface
         class RecordingService : public INotificationService
         {
         public:
            std::vector<std::_tstring> Messages;
            bool CanAsk() const override { return true; }
            void Notify(NotificationSeverity, const std::_tstring& message) override { Messages.push_back(message); }
            IndexType Ask(const std::_tstring&, const std::vector<std::_tstring>&, IndexType) override { return 0; }
         };

         RecordingService host;
         INotificationService& service = host;
         Assert::IsTrue(service.CanAsk());
         Assert::IsFalse(LoggingNotificationService().CanAsk());
         service.Notify(NotificationSeverity::Warning, _T("message"));
         Assert::AreEqual((size_t)1, host.Messages.size());
         Assert::AreEqual((IndexType)0, service.Ask(_T("question"), { _T("Yes"), _T("No") }, 1));
      }
   };
}
