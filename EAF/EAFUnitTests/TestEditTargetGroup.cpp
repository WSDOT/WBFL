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

// Input owners that are edited together: a document's bridge, and the input of an extension agent

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EditableInput.h>
#include <EAF\MacroTxn.h>
#include <EAF\Transaction.h>
#include <EAF\TxnManager.h>
#include <EAF\EAFExceptions.h>
#include <System\XProgrammingError.h>
#include <functional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using namespace WBFL::System;

namespace
{
   // Input that is one number, which may not be more than a limit
   class Number : public EditableInput
   {
   public:
      int nHeld = 0, nFired = 0, nCancelled = 0;
      double Limit = 100;
      std::function<void()> OnFire;

      double Get() const { return m_Value.Get(); }
      std::unique_ptr<Transaction> CreateTransaction(double value) { return m_Value.CreateTransaction(_T("Edit number"), value); }
      void Set(double value)
      {
         EditScope edit(*this, _T("Set number"));
         m_Value.Edit() = value;
         edit.Commit();
      }

   protected:
      void Validate(ValidationReport& report) const override { if (Limit < Get()) report.AddError(_T("Test.Limit"), _T("The number is too large")); }
      void HoldEvents() override { nHeld++; }
      void FireHeldEvents(const std::vector<const EditPartBase*>&) override { nFired++; if (OnFire) OnFire(); }
      void CancelHeldEvents() noexcept override { nCancelled++; }

   private:
      EditPart<double> m_Value{ *this, 1.0 };
   };

   // A transaction like PGSuper's, which undoes its own data, and also changes an extension's input
   class BridgeTxn : public Transaction
   {
   public:
      BridgeTxn(double& bridge, Number& extension, double value) : m_Bridge(bridge), m_Extension(extension), m_New(value) {}
      void Execute() override { m_Old = m_Bridge; m_Bridge = m_New; m_Extension.Set(m_New); }
      void Undo() override { m_Bridge = m_Old; }
      std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<BridgeTxn>(m_Bridge, m_Extension, m_New); }
      std::_tstring Name() const override { return _T("Edit bridge"); }
      bool IsUndoable() const override { return true; }
      bool IsRepeatable() const override { return true; }
   private:
      double& m_Bridge;
      Number& m_Extension;
      double m_Old = 0, m_New;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestEditTargetGroup)
   {
   public:
      TEST_METHOD(AnEditOfBothIsOneUndoStep)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension);
         {
            EditScope edit(bridge, _T("Edit pier"));
            Assert::IsTrue(extension.IsEditing());
            bridge.Set(5);
            extension.Set(6);
            Assert::AreEqual(0, bridge.nFired + extension.nFired);
            edit.Commit();
         }
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual(1, bridge.nFired);
         Assert::AreEqual(1, extension.nFired);

         mgr.Undo();
         Assert::AreEqual(1.0, bridge.Get());
         Assert::AreEqual(1.0, extension.Get());
         mgr.Redo();
         Assert::AreEqual(5.0, bridge.Get());
         Assert::AreEqual(6.0, extension.Get());
      }

      TEST_METHOD(AWrongValueInOnePutsBothBack)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.JoinEdits(extension); // the order doesn't matter
         mgr.JoinEdits(bridge);
         Assert::ExpectException<XValidation>([&]
         {
            EditScope edit(bridge, _T("Edit pier"));
            bridge.Set(5);
            extension.Set(101);
            edit.Commit();
         });
         Assert::AreEqual(1.0, bridge.Get());
         Assert::AreEqual(1.0, extension.Get());
         Assert::AreEqual(1, bridge.nCancelled);
         Assert::AreEqual(1, extension.nCancelled);
         Assert::IsFalse(mgr.CanUndo());
         Assert::IsFalse(bridge.IsEditing());
      }

      TEST_METHOD(AnExtensionCantRefuseAChangeToTheBridge)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension);
         extension.Set(50);
         {
            EditScope edit(bridge, _T("Edit bridge"));
            bridge.Set(5);
            extension.Limit = 5; // the change makes the extension's input wrong
            edit.Commit();
         }
         Assert::AreEqual(5.0, bridge.Get());
         Assert::IsTrue(extension.GetValidationReport().HasErrors());
      }

      TEST_METHOD(WhatATransactionChangesInAnExtensionIsUndoneWithIt)
      {
         TxnManager mgr;
         Number extension;
         double bridge = 1;
         mgr.JoinEdits(extension);
         mgr.Execute(BridgeTxn(bridge, extension, 7));
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual(7.0, extension.Get());

         mgr.Undo();
         Assert::AreEqual(1.0, bridge);
         Assert::AreEqual(1.0, extension.Get());
         mgr.Redo();
         Assert::AreEqual(7.0, bridge);
         Assert::AreEqual(7.0, extension.Get());

         mgr.Undo();
         mgr.Redo();
         extension.Set(9);
         mgr.Undo();
         Assert::AreEqual(7.0, extension.Get());
      }

      // what PGSuper does with the transaction of an extension's page: a macro with its own, copied on the way
      TEST_METHOD(ATransactionOfAPartIsUndoneWithTheBridge)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension);

         MacroTxn macro;
         macro.Name(_T("Edit pier"));
         macro.AddTransaction(bridge.CreateTransaction(5));
         macro.AddTransaction(extension.CreateTransaction(6));
         Assert::AreEqual(1.0, extension.Get()); // nothing changes until it's executed

         mgr.Execute(macro); // executes a copy
         Assert::AreEqual((IndexType)1, mgr.GetTxnCount());
         Assert::AreEqual(5.0, bridge.Get());
         Assert::AreEqual(6.0, extension.Get());
         Assert::AreEqual(1, extension.nFired);

         mgr.Undo();
         Assert::AreEqual(1.0, bridge.Get());
         Assert::AreEqual(1.0, extension.Get());
         mgr.Redo();
         Assert::AreEqual(5.0, bridge.Get());
         Assert::AreEqual(6.0, extension.Get());
      }

      TEST_METHOD(ARefusedTransactionOfAPartPutsTheBridgeBack)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension);

         MacroTxn macro;
         macro.Name(_T("Edit pier"));
         macro.AddTransaction(bridge.CreateTransaction(5));
         macro.AddTransaction(extension.CreateTransaction(101));
         Assert::ExpectException<XValidation>([&] { mgr.Execute(macro); });
         Assert::AreEqual(1.0, bridge.Get());
         Assert::AreEqual(1.0, extension.Get());
         Assert::IsFalse(mgr.CanUndo());
      }

      TEST_METHOD(APartWithTheSameValueNeedsNoTransaction)
      {
         Number extension;
         Assert::IsNull(extension.CreateTransaction(1).get());
         Assert::IsNotNull(extension.CreateTransaction(2).get());
      }

      TEST_METHOD(ARefusedTransactionStaysWithTheCaller)
      {
         TxnManager mgr;
         Number extension;
         double bridge = 1;
         mgr.JoinEdits(extension);
         std::unique_ptr<Transaction> txn = std::make_unique<BridgeTxn>(bridge, extension, 101);
         Assert::ExpectException<XValidation>([&] { mgr.Execute(std::move(txn)); });
         Assert::IsNotNull(txn.get());
         Assert::AreEqual(1.0, extension.Get());
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
      }

      TEST_METHOD(RepeatMakesTheChangeAgain)
      {
         TxnManager mgr;
         Number extension;
         double bridge = 1;
         mgr.JoinEdits(extension);
         mgr.Execute(BridgeTxn(bridge, extension, 7));
         extension.Limit = 100;
         mgr.Repeat();
         mgr.Undo();
         Assert::AreEqual(7.0, extension.Get());
         mgr.Undo();
         Assert::AreEqual(1.0, extension.Get());
      }

      TEST_METHOD(JoiningKeepsTheUndoListAndLeavingClearsIt)
      {
         TxnManager mgr;
         Number bridge;
         mgr.SetEditTarget(&bridge);
         bridge.Set(2);
         {
            Number extension;
            mgr.JoinEdits(extension);
            Assert::IsTrue(mgr.CanUndo());
            extension.Set(3);
            Assert::AreEqual((IndexType)2, mgr.GetTxnCount());
         } // an extension that is gone leaves by itself
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
         bridge.Set(4);
         mgr.Undo();
         Assert::AreEqual(2.0, bridge.Get());

         Number extension;
         mgr.JoinEdits(extension);
         mgr.LeaveEdits(extension);
         extension.Set(3);
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
         mgr.SetEditTarget(nullptr);
         bridge.Set(5);
         Assert::AreEqual((IndexType)0, mgr.GetTxnCount());
      }

      TEST_METHOD(EveryOwnerIsToldAlsoIfOneFails)
      {
         TxnManager mgr;
         Number bridge, extension;
         mgr.SetEditTarget(&bridge);
         mgr.JoinEdits(extension);
         bridge.OnFire = [&] { extension.Set(3); }; // an edit made by an event
         Assert::ExpectException<XShutDown>([&] { bridge.Set(2); });
         Assert::AreEqual(1, extension.nFired);
         bridge.OnFire = nullptr;
         bridge.Set(3);
         Assert::AreEqual(3.0, bridge.Get());
      }

      TEST_METHOD(ATargetJoinsOnce)
      {
         TxnManager mgr;
         Number extension;
         mgr.JoinEdits(extension);
         Assert::ExpectException<XProgrammingError>([&] { mgr.JoinEdits(extension); });
         EditScope edit(extension, _T("Open"));
         Number other;
         Assert::ExpectException<XProgrammingError>([&] { mgr.JoinEdits(other); });
      }
   };
}
