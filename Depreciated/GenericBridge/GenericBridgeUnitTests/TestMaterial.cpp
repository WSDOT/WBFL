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
   TEST_CLASS(TestMaterial)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestMaterial::PropertiesAndErrors()
{
   HRESULT hr;
   CComPtr<IMaterial> material;
   hr = material.CoCreateInstance(CLSID_Material);
   Assert::AreEqual(S_OK, hr);

   ///////////////////////////////////////
   // Test simple set/get
   Float64 value;
   Assert::AreEqual(E_INVALIDARG, material->put_E(0,-12.2));
   Assert::AreEqual(S_OK, material->put_E(0,100));
   Assert::AreEqual(E_POINTER, material->get_E(0,nullptr));;
   Assert::AreEqual(S_OK, material->get_E(0,&value));;
   Assert::AreEqual(100.0, value, TOLERANCE);

   Assert::AreEqual(S_OK, material->put_Density(0,-12.2));
   Assert::AreEqual(S_OK, material->put_Density(1,0));
   Assert::AreEqual(S_OK, material->put_Density(2,100));
   Assert::AreEqual(E_POINTER, material->get_Density(0,nullptr));;
   Assert::AreEqual(S_OK, material->get_Density(2,&value));;
   Assert::AreEqual(100.0, value, TOLERANCE);

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(material);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IMaterial ));
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(material,IID_IMaterial,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   Assert::IsTrue(TestIObjectSafety(material,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
}
