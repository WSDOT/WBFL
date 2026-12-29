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
#include <EAF\EAFUIBoundary.h>
#include <EAF\EAFExceptions.h>
#include <System\LogSinks.h>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   struct UIBoundaryReset
   {
      UIBoundaryReset() { Reset(); }
      ~UIBoundaryReset() { Reset(); }
      static void Reset()
      {
         WBFL::System::Logger::Reset();
         UI::SetPresenter(nullptr, 0); // nothing is posted to a window or thread
         UI::TakePendingFailures();
      }
   };

   std::exception_ptr MakeUnwind()
   {
      return std::make_exception_ptr(XUnwind(XUnwind::Reason::General, _T("f.cpp"), 1));
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestUIBoundary)
   {
   public:
      TEST_METHOD(ReportException_LogsOnce_AndQueuesTheFailure)
      {
         UIBoundaryReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         UI::ReportException(std::make_exception_ptr(std::runtime_error("bug")), _T("Message loop"));

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::IsTrue(LogSeverity::Critical == records[0].Severity);
         Assert::AreEqual(UI::LogCategory, records[0].Category.c_str());
         Assert::AreEqual(std::_tstring(_T("Message loop")), records[0].GetScopeText());

         auto failures = UI::TakePendingFailures();
         Assert::AreEqual((size_t)1, failures.size());
         Assert::IsTrue(FailureKind::Unknown == failures[0].Kind);
         Assert::IsTrue(failures[0].IsUnexpected());
      }

      TEST_METHOD(TakePendingFailures_ReturnsThemInOrder_AndEmptiesTheQueue)
      {
         UIBoundaryReset reset;
         UI::ReportException(MakeUnwind(), _T("first"));
         UI::ReportException(std::make_exception_ptr(std::runtime_error("bug")), _T("second"));

         auto failures = UI::TakePendingFailures();
         Assert::AreEqual((size_t)2, failures.size());
         Assert::IsTrue(FailureKind::RequestFailed == failures[0].Kind);
         Assert::IsTrue(FailureKind::Unknown == failures[1].Kind);
         Assert::IsTrue(UI::TakePendingFailures().empty());
      }

      TEST_METHOD(GetWorstFailure_PrefersTheOneThatClosesTheProgram)
      {
         Failure request, putBack, unexpected, fatal;
         request.Kind = FailureKind::RequestFailed;
         putBack.Kind = unexpected.Kind = FailureKind::ProgrammingError;
         putBack.EditPutBack = true;
         fatal.Kind = FailureKind::Fatal;

         std::vector<Failure> failures{ request, putBack };
         Assert::IsTrue(&failures[1] == &UI::GetWorstFailure(failures));
         failures = { request, putBack, unexpected, fatal };
         Assert::IsTrue(&failures[2] == &UI::GetWorstFailure(failures)); // not hidden by the edit that was put back
         failures = { request, request };
         Assert::IsTrue(&failures[0] == &UI::GetWorstFailure(failures));
         Assert::ExpectException<XProgrammingError>([] { UI::GetWorstFailure({}); });
      }

      TEST_METHOD(AFullQueue_StillKeepsAnUnexpectedFailure)
      {
         UIBoundaryReset reset;
         for (int i = 0; i < 16; i++)
         {
            UI::ReportException(MakeUnwind(), _T("request"));
         }
         UI::ReportException(MakeUnwind(), _T("one too many")); // only logged
         UI::ReportException(std::make_exception_ptr(std::runtime_error("bug")), _T("bug"));

         auto failures = UI::TakePendingFailures();
         Assert::AreEqual((size_t)16, failures.size());
         Assert::IsTrue(FailureKind::Unknown == failures.back().Kind);
         Assert::IsTrue(FailureKind::RequestFailed == failures.front().Kind);
      }

      TEST_METHOD(GuardWindowProc_ReturnsTheResult_WhenNothingIsThrown)
      {
         UIBoundaryReset reset;
         LRESULT result = UI::GuardWindowProc(nullptr, WM_SIZE, [] { return (LRESULT)42; });
         Assert::AreEqual((LRESULT)42, result);
         Assert::IsTrue(UI::TakePendingFailures().empty());
      }

      TEST_METHOD(GuardWindowProc_CatchesTheFailure_AndReturnsASafeResult)
      {
         UIBoundaryReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         auto Throw = []() -> LRESULT { throw std::runtime_error("bug"); }; // conformance: a library exception nobody translated
         Assert::AreEqual((LRESULT)-1, UI::GuardWindowProc(nullptr, WM_CREATE, Throw)); // the window isn't created
         Assert::AreEqual((LRESULT)FALSE, UI::GuardWindowProc(nullptr, WM_NCCREATE, Throw));
         Assert::AreEqual((LRESULT)0, UI::GuardWindowProc(nullptr, WM_PAINT, Throw));
         // MFC's main frame gives a command to the active MDI child first, and runs it itself if the child says 0 (not handled)
         Assert::AreEqual((LRESULT)TRUE, UI::GuardWindowProc(nullptr, WM_COMMAND, Throw));

         Assert::AreEqual((size_t)4, UI::TakePendingFailures().size());
         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)4, records.size());
         Assert::AreEqual(std::_tstring(_T("Window message 0x0001")), records[0].GetScopeText()); // WM_CREATE
         Assert::AreEqual(std::_tstring(_T("Window message 0x000F")), records[2].GetScopeText()); // WM_PAINT
      }

      TEST_METHOD(GuardWindowProc_LetsMFCExceptionsThrough)
      {
         UIBoundaryReset reset;
         bool bCaught = false;
         try
         {
            UI::GuardWindowProc(nullptr, WM_COMMAND, []() -> LRESULT { AfxThrowUserException(); return 0; });
         }
         catch (CException* e)
         {
            bCaught = true;
            e->Delete();
         }
         Assert::IsTrue(bCaught); // left for MFC's AfxCallWndProc
         Assert::IsTrue(UI::TakePendingFailures().empty());
      }

      TEST_METHOD(WindowProcExceptionMessage_IsTheOneDManipSends)
      {
         UINT message = UI::GetWindowProcExceptionMessage();
         Assert::AreNotEqual(0U, message);
         Assert::AreEqual(::RegisterWindowMessage(_T("WBFL.WindowProcException")), message); // the name in DManip's DisplayView.cpp
      }

      TEST_METHOD(ReportWindowProcException_NamesTheMessage)
      {
         UIBoundaryReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         UI::ReportWindowProcException(MakeUnwind(), WM_SETFOCUS);

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::AreEqual(std::_tstring(_T("Window message 0x0007")), records[0].GetScopeText());
         auto failures = UI::TakePendingFailures();
         Assert::AreEqual((size_t)1, failures.size());
         Assert::IsTrue(FailureKind::RequestFailed == failures[0].Kind);
      }
   };
}
