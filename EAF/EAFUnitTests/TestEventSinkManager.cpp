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
#include <EAF\EventSinkManager.h>
#include <EAF\EAFExceptions.h>
#include <System\LogSinks.h>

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

   enum class SinkFailedReason { Failed };
   class XSinkFailed : public XBaseT<XSinkFailed, SinkFailedReason>
   {
   public:
      using Reason = SinkFailedReason;
      using XBaseT::XBaseT;
   };

   // An event sink interface, as an agent's would be
   class ITestEvents
   {
   public:
      virtual ~ITestEvents() = default;
      virtual int OnValueChanged(int value) = 0; // a return value, as today's HRESULTs, is ignored
   };

   // A sink that records what it was told
   class RecordingSink : public ITestEvents
   {
   public:
      std::vector<int> Values;
      int OnValueChanged(int value) override
      {
         Values.push_back(value);
         return 0;
      }
   };

   // A sink that throws (a bug), and can discard its results
   class ThrowingSink : public ITestEvents, public IInvalidateAll
   {
   public:
      int InvalidateCount = 0;
      int OnValueChanged(int) override
      {
         throw XSinkFailed(XSinkFailed::Reason::Failed, _T(__FILE__), __LINE__);
      }
      void InvalidateAll() noexcept override
      {
         InvalidateCount++;
      }
   };

   // A sink that throws and can't discard its results
   class UnrecoverableSink : public ITestEvents
   {
   public:
      int OnValueChanged(int) override
      {
         throw XSinkFailed(XSinkFailed::Reason::Failed, _T(__FILE__), __LINE__);
      }
   };

   using Manager = EventSinkManager<ITestEvents>;
}

namespace EAFUnitTests
{
   TEST_CLASS(TestEventSinkManager)
   {
   public:
      TEST_METHOD(Fire_CallsEveryLiveSink_WithAMemberFunction)
      {
         Manager manager;
         auto a = std::make_shared<RecordingSink>();
         auto b = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(a);
         manager.RegisterEventSink(b);

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 7);

         Assert::AreEqual((size_t)1, a->Values.size());
         Assert::AreEqual(7, a->Values[0]);
         Assert::AreEqual((size_t)1, b->Values.size());
      }

      TEST_METHOD(Fire_CallsEveryLiveSink_WithAFunction)
      {
         Manager manager;
         auto a = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(a);

         int value = 3;
         manager.Fire(_T("ValueChanged"), [&](ITestEvents& sink) { sink.OnValueChanged(value * 2); });

         Assert::AreEqual((size_t)1, a->Values.size());
         Assert::AreEqual(6, a->Values[0]);
      }

      TEST_METHOD(Fire_SkipsSinksThatAreGone)
      {
         Manager manager;
         auto a = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(a);
         {
            auto gone = std::make_shared<RecordingSink>();
            manager.RegisterEventSink(gone);
         }

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1); // doesn't touch the destroyed sink
         Assert::AreEqual((size_t)1, a->Values.size());
      }

      TEST_METHOD(Fire_WithNoSinks_DoesNothing)
      {
         Manager manager;
         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1);
      }

      TEST_METHOD(ASinkThatThrows_IsLoggedAndInvalidated_AndTheOthersStillGetTheEvent)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Manager manager;
         auto before = std::make_shared<RecordingSink>();
         auto throwing = std::make_shared<ThrowingSink>();
         auto after = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(before);
         manager.RegisterEventSink(throwing);
         manager.RegisterEventSink(after);

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 4); // doesn't throw

         Assert::AreEqual((size_t)1, before->Values.size());
         Assert::AreEqual((size_t)1, after->Values.size());
         Assert::AreEqual(1, throwing->InvalidateCount);

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size()); // logged once
         Assert::IsTrue(records[0].Severity == LogSeverity::Error);
         Assert::AreEqual(_T("EAF.Events"), records[0].Category.c_str());
         Assert::IsTrue(records[0].Exception.has_value());
         auto scope = records[0].GetScopeText();
         Assert::IsTrue(scope.find(_T("ValueChanged")) != std::_tstring::npos);
         Assert::IsTrue(scope.find(_T("ThrowingSink")) != std::_tstring::npos);
         Assert::IsTrue(scope.find(_T("its results were discarded")) != std::_tstring::npos);
      }

      TEST_METHOD(ASinkThatThrowsAndCantRecover_IsShutDown_AfterTheOthersGetTheEvent)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Manager manager;
         auto unrecoverable = std::make_shared<UnrecoverableSink>();
         auto after = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(unrecoverable);
         manager.RegisterEventSink(after);

         try
         {
            manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 4);
            Assert::Fail(_T("Fire didn't throw"));
         }
         catch (const XShutDown& ex)
         {
            Assert::IsTrue(XShutDown::Reason::CorruptState == ex.GetReasonCode());
            Assert::AreEqual(_T("ValueChanged"), ex.FindContextValue(_T("event"))->c_str());
            Assert::IsTrue(ex.FindContextValue(_T("sink"))->find(_T("UnrecoverableSink")) != std::_tstring::npos);
            Assert::IsTrue(ex.GetCause() != nullptr);
         }

         Assert::AreEqual((size_t)1, after->Values.size()); // still told
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T("EAF.Events"), _T("")));
      }

      TEST_METHOD(ASinkMayUnregisterSinksWhileTheEventIsFired)
      {
         Manager manager;
         auto other = std::make_shared<RecordingSink>();

         class UnregisteringSink : public ITestEvents
         {
         public:
            Manager* pManager = nullptr;
            IDType OtherCookie = INVALID_ID;
            int OnValueChanged(int) override
            {
               pManager->UnregisterEventSink(OtherCookie);
               return 0;
            }
         };
         auto unregistering = std::make_shared<UnregisteringSink>();
         unregistering->pManager = &manager;
         manager.RegisterEventSink(unregistering);
         unregistering->OtherCookie = manager.RegisterEventSink(other);

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1);
         Assert::AreEqual((size_t)1, other->Values.size()); // it was live when the event was fired

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 2);
         Assert::AreEqual((size_t)1, other->Values.size()); // unregistered now
      }

      TEST_METHOD(Fire_IsLoggedAtDebug_InTheEventCategory)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         capture->SetLevel(LogSeverity::Debug);
         WBFL::System::Logger::AddSink(capture);

         Manager manager;
         auto a = std::make_shared<RecordingSink>();
         manager.RegisterEventSink(a);
         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1);
         Assert::IsTrue(capture->Contains(LogSeverity::Debug, _T("EAF.Events"), _T("Event ValueChanged fired to 1 sinks")));

         manager.SetEventLogCategory(_T("PGS.Events"));
         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1);
         Assert::IsTrue(capture->Contains(LogSeverity::Debug, _T("PGS.Events"), _T("Event ValueChanged fired to 1 sinks")));
      }

      TEST_METHOD(UnregisterEventSink)
      {
         Manager manager;
         auto a = std::make_shared<RecordingSink>();
         auto cookie = manager.RegisterEventSink(a);
         Assert::IsTrue(manager.UnregisterEventSink(cookie));
         Assert::IsFalse(manager.UnregisterEventSink(cookie)); // not registered any more

         manager.Fire(_T("ValueChanged"), &ITestEvents::OnValueChanged, 1);
         Assert::IsTrue(a->Values.empty());
      }
   };
}
