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
   TEST_CLASS(TestSectionCutTool)
   {
   public:
      TEST_METHOD(TestPrecastGirderBridge);
      TEST_METHOD(TestSplicedGirderBridge);
      TEST_METHOD(TestSkewedSlabTop);
   };

void TestSectionCutTool::TestPrecastGirderBridge()
{
#pragma Reminder("Improve these tests")
   // Left and right exterior girders need to be tested as well

   CComPtr<ISectionCutTool> tool;
   Assert::AreEqual(S_OK, tool.CoCreateInstance(CLSID_SectionCutTool));

   std::vector<Float64> spanLengths;
   spanLengths.push_back(100);
   spanLengths.push_back(200);
   spanLengths.push_back(100);

   GirderIndexType nGirderLines = 5;

   CComPtr<IGenericBridge> bridge;
   CComPtr<IShape> shape;

   GirderIDType ssMbrID       = ::GetGirderLineID(0,1);

   shape.CoCreateInstance(CLSID_FlangedGirderSection); // I-beam
   CComQIPtr<IFlangedGirderSection> fgs(shape);
   DimensionWFG(fgs);

   // Create bridge with no deck
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,NO_DECK,true,&bridge);

   IndexType beamIdx, slabIdx;
   CComPtr<ISection> section;
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft,cstBridge,3,spmGross,hdmHaunchIsZero,FALSE,&beamIdx,&slabIdx,&section));

   CComPtr<IElasticProperties> eprops;
   section->get_ElasticProperties(&eprops);

   Float64 value;
   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899315, value, TOLERANCE);

   // Create bridge with non-composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899315, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899315, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(25997381.589508355, value, TOLERANCE);

   // Repeat with stay in place deck panels
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899315, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899315, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(25997381.589508355, value, TOLERANCE);

   /////////////////////////////////////////////////////////////////////
   // Use a different girder section - NU beam
   /////////////////////////////////////////////////////////////////////
   shape.Release();
   shape.CoCreateInstance(CLSID_NUGirderSection); // NU I-beam
   CComQIPtr<INUGirderSection> ngs(shape);
   DimensionNUG(ngs);

   // Create bridge with no deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,NO_DECK,true,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(36035420.351917922, value, TOLERANCE);

   // Create bridge with non-composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(36035420.351917922, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(36035420.351917922, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(57682216.965132132, value, TOLERANCE);

   // Repeat with stay in place deck panels
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(36035420.351917922, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(36035420.351917922, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(57682216.965132132, value, TOLERANCE);

   /////////////////////////////////////////////////////////////////////
   // Use a different girder section - U beam
   /////////////////////////////////////////////////////////////////////
   shape.Release();
   shape.CoCreateInstance(CLSID_UGirderSection); // U-beam
   CComQIPtr<IUGirderSection> ugs(shape);
   DimensionUG(ugs);

   // Create bridge with no deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,NO_DECK,true,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(23361276.303486, value, TOLERANCE);

   // Create bridge with non-composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(23361276.303486, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,CIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(23361276.303486, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(37767619.516997069, value, TOLERANCE);

   // Repeat with stay in place deck panels
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,false,&bridge);

   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(23361276.303486355, value, TOLERANCE);

   // Create bridge with composite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,SIP_DECK,true,&bridge);

   // results before composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(23361276.303486355, value, TOLERANCE);

   // results at/after composite stage
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(37767619.516997069, value, TOLERANCE);
   

   /////////////////////////////////////////////////////////////////////
   // Use a different girder section - I beam with overlay deck
   /////////////////////////////////////////////////////////////////////
   shape.Release();
   shape.CoCreateInstance(CLSID_FlangedGirderSection); // I-beam
   fgs.Release();
   shape.QueryInterface(&fgs);
   DimensionWFG(fgs);

   // Create bridge with overlay
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,3.0,OVL_DECK,true,&bridge);

   // before composite
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,1,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(15970811.888899323, value, TOLERANCE);

   // after composite
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,25.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);

   eprops->get_EI11(&value);
   Assert::AreEqual(25997381.589508355, value, TOLERANCE);

   /////////////////////////////////////////////////////////
   // Test bridge section cut
   section.Release();
   tool->CreateBridgeSection(bridge,1.0,sbRight,3,bscAll,&section);
#pragma Reminder("UPDATE: Finish this unit test")

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(tool);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_ISectionCutTool ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(tool,IID_ISectionCutTool,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}

void TestSectionCutTool::TestSplicedGirderBridge()
{
   CComPtr<ISectionCutTool> tool;
   Assert::AreEqual(S_OK, tool.CoCreateInstance(CLSID_SectionCutTool));

   CComPtr<IGenericBridge> bridge;
   CreateSplicedGirderBridge(&bridge);

   GirderIDType ssMbrID      = GirderIDType(1); // interior girder

   // cut section in first prismatic zone
   IndexType beamIdx, slabIdx;
   CComPtr<ISection> section;
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,0.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   CComPtr<IElasticProperties> eprops;
   section->get_ElasticProperties(&eprops);
   
   Float64 Yb,Yt;
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   Float64 H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   // at first segment transition
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,50.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   // cut section at end of first segment first prismatic zone
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,100.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(11.77777, H, TOLERANCE);

   // cut section at end of left taper in center segment
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,125.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(14.0, H, TOLERANCE);

   // cut section at start of right taper in center segment
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,175.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(14.0, H, TOLERANCE);

   // cut section at end of second segment
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,200.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(11.0, H, TOLERANCE);

   // cut section in prismatic zone of last segment
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,225.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   //
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,250.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   //
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,275.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   // cut section at end
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,300.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(11.0, H, TOLERANCE);

   // 
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,325.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(14.0, H, TOLERANCE);

   // 
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,375.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(14.0, H, TOLERANCE);

   // 
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,400.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(11.77777, H, TOLERANCE);

   // 
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,450.0,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);

   // 
   section.Release();
   Assert::AreEqual(S_OK, tool->CreateGirderSectionBySSMbr(bridge,ssMbrID,500,sbLeft, cstBridge,3,spmGross,hdmHaunchIsZero, FALSE,&beamIdx,&slabIdx,&section));

   eprops.Release();
   section->get_ElasticProperties(&eprops);
   
   eprops->get_Ybottom(&Yb);
   eprops->get_Ytop(&Yt);
   H = Yb + Yt;
   Assert::AreEqual(10.0, H, TOLERANCE);
}

void TestSectionCutTool::TestSkewedSlabTop()
{
   // A skewed cut through a roadway whose cross slope changes along the alignment. A ridge point on the top of the slab
   // is the roadway where the cut line crosses the ridge line. (The surface profile was given the skew angle with the
   // wrong sign, so it cut along the mirror image of the cut line and a ridge point had the roadway elevation at the
   // mirrored station.)
   CComPtr<ISectionCutTool> tool;
   Assert::AreEqual(S_OK, tool.CoCreateInstance(CLSID_SectionCutTool));

   std::vector<Float64> spanLengths{ 100, 200, 100 };
   CComPtr<IShape> shape;
   shape.CoCreateInstance(CLSID_FlangedGirderSection);
   CComQIPtr<IFlangedGirderSection> fgs(shape);
   DimensionWFG(fgs);

   CComPtr<IGenericBridge> bridge;
   CreatePrecastGirderBridge(0.0, spanLengths, 10.0, 5, shape, 3.0, CIP_DECK, true, &bridge);

   CComPtr<IBridgeGeometry> geometry;
   bridge->get_BridgeGeometry(&geometry);
   CComPtr<IAlignment> alignment;
   bridge->get_Alignment(&alignment);
   CComPtr<IProfile> profile;
   alignment->GetProfile(0, &profile);

   // the roadway: the left lane, a 6 ft segment right of the alignment, and the right lane. The 6 ft segment's slope
   // goes from 8% to -8% between stations -100 and 500 (the bridge is from 0 to 400)
   CComPtr<ISurface> surface;
   surface.CoCreateInstance(CLSID_Surface);
   surface->put_SurfaceTemplateSegmentCount(3);
   surface->put_AlignmentPoint(1);
   surface->put_ProfileGradePoint(1);
   Assert::AreEqual(S_OK, profile->AddSurface(0, surface));
   for (auto [station, slope] : { std::make_pair(-100.0, 0.08), std::make_pair(500.0, -0.08) })
   {
      CComPtr<ISurfaceTemplate> surface_template;
      surface->CreateSurfaceTemplate(CComVariant(station), &surface_template);
      surface_template->UpdateSegmentParameters(0, 50.0, -0.02, tsHorizontal);
      surface_template->UpdateSegmentParameters(1, 6.0, slope, tsHorizontal);
      surface_template->UpdateSegmentParameters(2, 50.0, -0.02, tsHorizontal);
   }
   geometry->put_ProfileID(0);
   geometry->put_SurfaceID(0);

   // the alignment runs east, so the cut line skewed 30 degrees (the normal to the left turned clockwise) is at 60 degrees
   Float64 station = 50.0;
   Float64 skew = M_PI / 6;
   CComPtr<IDirection> direction;
   direction.CoCreateInstance(CLSID_Direction);
   direction->put_Value(PI_OVER_2 - skew);

   CComPtr<IShape> slab;
   Assert::AreEqual(S_OK, tool->CreateSlabShapeWithoutHaunches(bridge, station, direction, &slab));

   // the ridge point 6 ft right of the alignment, on the top of the slab, is 6/cos(skew) along the cut line
   Float64 x_ridge = 6.0 / cos(skew);
   CComPtr<IPoint2dCollection> points;
   slab->get_PolyPoints(&points);
   IndexType nPoints;
   points->get_Count(&nPoints);
   Float64 top = -DBL_MAX;
   for (IndexType i = 0; i < nPoints; i++)
   {
      CComPtr<IPoint2d> point;
      points->get_Item(i, &point);
      Float64 x, y;
      point->Location(&x, &y);
      if (IsEqual(x, x_ridge))
         top = Max(top, y);
   }
   Assert::IsTrue(top != -DBL_MAX);

   // where the cut line crosses the ridge line: 6 ft right of the alignment, 6*tan(skew) back from the cut station
   Float64 expected;
   profile->Elevation(0, CComVariant(station - 6.0 * tan(skew)), 6.0, &expected);
   Assert::AreEqual(expected, top, TOLERANCE);

   // the mirrored station has a different elevation, so the test can tell them apart
   Float64 mirrored;
   profile->Elevation(0, CComVariant(station + 6.0 * tan(skew)), 6.0, &mirrored);
   Assert::IsFalse(IsEqual(top, mirrored));
}
}
