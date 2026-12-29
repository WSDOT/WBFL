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
#include <EAF\EditScope.h>
#include <EAF\Boundary.h>
#include <EAF\EAFExceptions.h>
#include <System\LogSinks.h>
#include <System\XProgrammingError.h>
#include <stdexcept>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   // Restores the logger's start-up state before and after a test
   struct LoggerReset
   {
      LoggerReset() { WBFL::System::Logger::Reset(); }
      ~LoggerReset() { WBFL::System::Logger::Reset(); }
   };

   // An exception a step of an edit throws in these tests
   enum class StepFailedReason { Failed };
   class XStepFailed : public XBaseT<XStepFailed, StepFailedReason>
   {
   public:
      using Reason = StepFailedReason;
      using XBaseT::XBaseT;
   };

   // What an edit of a TestTarget becomes: puts back the old value, and the new one
   template <class Target>
   class ValueTxn_ : public Transaction
   {
   public:
      ValueTxn_(Target& target, std::_tstring name, int before, int after) : m_Target(target), m_Name(std::move(name)), m_Before(before), m_After(after) {}
      void Execute() override { m_Target.Value = m_After; }
      void Undo() override { m_Target.Value = m_Before; }
      std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<ValueTxn_>(m_Target, m_Name, m_Before, m_After); }
      std::_tstring Name() const override { return m_Name; }
      bool IsUndoable() const override { return true; }

   private:
      Target& m_Target;
      std::_tstring m_Name;
      int m_Before, m_After;
   };

   // An input owner: one value, a snapshot, and held events
   class TestTarget : public EditTarget
   {
   public:
      int Value = 0;
      std::vector<int> Fired;     // the values reported by fired events
      std::vector<int> Held;      // events held during the edit
      int BeginCount = 0;
      int CommitCount = 0;
      int RollbackCount = 0;
      bool bThrowOnBegin = false;
      bool bThrowOnCommit = false;
      bool bThrowShutDownOnCommit = false;
      std::_tstring Category = _T("EAF.Edits");

      void SetValue(int value)
      {
         Value = value;
         Held.push_back(value); // an event, held until the edit commits
      }

      std::_tstring GetEditLogCategory() const override
      {
         return Category;
      }

   protected:
      std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& name) override { return std::make_unique<ValueTxn_<TestTarget>>(*this, name, m_Snapshot, Value); }

      void BeginEdit() override
      {
         BeginCount++;
         if (bThrowOnBegin) throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__);
         m_Snapshot = Value;
         Held.clear();
      }

      void CommitEdit() override
      {
         CommitCount++;
         if (bThrowShutDownOnCommit) throw XShutDown(XShutDown::Reason::General, _T(__FILE__), __LINE__);
         if (bThrowOnCommit) throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__);
         Fired.insert(Fired.end(), Held.begin(), Held.end());
         Held.clear();
      }

      void RollbackEdit() noexcept override
      {
         RollbackCount++;
         Value = m_Snapshot;
         Held.clear();
      }

   private:
      int m_Snapshot = 0;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestEditScope)
   {
   public:
      TEST_METHOD(Commit_KeepsTheChangesAndFiresTheHeldEventsOnce)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         TestTarget target;
         {
            EditScope edit(target, _T("Set value"));
            Assert::IsTrue(edit.IsOutermost());
            Assert::IsTrue(edit.IsOpen());
            Assert::IsTrue(target.IsEditing());
            target.SetValue(1);
            target.SetValue(2);
            Assert::IsTrue(target.Fired.empty()); // held until the commit
            edit.Commit();
            Assert::IsFalse(edit.IsOpen());
            Assert::IsFalse(target.IsEditing());
         }

         Assert::AreEqual(2, target.Value);
         Assert::AreEqual((size_t)2, target.Fired.size());
         Assert::AreEqual(1, target.BeginCount);
         Assert::AreEqual(1, target.CommitCount);
         Assert::AreEqual(0, target.RollbackCount);
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("EAF.Edits"), _T("Edit: Set value")));
      }

      TEST_METHOD(NoCommit_RollsBackAndCancelsTheEvents)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         TestTarget target;
         target.Value = 5;
         {
            EditScope edit(target, _T("Set value"));
            target.SetValue(9);
         }

         Assert::AreEqual(5, target.Value);
         Assert::IsTrue(target.Fired.empty());
         Assert::IsTrue(target.Held.empty());
         Assert::AreEqual(1, target.RollbackCount);
         Assert::AreEqual(0, target.CommitCount);
         Assert::IsFalse(target.IsEditing());
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("EAF.Edits"), _T("Edit rolled back: Set value")));
      }

      TEST_METHOD(AStepThatThrows_RollsBackEveryStep)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         TestTarget target;
         target.Value = 5;
         try
         {
            EditScope edit(target, _T("Three steps"));
            target.SetValue(6);
            target.SetValue(7);
            throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__); // step 3 fails
         }
         catch (const XStepFailed&)
         {
         }

         Assert::AreEqual(5, target.Value); // steps 1 and 2 were undone
         Assert::IsTrue(target.Fired.empty());
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("EAF.Edits"), _T("Edit rolled back (an exception): Three steps")));
      }

      TEST_METHOD(InnerScopes_JoinTheOutermost)
      {
         TestTarget target;
         {
            EditScope outer(target, _T("Outer"));
            {
               EditScope inner(target, _T("Inner"));
               Assert::IsFalse(inner.IsOutermost());
               Assert::AreEqual((IndexType)2, target.GetEditDepth());
               target.SetValue(3);
               inner.Commit();
               Assert::IsTrue(target.Fired.empty()); // nothing fires until the outermost commits
            }
            Assert::AreEqual((IndexType)1, target.GetEditDepth());
            outer.Commit();
         }

         Assert::AreEqual(1, target.BeginCount);
         Assert::AreEqual(1, target.CommitCount);
         Assert::AreEqual(3, target.Value);
         Assert::AreEqual((size_t)1, target.Fired.size());
         Assert::AreEqual((IndexType)0, target.GetEditDepth());
      }

      TEST_METHOD(AnAbandonedInnerScope_RollsBackTheWholeEdit)
      {
         TestTarget target;
         target.Value = 1;
         bool bCommitFailed = false;
         {
            EditScope outer(target, _T("Outer"));
            target.SetValue(2);
            try
            {
               EditScope inner(target, _T("Inner"));
               target.SetValue(3);
               throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__);
            }
            catch (const XStepFailed&)
            {
               // a caller that ignores the failure: the outer edit can't be kept
            }

            try
            {
               outer.Commit();
            }
            catch (const XProgrammingError&)
            {
               bCommitFailed = true;
            }
            Assert::IsTrue(outer.IsOpen()); // not committed
         }

         Assert::IsTrue(bCommitFailed);
         Assert::AreEqual(1, target.Value);
         Assert::AreEqual(0, target.CommitCount);
         Assert::AreEqual(1, target.RollbackCount);
         Assert::IsTrue(target.Fired.empty());
      }

      TEST_METHOD(AFailedEdit_DoesntAffectTheNextOne)
      {
         TestTarget target;
         {
            EditScope outer(target, _T("Outer"));
            {
               EditScope inner(target, _T("Inner")); // abandoned
            }
         }

         {
            EditScope edit(target, _T("Next"));
            target.SetValue(4);
            edit.Commit(); // the abandoned inner scope of the last edit doesn't count
         }
         Assert::AreEqual(4, target.Value);
         Assert::AreEqual(1, target.CommitCount);
      }

      TEST_METHOD(BeginEditThatThrows_OpensNoScope)
      {
         TestTarget target;
         target.bThrowOnBegin = true;
         try
         {
            EditScope edit(target, _T("Set value"));
            Assert::Fail(_T("the scope opened"));
         }
         catch (const XStepFailed&)
         {
         }

         Assert::IsFalse(target.IsEditing());
         Assert::AreEqual(0, target.RollbackCount); // nothing to roll back
         Assert::IsTrue(LogScope::GetCurrent() == nullptr); // the edit's log scope ended too
      }

      TEST_METHOD(CommitEditThatThrows_IsShutDown_AndTheEditStaysCommitted)
      {
         TestTarget target;
         target.bThrowOnCommit = true;
         target.Value = 1;
         try
         {
            EditScope edit(target, _T("Set value"));
            target.SetValue(2);
            edit.Commit();
            Assert::Fail(_T("Commit didn't throw"));
         }
         catch (const XShutDown& ex)
         {
            Assert::IsTrue(XShutDown::Reason::CorruptState == ex.GetReasonCode());
            Assert::AreEqual(_T("Set value"), ex.FindContextValue(_T("edit"))->c_str());
            Assert::IsTrue(ex.GetCause() != nullptr); // the original failure is kept
         }

         Assert::AreEqual(2, target.Value); // the data was committed; it isn't rolled back
         Assert::AreEqual(0, target.RollbackCount);
         Assert::IsFalse(target.IsEditing());
      }

      TEST_METHOD(CommitEditThatThrowsShutDown_PassesItOnUnchanged)
      {
         TestTarget target;
         target.bThrowShutDownOnCommit = true;
         try
         {
            EditScope edit(target, _T("Set value"));
            edit.Commit();
            Assert::Fail(_T("Commit didn't throw"));
         }
         catch (const XShutDown& ex)
         {
            Assert::IsTrue(XShutDown::Reason::General == ex.GetReasonCode());
            Assert::IsTrue(ex.GetCause() == nullptr);
         }
      }

      TEST_METHOD(Rollback_IsADryRun)
      {
         TestTarget target;
         target.Value = 1;
         EditScope edit(target, _T("Try a value"));
         target.SetValue(8);
         Assert::AreEqual(8, target.Value); // a validator could read the edited data here
         edit.Rollback();
         Assert::IsFalse(edit.IsOpen());
         Assert::AreEqual(1, target.Value);
         Assert::IsFalse(target.IsEditing());

         edit.Rollback(); // nothing more happens, nor when the scope ends
         Assert::AreEqual(1, target.RollbackCount);
      }

      TEST_METHOD(CommitTwice_IsAProgrammingError)
      {
         TestTarget target;
         EditScope edit(target, _T("Set value"));
         edit.Commit();
         try
         {
            edit.Commit();
            Assert::Fail(_T("the second commit was accepted"));
         }
         catch (const XProgrammingError&)
         {
         }
         Assert::AreEqual(1, target.CommitCount);
      }

      TEST_METHOD(RecordsInsideTheEdit_CarryItsName)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         TestTarget target;
         target.Category = _T("PGS.Edits"); // an application's own category
         {
            EditScope edit(target, _T("Edit Girder"));
            WBFL_LOG(_T("PGS.Test"), Info, _T("inside"));
            edit.Commit();
         }
         WBFL_LOG(_T("PGS.Test"), Info, _T("outside"));

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)3, records.size());
         Assert::AreEqual(_T("Edit: Edit Girder"), records[0].GetScopeText().c_str());
         Assert::AreEqual(_T("PGS.Edits"), records[1].Category.c_str());
         Assert::IsTrue(records[2].GetScopeText().empty());
      }

      TEST_METHOD(DefaultEditLogCategory)
      {
         class DefaultTarget : public EditTarget
         {
         protected:
            void BeginEdit() override {}
            std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& /*name*/) override { return nullptr; } // it never commits
            void CommitEdit() override {}
            void RollbackEdit() noexcept override {}
         };
         DefaultTarget target;
         Assert::AreEqual(_T("EAF.Edits"), target.GetEditLogCategory().c_str());
      }

      // The exception that a request ends with
      template <class F>
      static std::exception_ptr Catch(F&& request)
      {
         try
         {
            request();
         }
         catch (...) // conformance: the test looks at the exception
         {
            return std::current_exception();
         }
         Assert::Fail(_T("nothing was thrown"));
         return nullptr;
      }

      TEST_METHOD(WasPutBack_IsTrue_ForAnErrorInsideAnEditThatWasRolledBack)
      {
         TestTarget target;
         auto ex = Catch([&]
         {
            EditScope edit(target, _T("Set value"));
            target.SetValue(1);
            PRECONDITION(target.Value == 2);
            edit.Commit();
         });
         Assert::AreEqual(0, target.Value);
         Assert::IsTrue(EditScope::WasPutBack(ex));

         // a boundary finds it
         LoggerReset reset;
         auto failure = Boundary::Handle(_T("Test"), ex);
         Assert::IsTrue(failure.IsUnexpected());
         Assert::IsTrue(failure.EditPutBack);
      }

      TEST_METHOD(WasPutBack_IsFalse_ForAnErrorOutsideTheEdit)
      {
         TestTarget target;
         auto before = Catch([] { PRECONDITION(1 == 2); });
         {
            EditScope edit(target, _T("Abandoned"));
         }
         auto after = Catch([] { PRECONDITION(1 == 2); });
         Assert::IsFalse(EditScope::WasPutBack(before));
         Assert::IsFalse(EditScope::WasPutBack(after)); // what an old rollback says must not be taken for this error
         Assert::IsFalse(EditScope::WasPutBack(nullptr));

         // after a commit the change is kept
         auto committed = Catch([&]
         {
            EditScope edit(target, _T("Set value"));
            target.SetValue(1);
            edit.Commit();
            PRECONDITION(1 == 2);
         });
         Assert::IsFalse(EditScope::WasPutBack(committed));
      }

      TEST_METHOD(WasPutBack_IsFalse_ForAnErrorThatCantBeTraced)
      {
         TestTarget target;
         auto standard = Catch([&]
         {
            EditScope edit(target, _T("Set value"));
            throw std::out_of_range("not numbered"); // conformance: the test is about exceptions of the standard library
         });
         Assert::IsFalse(EditScope::WasPutBack(standard));

         std::exception_ptr otherThread;
         {
            EditScope edit(target, _T("Set value"));
            std::thread([&] { otherThread = Catch([] { PRECONDITION(1 == 2); }); }).join();
         }
         Assert::IsFalse(EditScope::WasPutBack(otherThread));
      }

      TEST_METHOD(WasPutBack_IsFalse_WhenTheRollbackIsIncomplete)
      {
         class HalfTarget : public TestTarget
         {
         public:
            bool bComplete = false;
         protected:
            bool IsRollbackComplete() const noexcept override { return bComplete; }
         };

         HalfTarget target;
         auto edit = [&]
         {
            EditScope edit(target, _T("Set value"));
            PRECONDITION(1 == 2);
         };
         Assert::IsFalse(EditScope::WasPutBack(Catch(edit)));

         // also when the edit is inside the edit of another target, which is put back
         TestTarget outer;
         Assert::IsFalse(EditScope::WasPutBack(Catch([&] { EditScope scope(outer, _T("Outer")); edit(); })));

         // and when the target is in a group
         TestTarget other;
         EditTargetGroup group;
         group.Add(other);
         group.Add(target);
         Assert::IsFalse(EditScope::WasPutBack(Catch([&] { EditScope scope(other, _T("Group")); PRECONDITION(1 == 2); })));

         target.bComplete = true;
         Assert::IsTrue(EditScope::WasPutBack(Catch(edit)));
      }
   };
}
