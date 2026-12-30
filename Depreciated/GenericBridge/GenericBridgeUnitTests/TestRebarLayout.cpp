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
   // Three bars at 6, from 10 to 110 along the member. The row moves from x = 0 to x = 10 on the way, at a height of 5.
   TEST_CLASS(TestRebarLayout)
   {
      CComPtr<IRebarLayout> m_Layout;
      CComPtr<IFixedLengthRebarLayoutItem> m_Item;
      CComPtr<IRebarRowPattern> m_Row;

   public:
      TEST_METHOD_INITIALIZE(CreateLayout)
      {
         CComPtr<IRebar> rebar;
         Assert::AreEqual(S_OK, rebar.CoCreateInstance(CLSID_Rebar));
         rebar->Init(CComBSTR("Bar"), 29000.0, 0.490, 90.0, 60.0, 0.5, 0.2, 2); // installed in stage 2

         m_Item.CoCreateInstance(CLSID_FixedLengthRebarLayoutItem);
         m_Item->put_Start(10.0);
         m_Item->put_End(110.0);

         m_Row.CoCreateInstance(CLSID_RebarRowPattern);
         m_Row->putref_Rebar(rebar);
         m_Row->putref_RebarLayoutItem(m_Item);
         m_Row->put_AnchorPoint(etStart, Point(0.0, 5.0));
         m_Row->put_AnchorPoint(etEnd, Point(10.0, 5.0));
         m_Row->put_Count(3);
         m_Row->put_Spacing(6.0);
         m_Row->put_Hook(qcbLeft, ht90);
         m_Row->put_Hook(qcbRight, htNone);
         m_Row->put_Orientation(rroHCenter);
         m_Item->AddRebarPattern(m_Row);

         m_Layout.CoCreateInstance(CLSID_RebarLayout);
         m_Layout->Add(m_Item);
      }

      TEST_METHOD(OrientationPlacesTheBars)
      {
         // half way, the anchor point is at (5,5)
         CheckRow(rroLeft, { {5, 5}, {11, 5}, {17, 5} });
         CheckRow(rroHCenter, { {-1, 5}, {5, 5}, {11, 5} });
         CheckRow(rroRight, { {5, 5}, {-1, 5}, {-7, 5} });
         CheckRow(rroUp, { {5, 5}, {5, 11}, {5, 17} });
         CheckRow(rroVCenter, { {5, -1}, {5, 5}, {5, 11} });
         CheckRow(rroDown, { {5, 5}, {5, -1}, {5, -7} });
      }

      TEST_METHOD(ThereIsNoBarAfterTheLast)
      {
         CComPtr<IPoint2d> point;
         Assert::AreEqual(E_INVALIDARG, m_Row->get_Location(50.0, 3, &point));
      }

      TEST_METHOD(SectionHasTheBarsAtTheCut)
      {
         CComPtr<IRebarSection> section;
         Assert::AreEqual(S_OK, m_Layout->CreateRebarSection(60.0, 2, &section));
         IndexType count;
         section->get_Count(&count);
         Assert::IsTrue(count == 3);

         CComPtr<IRebarSectionItem> item;
         section->get_Item(2, &item);
         CComPtr<IPoint2d> location;
         item->get_Location(&location);
         Float64 x, y;
         location->Location(&x, &y);
         Assert::AreEqual(11.0, x, TOLERANCE);
         Assert::AreEqual(5.0, y, TOLERANCE);
         Float64 extension;
         item->get_LeftExtension(&extension);
         Assert::AreEqual(50.0, extension, TOLERANCE);
         item->get_RightExtension(&extension);
         Assert::AreEqual(50.0, extension, TOLERANCE);
         HookType hook;
         item->get_LeftHook(&hook);
         Assert::IsTrue(hook == ht90);
         item->get_RightHook(&hook);
         Assert::IsTrue(hook == htNone);
      }

      TEST_METHOD(SectionLeavesOutBarsThatArentThere)
      {
         CheckCount(5.0, 2, 0); // before the bars start
         CheckCount(110.5, 2, 0); // after they end
         CheckCount(10.0, 2, 3); // right at the start
         CheckCount(60.0, 1, 0); // not installed yet
         CheckCount(60.0, 3, 3);
      }

   private:
      static CComPtr<IPoint2d> Point(Float64 x, Float64 y)
      {
         CComPtr<IPoint2d> point;
         point.CoCreateInstance(CLSID_Point2d);
         point->Move(x, y);
         return point;
      }

      void CheckRow(RebarRowOrientation orientation, const std::vector<std::pair<double, double>>& expected)
      {
         m_Row->put_Orientation(orientation);
         for (IndexType i = 0; i < expected.size(); i++)
         {
            CComPtr<IPoint2d> point;
            Assert::AreEqual(S_OK, m_Row->get_Location(50.0, i, &point));
            Float64 x, y;
            point->Location(&x, &y);
            Assert::AreEqual(expected[i].first, x, TOLERANCE);
            Assert::AreEqual(expected[i].second, y, TOLERANCE);
         }
      }

      void CheckCount(Float64 cut, StageIndexType stage, IndexType expected)
      {
         CComPtr<IRebarSection> section;
         m_Layout->CreateRebarSection(cut, stage, &section);
         IndexType count;
         section->get_Count(&count);
         Assert::IsTrue(count == expected);
      }
   };
}
