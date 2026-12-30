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

bool TestIObjectSafety(IUnknown* punk,REFIID riid,DWORD dwSupportedOptions)
{
   CComQIPtr<IObjectSafety> safety(punk);

   if ( safety == nullptr )
      return false;


   DWORD dwSupported, dwEnabled;
   safety->GetInterfaceSafetyOptions(riid,&dwSupported,&dwEnabled);
   return dwSupported == dwSupportedOptions;
}

void TestWebSections(IPrestressedGirderSection* pSection, const std::vector<std::pair<Float64, Float64>>& vExpectedValues)
{
   Assert::IsTrue(pSection != nullptr);

   CComPtr<IDblArray> vY;
   CComPtr<IDblArray> vW;
   CComPtr<IBstrArray> vDesc;
   Assert::AreEqual(S_OK, pSection->GetWebSections(&vY, &vW, &vDesc));

   IndexType nItems;
   Assert::AreEqual(S_OK, vY->get_Count(&nItems));
   Assert::IsTrue(nItems == vExpectedValues.size());

   IndexType i = 0;
   for (const auto& expected_value : vExpectedValues)
   {
      Float64 Yg, bw;
      vY->get_Item(i, &Yg);
      vW->get_Item(i, &bw);
      Assert::AreEqual(std::get<0>(expected_value), Yg, TOLERANCE);
      Assert::AreEqual(std::get<1>(expected_value), bw, TOLERANCE);
      i++;
   }
}
