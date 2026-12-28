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
   TEST_CLASS(TestMultiWebSection)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestMultiWebSection::PropertiesAndErrors()
{
   CComPtr<IMultiWebSection> beam_section;
   Assert::AreEqual(S_OK, beam_section.CoCreateInstance(CLSID_MultiWebSection));

   CComPtr<IMultiWeb> beam;
   beam_section->get_Beam(&beam);
   Assert::IsTrue(beam != nullptr);

   beam->put_D1(8);
   beam->put_D2(18);
   beam->put_W1(6);
   beam->put_W2(18);
   beam->put_T1(8);
   beam->put_T2(6);
   beam->put_WebCount(3);

   CComQIPtr<IPrestressedGirderSection> section(beam_section);

   std::vector<std::pair<Float64, Float64>> vExpectedValues
   { 
      std::pair<Float64, Float64>(-8.0,24.0)
   };

   TestWebSections(section, vExpectedValues);
}
}
