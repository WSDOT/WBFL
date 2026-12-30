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
   TEST_CLASS(TestPierCollection)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestPierCollection::PropertiesAndErrors()
{
   // Create a default bridge
   CComPtr<IGenericBridge> bridge;
   bridge.CoCreateInstance(CLSID_GenericBridge);

   CComPtr<IBridgeGeometry> bridgeGeometry;
   bridge->get_BridgeGeometry(&bridgeGeometry);

   IDType alignmentID = 0;
   IDType profileID = 0;

   CComPtr<IAlignment> alignment;
   alignment.CoCreateInstance(CLSID_Alignment);
   
   bridgeGeometry->AddAlignment(alignmentID, alignment);
   bridgeGeometry->put_BridgeAlignmentID(alignmentID);

   CComPtr<ISinglePierLineFactory> pier_1_factory;
   pier_1_factory.CoCreateInstance(CLSID_SinglePierLineFactory);
   pier_1_factory->put_AlignmentID(alignmentID);
   pier_1_factory->put_Station(CComVariant(0.0));
   pier_1_factory->put_Direction(CComBSTR("NORMAL"));
   pier_1_factory->put_Length(10);
   pier_1_factory->put_Offset(-5);
   bridgeGeometry->AddPierLineFactory(pier_1_factory);

   CComPtr<ISinglePierLineFactory> pier_2_factory;
   pier_2_factory.CoCreateInstance(CLSID_SinglePierLineFactory);
   pier_2_factory->put_AlignmentID(alignmentID);
   pier_2_factory->put_Station(CComVariant(100.0));
   pier_2_factory->put_Direction(CComBSTR("NORMAL"));
   pier_2_factory->put_Length(10);
   pier_2_factory->put_Offset(-5);
   bridgeGeometry->AddPierLineFactory(pier_2_factory);

   CComPtr<IPierCollection> piers;
   bridge->get_Piers(&piers);

   Assert::IsTrue(piers != nullptr);

   PierIndexType count;
   Assert::AreEqual(E_POINTER, piers->get_Count(nullptr));
   Assert::AreEqual(S_OK, piers->get_Count(&count));
   Assert::IsTrue(count == 2);

   CComPtr<IBridgePier> pier1, pier2;
   Assert::AreEqual(E_POINTER, piers->get_Item(0,nullptr));
   Assert::AreEqual(E_INVALIDARG, piers->get_Item(-1,&pier1));
   Assert::AreEqual(E_INVALIDARG, piers->get_Item(100,&pier1));
   Assert::AreEqual(S_OK, piers->get_Item(0,&pier1));
   Assert::AreEqual(S_OK, piers->get_Item(1,&pier2));

   Assert::IsTrue(pier1 != nullptr);
   Assert::IsTrue(pier2 != nullptr);

   CComPtr<IStation> station;
   Float64 value;
   pier1->get_Station(&station);
   station->get_Value(&value);
   Assert::AreEqual(0.0, value, TOLERANCE);

   station.Release();
   pier2->get_Station(&station);
   station->get_Value(&value);
   Assert::AreEqual(100.0, value, TOLERANCE);

   CComPtr<IBridgePier> foundPier;
   Assert::AreEqual(E_FAIL, piers->FindPier(-200,&foundPier));

   foundPier.Release();
   Assert::AreEqual(S_OK, piers->FindPier(200,&foundPier));
   station.Release();
   foundPier->get_Station(&station);
   station->get_Value(&value);
   Assert::AreEqual(100.0, value, TOLERANCE);

   foundPier.Release();
   Assert::AreEqual(S_OK, piers->FindPier(50,&foundPier));
   station.Release();
   foundPier->get_Station(&station);
   station->get_Value(&value);
   Assert::AreEqual(0.0, value, TOLERANCE);

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(piers);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IPierCollection ));
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(piers,IID_IPierCollection,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   Assert::IsTrue(TestIObjectSafety(piers,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
}
