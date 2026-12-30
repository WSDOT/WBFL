///////////////////////////////////////////////////////////////////////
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
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <WBFLGeometry/NativeShape.h>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeUnitTests
{
   // Sloped barriers on both sides of the bridge are placed the same as by the COM library
   TEST_CLASS(TestNativeRailingSystem)
   {
      static CComPtr<IShape> Shape(Float64 sign, Float64 scale)
      {
         CComPtr<IPolyShape> shape;
         shape.CoCreateInstance(CLSID_PolyShape);
         for (const auto& [x, y] : { std::pair(-0.1, -0.2), std::pair(0.0, 2.8), std::pair(0.6, 2.8), std::pair(0.9, 0.4), std::pair(1.3, 0.0), std::pair(1.1, -0.2) })
            shape->AddPoint(sign * scale * x, scale * y);
         return CComQIPtr<IShape>(shape).p;
      }

      static CComPtr<IBarrier> ComBarrier(Float64 sign, Float64 scale)
      {
         CComPtr<IGenericBarrier> barrier;
         Assert::AreEqual(S_OK, barrier.CoCreateInstance(CLSID_GenericBarrier));
         barrier->Init(Shape(sign, scale), 0.15 * scale, 0.2 * scale, 0.05 * scale);
         return CComQIPtr<IBarrier>(barrier).p;
      }

      static Native::Barrier NativeBarrier(Float64 sign, Float64 scale, bool isContinuous)
      {
         const auto shape = CComQIPtr<INativeShape>(Shape(sign, scale))->CreateNativeShape();
         return Native::Barrier(*shape, { 0.15 * scale, 0.2 * scale, 0.05 * scale }, std::make_shared<Native::StagedMaterial>(), isContinuous);
      }

      static void Compare(const std::wstring& name, IShape* com, const WBFL::Geometry::Shape& native)
      {
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         Float64 area, Ixx, x, y;
         properties->get_Area(&area);
         properties->get_Ixx(&Ixx);
         centroid->Location(&x, &y);
         const auto nativeProperties = native.GetProperties();
         Assert::AreEqual(area, nativeProperties.GetArea(), 1.0e-12, name.c_str());
         Assert::AreEqual(Ixx, nativeProperties.GetIxx(), 1.0e-12, name.c_str());
         Assert::AreEqual(x, nativeProperties.GetCentroid().X(), 1.0e-12, name.c_str());
         Assert::AreEqual(y, nativeProperties.GetCentroid().Y(), 1.0e-12, name.c_str());
      }

   public:
      TEST_METHOD(RailingSystems)
      {
         for (auto orientation : { tboLeft, tboRight })
            for (int nParts : { 1, 2, 3 })
               for (auto position : { swpBetweenBarriers, swpBeneathBarriers })
               {
                  const Float64 sign = orientation == tboLeft ? 1.0 : -1.0;
                  const std::wstring name = std::wstring(orientation == tboLeft ? L"left " : L"right ") + std::to_wstring(nParts) + (position == swpBetweenBarriers ? L" between" : L" beneath");

                  CComPtr<ISidewalkBarrier> com;
                  Assert::AreEqual(S_OK, com.CoCreateInstance(CLSID_SidewalkBarrier));
                  if (nParts == 1) com->put_Barrier1(ComBarrier(sign, 1.0), orientation);
                  if (nParts == 2) com->put_Barrier2(ComBarrier(sign, 1.0), 0.5, 0.4, 5.0, orientation, position);
                  if (nParts == 3) com->put_Barrier3(ComBarrier(sign, 1.0), 0.5, 0.4, 5.0, orientation, position, ComBarrier(sign, 0.8));
                  com->put_IsExteriorStructurallyContinuous(VARIANT_TRUE);
                  com->put_IsSidewalkStructurallyContinuous(VARIANT_TRUE);

                  std::optional<Native::RailingSystem::Sidewalk> sidewalk;
                  if (1 < nParts) sidewalk = { 0.5, 0.4, 5.0, position == swpBetweenBarriers ? Native::RailingSystem::SidewalkPlacement::BetweenBarriers : Native::RailingSystem::SidewalkPlacement::BeneathBarriers, true };
                  std::optional<Native::Barrier> interior;
                  if (nParts == 3) interior = NativeBarrier(sign, 0.8, false);
                  const Native::RailingSystem native(orientation == tboLeft ? Native::BridgeSide::Left : Native::BridgeSide::Right, NativeBarrier(sign, 1.0, true), sidewalk, interior);

                  CComPtr<IShape> shape, structuralShape;
                  com->get_Shape(&shape);
                  Compare(name + L" shape", shape, *native.CreateShape());
                  com->get_StructuralShape(VARIANT_TRUE, VARIANT_TRUE, VARIANT_TRUE, &structuralShape);
                  Compare(name + L" structural shape", structuralShape, *native.CreateStructuralShape());

                  Float64 value;
                  com->get_ExteriorCurbWidth(&value);
                  Assert::AreEqual(value, native.GetExteriorCurbWidth(), 1.0e-12, name.c_str());
                  com->get_CurbWidth(&value);
                  Assert::AreEqual(value, native.GetCurbWidth(), 1.0e-12, name.c_str());
                  com->get_OverlayToeWidth(&value);
                  Assert::AreEqual(value, native.GetOverlayToeWidth(), 1.0e-12, name.c_str());
               }
      }

      // Known fault of the COM library: a copy lifts the barriers on a sidewalk once more. SectionCutTool uses a copy.
      TEST_METHOD(ComCopyIsLiftedTwice)
      {
         CComPtr<ISidewalkBarrier> railing, copy;
         railing.CoCreateInstance(CLSID_SidewalkBarrier);
         railing->put_Barrier2(ComBarrier(1.0, 1.0), 0.5, 0.4, 5.0, tboLeft, swpBeneathBarriers);
         railing->Clone(&copy);
         const auto getTop = [](ISidewalkBarrier* railing)
         {
            CComPtr<IShape> shape;
            railing->get_Shape(&shape);
            CComPtr<IRect2d> box;
            shape->get_BoundingBox(&box);
            Float64 top;
            box->get_Top(&top);
            return top;
         };
         Assert::AreEqual(3.3, getTop(railing), 1.0e-12);
         Assert::AreEqual(3.8, getTop(copy), 1.0e-12);
      }
   };
}
