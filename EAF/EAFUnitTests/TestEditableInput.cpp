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

// Input divided into parts: edits are all-or-nothing, checked, and steps in the Undo list

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EditableInput.h>
#include <EAF\TxnManager.h>
#include <EAF\MacroTxn.h>
#include <numeric>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   struct Piers
   {
      std::vector<double> Stations{ 100, 200, 300 };
      static inline int nCopies = 0;
      Piers() = default;
      Piers(const Piers& other) : Stations(other.Stations) { nCopies++; }
      Piers& operator=(const Piers&) = default;
   };

   struct Loads
   {
      double DC = 1.25;
   };

   // A small bridge: the piers must be in order; a large load factor is only a warning
   class Bridge : public EditableInput
   {
   public:
      int nHeld = 0;
      int nFired = 0;
      int nCancelled = 0;
      std::_tstring Changed; // the parts the last event was about

      const Piers& GetPiers() const { return m_Piers.Get(); }
      double GetDC() const { return m_Loads->DC; }

      void MovePier(size_t idx, double station)
      {
         EditScope edit(*this, _T("Move pier"));
         m_Piers.Edit().Stations[idx] = station;
         edit.Commit();
      }

      void SetDC(double dc)
      {
         EditScope edit(*this, _T("Set DC"));
         m_Loads.Edit().DC = dc;
         edit.Commit();
      }

      void Load(std::vector<double> stations)
      {
         Piers piers;
         piers.Stations = std::move(stations);
         m_Piers.Load(piers);
      }

      void EditWithoutAnEdit() { m_Loads.Edit().DC = 9; }

   protected:
      void Validate(ValidationReport& report) const override
      {
         const auto& s = m_Piers->Stations;
         for (size_t i = 1; i < s.size(); i++)
            if (s[i] <= s[i - 1]) report.AddError(_T("Test.PierOrder"), _T("Pier ") + std::to_wstring(i + 1) + _T(" must be after pier ") + std::to_wstring(i));
         if (2 < m_Loads->DC) report.AddWarning(_T("Test.LargeFactor"), _T("The DC load factor is unusual"));
      }
      void HoldEvents() override { nHeld++; }
      void FireHeldEvents(const std::vector<const EditPartBase*>& changed) override
      {
         nFired++;
         Changed.clear();
         for (auto* pPart : changed) Changed += pPart == &m_Piers ? _T("Piers ") : _T("Loads ");
      }
      void CancelHeldEvents() noexcept override { nCancelled++; }

   private:
      EditPart<Piers> m_Piers{ *this };
      EditPart<Loads> m_Loads{ *this };
   };

   void AreStations(std::vector<double> expected, const Bridge& bridge)
   {
      Assert::IsTrue(expected == bridge.GetPiers().Stations);
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestEditableInput)
   {
   public:
      TEST_METHOD(AnEdit_IsAnUndoStep)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         bridge.MovePier(1, 250);
         AreStations({ 100, 250, 300 }, bridge);
         Assert::AreEqual(1, bridge.nFired);
         Assert::AreEqual(_T("Move pier"), mgr.UndoName().c_str());

         mgr.Undo();
         AreStations({ 100, 200, 300 }, bridge);
         Assert::AreEqual(2, bridge.nFired); // the views are told about an Undo too
         Assert::AreEqual(_T("Move pier"), mgr.RedoName().c_str());

         mgr.Redo();
         AreStations({ 100, 250, 300 }, bridge);
         Assert::IsFalse(mgr.CanRepeat()); // putting the same values in again does nothing
      }

      TEST_METHOD(SeveralChanges_AreOneEdit_AndMayBeOutOfOrderInBetween)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         {
            EditScope edit(bridge, _T("Shift piers"));
            bridge.MovePier(1, 350); // past pier 3 for a moment
            Assert::IsTrue(bridge.GetValidationReport().HasErrors());
            bridge.MovePier(2, 450);
            bridge.SetDC(1.5);
            Assert::AreEqual(0, bridge.nFired);
            edit.Commit();
         }
         AreStations({ 100, 350, 450 }, bridge);
         Assert::AreEqual(1, bridge.nFired);
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual(_T("Shift piers"), mgr.UndoName().c_str());

         mgr.Undo();
         AreStations({ 100, 200, 300 }, bridge);
         Assert::AreEqual(1.25, bridge.GetDC());
      }

      TEST_METHOD(AnEditThatLeavesAnError_IsRefused)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         try
         {
            bridge.MovePier(1, 350);
            Assert::Fail();
         }
         catch (const XValidation& e)
         {
            Assert::AreEqual((IndexType)1, e.GetReport().GetCount());
            Assert::IsTrue(e.GetReport().Contains(_T("Test.PierOrder")));
         }
         AreStations({ 100, 200, 300 }, bridge);
         Assert::AreEqual(0, bridge.nFired);
         Assert::AreEqual(1, bridge.nCancelled);
         Assert::IsFalse(mgr.CanUndo());
         Assert::IsFalse(bridge.IsEditing());

         bridge.MovePier(1, 250); // the next edit isn't affected
         AreStations({ 100, 250, 300 }, bridge);
      }

      TEST_METHOD(TheEvents_SayWhichPartsChanged)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         bridge.SetDC(1.5);
         Assert::AreEqual(_T("Loads "), bridge.Changed.c_str());
         {
            EditScope edit(bridge, _T("Both"));
            bridge.SetDC(1.75);
            bridge.MovePier(1, 250);
            edit.Commit();
         }
         Assert::AreEqual(_T("Piers Loads "), bridge.Changed.c_str());
         mgr.Undo();
         Assert::AreEqual(_T("Piers Loads "), bridge.Changed.c_str());
         mgr.Undo();
         Assert::AreEqual(_T("Loads "), bridge.Changed.c_str());
      }

      TEST_METHOD(AWarning_DoesntRefuseTheEdit)
      {
         Bridge bridge;
         bridge.SetDC(3);
         Assert::AreEqual(3.0, bridge.GetDC());
         Assert::IsTrue(bridge.GetValidationReport().HasWarnings());
      }

      // an old file can have several problems, and the user fixes them one at a time
      TEST_METHOD(InputLoadedWithErrors_CanBeFixedOneAtATime)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         bridge.Load({ 300, 200, 100 }); // two errors
         Assert::AreEqual((IndexType)2, bridge.GetValidationReport().GetCount());

         bridge.SetDC(1.5);          // has nothing to do with them
         bridge.MovePier(2, 400);    // fixes one
         Assert::AreEqual((IndexType)1, bridge.GetValidationReport().GetCount());

         Assert::ExpectException<XValidation>([&] { bridge.MovePier(2, 150); }); // makes a new one

         mgr.Undo(); // back to two errors: Undo isn't refused
         Assert::AreEqual((IndexType)2, bridge.GetValidationReport().GetCount());
      }

      // An import is a transaction like any other edit. There is no way to make one that Undo stops at
      TEST_METHOD(EveryEdit_CanBeUndone)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         bridge.MovePier(1, 250);
         {
            EditScope edit(bridge, _T("Import"));
            bridge.MovePier(1, 260);
            bridge.MovePier(2, 400);
            edit.Commit();
         }
         Assert::AreEqual(_T("Import"), mgr.UndoName().c_str());
         mgr.Undo();
         AreStations({ 100, 250, 300 }, bridge);
         mgr.Undo();
         AreStations({ 100, 200, 300 }, bridge);
      }

      // Bug: Redo brought back edits that were undone before the last one was made
      TEST_METHOD(ANewEdit_DiscardsTheUndoneOnes)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         bridge.SetDC(1.5);
         mgr.Undo();
         bridge.MovePier(1, 250);
         Assert::IsFalse(mgr.CanRedo());
         mgr.Undo();
         mgr.Redo();
         Assert::IsFalse(mgr.CanRedo());
         Assert::AreEqual(1.25, bridge.GetDC());
      }

      TEST_METHOD(Rollback_TriesAnEditAndPutsEverythingBack)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         {
            EditScope trial(bridge, _T("Trial"));
            bridge.MovePier(1, 350);
            Assert::IsTrue(bridge.GetValidationReport().HasErrors());
         }
         AreStations({ 100, 200, 300 }, bridge);
         Assert::IsFalse(mgr.CanUndo());
      }

      TEST_METHOD(AnEditThatChangesNothing_IsNoUndoStep)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         { EditScope edit(bridge, _T("Nothing")); edit.Commit(); }
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
      }

      TEST_METHOD(OnlyTheChangedPart_IsCopied_Once)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         Piers::nCopies = 0;
         bridge.SetDC(1.5);
         Assert::AreEqual(0, Piers::nCopies);
         {
            EditScope edit(bridge, _T("Shift"));
            bridge.MovePier(2, 450);
            bridge.MovePier(1, 350);
            edit.Commit();
         }
         mgr.Undo();
         mgr.Redo();
         Assert::AreEqual(1, Piers::nCopies);
      }

      TEST_METHOD(ATransactionInAnOpenEdit_IsPartOfIt)
      {
         class SetDCTxn : public Transaction
         {
         public:
            explicit SetDCTxn(Bridge& bridge) : m_Bridge(bridge) {}
            void Execute() override { m_Bridge.SetDC(1.75); }
            std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<SetDCTxn>(m_Bridge); }
            std::_tstring Name() const override { return _T("Set DC"); }
         private:
            Bridge& m_Bridge;
         };

         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         {
            EditScope edit(bridge, _T("Both"));
            mgr.Execute(std::make_unique<SetDCTxn>(bridge));
            bridge.MovePier(1, 250);
            Assert::ExpectException<XProgrammingError>([&] { mgr.Undo(); }); // not while an edit is open
            edit.Commit();
         }
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         mgr.Undo();
         Assert::AreEqual(1.25, bridge.GetDC());
         AreStations({ 100, 200, 300 }, bridge);
      }

      TEST_METHOD(WithoutATransactionManager_EditsStillWork)
      {
         Bridge bridge;
         bridge.MovePier(1, 250);
         AreStations({ 100, 250, 300 }, bridge);
         Assert::ExpectException<XValidation>([&] { bridge.MovePier(1, 350); });
         AreStations({ 100, 250, 300 }, bridge);
      }

      TEST_METHOD(TheManagerAndTheInput_CanBeDestroyedInAnyOrder)
      {
         TxnManager mgr;
         {
            Bridge bridge;
            mgr.SetEditTarget(&bridge);
            bridge.MovePier(1, 250);
            Assert::IsTrue(mgr.CanUndo());
         }
         Assert::IsTrue(mgr.GetEditTarget() == nullptr);
         Assert::IsFalse(mgr.CanUndo()); // its data is gone

         Bridge bridge;
         {
            TxnManager other;
            other.SetEditTarget(&bridge);
            mgr.SetEditTarget(&bridge); // one manager at a time
            Assert::IsTrue(other.GetEditTarget() == nullptr);
         }
         bridge.MovePier(1, 250);
         Assert::IsTrue(mgr.CanUndo());
      }

      TEST_METHOD(ChangingAPartWithoutAnEdit_IsAProgrammingError)
      {
         Bridge bridge;
         Assert::ExpectException<XProgrammingError>([&] { bridge.EditWithoutAnEdit(); });
         Assert::AreEqual(1.25, bridge.GetDC());
         EditScope edit(bridge, _T("Load in an edit"));
         Assert::ExpectException<XProgrammingError>([&] { bridge.Load({ 1, 2 }); });
      }
   };

   /// An owner that keeps its input in variables of its own, as applications did before edits
   class OldBridge : public EditableInput
   {
   public:
      std::vector<double> Spans{ 100, 120 };
      double Humidity = 75;
      int nHeld = 0, nFired = 0, nCancelled = 0, nRestored = 0;
      size_t nChanged = 0;
      bool bHoldFails = false;

      void SetSpan(size_t idx, double length)
      {
         EditScope edit(*this, _T("Set span"));
         Spans[idx] = length;
         edit.Commit();
      }

      const EditPartBase& GetSpansPart() const { return m_SpansPart; }

   protected:
      void Validate(ValidationReport& report) const override
      {
         for (size_t i = 0; i < Spans.size(); i++)
            if (Spans[i] <= 0) report.AddError(_T("Test.SpanLength"), _T("Bad length of span ") + std::to_wstring(i + 1));
      }
      void HoldEvents() override
      {
         PRECONDITION(!bHoldFails);
         nHeld++;
      }
      void FireHeldEvents(const std::vector<const EditPartBase*>& changed) override { nFired++; nChanged = changed.size(); }
      void CancelHeldEvents() noexcept override { nCancelled++; }

   private:
      WatchedPart<std::vector<double>> m_SpansPart{ *this, Spans, [this](auto& variable, const auto& value) { variable = value; nRestored++; } };
      WatchedPart<double> m_HumidityPart{ *this, Humidity };
   };

   /// An owner with data that follows from what is edited
   class BridgeWithLength : public EditableInput
   {
   public:
      std::vector<double> Spans{ 100, 120 };
      double Length = 220; // the sum of the spans
      double Humidity = 75;
      int nCompleted = 0;

   protected:
      void CompleteEdit() override
      {
         nCompleted++;
         Length = std::accumulate(Spans.begin(), Spans.end(), 0.0);
         PRECONDITION(Length != 999); // so a test can make it fail
      }
      void Validate(ValidationReport& report) const override { if (500 < Length) report.AddError(_T("Test.Length"), _T("The bridge is too long")); }

   private:
      WatchedPart<std::vector<double>> m_SpansPart{ *this, Spans };
      WatchedPart<double> m_LengthPart{ *this, Length };
      WatchedPart<double> m_HumidityPart{ *this, Humidity };
   };

   /// A transaction that knows nothing of the length
   class SetSpanTxn : public Transaction
   {
   public:
      SetSpanTxn(BridgeWithLength& bridge, double length) : m_Bridge(bridge), m_New(length) {}
      void Execute() override { m_Old = std::exchange(m_Bridge.Spans[0], m_New); }
      void Undo() override { m_Bridge.Spans[0] = m_Old; }
      std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<SetSpanTxn>(m_Bridge, m_New); }
      std::_tstring Name() const override { return _T("Set span"); }
      bool IsUndoable() const override { return true; }
   private:
      BridgeWithLength& m_Bridge;
      double m_New, m_Old = 0;
   };

   TEST_CLASS(TestCompleteEdit)
   {
   public:
      static void SetSpan(BridgeWithLength& bridge, double length)
      {
         EditScope edit(bridge, _T("Set span"));
         bridge.Spans[0] = length;
         edit.Commit();
      }

      TEST_METHOD(WhatFollowsFromAnEdit_IsPartOfIt)
      {
         BridgeWithLength bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         SetSpan(bridge, 80);
         Assert::AreEqual(200.0, bridge.Length);
         mgr.Undo();
         Assert::AreEqual(220.0, bridge.Length);
         mgr.Redo();
         Assert::AreEqual(200.0, bridge.Length);
         Assert::AreEqual(1, bridge.nCompleted); // Undo and Redo put back data that is complete
      }

      TEST_METHOD(WhatFollowsFromATransaction_IsPartOfIt)
      {
         BridgeWithLength bridge, extension;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension); // the bridge is now in a group

         mgr.Execute(SetSpanTxn(bridge, 80));
         Assert::AreEqual(200.0, bridge.Length);
         mgr.Undo();
         Assert::AreEqual(100.0, bridge.Spans[0]);
         Assert::AreEqual(220.0, bridge.Length); // the transaction can't put it back, but the edit does
         mgr.Redo();
         Assert::AreEqual(200.0, bridge.Length);
         Assert::AreEqual(0, extension.nCompleted); // its input wasn't changed
      }

      TEST_METHOD(WhatFollows_IsCheckedWithTheEdit)
      {
         BridgeWithLength bridge;
         Assert::ExpectException<XValidation>([&] { SetSpan(bridge, 400); });
         Assert::AreEqual(100.0, bridge.Spans[0]);
         Assert::AreEqual(220.0, bridge.Length);
      }

      TEST_METHOD(AnEditThatCantBeCompleted_IsRolledBack)
      {
         BridgeWithLength bridge;
         Assert::ExpectException<XProgrammingError>([&] { SetSpan(bridge, 879); });
         Assert::AreEqual(100.0, bridge.Spans[0]);
         Assert::AreEqual(220.0, bridge.Length);
         Assert::IsFalse(bridge.IsEditing());
      }

      TEST_METHOD(AnEditThatChangesNothing_IsNotCompleted)
      {
         BridgeWithLength bridge;
         SetSpan(bridge, 100);
         Assert::AreEqual(0, bridge.nCompleted);
      }
   };

   /// Data that has an ID, which isn't compared
   struct Event
   {
      int ID = 1;
      double Day = 0;
      bool operator==(const Event& other) const { return Day == other.Day; }
   };

   class Schedule : public EditableInput
   {
   public:
      Event Item;
   protected:
      void Validate(ValidationReport&) const override {}
   private:
      WatchedPart<Event> m_ItemPart{ *this, Item };
   };

   /// Makes a new event, with a new ID, each time that it is executed
   class NewEventTxn : public Transaction
   {
   public:
      explicit NewEventTxn(Schedule& schedule) : m_Schedule(schedule) {}
      void Execute() override { m_Schedule.Item = Event{ ++m_LastID, 28 }; }
      void Undo() override {}
      std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<NewEventTxn>(m_Schedule); }
      std::_tstring Name() const override { return _T("New event"); }
      bool IsUndoable() const override { return true; }
   private:
      Schedule& m_Schedule;
      int m_LastID = 1;
   };

   TEST_CLASS(TestWatchedPart)
   {
   public:
      TEST_METHOD(Redo_PutsBackDataThatIsNotCompared)
      {
         Schedule schedule;
         TxnManager mgr;
         mgr.SetEditTarget(&schedule);
         mgr.Execute(std::make_unique<NewEventTxn>(schedule));
         Assert::AreEqual(2, schedule.Item.ID);
         mgr.Undo();
         Assert::AreEqual(1, schedule.Item.ID);
         mgr.Redo(); // the transaction makes an event with ID 3. The next steps in the Undo list know it as 2
         Assert::AreEqual(2, schedule.Item.ID);
      }

      TEST_METHOD(AnEdit_IsAnUndoStep)
      {
         OldBridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         const auto* pSpans = &bridge.Spans;

         bridge.SetSpan(0, 90);
         Assert::AreEqual((size_t)1, bridge.nChanged); // the humidity didn't change
         Assert::AreEqual(1, bridge.nFired);

         mgr.Undo();
         Assert::AreEqual(100.0, bridge.Spans[0]);
         mgr.Redo();
         Assert::AreEqual(90.0, bridge.Spans[0]);
         Assert::AreEqual(120.0, bridge.Spans[1]);
         Assert::IsTrue(pSpans == &bridge.Spans);
         Assert::AreEqual(2, bridge.nRestored); // the owner's function was used
      }

      TEST_METHOD(SeveralEdits_AreUndoneOneByOne)
      {
         OldBridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         bridge.SetSpan(0, 90);
         bridge.SetSpan(0, 80);
         mgr.Undo();
         Assert::AreEqual(90.0, bridge.Spans[0]);
         mgr.Undo();
         Assert::AreEqual(100.0, bridge.Spans[0]);
      }

      TEST_METHOD(ARefusedEdit_ChangesNothing)
      {
         OldBridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         Assert::ExpectException<WBFL::System::XValidation>([&] { bridge.SetSpan(1, -5); });
         Assert::AreEqual(120.0, bridge.Spans[1]);
         Assert::AreEqual(1, bridge.nCancelled);
         Assert::AreEqual(0, bridge.nFired);
         Assert::IsFalse(mgr.CanUndo());
      }

      TEST_METHOD(AnEditThatChangesNothing_IsNotAnUndoStep)
      {
         OldBridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);

         bridge.SetSpan(0, 100);
         Assert::IsFalse(mgr.CanUndo());
         Assert::AreEqual((size_t)0, bridge.nChanged);
      }

      // Transactions, as the dialogs make them: OK without a change isn't a step in the Undo list
      TEST_METHOD(ATransactionThatChangesNothing_IsNotAnUndoStep)
      {
         struct SetSpan : public InputTransaction
         {
            OldBridge& Bridge; double Value; double Old;
            SetSpan(OldBridge& bridge, double value) : Bridge(bridge), Value(value), Old(bridge.Spans[0]) {}
            void Execute() override { Bridge.SetSpan(0, Value); }
            void Undo() override { Bridge.SetSpan(0, Old); }
            std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<SetSpan>(Bridge, Value); }
            std::_tstring Name() const override { return _T("Set span"); }
            bool IsUndoable() const override { return true; }
         };
         // it can have changed something that the bridge doesn't know of
         struct Other : public Transaction
         {
            std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<Other>(); }
            std::_tstring Name() const override { return _T("Other"); }
         };

         OldBridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         mgr.Execute(SetSpan(bridge, 90));
         mgr.Execute(SetSpan(bridge, 80));
         mgr.Undo();
         mgr.Execute(SetSpan(bridge, 90));
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::IsTrue(mgr.CanRedo()); // a new step would have ended this
         mgr.Redo();
         Assert::AreEqual(80.0, bridge.Spans[0]);

         auto macro = std::make_unique<MacroTxn>();
         macro->AddTransaction(std::make_unique<SetSpan>(bridge, 70));
         macro->AddTransaction(std::make_unique<SetSpan>(bridge, 80));
         mgr.Execute(std::move(macro)); // there and back
         Assert::AreEqual((IndexType)2, mgr.GetTxnCount());

         macro = std::make_unique<MacroTxn>();
         macro->AddTransaction(std::make_unique<SetSpan>(bridge, 80));
         macro->AddTransaction(std::make_unique<Other>());
         mgr.Execute(std::move(macro));
         Assert::AreEqual((IndexType)3, mgr.GetTxnCount());
         mgr.Execute(std::make_unique<Other>());
         Assert::AreEqual((IndexType)4, mgr.GetTxnCount());
      }

      TEST_METHOD(IsChanged_OnlyInAnEdit)
      {
         OldBridge bridge;
         bridge.Spans[0] = 50; // not in an edit
         Assert::IsFalse(bridge.GetSpansPart().IsChanged());

         EditScope edit(bridge, _T("Test"));
         Assert::IsFalse(bridge.GetSpansPart().IsChanged());
         bridge.Spans[0] = 60;
         Assert::IsTrue(bridge.GetSpansPart().IsChanged());
         edit.Rollback();
         Assert::AreEqual(50.0, bridge.Spans[0]);
         Assert::IsFalse(bridge.GetSpansPart().IsChanged());
      }

      TEST_METHOD(AnEditThatCannotOpen_LeavesNothingBehind)
      {
         OldBridge bridge;
         bridge.bHoldFails = true;
         Assert::ExpectException<XProgrammingError>([&] { EditScope edit(bridge, _T("Test")); });
         Assert::IsFalse(bridge.IsEditing());
         bridge.Spans[0] = 60;
         Assert::IsFalse(bridge.GetSpansPart().IsChanged());

         bridge.bHoldFails = false;
         bridge.SetSpan(0, 70);
         Assert::AreEqual(70.0, bridge.Spans[0]);
      }
   };
}
