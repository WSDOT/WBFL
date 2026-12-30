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

namespace GenericBridgeUnitTests
{
   TEST_CLASS(TestHaunchDepthFunction)
   {
      static CComPtr<IDblArray> Depths(const std::vector<Float64>& values)
      {
         CComPtr<IDblArray> depths;
         Assert::AreEqual(S_OK, depths.CoCreateInstance(CLSID_DblArray));
         for (auto value : values)
            depths->Add(value);
         return depths;
      }

      static void CheckDepths(IHaunchDepthFunction* function, const std::vector<std::pair<Float64, Float64>>& expected)
      {
         for (const auto& [location, depth] : expected)
         {
            Float64 value;
            Assert::AreEqual(S_OK, function->GetHaunchDepth(location, &value));
            Assert::AreEqual(depth, value, TOLERANCE);
         }
      }

      static CComPtr<ISimpleHaunchDepthFunction> Simple(const std::vector<Float64>& values) // from 10 to 110 along the segment
      {
         CComPtr<ISimpleHaunchDepthFunction> function;
         Assert::AreEqual(S_OK, function.CoCreateInstance(CLSID_SimpleHaunchDepthFunction));
         function->Initialize(10.0, 100.0, Depths(values));
         return function;
      }

   public:
      TEST_METHOD(NoDepthsIsNoHaunch)
      {
         CheckDepths(Simple({}), { {50.0, 0.0} });
      }

      TEST_METHOD(OneDepthIsConstant)
      {
         CheckDepths(Simple({ 3.0 }), { {0.0, 3.0}, {60.0, 3.0}, {200.0, 3.0} });
      }

      TEST_METHOD(ThreeDepthsAreAParabola)
      {
         // At the quarter point the line between the ends is at 5.5 and the parabola is 3/4 of the 3 it is down at the middle
         CheckDepths(Simple({ 6.0, 2.0, 4.0 }), { {10.0, 6.0}, {35.0, 3.25}, {60.0, 2.0}, {110.0, 4.0} });
      }

      TEST_METHOD(OtherDepthsAreStraightLinesBetweenEqualSpaces)
      {
         CheckDepths(Simple({ 1.0, 2.0, 4.0, 3.0, 5.0 }),
            { {5.0, 1.0}, {10.0, 1.0}, {35.0, 2.0}, {47.5, 3.0}, {60.0, 4.0}, {110.0, 5.0}, {120.0, 5.0} });
      }

      TEST_METHOD(CompositeFunctionUsesTheLayoutAtTheLocation)
      {
         CComPtr<ICompositeHaunchDepthFunction> function;
         Assert::AreEqual(S_OK, function.CoCreateInstance(CLSID_CompositeHaunchDepthFunction));
         function->Initialize(0.0, 100.0, Depths({ 1.0 }));
         function->AddLayout(50.0, Depths({ 2.0, 3.0 }));
         function->AddLayout(100.0, Depths({ 5.0 }));
         CheckDepths(function, { {-5.0, 1.0}, {50.0, 1.0}, {100.0, 1.0}, {125.0, 2.5}, {150.0, 3.0}, {200.0, 5.0}, {260.0, 5.0} });
      }
   };
}
