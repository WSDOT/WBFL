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
#include <EAF\EAFExceptions.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using WBFL::System::LogSeverity;

namespace
{
   // An application's classes, built on EAF's as PGS::XUnwind, PGS::XInput and PGS::XShutDown will be
   enum class AppUnwindReason { AnalysisFailed, NoConvergence };
   class AppUnwind : public WBFL::System::XBaseT<AppUnwind, AppUnwindReason, XUnwind>
   {
   public:
      using Reason = AppUnwindReason;
      using XBaseT::XBaseT;
      std::_tstring GetUserMessage() const override
      {
         return GetReasonCode() == Reason::AnalysisFailed ? _T("The analysis failed.") : _T("The analysis didn't converge.");
      }
   };

   enum class AppInputReason { SpanLengthMustBePositive };
   class AppInput : public WBFL::System::XBaseT<AppInput, AppInputReason, XUnwind>
   {
   public:
      using Reason = AppInputReason;
      using XBaseT::XBaseT;
      LogSeverity GetLogSeverity() const noexcept override { return LogSeverity::Warning; } // a rejection
   };

   enum class AppShutDownReason { BridgeModelInvalid };
   class AppShutDown : public WBFL::System::XBaseT<AppShutDown, AppShutDownReason, XShutDown>
   {
   public:
      using Reason = AppShutDownReason;
      using XBaseT::XBaseT;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestEAFExceptions)
   {
   public:
      TEST_METHOD(XUnwind_ReasonTexts)
      {
         Assert::AreEqual(_T("The request failed"), XUnwind(XUnwind::Reason::General, _T("f.cpp"), 1).GetReasonText().c_str());
         Assert::AreEqual(_T("The model has errors"), XUnwind(XUnwind::Reason::ModelHasErrors, _T("f.cpp"), 1).GetReasonText().c_str());
         Assert::AreEqual(_T("reason 99"), XUnwind(static_cast<XUnwind::Reason>(99), _T("f.cpp"), 1).GetReasonText().c_str());
      }

      TEST_METHOD(XUnwind_Defaults)
      {
         XUnwind ex(XUnwind::Reason::ModelHasErrors, _T("f.cpp"), 12);
         Assert::IsTrue(ex.GetUserMessage().empty()); // the host's generic message is used
         Assert::IsTrue(LogSeverity::Error == ex.GetLogSeverity());
         Assert::IsTrue(XUnwind::Reason::ModelHasErrors == ex.GetReasonCode());
         Assert::AreEqual((Int32)1, ex.GetReason());
         Assert::AreEqual(_T("f.cpp"), ex.GetFile().c_str());
         Assert::AreEqual((Uint32)12, ex.GetLine());
      }

      TEST_METHOD(XUnwind_UserMessage)
      {
         XUnwind ex(XUnwind::Reason::General, _T("f.cpp"), 1);
         ex.SetUserMessage(_T("The girder can't be designed."));
         Assert::AreEqual(_T("The girder can't be designed."), ex.GetUserMessage().c_str());

         // the message travels with a copy, as it does when the exception is thrown by value
         XUnwind copy(ex);
         Assert::AreEqual(_T("The girder can't be designed."), copy.GetUserMessage().c_str());
      }

      TEST_METHOD(XUnwind_IsCaughtAsXBaseAndStdException)
      {
         try
         {
            throw XUnwind(XUnwind::Reason::General, _T("f.cpp"), 1);
         }
         catch (const std::exception& ex)
         {
            Assert::IsNotNull(dynamic_cast<const WBFL::System::XBase*>(&ex));
            Assert::IsNotNull(ex.what());
            return;
         }
         Assert::Fail(_T("XUnwind wasn't caught as std::exception"));
      }

      TEST_METHOD(ApplicationUnwind_IsCaughtAsXUnwind_WithItsOwnReasonAndMessage)
      {
         try
         {
            throw AppUnwind(AppUnwind::Reason::NoConvergence, _T("app.cpp"), 7, { {_T("girder"), 3} });
         }
         catch (const XUnwind& ex)
         {
            Assert::AreEqual((Int32)AppUnwindReason::NoConvergence, ex.GetReason()); // the most-derived class's reason
            Assert::AreEqual(_T("The analysis didn't converge."), ex.GetUserMessage().c_str());
            Assert::IsTrue(LogSeverity::Error == ex.GetLogSeverity());
            Assert::AreEqual(_T("3"), ex.FindContextValue(_T("girder"))->c_str());
            return;
         }
         Assert::Fail(_T("the application's class wasn't caught as XUnwind"));
      }

      TEST_METHOD(ApplicationInput_IsARejection_LoggedAtWarning)
      {
         try
         {
            throw AppInput(AppInput::Reason::SpanLengthMustBePositive, _T("app.cpp"), 9);
         }
         catch (const XUnwind& ex)
         {
            Assert::IsTrue(LogSeverity::Warning == ex.GetLogSeverity());
            return;
         }
         Assert::Fail(_T("the application's input class wasn't caught as XUnwind"));
      }

      TEST_METHOD(XShutDown_ReasonTexts)
      {
         Assert::AreEqual(_T("The program can't go on safely"), XShutDown(XShutDown::Reason::General, _T("f.cpp"), 1).GetReasonText().c_str());
         Assert::AreEqual(_T("A required component couldn't be created"), XShutDown(XShutDown::Reason::ComponentCreationFailed, _T("f.cpp"), 1).GetReasonText().c_str());
         Assert::AreEqual(_T("The program's data may be inconsistent"), XShutDown(XShutDown::Reason::CorruptState, _T("f.cpp"), 1).GetReasonText().c_str());
         Assert::AreEqual(_T("reason 42"), XShutDown(static_cast<XShutDown::Reason>(42), _T("f.cpp"), 1).GetReasonText().c_str());
      }

      TEST_METHOD(XShutDown_AttemptSaveAndUserMessage)
      {
         XShutDown ex(XShutDown::Reason::CorruptState, _T("f.cpp"), 1);
         Assert::IsTrue(ex.AttemptSave()); // the default
         Assert::IsTrue(ex.GetUserMessage().empty());

         ex.SetAttemptSave(false);
         ex.SetUserMessage(_T("The bridge model is damaged."));
         Assert::IsFalse(ex.AttemptSave());
         Assert::AreEqual(_T("The bridge model is damaged."), ex.GetUserMessage().c_str());
      }

      TEST_METHOD(ApplicationShutDown_IsCaughtAsXShutDown_NotAsXUnwind)
      {
         bool bCaughtAsUnwind = false;
         try
         {
            try
            {
               throw AppShutDown(AppShutDown::Reason::BridgeModelInvalid, _T("app.cpp"), 5);
            }
            catch (const XUnwind&)
            {
               bCaughtAsUnwind = true;
            }
         }
         catch (const XShutDown& ex)
         {
            Assert::IsFalse(bCaughtAsUnwind);
            Assert::AreEqual((Int32)AppShutDownReason::BridgeModelInvalid, ex.GetReason());
            Assert::IsTrue(ex.AttemptSave());
            return;
         }
         Assert::Fail(_T("the application's class wasn't caught as XShutDown"));
      }
   };
}
