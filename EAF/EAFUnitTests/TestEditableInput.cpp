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

      TEST_METHOD(AnEditThatCantBeUndone_StopsUndo)
      {
         Bridge bridge;
         TxnManager mgr;
         mgr.SetEditTarget(&bridge);
         bridge.MovePier(1, 250);
         {
            EditScope edit(bridge, _T("Import"), EditUndo::No);
            bridge.MovePier(1, 260); // an inner edit doesn't decide
            edit.Commit();
         }
         Assert::IsFalse(mgr.CanUndo()); // undoing "Move pier" would lose the import
         bridge.MovePier(1, 270);
         Assert::IsTrue(mgr.CanUndo());
         mgr.Undo();
         AreStations({ 100, 260, 300 }, bridge);
         Assert::IsFalse(mgr.CanUndo());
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
         { EditScope edit(bridge, _T("Nothing"), EditUndo::No); edit.Commit(); }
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
}
