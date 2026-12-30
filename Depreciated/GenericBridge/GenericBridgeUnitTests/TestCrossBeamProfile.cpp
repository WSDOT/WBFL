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
   // The bottoms of the scalloped and point defined cross beams. The deck is level at 100 and 0.5 thick and the upper
   // cross beam is 1 deep, so the top of the lower cross beam is at 98.5. The cross beam is 30 long, centered on the
   // alignment, with columns at 5, 15 and 25.
   TEST_CLASS(TestCrossBeamProfile)
   {
      CComPtr<IPierEx> m_Pier;

      template <class T>
      CComPtr<T> CrossBeam(REFCLSID clsid, Float64 endDepth)
      {
         CComPtr<T> crossBeam;
         Assert::AreEqual(S_OK, crossBeam.CoCreateInstance(clsid));
         crossBeam->put_HU(1.0);
         crossBeam->put_H1L(endDepth);
         crossBeam->put_H1R(endDepth);
         m_Pier->putref_CrossBeam(crossBeam);
         return crossBeam;
      }

      static CComPtr<IPoint2dCollection> Points(const std::vector<std::pair<Float64, Float64>>& values)
      {
         CComPtr<IPoint2dCollection> points;
         points.CoCreateInstance(CLSID_Point2dCollection);
         for (const auto& [x, y] : values)
         {
            CComPtr<IPoint2d> point;
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(x, y);
            points->Add(point);
         }
         return points;
      }

      static void CheckDepths(ICrossBeam* crossBeam, const std::vector<std::pair<Float64, Float64>>& expected)
      {
         for (const auto& [Xxb, depth] : expected)
         {
            Float64 value;
            Assert::AreEqual(S_OK, crossBeam->get_Depth(0, Xxb, &value));
            Assert::AreEqual(depth, value, TOLERANCE);
         }
      }

   public:
      TEST_METHOD_INITIALIZE(CreatePier)
      {
         Assert::AreEqual(S_OK, m_Pier.CoCreateInstance(CLSID_Pier));
         m_Pier->put_CurbLineOffset(qcbLeft, -20.0);
         m_Pier->put_CurbLineOffset(qcbRight, 20.0);
         m_Pier->put_DeckThickness(0.5);
         m_Pier->putref_DeckProfile(Points({ {-30.0, 100.0}, {30.0, 100.0} }));

         CComPtr<IColumnLayout> columns;
         columns.CoCreateInstance(CLSID_ColumnLayout);
         columns->put_Uniform(VARIANT_FALSE);
         columns->put_ColumnCount(3);
         columns->put_Spacing(0, 10.0);
         columns->put_Spacing(1, 10.0);
         columns->put_Overhang(qcbLeft, 5.0);
         columns->put_Overhang(qcbRight, 5.0);
         columns->SetReferenceColumn(1, 0.0);
         m_Pier->putref_ColumnLayout(columns);
      }

      TEST_METHOD(ScallopsRiseBetweenTheColumns)
      {
         auto crossBeam = CrossBeam<IScallopedCrossBeam>(CLSID_ScallopedCrossBeam, 4.0);
         crossBeam->put_RL(6.5);
         crossBeam->put_RR(6.5);
         for (ColumnIndexType i = 0; i < 3; i++)
            Assert::AreEqual(S_OK, crossBeam->put_ColumnScallopDepth(i, 4.0));
         crossBeam->put_ColumnScallopRadius(0, 13.0);
         crossBeam->put_ColumnScallopRadius(1, 13.0);
         // 13 - 12 = 1 up in the middle of a bay of 10 (5-12-13), 6.5 - 6 = 0.5 in an overhang of 5 (2.5-6-6.5)
         CheckDepths(crossBeam, { {0, 4}, {2.5, 3.5}, {5, 4}, {10, 3}, {15, 4}, {20, 3}, {25, 4}, {27.5, 3.5}, {30, 4} });
      }

      TEST_METHOD(ScallopsNeedDepthAndRadius)
      {
         auto crossBeam = CrossBeam<IScallopedCrossBeam>(CLSID_ScallopedCrossBeam, 4.0);
         Assert::AreEqual(E_INVALIDARG, crossBeam->put_ColumnScallopDepth(0, 0.0));
         Assert::AreEqual(E_INVALIDARG, crossBeam->put_ColumnScallopRadius(0, -1.0));
         Float64 value;
         Assert::AreEqual(E_INVALIDARG, crossBeam->get_ColumnScallopDepth(0, &value));
         CComPtr<IPoint2dCollection> points;
         Assert::AreEqual(E_UNEXPECTED, crossBeam->get_BottomSurface(0, &points)); // three columns and no depths
      }

      TEST_METHOD(PointsAreJoinedByStraightLinesOrArcs)
      {
         auto crossBeam = CrossBeam<IPointDefinedCrossBeam>(CLSID_PointDefinedCrossBeam, 2.0);
         crossBeam->SetPoints(Points({ {-5.0, 94.5}, {5.0, 94.5} })); // 4 deep from 10 to 20
         CheckDepths(crossBeam, { {0, 2}, {5, 3}, {10, 4}, {15, 4}, {20, 4}, {25, 3}, {30, 2} });

         Assert::AreEqual(S_OK, crossBeam->SetTransition(0, cbtArcUpward, 13.0));
         CheckDepths(crossBeam, { {5, 3}, {10, 4}, {15, 3}, {20, 4} });
         Assert::AreEqual(S_OK, crossBeam->SetTransition(0, cbtArcDownward, 13.0));
         CheckDepths(crossBeam, { {5, 3}, {10, 4}, {15, 5}, {20, 4} });
      }

      TEST_METHOD(ArcsThatDontFitAreRefused)
      {
         auto crossBeam = CrossBeam<IPointDefinedCrossBeam>(CLSID_PointDefinedCrossBeam, 2.0);
         crossBeam->SetPoints(Points({ {-5.0, 98.0}, {5.0, 98.0} })); // 0.5 below the top
         Assert::AreEqual(E_INVALIDARG, crossBeam->SetTransition(1, cbtArcUpward, 13.0)); // there is one space
         Assert::AreEqual(E_INVALIDARG, crossBeam->SetTransition(0, cbtArcUpward, 4.0)); // 10 apart, diameter 8
         Assert::AreEqual(E_INVALIDARG, crossBeam->SetTransition(0, cbtArcUpward, 13.0)); // 1 up, through the top
         CrossBeamTransition transition;
         Float64 radius;
         crossBeam->GetTransition(0, &transition, &radius);
         Assert::IsTrue(transition == cbtStraight); // refused, so unchanged
      }
   };
}
