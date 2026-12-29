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
#include <EAF\Boundary.h>
#include <EAF\EAFExceptions.h>
#include <System\LogSinks.h>
#include <System\CrashDump.h>
#include <System\SessionFiles.h>
#include <filesystem>
#include <System\XProgrammingError.h>
#include <new>
#include <stdexcept>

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

   template <class X>
   std::exception_ptr MakeException(X ex)
   {
      return std::make_exception_ptr(std::move(ex));
   }

   enum class AppInputReason { SpanLengthMustBePositive };
   class AppInput : public XBaseT<AppInput, AppInputReason, XUnwind>
   {
   public:
      using Reason = AppInputReason;
      using XBaseT::XBaseT;
      LogSeverity GetLogSeverity() const noexcept override { return LogSeverity::Warning; }
      std::_tstring GetUserMessage() const override { return _T("Span length must be positive."); }
   };

   enum class LibraryReason { Failed };
   class XLibrary : public XBaseT<XLibrary, LibraryReason>
   {
   public:
      using Reason = LibraryReason;
      using XBaseT::XBaseT;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestBoundary)
   {
   public:
      TEST_METHOD(Classify_XUnwind_IsARequestThatFailed)
      {
         XUnwind ex(XUnwind::Reason::General, _T("f.cpp"), 1);
         ex.SetUserMessage(_T("The girder can't be designed."));
         auto failure = Boundary::Classify(MakeException(ex));

         Assert::IsTrue(FailureKind::RequestFailed == failure.Kind);
         Assert::IsTrue(LogSeverity::Error == failure.Severity);
         Assert::AreEqual(_T("The girder can't be designed."), failure.UserMessage.c_str());
         Assert::IsFalse(failure.AttemptSave);
         Assert::IsFalse(failure.IsUnexpected());
         Assert::IsTrue(failure.Exception != nullptr);
      }

      TEST_METHOD(Classify_ARejection_IsLoggedAtWarning_WithTheApplicationsMessage)
      {
         auto failure = Boundary::Classify(MakeException(AppInput(AppInput::Reason::SpanLengthMustBePositive, _T("f.cpp"), 1)));
         Assert::IsTrue(FailureKind::RequestFailed == failure.Kind);
         Assert::IsTrue(LogSeverity::Warning == failure.Severity);
         Assert::AreEqual(_T("Span length must be positive."), failure.UserMessage.c_str());
      }

      TEST_METHOD(Classify_XShutDown_IsFatal)
      {
         XShutDown ex(XShutDown::Reason::CorruptState, _T("f.cpp"), 1);
         ex.SetUserMessage(_T("The bridge model is damaged."));
         ex.SetAttemptSave(false);
         auto failure = Boundary::Classify(MakeException(ex));

         Assert::IsTrue(FailureKind::Fatal == failure.Kind);
         Assert::IsTrue(LogSeverity::Critical == failure.Severity);
         Assert::AreEqual(_T("The bridge model is damaged."), failure.UserMessage.c_str());
         Assert::IsFalse(failure.AttemptSave);
         Assert::IsFalse(failure.IsUnexpected());

         auto withSave = Boundary::Classify(MakeException(XShutDown(XShutDown::Reason::General, _T("f.cpp"), 1)));
         Assert::IsTrue(withSave.AttemptSave);
      }

      TEST_METHOD(Classify_APreconditionFailure_IsAProgrammingError)
      {
         auto failure = Boundary::Classify(MakeException(XProgrammingError(XProgrammingError::Reason::IndexOutOfRange, _T("i < n"), _T("7 < 5"), _T("Func"), _T("f.cpp"), 1)));
         Assert::IsTrue(FailureKind::ProgrammingError == failure.Kind);
         Assert::IsTrue(LogSeverity::Error == failure.Severity);
         Assert::IsTrue(failure.UserMessage.empty()); // the host's generic message
         Assert::IsTrue(failure.IsUnexpected());
      }

      TEST_METHOD(Classify_AnythingElse_IsUnknown_AndCritical)
      {
         std::vector<std::exception_ptr> others{
            MakeException(XLibrary(XLibrary::Reason::Failed, _T("f.cpp"), 1)), // a library exception nobody translated
            MakeException(std::runtime_error("standard library")),
            MakeException(std::bad_alloc()),                                   // out of memory
            MakeException(42),                                                 // not a std::exception at all
            std::exception_ptr()                                               // nothing
         };

         for (const auto& ex : others)
         {
            auto failure = Boundary::Classify(ex);
            Assert::IsTrue(FailureKind::Unknown == failure.Kind);
            Assert::IsTrue(LogSeverity::Critical == failure.Severity);
            Assert::IsTrue(failure.UserMessage.empty());
            Assert::IsTrue(failure.IsUnexpected());
         }
      }

      TEST_METHOD(Handle_LogsOnce_AtTheFailuresSeverity)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         auto failure = Boundary::Handle(_T("PGS.Boundary"), MakeException(std::runtime_error("bug")));

         Assert::IsTrue(FailureKind::Unknown == failure.Kind);
         Assert::AreEqual((Uint64)0, failure.OperationId); // no operation open
         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::IsTrue(LogSeverity::Critical == records[0].Severity);
         Assert::AreEqual(_T("PGS.Boundary"), records[0].Category.c_str());
         Assert::IsTrue(records[0].Exception.has_value());
      }

      TEST_METHOD(Handle_WritesACrashDump_ForACriticalFailureOnly)
      {
         LoggerReset reset;
         auto folder = std::filesystem::temp_directory_path() / std::format(_T("EAFBoundaryDump_{}"), ::GetCurrentProcessId());
         std::filesystem::remove_all(folder);

         {
            SessionFiles files(folder, _T("Test"));
            CrashDump::Configure(files);

            auto failed = Boundary::Handle(_T("PGS.Boundary"), MakeException(XUnwind(XUnwind::Reason::General, _T("f.cpp"), 1)));
            Assert::IsTrue(failed.DumpFile.empty()); // a request that failed isn't a crash

            auto unknown = Boundary::Handle(_T("PGS.Boundary"), MakeException(std::runtime_error("bug")));
            Assert::IsFalse(unknown.DumpFile.empty());
            Assert::IsTrue(std::filesystem::exists(unknown.DumpFile));
            Assert::IsTrue(unknown.DumpFile.parent_path() == folder);

            CrashDump::Disable();
            auto notConfigured = Boundary::Handle(_T("PGS.Boundary"), MakeException(std::runtime_error("bug")));
            Assert::IsTrue(notConfigured.DumpFile.empty());
         }

         std::error_code ec;
         std::filesystem::remove_all(folder, ec);
      }

      TEST_METHOD(Handle_WithNoException_IsLogged)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         auto failure = Boundary::Handle(Boundary::DefaultCategory, std::exception_ptr());
         Assert::IsTrue(FailureKind::Unknown == failure.Kind);
         Assert::IsTrue(capture->Contains(LogSeverity::Critical, _T("EAF.Boundary"), _T("no exception")));
      }

      TEST_METHOD(Run_ReturnsNothing_WhenTheRequestSucceeds)
      {
         bool bCalled = false;
         auto failure = Boundary::Run(Boundary::DefaultCategory, _T("Edit Girder"), [&] { bCalled = true; });
         Assert::IsTrue(bCalled);
         Assert::IsFalse(failure.has_value());
         Assert::IsTrue(OperationScope::GetCurrent() == nullptr); // the operation ended
      }

      TEST_METHOD(Run_ReturnsTheFailure_WithTheOperation)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         auto failure = Boundary::Run(_T("PGS.Boundary"), _T("Edit Girder"), [] {
            XUnwind ex(XUnwind::Reason::ModelHasErrors, _T(__FILE__), __LINE__);
            throw ex;
         });

         Assert::IsTrue(failure.has_value());
         Assert::IsTrue(FailureKind::RequestFailed == failure->Kind);
         Assert::AreEqual(_T("Edit Girder"), failure->Operation.c_str());
         Assert::IsTrue(0 < failure->OperationId);
         Assert::IsTrue(OperationScope::GetCurrent() == nullptr);

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::AreEqual(std::format(_T("Edit Girder #{}"), failure->OperationId), records[0].GetScopeText());
      }

      TEST_METHOD(Run_WritesTheOperationsRecentDetail_BeforeTheError)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>(); // Info and above: Debug records are kept only by the flight recorder
         WBFL::System::Logger::AddSink(capture);

         WBFL_LOG(_T("PGS.Test"), Debug, _T("before the operation"));
         auto failure = Boundary::Run(_T("PGS.Boundary"), _T("Report: Details"), [] {
            WBFL_LOG(_T("PGS.Test"), Debug, _T("inside the operation"));
            throw std::runtime_error("bug"); // conformance: the test needs a standard-library exception
         });

         Assert::IsTrue(failure.has_value());
         auto records = capture->GetRecords();
         bool bInside = false;
         bool bBefore = false;
         for (const auto& record : records)
         {
            if (record.GetMessage() == _T("inside the operation")) bInside = record.IsContext;
            if (record.GetMessage() == _T("before the operation")) bBefore = true;
         }
         Assert::IsTrue(bInside);   // written as context before the error
         Assert::IsFalse(bBefore);  // another operation's detail isn't
         Assert::IsTrue(capture->Contains(LogSeverity::Critical, _T("PGS.Boundary"), _T("")));
      }

      TEST_METHOD(OperationScopes_NestAndHaveUniqueIds)
      {
         Assert::IsTrue(OperationScope::GetCurrent() == nullptr);
         {
            OperationScope outer(_T("Outer"));
            Assert::IsTrue(OperationScope::GetCurrent() == &outer);
            Assert::AreEqual(_T("Outer"), outer.GetName().c_str());
            {
               OperationScope inner(_T("Inner"));
               Assert::IsTrue(OperationScope::GetCurrent() == &inner);
               Assert::IsTrue(outer.GetId() < inner.GetId());
            }
            Assert::IsTrue(OperationScope::GetCurrent() == &outer);
         }
         Assert::IsTrue(OperationScope::GetCurrent() == nullptr);
      }

      TEST_METHOD(Handle_ReleasesTheMemorySetAside_WhenThereIsNoneLeft)
      {
         LoggerReset reset;
         Assert::IsTrue(Boundary::SetAsideMemory());
         Assert::IsTrue(Boundary::SetAsideMemory()); // it is there already

         Boundary::Handle(_T("Test"), MakeException(std::runtime_error("something else")));
         Assert::IsTrue(Boundary::ReleaseMemory());  // it was kept
         Assert::IsFalse(Boundary::ReleaseMemory());

         Assert::IsTrue(Boundary::SetAsideMemory());
         Boundary::Handle(_T("Test"), MakeException(std::bad_alloc()));
         Assert::IsFalse(Boundary::ReleaseMemory()); // it was released
      }
   };
}
