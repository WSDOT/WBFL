///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "TestHelpers.h"

namespace GenericBridgeUnitTests
{
   TEST_CLASS(TestAlignmentOffsetStrategy)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestAlignmentOffsetStrategy::PropertiesAndErrors()
{
   HRESULT hr;
   CComPtr<IAlignmentOffsetStrategy> strategy;
   hr = strategy.CoCreateInstance(CLSID_AlignmentOffsetStrategy);
   Assert::AreEqual(S_OK, hr);
/*
   //////////////////////
   // Test default values
   Float64 value;
   Assert::AreEqual(E_POINTER, strategy->get_Overhang(nullptr));
   Assert::AreEqual(S_OK, strategy->get_Overhang(&value));
   Assert::IsTrue(IsZero(value));

   ///////////////////////////////////////
   // Test Set with event sink
   CComObject<CTestConstantOverhangStrategy>* pTestConstantOverhangStrategy;
   CComObject<CTestConstantOverhangStrategy>::CreateInstance(&pTestConstantOverhangStrategy);
   
   DWORD dwCookie;
   CComPtr<IUnknown> punk(pTestConstantOverhangStrategy);
   Assert::AreEqual(S_OK, AtlAdvise(strategy,punk,IID_IDeckOverhangStrategyEvents,&dwCookie));

   CComPtr<IWBFLTransactionMgr> txnMgr;
   txnMgr.CoCreateInstance(CLSID_TransactionMgr);

   CComQIPtr<IWBFLSupportTransactions> supTxns(strategy);
   Assert::IsTrue(supTxns != nullptr);
   Assert::AreEqual(S_OK, supTxns->putref_TransactionMgr(txnMgr));

   pTestConstantOverhangStrategy->InitEventTest();
   Assert::AreEqual(S_OK, strategy->put_Overhang(0));
   Assert::IsFalse(pTestConstantOverhangStrategy->PassedEventTest());

   pTestConstantOverhangStrategy->InitEventTest();
   Assert::AreEqual(S_OK, strategy->put_Overhang(10));
   Assert::IsTrue(pTestConstantOverhangStrategy->PassedEventTest());

   strategy->get_Overhang(&value);
   Assert::AreEqual(10.0, value, TOLERANCE);

   pTestConstantOverhangStrategy->InitEventTest();
   Assert::AreEqual(S_OK, strategy->put_Overhang(-10));
   Assert::IsTrue(pTestConstantOverhangStrategy->PassedEventTest());

   strategy->get_Overhang(&value);
   Assert::AreEqual(-10.0, value, TOLERANCE);

   pTestConstantOverhangStrategy->InitEventTest();
   txnMgr->Undo();
   Assert::IsTrue(pTestConstantOverhangStrategy->PassedEventTest());

   strategy->get_Overhang(&value);
   Assert::AreEqual(10.0, value, TOLERANCE);

   pTestConstantOverhangStrategy->InitEventTest();
   txnMgr->Undo();
   Assert::IsTrue(pTestConstantOverhangStrategy->PassedEventTest());

   strategy->get_Overhang(&value);
   Assert::AreEqual(0.0, value, TOLERANCE);
*/
   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(strategy);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IAlignmentOffsetStrategy ));
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(strategy,IID_IAlignmentOffsetStrategy,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   Assert::IsTrue(TestIObjectSafety(strategy,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
}
