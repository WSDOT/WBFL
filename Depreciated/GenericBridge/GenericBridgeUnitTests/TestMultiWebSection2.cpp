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
   TEST_CLASS(TestMultiWebSection2)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestMultiWebSection2::PropertiesAndErrors()
{
   CComPtr<IMultiWebSection2> beam_section;
   Assert::AreEqual(S_OK, beam_section.CoCreateInstance(CLSID_MultiWebSection2));

   CComPtr<IMultiWeb2> beam;
   beam_section->get_Beam(&beam);
   Assert::IsTrue(beam != nullptr);

   beam->put_H1(24);
   beam->put_H2(3);
   beam->put_H3(6);
   beam->put_C1(0);
   beam->put_C2(0);
   beam->put_F1(6);
   beam->put_F2(6);
   beam->put_W1(6);
   beam->put_W2(12);
   beam->put_T1(1);
   beam->put_T2(6);
   beam->put_T3(1);
   beam->put_T4(2);
   beam->put_T5(8);
   beam->put_WebCount(3);

   CComQIPtr<IPrestressedGirderSection> section(beam_section);

   std::vector<std::pair<Float64, Float64>> vExpectedValues
   { 
      std::pair<Float64, Float64>(-9.0,64.0),
      std::pair<Float64, Float64>(-15.0,28.0)
   };

   TestWebSections(section, vExpectedValues);


   // Top and bottom widths
   // W = 2*W1 + 2*(T1+T2+T3) + (nWebs-2)*(2*T4+T5) + (nWebs-1)*W2 = 2(6) + 2(1+6+1) + 1(2+8+2) + 2(12) = 64
   // Bottom width is measured between the outside faces of the exterior webs at the bottom of the section
   // Wb = W - 2*(W1+T1) = 64 - 2(6+1) = 50
   Float64 left, right;
   Assert::AreEqual(S_OK, section->get_TopWidth(&left, &right));
   Assert::AreEqual(32.0, left, TOLERANCE);
   Assert::AreEqual(32.0, right, TOLERANCE);

   Assert::AreEqual(S_OK, section->get_BottomWidth(&left, &right));
   Assert::AreEqual(25.0, left, TOLERANCE);
   Assert::AreEqual(25.0, right, TOLERANCE);

   // Double tee (two webs) with no top web taper (T1 = 0), like the TxDOT double tee
   // W = 2*W1 + 2*(T1+T2+T3) + W2 = 2(24) + 2(0+6.5+1.5) + 48 = 112
   // Wb = W - 2*(W1+T1) = 112 - 2(24+0) = 64
   beam->put_H1(27);
   beam->put_H2(3);
   beam->put_H3(6);
   beam->put_C1(0);
   beam->put_C2(0);
   beam->put_F1(3);
   beam->put_F2(0);
   beam->put_W1(24);
   beam->put_W2(48);
   beam->put_T1(0);
   beam->put_T2(6.5);
   beam->put_T3(1.5);
   beam->put_T4(0);
   beam->put_T5(0);
   beam->put_WebCount(2);

   Assert::AreEqual(S_OK, section->get_TopWidth(&left, &right));
   Assert::AreEqual(56.0, left, TOLERANCE);
   Assert::AreEqual(56.0, right, TOLERANCE);

   Assert::AreEqual(S_OK, section->get_BottomWidth(&left, &right));
   Assert::AreEqual(32.0, left, TOLERANCE);
   Assert::AreEqual(32.0, right, TOLERANCE);
}
}
