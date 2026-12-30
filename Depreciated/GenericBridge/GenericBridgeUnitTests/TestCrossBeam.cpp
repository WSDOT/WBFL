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
#include <PointDefinedArc.h>
#include <limits>

namespace GenericBridgeUnitTests
{
   TEST_CLASS(TestCrossBeam)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestCrossBeam::PropertiesAndErrors()
{
   // Point-defined transitions: independent expected ordinates and invalid geometry.
   WBFL::Geometry::PointDefinedArc arc;
   Assert::IsTrue(arc.Initialize(0,0,10,0,10,true));
   Assert::AreEqual(10-std::sqrt(75.0), arc.Evaluate(5), TOLERANCE);
   Assert::AreEqual(0.0, arc.Evaluate(0), TOLERANCE);
   Assert::AreEqual(0.0, arc.Evaluate(10), TOLERANCE);
   Assert::IsTrue(arc.IsBelowLine(0,2,10,2));
   Assert::IsFalse(arc.IsBelowLine(0,1,10,1));
   Assert::IsTrue(arc.Initialize(0,0,10,0,10,false));
   Assert::AreEqual(std::sqrt(75.0)-10, arc.Evaluate(5), TOLERANCE);
   Assert::IsTrue(arc.Initialize(0,0,10,0,5,true));
   Assert::AreEqual(5.0, arc.Evaluate(5), TOLERANCE);
   Assert::IsFalse(arc.Initialize(0,0,10,0,4.99,true));
   Assert::IsFalse(arc.Initialize(0,0,0,1,10,true));
   Assert::IsFalse(arc.Initialize(10,0,0,0,10,true));
   Assert::IsFalse(arc.Initialize(0,0,10,10,8,true)); // minor arc turns back in X
   Assert::IsFalse(arc.Initialize(0,0,10,0,std::numeric_limits<double>::infinity(),true));
   Assert::IsTrue(arc.Initialize(0,0,10,0,1e12,true));
   Assert::IsTrue(std::abs(arc.Evaluate(5)-1.25e-11)<1e-20);
   Assert::IsTrue(arc.Initialize(0,-3,10,-1,20,true));
   double previous = 0;
   for (int sample = 1; sample <= 100; ++sample)
   {
      double x,y;
      arc.PointAtFraction(double(sample)/100,x,y);
      Assert::IsTrue(x>previous);
      Assert::IsTrue(std::abs(y-arc.Evaluate(x))<1e-10);
      previous=x;
   }

   //// Create a default bridge
   //CComPtr<IGenericBridge> bridge;
   //bridge.CoCreateInstance(CLSID_GenericBridge);

   //bridge->InsertSpanAndPier(0, 10.00, qcbAfter, qcbRight);

   //CComPtr<IPierCollection> piers;
   //bridge->get_Piers(&piers);

   //CComPtr<IPier> pier;
   //piers->get_Item(0,&pier);

   //CComPtr<ITransversePierDescription> tpd;
   //pier->CreateTransversePierDescription();
   //pier->get_TransversePierDescription(&tpd);

   //CComPtr<ICrossBeam> crossBeam;
   //Assert::AreEqual(E_POINTER, tpd->get_CrossBeam(nullptr));
   //Assert::AreEqual(S_OK, tpd->get_CrossBeam(&crossBeam));
   //Assert::IsTrue(crossBeam != nullptr);

   //Float64 length;
   //Assert::AreEqual(E_POINTER, crossBeam->get_Length(nullptr));
   //Assert::AreEqual(S_OK, crossBeam->get_Length(&length));
   //Assert::AreEqual(0.0, length, TOLERANCE);

   //IndexType count;
   //Assert::AreEqual(E_POINTER, crossBeam->get_SegmentCount(nullptr));
   //Assert::AreEqual(S_OK, crossBeam->get_SegmentCount(&count));
   //Assert::IsTrue(count == 0);

   //VARIANT_BOOL bFractional;
   //Assert::AreEqual(E_POINTER, crossBeam->get_Fractional(nullptr));
   //Assert::AreEqual(S_OK, crossBeam->get_Fractional(&bFractional));
   //Assert::IsTrue(bFractional == VARIANT_FALSE);

   //VARIANT_BOOL bSymmetrical;
   //Assert::AreEqual(E_POINTER, crossBeam->get_Symmetrical(nullptr));
   //Assert::AreEqual(S_OK, crossBeam->get_Symmetrical(&bSymmetrical));
   //Assert::IsTrue(bSymmetrical == VARIANT_FALSE);

   /////////////////////////////////////////
   //// Test Error Info
   //CComQIPtr<ISupportErrorInfo> eInfo(crossBeam);
   //Assert::IsTrue(eInfo != 0);

   //// Interfaces that should be supported
   //Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_ICrossBeam ));
   //Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStructuredStorage2 ));

   //// Interface that is not supported
   //Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   //// Test IObjectSafety
   //Assert::IsTrue(TestIObjectSafety(crossBeam,IID_ICrossBeam,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
   //Assert::IsTrue(TestIObjectSafety(crossBeam,IID_IStructuredStorage2,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}
}
