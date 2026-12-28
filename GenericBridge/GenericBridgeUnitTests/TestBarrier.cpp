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
   // Rectangular barriers 3 high. The exterior barrier is 1 wide with its outside face at the deck edge, x = 0.
   // The interior barrier is 0.6 wide. Sidewalks are 5 wide, 0.5 high at the exterior and 0.4 at the interior.
   TEST_CLASS(TestBarrier)
   {
      static CComPtr<IBarrier> Barrier(Float64 left, Float64 width, Float64 curb, Float64 interiorToe, Float64 exteriorToe)
      {
         CComPtr<IRectangle> rect;
         rect.CoCreateInstance(CLSID_Rect);
         rect->put_Width(width);
         rect->put_Height(3.0);
         CComQIPtr<IXYPosition> position(rect);
         CComPtr<IPoint2d> corner;
         corner.CoCreateInstance(CLSID_Point2d);
         corner->Move(left, 0.0);
         position->put_LocatorPoint(lpBottomLeft, corner);

         CComPtr<IGenericBarrier> barrier;
         Assert::AreEqual(S_OK, barrier.CoCreateInstance(CLSID_GenericBarrier));
         barrier->Init(CComQIPtr<IShape>(rect), curb, interiorToe, exteriorToe);
         return CComQIPtr<IBarrier>(barrier).p;
      }

      static CComPtr<IBarrier> Exterior(Float64 left = 0.0) { return Barrier(left, 1.0, 0.1, 0.2, 0.3); }
      static CComPtr<IBarrier> Interior() { return Barrier(0.0, 0.6, 0.02, 0.05, 0.1); }

      static CComPtr<ISidewalkBarrier> Railing()
      {
         CComPtr<ISidewalkBarrier> railing;
         Assert::AreEqual(S_OK, railing.CoCreateInstance(CLSID_SidewalkBarrier));
         return railing;
      }

      static void CheckBox(IShape* shape, Float64 left, Float64 right, Float64 bottom, Float64 top)
      {
         CComPtr<IRect2d> box;
         shape->get_BoundingBox(&box);
         Float64 value;
         box->get_Left(&value);
         Assert::AreEqual(left, value, TOLERANCE);
         box->get_Right(&value);
         Assert::AreEqual(right, value, TOLERANCE);
         box->get_Bottom(&value);
         Assert::AreEqual(bottom, value, TOLERANCE);
         box->get_Top(&value);
         Assert::AreEqual(top, value, TOLERANCE);
      }

      static void CheckSidewalk(ISidewalkBarrier* railing, Float64 left, Float64 right)
      {
         CComPtr<IShape> shape;
         railing->get_SidewalkShape(&shape);
         CheckBox(shape, left, right, 0.0, 0.5);
         CComPtr<IShapeProperties> properties;
         shape->get_ShapeProperties(&properties);
         Float64 area;
         properties->get_Area(&area);
         Assert::AreEqual((right - left) * 0.45, area, TOLERANCE);
      }

      static void CheckWidths(ISidewalkBarrier* railing, Float64 curb, Float64 overlayToe)
      {
         Float64 value;
         railing->get_ExteriorCurbWidth(&value);
         Assert::AreEqual(0.9, value, TOLERANCE);
         railing->get_CurbWidth(&value);
         Assert::AreEqual(curb, value, TOLERANCE);
         railing->get_OverlayToeWidth(&value);
         Assert::AreEqual(overlayToe, value, TOLERANCE);
      }

   public:
      TEST_METHOD(BarrierAlone)
      {
         auto railing = Railing();
         railing->put_Barrier1(Exterior(), tboLeft);
         VARIANT_BOOL result;
         railing->get_HasSidewalk(&result);
         Assert::IsTrue(result == VARIANT_FALSE);
         railing->get_HasInteriorBarrier(&result);
         Assert::IsTrue(result == VARIANT_FALSE);
         CheckWidths(railing, 0.9, 0.8);
      }

      TEST_METHOD(BarrierAloneOnTheRight)
      {
         auto railing = Railing();
         railing->put_Barrier1(Exterior(-1.0), tboRight);
         CheckWidths(railing, 0.9, 0.8);
      }

      TEST_METHOD(SidewalkStartsAtTheToeOfTheExteriorBarrier)
      {
         auto railing = Railing();
         railing->put_Barrier2(Exterior(), 0.5, 0.4, 5.0, tboLeft, swpBetweenBarriers);
         CheckSidewalk(railing, 0.8, 6.0);
         CheckWidths(railing, 6.0, 6.0);
      }

      TEST_METHOD(SidewalkOnTheRightIsAMirrorImage)
      {
         auto railing = Railing();
         railing->put_Barrier2(Exterior(-1.0), 0.5, 0.4, 5.0, tboRight, swpBetweenBarriers);
         CheckSidewalk(railing, -6.0, -0.8);
         CheckWidths(railing, 6.0, 6.0);
      }

      TEST_METHOD(SidewalkUnderTheExteriorBarrierLiftsIt)
      {
         auto railing = Railing();
         railing->put_Barrier2(Exterior(), 0.5, 0.4, 5.0, tboLeft, swpBeneathBarriers);
         CheckSidewalk(railing, 0.3, 6.0);
         CComPtr<IBarrier> barrier;
         railing->get_ExteriorBarrier(&barrier);
         CComPtr<IShape> shape;
         barrier->get_Shape(&shape);
         CheckBox(shape, 0.0, 1.0, 0.5, 3.5);
      }

      TEST_METHOD(SidewalkBetweenTwoBarriers)
      {
         auto railing = Railing();
         railing->put_Barrier3(Exterior(), 0.5, 0.4, 5.0, tboLeft, swpBetweenBarriers, Interior());
         CheckSidewalk(railing, 0.8, 6.1);
         CheckWidths(railing, 6.58, 6.55);
         CComPtr<IShape> shape;
         railing->get_Shape(&shape);
         CheckBox(shape, 0.0, 6.6, 0.0, 3.0);
      }

      TEST_METHOD(SidewalkUnderTwoBarriers)
      {
         auto railing = Railing();
         railing->put_Barrier3(Exterior(), 0.5, 0.4, 5.0, tboLeft, swpBeneathBarriers, Interior());
         CheckSidewalk(railing, 0.3, 6.55); // to the interior toe of the interior barrier
         CComPtr<IBarrier> barrier;
         railing->get_InteriorBarrier(&barrier);
         CComPtr<IShape> shape;
         barrier->get_Shape(&shape);
         CheckBox(shape, 6.0, 6.6, 0.4, 3.4);
      }

      TEST_METHOD(OnlyContinuousPartsThatAreAskedForAreStructural)
      {
         auto railing = Railing();
         railing->put_Barrier3(Exterior(), 0.5, 0.4, 5.0, tboLeft, swpBetweenBarriers, Interior());
         CComPtr<IShape> shape;
         railing->get_StructuralShape(VARIANT_TRUE, VARIANT_TRUE, VARIANT_TRUE, &shape);
         Assert::IsTrue(shape == nullptr); // nothing is continuous
         railing->put_IsExteriorStructurallyContinuous(VARIANT_TRUE);
         railing->put_IsSidewalkStructurallyContinuous(VARIANT_TRUE);
         railing->get_StructuralShape(VARIANT_TRUE, VARIANT_TRUE, VARIANT_TRUE, &shape);
         CheckBox(shape, 0.0, 6.1, 0.0, 3.0);
         shape.Release();
         railing->get_StructuralShape(VARIANT_TRUE, VARIANT_FALSE, VARIANT_TRUE, &shape);
         CheckBox(shape, 0.0, 1.0, 0.0, 3.0);
      }
   };
}
