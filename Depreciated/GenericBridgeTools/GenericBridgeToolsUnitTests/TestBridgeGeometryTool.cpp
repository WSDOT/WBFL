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

namespace GenericBridgeToolsUnitTests
{
   TEST_CLASS(TestBridgeGeometryTool)
   {
   public:
      TEST_METHOD(TestPrecastGirderBridge);
      TEST_METHOD(TestSplicedGirderBridge);
   };

void TestBridgeGeometryTool::TestPrecastGirderBridge()
{
   CComPtr<IBridgeGeometryTool> tool;
   Assert::AreEqual(S_OK, tool.CoCreateInstance(CLSID_BridgeGeometryTool));

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(tool);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IBridgeGeometryTool ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(tool,IID_IBridgeGeometryTool,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}

void TestBridgeGeometryTool::TestSplicedGirderBridge()
{
   CComPtr<IBridgeGeometryTool> tool;
   Assert::AreEqual(S_OK, tool.CoCreateInstance(CLSID_BridgeGeometryTool));

   CComPtr<IGenericBridge> bridge;
   CreateSplicedGirderBridge(&bridge);

   CComPtr<IPoint2d> pnt;
   Assert::AreEqual(S_OK, tool->PointBySSMbr(bridge,1, 50, &pnt));
   Float64 x,y;
   pnt->Location(&x,&y);
   Assert::AreEqual(50.0, x, TOLERANCE);
   Assert::AreEqual(0.0, y, TOLERANCE);

   CComPtr<IStation> objStation;
   Float64 offset;
	Assert::AreEqual(S_OK, tool->StationAndOffsetBySSMbr(bridge,0,50.0,&objStation,&offset));

   Float64 station;
   objStation->get_Value(&station);
   Assert::AreEqual(50.0, station, TOLERANCE);
   Assert::AreEqual(-10.0, offset, TOLERANCE);

   Float64 overhang;
   Assert::AreEqual(S_OK, tool->DeckOverhangBySSMbr(bridge,0,50.0,nullptr,qcbLeft,&overhang));
   Assert::AreEqual(6.0, overhang, TOLERANCE);

   Assert::AreEqual(S_OK, tool->DeckOverhangBySSMbr(bridge, 0, 50.0, nullptr, qcbRight, &overhang));
   Assert::AreEqual(26.0, overhang, TOLERANCE);

   Float64 spacing;
   Assert::AreEqual(S_OK, tool->GirderSpacingBySSMbr(bridge,1,50.0,0,&spacing));
   Assert::AreEqual(10.0, spacing, TOLERANCE);

   Assert::AreEqual(S_OK, tool->GirderSpacingBySSMbr(bridge,1,50.0,2,&spacing));
   Assert::AreEqual(10.0, spacing, TOLERANCE);
}
}
