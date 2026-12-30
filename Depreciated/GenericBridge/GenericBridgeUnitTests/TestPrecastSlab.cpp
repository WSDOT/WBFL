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

namespace GenericBridgeUnitTests
{
   TEST_CLASS(TestPrecastSlab)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestPrecastSlab::PropertiesAndErrors()
{
   HRESULT hr;
   CComPtr<IPrecastSlab> slab;
   hr = slab.CoCreateInstance(CLSID_PrecastSlab);
   Assert::AreEqual(S_OK, hr);

   TestBridgeDeck(slab);

   //////////////////////
   // Test default values
   Float64 value;
   Assert::AreEqual(E_POINTER, slab->get_PanelDepth(nullptr));
   Assert::AreEqual(S_OK, slab->get_PanelDepth(&value));
   Assert::IsTrue(IsZero(value));

   Assert::AreEqual(E_POINTER, slab->get_CastDepth(nullptr));
   Assert::AreEqual(S_OK, slab->get_CastDepth(&value));
   Assert::IsTrue(IsZero(value));

   Assert::AreEqual(E_POINTER, slab->get_OverhangDepth(qcbLeft,nullptr));
   Assert::AreEqual(S_OK, slab->get_OverhangDepth(qcbLeft, &value));
   Assert::IsTrue(IsZero(value));

   DeckOverhangTaper taper;
   Assert::AreEqual(E_POINTER, slab->get_OverhangTaper(qcbLeft, nullptr));
   Assert::AreEqual(S_OK, slab->get_OverhangTaper(qcbLeft, &taper));
   Assert::IsTrue(taper == dotNone);


   CComQIPtr<IBridgeDeck> deck(slab);
   Assert::IsTrue(deck != nullptr);
   CComPtr<IDeckBoundary> deckBoundary;
   Assert::AreEqual(E_POINTER, deck->get_DeckBoundary(nullptr));
   Assert::AreEqual(S_OK, deck->get_DeckBoundary(&deckBoundary));

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(slab);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IPrecastSlab ));
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(slab,IID_IPrecastSlab,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   Assert::IsTrue(TestIObjectSafety(slab,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
}
