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
   // GenericBridge's deck rebar, here because it needs a bridge with piers
   TEST_CLASS(TestDeckRebar)
   {
   public:
      TEST_METHOD(NegativeMomentBarsAreMeasuredFromThePier)
      {
         CComPtr<IGenericBridge> bridge;
         CreateSplicedGirderBridge(&bridge);
         CComPtr<IPierCollection> piers;
         bridge->get_Piers(&piers);
         CComPtr<IBridgePier> pier;
         Assert::AreEqual(S_OK, piers->FindPierByID(1, &pier));
         Float64 location;
         pier->get_Location(&location);

         CComPtr<INegativeMomentBridgeDeckRebarLayoutItem> item;
         Assert::AreEqual(S_OK, item.CoCreateInstance(CLSID_NegativeMomentBridgeDeckRebarLayoutItem));
         item->putref_Bridge(bridge);
         item->put_PierID(1);
         Assert::AreEqual(E_INVALIDARG, item->put_LeftCutoff(-1.0));
         Assert::AreEqual(E_INVALIDARG, item->put_RightCutoff(-1.0));
         item->put_LeftCutoff(10.0);
         item->put_RightCutoff(15.0);

         Float64 value;
         item->get_Start(&value);
         Assert::AreEqual(location - 10.0, value, TOLERANCE);
         item->get_Length(&value);
         Assert::AreEqual(25.0, value, TOLERANCE);
         for (const auto& [distance, inside] : { std::pair(-11.0, false), std::pair(-9.0, true), std::pair(14.0, true), std::pair(16.0, false) })
         {
            VARIANT_BOOL result;
            item->ContainsLocation(location + distance, 0.0, &result);
            Assert::IsTrue((result == VARIANT_TRUE) == inside);
         }
      }

      TEST_METHOD(FullLengthBarsRunTheLengthOfTheBridge)
      {
         CComPtr<IGenericBridge> bridge;
         CreateSplicedGirderBridge(&bridge);
         CComPtr<IBridgeDeckRebarLayoutItem> item;
         Assert::AreEqual(S_OK, item.CoCreateInstance(CLSID_BridgeDeckRebarLayoutItem));
         item->putref_Bridge(bridge);
         Float64 expected, value;
         bridge->get_Length(&expected);
         item->get_Start(&value);
         Assert::AreEqual(0.0, value, TOLERANCE);
         item->get_Length(&value);
         Assert::AreEqual(expected, value, TOLERANCE);
      }
   };
}
