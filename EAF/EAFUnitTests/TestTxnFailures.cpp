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

// Transactions that fail: TxnManager and MacroTxn complete or throw, and a step that throws leaves the history
// (and, with an edit target, the data) as it was (devdocs "Error Handling", "Changing state").

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\TxnManager.h>
#include <EAF\MacroTxn.h>
#include <EAF\EditScope.h>
#include <System\Exception.h>
#include <System\LogSinks.h>
#include <System\XProgrammingError.h>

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

   // The exception a failing step throws in these tests
   enum class StepFailedReason { Failed };
   class XStepFailed : public XBaseT<XStepFailed, StepFailedReason>
   {
   public:
      using Reason = StepFailedReason;
      using XBaseT::XBaseT;
   };

   using Journal = std::vector<std::_tstring>;

   // Whether a step fails; shared by a step and its clones, so a test can change it after the step is in a history
   struct StepControl
   {
      bool bThrowOnExecute = false;
      bool bThrowOnUndo = false;
   };

   // A step that records what it does in a journal, and optionally sets a value
   class StepTxn : public Transaction
   {
   public:
      StepTxn(Journal& journal, std::_tstring name) : m_Journal(journal), m_Name(std::move(name)), m_Control(std::make_shared<StepControl>()) {}

      StepTxn& NotUndoable() { m_bUndoable = false; return *this; }
      StepTxn& Sets(int* pValue, int newValue) { m_pValue = pValue; m_NewValue = newValue; return *this; }
      std::shared_ptr<StepControl> Control() const { return m_Control; }

      void Execute() override
      {
         if (m_pValue)
         {
            m_OldValue = *m_pValue;
            *m_pValue = m_NewValue; // changed before the failure, so a rollback has something to restore
         }

         if (m_Control->bThrowOnExecute)
         {
            m_Journal.push_back(_T("throw E ") + m_Name);
            throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__);
         }
         m_Journal.push_back(_T("E ") + m_Name);
      }

      void Undo() override
      {
         if (m_Control->bThrowOnUndo)
         {
            m_Journal.push_back(_T("throw U ") + m_Name);
            throw XStepFailed(XStepFailed::Reason::Failed, _T(__FILE__), __LINE__);
         }
         if (m_pValue)
         {
            *m_pValue = m_OldValue;
         }
         m_Journal.push_back(_T("U ") + m_Name);
      }

      std::unique_ptr<Transaction> CreateClone() const override
      {
         auto clone = std::make_unique<StepTxn>(m_Journal, m_Name);
         clone->m_Control = m_Control;
         clone->m_bUndoable = m_bUndoable;
         clone->m_pValue = m_pValue;
         clone->m_NewValue = m_NewValue;
         return clone;
      }

      std::_tstring Name() const override { return m_Name; }
      bool IsUndoable() const override { return m_bUndoable; }
      bool IsRepeatable() const override { return true; }

   private:
      Journal& m_Journal;
      std::_tstring m_Name;
      std::shared_ptr<StepControl> m_Control;
      bool m_bUndoable = true;
      int* m_pValue = nullptr;
      int m_NewValue = 0;
      int m_OldValue = 0;
   };

   std::unique_ptr<StepTxn> Step(Journal& journal, LPCTSTR name)
   {
      return std::make_unique<StepTxn>(journal, name);
   }

   std::unique_ptr<StepTxn> FailingStep(Journal& journal, LPCTSTR name)
   {
      auto step = Step(journal, name);
      step->Control()->bThrowOnExecute = true;
      return step;
   }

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

   // An input owner with one value and a snapshot
   class TestTarget : public EditTarget
   {
   public:
      int Value = 0;
      int BeginCount = 0;
      int CommitCount = 0;
      int RollbackCount = 0;
      std::_tstring Category = _T("EAF.Edits");

      std::_tstring GetEditLogCategory() const override { return Category; }

   protected:
      void BeginEdit() override { BeginCount++; m_Snapshot = Value; }
      bool HasEditChanges() const override { return Value != m_Snapshot; }
      std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& name) override { return std::make_unique<ValueTxn_<TestTarget>>(*this, name, m_Snapshot, Value); }
      void CommitEdit() override { CommitCount++; }
      void RollbackEdit() noexcept override { RollbackCount++; Value = m_Snapshot; }

   private:
      int m_Snapshot = 0;
   };

   void AreEqual(const Journal& expected, const Journal& actual)
   {
      std::_tstring e, a;
      for (const auto& s : expected) e += s + _T("; ");
      for (const auto& s : actual) a += s + _T("; ");
      Assert::AreEqual(e, a);
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestMacroTxnRollback)
   {
   public:
      TEST_METHOD(Execute_RunsTheStepsInOrder_AndUndoReversesThem)
      {
         Journal journal;
         MacroTxn macro;
         macro.AddTransaction(Step(journal, _T("A")));
         macro.AddTransaction(Step(journal, _T("B")));
         macro.Execute();
         macro.Undo();
         AreEqual({ _T("E A"), _T("E B"), _T("U B"), _T("U A") }, journal);
      }

      // Bug: the rollback stopped before the first step, so it was never undone (and an exception skipped the rollback)
      TEST_METHOD(Execute_WhenALaterStepThrows_UndoesEveryStepBeforeIt)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Journal journal;
         MacroTxn macro;
         macro.Name(_T("Three steps"));
         macro.AddTransaction(Step(journal, _T("A")));
         macro.AddTransaction(Step(journal, _T("B")));
         macro.AddTransaction(FailingStep(journal, _T("C")));

         Assert::ExpectException<XStepFailed>([&] { macro.Execute(); });
         AreEqual({ _T("E A"), _T("E B"), _T("throw E C"), _T("U B"), _T("U A") }, journal);
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("EAF.Edits"), _T("Three steps: a step failed; the 2 steps before it were undone")));
      }

      // Bug: when the first step failed, the rollback stepped before the start of the list (undefined behaviour)
      TEST_METHOD(Execute_WhenTheFirstStepThrows_UndoesNothing)
      {
         Journal journal;
         MacroTxn macro;
         macro.AddTransaction(FailingStep(journal, _T("A")));
         macro.AddTransaction(Step(journal, _T("B")));

         Assert::ExpectException<XStepFailed>([&] { macro.Execute(); });
         AreEqual({ _T("throw E A") }, journal);
      }

      TEST_METHOD(Execute_WhenAStepBeforeTheFailureCantBeUndone_LogsAnError)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Journal journal;
         MacroTxn macro;
         macro.Name(_T("Mixed"));
         macro.AddTransaction(Step(journal, _T("A")));
         auto b = Step(journal, _T("B"));
         b->NotUndoable();
         macro.AddTransaction(std::move(b));
         macro.AddTransaction(FailingStep(journal, _T("C")));

         Assert::ExpectException<XStepFailed>([&] { macro.Execute(); });
         AreEqual({ _T("E A"), _T("E B"), _T("throw E C"), _T("U A") }, journal); // B is skipped, A is still undone
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T("EAF.Edits"), _T("Mixed: step \"B\" can't be undone after a later step failed")));
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T("EAF.Edits"), _T("Mixed: a step failed and the steps before it couldn't all be undone")));
      }

      TEST_METHOD(Execute_WhenUndoingAStepThrowsDuringTheRollback_UndoesTheOthers)
      {
         Journal journal;
         MacroTxn macro;
         macro.AddTransaction(Step(journal, _T("A")));
         auto b = Step(journal, _T("B"));
         b->Control()->bThrowOnUndo = true;
         macro.AddTransaction(std::move(b));
         macro.AddTransaction(FailingStep(journal, _T("C")));

         Assert::ExpectException<XStepFailed>([&] { macro.Execute(); }); // C's exception, not B's
         AreEqual({ _T("E A"), _T("E B"), _T("throw E C"), _T("throw U B"), _T("U A") }, journal);
      }

      TEST_METHOD(Undo_WhenAStepThrows_ExecutesAgainTheStepsAlreadyUndone)
      {
         Journal journal;
         MacroTxn macro;
         macro.AddTransaction(Step(journal, _T("A")));
         auto b = Step(journal, _T("B"));
         auto bControl = b->Control();
         macro.AddTransaction(std::move(b));
         macro.AddTransaction(Step(journal, _T("C")));
         macro.Execute();
         journal.clear();

         bControl->bThrowOnUndo = true;
         Assert::ExpectException<XStepFailed>([&] { macro.Undo(); });
         AreEqual({ _T("U C"), _T("throw U B"), _T("E C") }, journal);
      }

      TEST_METHOD(AddTransaction_Null_IsAProgrammingError)
      {
         MacroTxn macro;
         Assert::ExpectException<XProgrammingError>([&] { macro.AddTransaction(std::unique_ptr<Transaction>()); });
      }
   };

   TEST_CLASS(TestTxnManagerFailures)
   {
   public:
      TEST_METHOD(EachManagerHasItsOwnHistory)
      {
         Journal journal;
         TxnManager first, second; // one per document
         first.Execute(Step(journal, _T("A")));
         Assert::AreEqual((IndexType)1, first.GetTxnCount());
         Assert::AreEqual((IndexType)0, second.GetTxnCount());
         Assert::IsFalse(second.CanUndo());
      }

      TEST_METHOD(EachStepIsLogged)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Journal journal;
         TxnManager mgr;
         mgr.Execute(Step(journal, _T("Set span length")));
         mgr.Undo();
         mgr.Redo();
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("EAF.Edits"), _T("Transaction executed: Set span length")));
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("EAF.Edits"), _T("Transaction undone: Set span length")));
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("EAF.Edits"), _T("Transaction redone: Set span length")));
      }

      TEST_METHOD(Execute_WhenTheTransactionThrows_LeavesTheHistoryAndTheCallerKeepsIt)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Journal journal;
         TxnManager mgr;
         mgr.Execute(Step(journal, _T("A")));

         std::unique_ptr<Transaction> failing = FailingStep(journal, _T("B"));
         Assert::ExpectException<XStepFailed>([&] { mgr.Execute(std::move(failing)); });
         Assert::IsNotNull(failing.get()); // the caller still owns it
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual(_T("A"), mgr.UndoName().c_str());
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("EAF.Edits"), _T("Transaction failed: B (the transaction history is unchanged)")));
      }

      TEST_METHOD(Undo_WhenUndoThrows_TheTransactionStaysInTheHistory)
      {
         Journal journal;
         TxnManager mgr;
         auto a = Step(journal, _T("A"));
         auto control = a->Control();
         mgr.Execute(std::move(a));

         control->bThrowOnUndo = true;
         Assert::ExpectException<XStepFailed>([&] { mgr.Undo(); });
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual((IndexType)0, mgr.GetUndoCount());
         Assert::IsTrue(mgr.CanUndo());
         Assert::IsTrue(mgr.IsRepeatMode());

         // it can be undone once the problem is gone
         control->bThrowOnUndo = false;
         mgr.Undo();
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
         Assert::AreEqual((IndexType)1, mgr.GetUndoCount());
         Assert::IsTrue(mgr.IsRedoMode());
      }

      TEST_METHOD(Redo_WhenExecuteThrows_TheTransactionStaysInTheUndoHistory)
      {
         Journal journal;
         TxnManager mgr;
         auto a = Step(journal, _T("A"));
         auto control = a->Control();
         mgr.Execute(std::move(a));
         mgr.Undo();

         control->bThrowOnExecute = true;
         Assert::ExpectException<XStepFailed>([&] { mgr.Redo(); });
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
         Assert::AreEqual((IndexType)1, mgr.GetUndoCount());
         Assert::IsTrue(mgr.CanRedo());

         control->bThrowOnExecute = false;
         mgr.Redo();
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual((IndexType)0, mgr.GetUndoCount());
      }

      TEST_METHOD(WithAnEditTarget_EachStepRunsInAnEditScope)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);

         Journal journal;
         TestTarget target;
         target.Category = _T("PGS.Edits");
         TxnManager mgr;
         mgr.SetEditTarget(&target);
         Assert::IsTrue(mgr.GetEditTarget() == &target);
         Assert::AreEqual(_T("PGS.Edits"), mgr.GetLogCategory().c_str());

         auto step = Step(journal, _T("Set value"));
         step->Sets(&target.Value, 5);
         mgr.Execute(std::move(step));
         Assert::AreEqual(5, target.Value);
         Assert::AreEqual(1, target.BeginCount);
         Assert::AreEqual(1, target.CommitCount);
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("PGS.Edits"), _T("Edit: Set value")));
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("PGS.Edits"), _T("Transaction executed: Set value")));

         mgr.Undo();
         Assert::AreEqual(0, target.Value);
         Assert::AreEqual(2, target.CommitCount);
         Assert::IsTrue(capture->Contains(LogSeverity::Info, _T("PGS.Edits"), _T("Edit: Undo Set value")));

         mgr.Redo();
         Assert::AreEqual(5, target.Value);
         Assert::AreEqual(3, target.CommitCount);
         Assert::AreEqual(0, target.RollbackCount);
         Assert::IsFalse(target.IsEditing());
      }

      TEST_METHOD(WithAnEditTarget_AStepThatThrowsLeavesTheDataAsItWas)
      {
         Journal journal;
         TestTarget target;
         target.Value = 1;
         TxnManager mgr;
         mgr.SetEditTarget(&target);

         auto step = FailingStep(journal, _T("Set value"));
         step->Sets(&target.Value, 5); // changes the value, then throws
         std::unique_ptr<Transaction> txn = std::move(step);
         Assert::ExpectException<XStepFailed>([&] { mgr.Execute(std::move(txn)); });
         Assert::AreEqual(1, target.Value); // restored by the edit scope
         Assert::AreEqual(1, target.RollbackCount);
         Assert::AreEqual(0, target.CommitCount);
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
         Assert::IsFalse(target.IsEditing());
      }

      TEST_METHOD(WithAnEditTarget_AMacroWhoseStepCantBeUndoneIsStillRolledBack)
      {
         Journal journal;
         TestTarget target;
         TxnManager mgr;
         mgr.SetEditTarget(&target);

         auto macro = std::make_unique<MacroTxn>();
         auto a = Step(journal, _T("A"));
         a->Sets(&target.Value, 5).NotUndoable(); // MacroTxn can't undo it...
         macro->AddTransaction(std::move(a));
         macro->AddTransaction(FailingStep(journal, _T("B")));

         std::unique_ptr<Transaction> txn = std::move(macro);
         Assert::ExpectException<XStepFailed>([&] { mgr.Execute(std::move(txn)); });
         Assert::AreEqual(0, target.Value); // ...but the edit scope restores the data
         Assert::AreEqual(1, target.RollbackCount);
      }

      TEST_METHOD(Misuse_IsAProgrammingError)
      {
         TxnManager mgr;
         Assert::ExpectException<XProgrammingError>([&] { mgr.Execute(std::unique_ptr<Transaction>()); });
         Assert::ExpectException<XProgrammingError>([&] { mgr.Undo(); }); // nothing to undo
         Assert::ExpectException<XProgrammingError>([&] { mgr.Repeat(); }); // nothing to repeat
      }
   };
}
