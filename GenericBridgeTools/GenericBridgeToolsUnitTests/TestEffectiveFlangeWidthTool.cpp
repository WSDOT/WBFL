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
   TEST_CLASS(TestEffectiveFlangeWidthTool)
   {
   public:
      TEST_METHOD(TestPrecastGirderBridge);
      TEST_METHOD(TestSpliceGirderBridge);
   };

void TestEffectiveFlangeWidthTool::TestPrecastGirderBridge()
{
   CComPtr<IEffectiveFlangeWidthTool> tool;
   tool.CoCreateInstance(CLSID_EffectiveFlangeWidthTool);
   Assert::IsTrue(tool != nullptr);

   std::vector<Float64> spanLengths;
   spanLengths.push_back(100);
   spanLengths.push_back(200);
   spanLengths.push_back(100);

   GirderIndexType nGirderLines = 5;

   CComPtr<IGenericBridge> bridge;
   CComPtr<IShape> shape;

   Float64 value;

   // Use bad shape
   shape.CoCreateInstance(CLSID_Circle);
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,CIP_DECK,true,&bridge);
   Assert::AreEqual(GBMT_E_GIRDERSECTION, tool->EffectiveFlangeWidthBySSMbr(bridge,::GetGirderLineID(0,1),25.0,&value));

   // Need a valid shape... use an I-beam
   shape.Release();
   shape.CoCreateInstance(CLSID_FlangedGirderSection);

   // No deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,NO_DECK,true,&bridge);
   Assert::AreEqual(GBMT_E_NODECK, tool->EffectiveFlangeWidthBySSMbr(bridge,::GetGirderLineID(0,1),25.0,&value));

   // Noncomposite deck
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,SIP_DECK,false,&bridge);
   Assert::AreEqual(GBMT_E_COMPOSITEDECK, tool->EffectiveFlangeWidthBySSMbr(bridge,::GetGirderLineID(0,1),25.0,&value));

   // use a I-Beam for the shape
   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,CIP_DECK,true,&bridge);
   
   SpanIndexType nSpans = spanLengths.size();
   for ( SpanIndexType spanIdx = 0; spanIdx < nSpans; spanIdx++ )
   {
      for ( GirderIndexType gdrIdx = 0; gdrIdx < nGirderLines; gdrIdx++ )
      {
         GirderIDType ssMbrID       = ::GetGirderLineID(spanIdx,gdrIdx);

	      Assert::AreEqual(S_OK, tool->EffectiveFlangeWidthBySSMbr(bridge,ssMbrID,25.0,&value));
         Assert::AreEqual(8.0, value, TOLERANCE);

         Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,25.0,&value));
         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(9.0, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(10.0, value, TOLERANCE); // interior
         }
      }
   }

   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,SIP_DECK,true,&bridge);
   
   for ( SpanIndexType spanIdx = 0; spanIdx < nSpans; spanIdx++ )
   {
      for ( GirderIndexType gdrIdx = 0; gdrIdx < nGirderLines; gdrIdx++ )
      {
         GirderIDType ssMbrID       = ::GetGirderLineID(spanIdx,gdrIdx);  //GirderIDType(::HashSpanGirder(spanIdx,gdrIdx)   );

	      Assert::AreEqual(S_OK, tool->EffectiveFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));
         Assert::AreEqual(8.0, value, TOLERANCE);

         Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));
         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(9.0, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(10.0, value, TOLERANCE); // interior
         }
      }
   }
   

   // Repeat test with U-beams
   bridge.Release();
   shape.Release();
   shape.CoCreateInstance(CLSID_UGirderSection);

   CComQIPtr<IUGirderSection> section(shape);
   CComPtr<IUBeam> beam;
   section->get_Beam(&beam);
   beam->put_W1(4);
   beam->put_W2(6.4047619047619047619047619047619);
   beam->put_W3(1.0);
   beam->put_W4(3./12);
   beam->put_W5(5./12);
   beam->put_D1(72./12);
   beam->put_D2(0.5);
   beam->put_D3(0.5);
   beam->put_D4(4.5/12);
   beam->put_D5(1.5/12);
   beam->put_D6(4.5/12);
   beam->put_D7(1.5/12);
   beam->put_T(7./12);

   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,CIP_DECK,true,&bridge);
   for ( SpanIndexType spanIdx = 0; spanIdx < nSpans; spanIdx++ )
   {
      for ( GirderIndexType gdrIdx = 0; gdrIdx < nGirderLines; gdrIdx++ )
      {
         GirderIDType ssMbrID       = ::GetGirderLineID(spanIdx,gdrIdx);  //GirderIDType(::HashSpanGirder(spanIdx,gdrIdx)   );

	      Assert::AreEqual(S_OK, tool->EffectiveFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));

         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(8.9761904761904772, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(9.9761904761904781, value, TOLERANCE); // interior
         }

         Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));
         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(9.0, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(10.0, value, TOLERANCE); // interior
         }
      }
   }

   bridge.Release();
   CreatePrecastGirderBridge(0.0,spanLengths,10.0,nGirderLines,shape,4.0,SIP_DECK,true,&bridge);
   for ( SpanIndexType spanIdx = 0; spanIdx < nSpans; spanIdx++ )
   {
      for ( GirderIndexType gdrIdx = 0; gdrIdx < nGirderLines; gdrIdx++ )
      {
         GirderIDType ssMbrID       = ::GetGirderLineID(spanIdx,gdrIdx);  //GirderIDType(::HashSpanGirder(spanIdx,gdrIdx)   );

	      Assert::AreEqual(S_OK, tool->EffectiveFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));

         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(8.9761904761904772, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(9.9761904761904781, value, TOLERANCE); // interior
         }

         Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,0.25,&value));
         if ( gdrIdx == 0 || gdrIdx == nGirderLines-1 )
         {
            Assert::AreEqual(9.0, value, TOLERANCE); // exterior
         }
         else
         {
            Assert::AreEqual(10.0, value, TOLERANCE); // interior
         }
      }
   }

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(tool);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IEffectiveFlangeWidthTool ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(tool,IID_IEffectiveFlangeWidthTool,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));
}

void TestEffectiveFlangeWidthTool::TestSpliceGirderBridge()
{
   CComPtr<IGenericBridge> bridge;
   CreateSplicedGirderBridge(&bridge);

   CComPtr<IEffectiveFlangeWidthTool> tool;
   tool.CoCreateInstance(CLSID_EffectiveFlangeWidthTool);
   Assert::IsTrue(tool != nullptr);

   Float64 value;

   // Center girder
   GirderIDType ssMbrID       = GirderIDType(1);
   Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,25.0,&value));
   Assert::AreEqual(10.0, value, TOLERANCE);

   // Left exterior girder
   ssMbrID      = GirderIDType(0);
   Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,25.0,&value));
   Assert::AreEqual(11.0, value, TOLERANCE);

   // Right exterior girder
   ssMbrID      = GirderIDType(2);
   Assert::AreEqual(S_OK, tool->TributaryFlangeWidthBySSMbr(bridge,ssMbrID,25.0,&value));
   Assert::AreEqual(11.0, value, TOLERANCE);
}
}
