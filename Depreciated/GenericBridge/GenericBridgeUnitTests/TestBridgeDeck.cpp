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
#include "TestBridgeDeck.h"

void TestBridgeDeck(IUnknown* pUnk)
{
   CComQIPtr<IBridgeDeck> deck(pUnk);
   Assert::IsTrue(deck != nullptr);

   // Test default values
   VARIANT_BOOL bComposite;
   Assert::AreEqual(E_POINTER, deck->get_Composite(nullptr));
   Assert::AreEqual(S_OK, deck->get_Composite(&bComposite));
   Assert::IsTrue(bComposite == VARIANT_TRUE);

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(deck);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IBridgeDeck ));
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(deck,IID_IBridgeDeck,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   Assert::IsTrue(TestIObjectSafety(deck,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
