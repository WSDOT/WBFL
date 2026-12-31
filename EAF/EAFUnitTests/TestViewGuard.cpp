///////////////////////////////////////////////////////////////////////
// PGSuper - Prestressed Girder SUPERstructure Design and Analysis
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EAFViewGuard.h>
#include <EAF\EAFUIBoundary.h>
#include <EAF\EAFExceptions.h>
#include <EAF\EAFHints.h>
#include <MfcTools\Exceptions.h>
#include <System\LogSinks.h>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   constexpr LPARAM Hint = 42;

   // A view without a window. It remembers what it was told.
   class TestView : public CView
   {
   public:
      std::function<void()> OnUpdateDo;
      std::function<void()> OnErrorDo;
      int nUpdates = 0;
      std::vector<CString> Errors;
      CView* pLastSender = nullptr;
      CObject* pLastHint = nullptr;

   protected:
      void OnDraw(CDC*) override {}
      void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint) override
      {
         if (lHint == EAF_HINT_UPDATEERROR)
         {
            Errors.push_back(*(CString*)pHint);
            if (OnErrorDo) OnErrorDo();
            return;
         }
         Assert::AreEqual(Hint, lHint);
         pLastSender = pSender;
         pLastHint = pHint;
         nUpdates++;
         if (OnUpdateDo) OnUpdateDo();
      }
   };

   class TestInputView : public TestView, public UI::IInputView {};

   class TestDocument : public CDocument, public UI::IViewGuardDocument
   {
   public:
      bool bHasInputErrors = false;
      bool bCanDiscard = true;
      int nDiscards = 0;
      bool HasInputErrors() const override { return bHasInputErrors; }
      std::_tstring GetInputErrorMessage() const override { return _T("The span is too long"); }
      bool DiscardResults() override { if (bCanDiscard) nDiscards++; return bCanDiscard; }
   };

   // Three views, and what the second one does is the test
   template <class T>
   struct Session
   {
      Session()
      {
         Reset();
         WBFL::System::Logger::AddSink(Log);
         Document.m_bAutoDelete = FALSE;
         Document.AddView(&First);
         Document.AddView(&Second);
         Document.AddView(&Third);
      }
      ~Session()
      {
         Document.RemoveView(&First);
         Document.RemoveView(&Second);
         Document.RemoveView(&Third);
         Reset();
      }
      static void Reset()
      {
         WBFL::System::Logger::Reset();
         UI::SetPresenter(nullptr, 0); // nothing is posted to a window or thread
         UI::TakePendingFailures();
      }
      void Update(CView* pSender = nullptr, CObject* pHint = nullptr) { UI::ViewGuard(Document).UpdateAllViews(Document, pSender, Hint, pHint); }

      size_t CountLog(LogSeverity severity) const
      {
         size_t n = 0;
         for (const auto& record : Log->GetRecords()) if (record.Severity == severity) n++;
         return n;
      }

      // Returns true if the log says that a view failed although the input is valid
      bool IsProgrammingError() const
      {
         for (const auto& record : Log->GetRecords())
         {
            if (record.Severity == LogSeverity::Error && record.GetMessage().find(_T("This is a programming error")) != std::_tstring::npos) return true;
         }
         return false;
      }

      std::shared_ptr<CaptureLogSink> Log = std::make_shared<CaptureLogSink>();
      TestDocument Document;
      TestView First;
      T Second;
      TestView Third;
   };

   void ThrowUnwind() { throw XUnwind(XUnwind::Reason::General, _T("f.cpp"), 1); }
   void ThrowBug() { throw std::runtime_error("bug"); } // conformance: a library exception nobody translated
   void ThrowFatal() { throw XShutDown(XShutDown::Reason::CorruptState, _T("f.cpp"), 1); }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestViewGuard)
   {
   public:
      TEST_METHOD(UpdateAllViews_UpdatesEveryViewExceptTheSender)
      {
         Session<TestView> session;
         CObject* pHint = &session.Document;
         session.Update(&session.First, pHint);
         Assert::AreEqual(0, session.First.nUpdates);
         Assert::AreEqual(1, session.Second.nUpdates);
         Assert::AreEqual(1, session.Third.nUpdates);
         Assert::IsTrue(session.Third.pLastSender == &session.First);
         Assert::IsTrue(session.Third.pLastHint == pHint);
      }

      TEST_METHOD(UpdateAllViews_GoesOn_AndOnlyTheViewThatFailedShowsTheMessage)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = ThrowUnwind;
         session.Update();
         Assert::AreEqual(1, session.Third.nUpdates);
         Assert::AreEqual((size_t)0, session.First.Errors.size());
         Assert::AreEqual((size_t)1, session.Second.Errors.size());
         Assert::AreEqual((size_t)0, session.Third.Errors.size());
         Assert::IsFalse(session.Second.Errors[0].IsEmpty());
         Assert::IsTrue(UI::TakePendingFailures().empty(), L"no message box");
      }

      TEST_METHOD(AnOutputView_ThatCantBeCalculated_IsNotAProgrammingError)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = ThrowUnwind;
         session.Update();
         Assert::IsFalse(session.IsProgrammingError());
         Assert::AreEqual((size_t)0, session.CountLog(LogSeverity::Critical));
         Assert::AreEqual(0, session.Document.nDiscards);
      }

      TEST_METHOD(AnInputView_ThatFailsWithValidInput_IsAProgrammingError)
      {
         Session<TestInputView> session;
         session.Second.OnUpdateDo = ThrowUnwind;
         session.Update();
         Assert::IsTrue(session.IsProgrammingError());
         Assert::IsTrue(0 <= session.Second.Errors.at(0).Find(_T("probably an error in the program")));
         Assert::AreEqual(1, session.Third.nUpdates);
      }

      TEST_METHOD(AnInputView_ThatFailsWithInputErrors_IsNot)
      {
         Session<TestInputView> session;
         session.Document.bHasInputErrors = true;
         session.Second.OnUpdateDo = ThrowUnwind;
         session.Update();
         Assert::IsFalse(session.IsProgrammingError());
         Assert::AreEqual(-1, session.Second.Errors.at(0).Find(_T("probably an error in the program")));
      }

      TEST_METHOD(AViewThatFailsWithInputErrors_ShowsTheDocumentsMessage)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = [&]
         {
            session.Document.bHasInputErrors = true; // the calculation finds the error
            THROW_UNWIND(_T("Another text"), 1);
         };
         session.Update();
         Assert::AreEqual(_T("The span is too long"), session.Second.Errors.at(0).GetString());
      }

      TEST_METHOD(AnUnexpectedError_DiscardsTheResults_BeforeTheNextViewIsUpdated)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = ThrowBug;
         session.Third.OnUpdateDo = [&] { Assert::AreEqual(1, session.Document.nDiscards); };
         session.Update();
         Assert::AreEqual(1, session.Third.nUpdates);
         Assert::AreEqual((size_t)1, session.CountLog(LogSeverity::Critical));
         Assert::IsTrue(0 <= session.Second.Errors.at(0).Find(_T("internal error")));
      }

      TEST_METHOD(AnUnexpectedError_GoesToTheApplication_WhenTheResultsCantBeDiscarded)
      {
         Session<TestView> session;
         session.Document.bCanDiscard = false;
         session.Second.OnUpdateDo = ThrowBug;
         Assert::ExpectException<std::runtime_error>([&] { session.Update(); });
         Assert::AreEqual((size_t)0, session.Second.Errors.size());
         Assert::AreEqual((size_t)0, session.CountLog(LogSeverity::Critical), L"the application logs it");
      }

      TEST_METHOD(AFatalError_GoesToTheApplication)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = ThrowFatal;
         Assert::ExpectException<XShutDown>([&] { session.Update(); });
         Assert::AreEqual(0, session.Document.nDiscards);
      }

      TEST_METHOD(TheMFCExceptionsOfTheAgents_AreShownInTheView)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = [] { THROW_UNWIND(_T("No camber"), 1); };
         session.Update();
         Assert::AreEqual(_T("No camber"), session.Second.Errors.at(0).GetString());
         Assert::AreEqual(1, session.Third.nUpdates);
      }

      TEST_METHOD(OtherMFCExceptions_ComeThrough)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = [] { AfxThrowUserException(); };
         bool bCaught = false;
         try
         {
            session.Update();
         }
         catch (CUserException* e)
         {
            bCaught = true;
            e->Delete();
         }
         Assert::IsTrue(bCaught);
      }

      TEST_METHOD(AViewThatCantShowTheMessage_LeavesItToTheApplication)
      {
         Session<TestView> session;
         session.Second.OnUpdateDo = ThrowUnwind;
         session.Second.OnErrorDo = ThrowUnwind;
         session.Update();
         Assert::AreEqual((size_t)1, UI::TakePendingFailures().size());
         Assert::AreEqual(1, session.Third.nUpdates);
      }

      TEST_METHOD(HandleViewException_IsOnlyForWhatAViewShows)
      {
         Session<TestView> session;
         const auto ex = std::make_exception_ptr(std::runtime_error("bug"));
         Assert::IsFalse(UI::HandleViewException(&session.First, WM_COMMAND, ex));
         Assert::IsFalse(UI::HandleViewException(&session.First, WM_PAINT, ex), L"not a CEAFDocument");
      }
   };
}
