///////////////////////////////////////////////////////////////////////
// Geometry - Geometric Modeling Library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// TestNativeShape.cpp
//
// Every COM shape gives a copy of the native shape it wraps, with its actual type and the same section properties
#include "pch.h"
#pragma warning(push)
#pragma warning(disable : 4251) // private members of the GeomModel classes are standard library types
#include <WBFLGeometry/GeomHelpers.h>
#include <WBFLGeometry/NativeShape.h>
#include <GeomModel/GeomModel.h>
#pragma warning(pop)
#include <System/XProgrammingError.h>

namespace GeometryUnitTests
{

TEST_CLASS(TestNativeShape)
{
   template <class I, class F>
   static CComPtr<IShape> Create(const CLSID& clsid, F&& dimension)
   {
      CComPtr<I> object;
      Assert::AreEqual(S_OK, object.CoCreateInstance(clsid));
      dimension(object.p);
      CComPtr<IShape> shape;
      Assert::AreEqual(S_OK, object.QueryInterface(&shape));
      return shape;
   }

   static void AssertNear(Float64 expected, Float64 actual, Float64 scale, const wchar_t* message)
   {
      Assert::AreEqual(expected, actual, 1e-9 * scale, message);
   }

   static void AssertSameProperties(IShape* pShape, const WBFL::Geometry::Shape& native)
   {
      CComPtr<IShapeProperties> props;
      pShape->get_ShapeProperties(&props);
      Float64 area, ixx, iyy, ixy, x, y;
      props->get_Area(&area);
      props->get_Ixx(&ixx);
      props->get_Iyy(&iyy);
      props->get_Ixy(&ixy);
      CComPtr<IPoint2d> centroid;
      props->get_Centroid(&centroid);
      centroid->Location(&x, &y);

      const auto native_props = native.GetProperties();
      Assert::IsTrue(0 < area, L"the shape must have an area for this to be a test");
      AssertNear(area, native_props.GetArea(), area, L"area");
      AssertNear(ixx, native_props.GetIxx(), ixx + iyy, L"Ixx");
      AssertNear(iyy, native_props.GetIyy(), ixx + iyy, L"Iyy");
      AssertNear(ixy, native_props.GetIxy(), ixx + iyy, L"Ixy");
      const auto native_centroid = native_props.GetCentroid();
      const Float64 size = sqrt(area) + fabs(x) + fabs(y);
      AssertNear(x, native_centroid.X(), size, L"centroid X");
      AssertNear(y, native_centroid.Y(), size, L"centroid Y");
   }

   // The native shape has the expected type and the same properties, also after the COM shape is moved and rotated,
   // and it is a copy
   template <class N>
   static void AssertNativeShape(IShape* pShape)
   {
      auto native = geomUtil::GetNativeShape(pShape);
      Assert::IsTrue(typeid(*native) == typeid(N), L"native type");
      AssertSameProperties(pShape, *native);

      CComQIPtr<IXYPosition> position(pShape);
      position->Rotate(1.0, 2.0, 0.3);
      position->Offset(10.0, 20.0);
      native = geomUtil::GetNativeShape(pShape);
      Assert::IsTrue(typeid(*native) == typeid(N), L"native type after it is moved");
      AssertSameProperties(pShape, *native);

      const auto before = native->GetProperties().GetCentroid();
      position->Offset(5.0, 0.0);
      Assert::AreEqual(before.X(), native->GetProperties().GetCentroid().X(), L"the native shape is a copy");
   }

   // A COM shape from outside of the library, that isn't a wrapper around a native shape
   class ForeignShape : public IShape
   {
   public:
      STDMETHOD_(ULONG, AddRef)() override { return 2; }
      STDMETHOD_(ULONG, Release)() override { return 1; }
      STDMETHOD(QueryInterface)(REFIID iid, void** ppv) override
      {
         *ppv = (iid == __uuidof(IUnknown) || iid == __uuidof(IShape)) ? this : nullptr;
         return *ppv ? S_OK : E_NOINTERFACE;
      }
      STDMETHOD(get_ShapeProperties)(IShapeProperties**) override { return E_NOTIMPL; }
      STDMETHOD(get_BoundingBox)(IRect2d**) override { return E_NOTIMPL; }
      STDMETHOD(get_PolyPoints)(IPoint2dCollection**) override { return E_NOTIMPL; }
      STDMETHOD(PointInShape)(IPoint2d*, VARIANT_BOOL*) override { return E_NOTIMPL; }
      STDMETHOD(Clone)(IShape**) override { return E_NOTIMPL; }
      STDMETHOD(ClipWithLine)(ILine2d*, IShape**) override { return E_NOTIMPL; }
      STDMETHOD(ClipIn)(IRect2d*, IShape**) override { return E_NOTIMPL; }
      STDMETHOD(get_Perimeter)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(FurthestDistance)(ILine2d*, Float64*) override { return E_NOTIMPL; }
      STDMETHOD(FurthestPoint)(ILine2d*, IPoint2d**, Float64*) override { return E_NOTIMPL; }
   };

   static CComPtr<IShape> CreateRectangle(Float64 width, Float64 height)
   {
      return Create<IRectangle>(CLSID_Rect, [&](IRectangle* s) { s->put_Width(width); s->put_Height(height); });
   }

   static CComPtr<IShape> CreateBar(Float64 area, Float64 x, Float64 y)
   {
      return Create<IGenericShape>(CLSID_GenericShape, [&](IGenericShape* s)
      {
         s->put_Area(area);
         CComPtr<IPoint2d> centroid;
         centroid.CoCreateInstance(CLSID_Point2d);
         centroid->Move(x, y);
         s->putref_Centroid(centroid);
      });
   }

public:
   TEST_METHOD(Circle)
   {
      auto shape = Create<ICircle>(CLSID_Circle, [](ICircle* s) { s->put_Radius(3); });
      AssertNativeShape<WBFL::Geometry::Circle>(shape);
   }

   TEST_METHOD(CircularSegment)
   {
      auto shape = Create<ICircularSegment>(CLSID_CircularSegment, [](ICircularSegment* s) { s->put_Radius(50); s->put_MidOrdinate(40); s->put_Rotation(0.75); });
      AssertNativeShape<WBFL::Geometry::CircularSegment>(shape);
   }

   TEST_METHOD(Rectangle)
   {
      auto shape = Create<IRectangle>(CLSID_Rect, [](IRectangle* s) { s->put_Height(30); s->put_Width(10); });
      AssertNativeShape<WBFL::Geometry::Rectangle>(shape);
   }

   TEST_METHOD(Triangle)
   {
      auto shape = Create<ITriangle>(CLSID_Triangle, [](ITriangle* s) { s->put_Height(5); s->put_Offset(1); s->put_Width(5); });
      AssertNativeShape<WBFL::Geometry::Triangle>(shape);
   }

   TEST_METHOD(TrafficBarrier)
   {
      auto shape = Create<ITrafficBarrier>(CLSID_TrafficBarrier, [](ITrafficBarrier* s) { s->put_X1(3.5); s->put_X2(10.5); s->put_X3(11.5); s->put_X4(2.375); s->put_X5(4.875); s->put_Y1(3); s->put_Y2(7); s->put_Y3(32); s->put_Y4(7.5); });
      AssertNativeShape<WBFL::Geometry::TrafficBarrier>(shape);
   }

   TEST_METHOD(BoxBeam)
   {
      auto shape = Create<IBoxBeam>(CLSID_BoxBeam, [](IBoxBeam* s) { s->put_C1(0); s->put_F1(5); s->put_F2(5); s->put_H1(5.5); s->put_H2(29.5); s->put_H3(5); s->put_H4(4); s->put_H5(3); s->put_H6(5); s->put_H7(17); s->put_W1(3); s->put_W2(5); s->put_W3(27.75); s->put_W4(5); });
      AssertNativeShape<WBFL::Geometry::BoxBeam>(shape);
   }

   TEST_METHOD(BulbTee)
   {
      auto shape = Create<IBulbTee>(CLSID_BulbTee, [](IBulbTee* s) { s->put_C1(1); s->put_D1(6); s->put_D2(3); s->put_D3(3); s->put_D4(5.125); s->put_D5(4.5); s->put_D6(3); s->put_D7(44.375); s->put_T1(6.125); s->put_T2(6.125); s->put_W1(18.4375); s->put_W2(3); s->put_W3(13.125); s->put_W4(3); s->put_W5(60); });
      AssertNativeShape<WBFL::Geometry::BulbTee>(shape);
   }

   TEST_METHOD(BulbTee2)
   {
      auto shape = Create<IBulbTee2>(CLSID_BulbTee2, [](IBulbTee2* s) { s->put_C1(1); s->put_C2(15); s->put_D1(6); s->put_D2(3); s->put_D3(3); s->put_D4(5.125); s->put_D5(4.5); s->put_D6(3); s->put_D7(44.375); s->put_T1(6.125); s->put_T2(6.125); s->put_W1(18.4375); s->put_W2(3); s->put_W3(13.125); s->put_W4(3); s->put_W5(30); s->put_W6(30); s->put_n1(0.02); s->put_n2(-0.02); });
      AssertNativeShape<WBFL::Geometry::BulbTee>(shape);
   }

   TEST_METHOD(DeckedSlabBeam)
   {
      auto shape = Create<IDeckedSlabBeam>(CLSID_DeckedSlabBeam, [](IDeckedSlabBeam* s) { s->put_A(60); s->put_B(9); s->put_C(12); s->put_F(1.75); s->put_LeftBlockOut(VARIANT_TRUE); s->put_RightBlockOut(VARIANT_TRUE); s->put_Tb(7); s->put_Tt(8); s->put_W(6); });
      AssertNativeShape<WBFL::Geometry::DeckedSlabBeam>(shape);
   }

   TEST_METHOD(MultiWeb)
   {
      auto shape = Create<IMultiWeb>(CLSID_MultiWeb, [](IMultiWeb* s) { s->put_D1(6); s->put_D2(21); s->put_T1(7.25); s->put_T2(5.25); s->put_W1(13.125); s->put_W2(12); s->put_WebCount(3); });
      AssertNativeShape<WBFL::Geometry::MultiWeb>(shape);
   }

   TEST_METHOD(MultiWeb2)
   {
      auto shape = Create<IMultiWeb2>(CLSID_MultiWeb2, [](IMultiWeb2* s) { s->put_F1(3); s->put_F2(5); s->put_H1(20); s->put_H2(3); s->put_H3(6); s->put_T1(1.25); s->put_T2(5.25); s->put_T3(2.25); s->put_T4(2.25); s->put_T5(6); s->put_W1(30); s->put_W2(36); s->put_WebCount(4); });
      AssertNativeShape<WBFL::Geometry::MultiWeb2>(shape);
   }

   TEST_METHOD(NUBeam)
   {
      auto shape = Create<INUBeam>(CLSID_NUBeam, [](INUBeam* s) { s->put_D1(65); s->put_D2(45); s->put_D3(2015); s->put_D4(140); s->put_D5(135); s->put_R1(200); s->put_R2(200); s->put_R3(50); s->put_R4(50); s->put_T(150); s->put_W1(1225); s->put_W2(975); });
      AssertNativeShape<WBFL::Geometry::NUBeam>(shape);
   }

   TEST_METHOD(NUDeckedIBeam)
   {
      auto shape = Create<INUDeckedIBeam>(CLSID_NUDeckedIBeam, [](INUDeckedIBeam* s) { s->put_C1(1); s->put_D1(2); s->put_D2(6); s->put_D3(9); s->put_D4(3); s->put_D5(13); s->put_D6(5); s->put_H(108); s->put_R1(10); s->put_R2(22.5); s->put_T(4); s->put_W1(26); s->put_W2(49); s->put_W3(1); s->put_W4(38); });
      AssertNativeShape<WBFL::Geometry::NUDeckedIBeam>(shape);
   }

   TEST_METHOD(PCIDeckedIBeam)
   {
      auto shape = Create<IPCIDeckedIBeam>(CLSID_PCIDeckedIBeam, [](IPCIDeckedIBeam* s) { s->put_C1(1); s->put_D1(8); s->put_D2(1); s->put_D3(0.5); s->put_D4(0.5); s->put_D5(1); s->put_D6(9); s->put_D7(3); s->put_D8(10); s->put_D9(3.75); s->put_H(54); s->put_R1(9); s->put_R2(12); s->put_R3(2); s->put_T(4); s->put_W1(26); s->put_W2(45.5); s->put_W3(7.5); s->put_W4(1); s->put_W5(5.5); s->put_W6(38.375); });
      AssertNativeShape<WBFL::Geometry::PCIDeckedIBeam>(shape);
   }

   TEST_METHOD(PlateGirder)
   {
      auto shape = Create<IPlateGirder>(CLSID_PlateGirder, [](IPlateGirder* s) { s->put_BottomFlangeThickness(2.25); s->put_BottomFlangeWidth(22); s->put_TopFlangeThickness(1.25); s->put_TopFlangeWidth(22); s->put_WebHeight(122); s->put_WebWidth(0.438); });
      AssertNativeShape<WBFL::Geometry::PlateGirder>(shape);
   }

   TEST_METHOD(PrecastBeam)
   {
      auto shape = Create<IPrecastBeam>(CLSID_PrecastBeam, [](IPrecastBeam* s) { s->put_D1(0.073); s->put_D2(0.067); s->put_D3(0.051); s->put_D4(0.152); s->put_D5(0.076); s->put_D6(0); s->put_D7(1.448); s->put_T1(0.152); s->put_T2(0.152); s->put_W1(0.419); s->put_W2(0.051); s->put_W3(0.241); s->put_W4(0); });
      AssertNativeShape<WBFL::Geometry::PrecastBeam>(shape);
   }

   TEST_METHOD(PrecastBeam2)
   {
      auto shape = Create<IPrecastBeam2>(CLSID_PrecastBeam2, [](IPrecastBeam2* s) { s->put_C1(1); s->put_D1(3); s->put_D2(3); s->put_D3(3); s->put_D4(3); s->put_D5(4.5); s->put_D6(5.125); s->put_H(100); s->put_T1(6.125); s->put_T2(6.125); s->put_W1(6); s->put_W2(18.4375); s->put_W3(3); s->put_W4(3); s->put_W5(13.125); });
      AssertNativeShape<WBFL::Geometry::PrecastBeam>(shape);
   }

   TEST_METHOD(UBeam)
   {
      auto shape = Create<IUBeam>(CLSID_UBeam, [](IUBeam* s) { s->put_D1(60); s->put_D2(6); s->put_D3(6); s->put_D4(4.5); s->put_D5(1.5); s->put_D6(4.5); s->put_D7(1.5); s->put_T(7); s->put_W1(60); s->put_W2(85.43); s->put_W3(12); s->put_W4(3); s->put_W5(5); });
      AssertNativeShape<WBFL::Geometry::UBeam>(shape);
   }

   TEST_METHOD(UBeam2)
   {
      auto shape = Create<IUBeam2>(CLSID_UBeam2, [](IUBeam2* s) { s->put_D1(40); s->put_D2(8.25); s->put_D3(3); s->put_D4(0.875); s->put_D5(5.875); s->put_D6(21.625); s->put_W1(55); s->put_W2(89); s->put_W3(3); s->put_W4(0.375); s->put_W5(8.25); s->put_W6(15.75); s->put_W7(1.75); });
      AssertNativeShape<WBFL::Geometry::UBeam2>(shape);
   }

   TEST_METHOD(VoidedSlab)
   {
      auto shape = Create<IVoidedSlab>(CLSID_VoidedSlab, [](IVoidedSlab* s) { s->put_Height(18); s->put_VoidCount(3); s->put_VoidDiameter(0.833); s->put_VoidSpacing(12.5); s->put_Width(48); });
      AssertNativeShape<WBFL::Geometry::VoidedSlab>(shape);
   }

   TEST_METHOD(VoidedSlab2)
   {
      auto shape = Create<IVoidedSlab2>(CLSID_VoidedSlab2, [](IVoidedSlab2* s) { s->put_ExteriorVoidDiameter(20); s->put_ExteriorVoidElevation(12); s->put_ExteriorVoidSpacing(45); s->put_Height(36); s->put_InteriorVoidDiameter(30); s->put_InteriorVoidElevation(18); s->put_InteriorVoidSpacing(45); s->put_VoidCount(5); s->put_Width(260); });
      AssertNativeShape<WBFL::Geometry::VoidedSlab2>(shape);
   }

   TEST_METHOD(PolyShape)
   {
      auto shape = Create<IPolyShape>(CLSID_PolyShape, [](IPolyShape* s) { s->AddPoint(0, 0); s->AddPoint(0, 10); s->AddPoint(7, 15); s->AddPoint(10, 0); });
      AssertNativeShape<WBFL::Geometry::Polygon>(shape);
   }

   TEST_METHOD(GenericShape)
   {
      // a generic shape has properties but no points, so it has no area when it is converted to a polygon
      auto shape = CreateBar(0.31, 12.0, 3.0);
      Assert::AreEqual(0.0, geomUtil::ConvertShape(shape)->GetProperties().GetArea());

      auto native = geomUtil::GetNativeShape(shape);
      Assert::IsTrue(typeid(*native) == typeid(WBFL::Geometry::GenericShape));
      AssertSameProperties(shape, *native);
   }

   TEST_METHOD(Composite)
   {
      // a tube with a bar in it, inside of another composite
      CComPtr<ICompositeShape> tube;
      tube.CoCreateInstance(CLSID_CompositeShape);
      tube->AddShape(CreateRectangle(20.0, 30.0), VARIANT_FALSE);
      tube->AddShape(CreateRectangle(10.0, 12.0), VARIANT_TRUE);
      CComQIPtr<IShape> tube_shape(tube);

      CComPtr<ICompositeShape> composite;
      composite.CoCreateInstance(CLSID_CompositeShape);
      composite->AddShape(tube_shape, VARIANT_FALSE);
      composite->AddShape(CreateBar(2.0, 0.0, 12.0), VARIANT_FALSE);
      CComQIPtr<IShape> shape(composite);

      auto native = geomUtil::GetNativeShape(shape);
      Assert::AreEqual(20.0 * 30.0 - 10.0 * 12.0 + 2.0, native->GetProperties().GetArea(), 1e-9);
      AssertSameProperties(shape, *native);

      using WBFL::Geometry::CompositeShape;
      auto native_composite = std::dynamic_pointer_cast<CompositeShape>(native);
      Assert::IsNotNull(native_composite.get());
      Assert::AreEqual((size_t)2, (size_t)native_composite->GetShapeCount());
      auto native_tube = std::dynamic_pointer_cast<const CompositeShape>(native_composite->GetShape(0));
      Assert::IsNotNull(native_tube.get());
      Assert::IsTrue(native_tube->GetShapeType(0) == CompositeShape::ShapeType::Solid);
      Assert::IsTrue(native_tube->GetShapeType(1) == CompositeShape::ShapeType::Void);
   }

   TEST_METHOD(VoidsAreKept)
   {
      // a voided slab isn't a composite shape, so its voids are lost when it is converted to a polygon
      auto shape = Create<IVoidedSlab>(CLSID_VoidedSlab, [](IVoidedSlab* s) { s->put_Height(18); s->put_Width(48); s->put_VoidCount(3); s->put_VoidDiameter(8); s->put_VoidSpacing(12.5); });
      const Float64 solid = 18.0 * 48.0;
      Assert::AreEqual(solid, geomUtil::ConvertShape(shape)->GetProperties().GetArea(), 1e-6);
      Assert::AreEqual(solid - 3 * M_PI * 16.0, geomUtil::GetNativeShape(shape)->GetProperties().GetArea(), 1e-6);
   }

   TEST_METHOD(NoNativeShapeIsAnError)
   {
      ForeignShape foreign;
      try
      {
         geomUtil::GetNativeShape(&foreign);
         Assert::Fail(L"expected an exception");
      }
      catch (const WBFL::Geometry::XGeometry& e)
      {
         Assert::IsTrue(e.GetReasonCode() == WBFL::Geometry::XGeometry::Reason::InvalidShape);
      }

      Assert::ExpectException<WBFL::System::XProgrammingError>([] { geomUtil::GetNativeShape(nullptr); });
   }
};

}
