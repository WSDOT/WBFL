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
   // The native girder sections answer every question the same as the COM ones, also after they are moved, rotated, copied and worn down.
   // Each section gets the beam shape that is inside of the COM shape.
   TEST_CLASS(TestNativeSections)
   {
      static void Compare(const std::wstring& name, Float64 com, Float64 native)
      {
         auto message = name + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Assert::IsTrue(fabs(native - com) <= 1.0e-10 * (std::max)(1.0, fabs(com)), message.c_str());
      }

      static void Compare(const std::wstring& name, IPoint2d* com, const WBFL::Geometry::Point2d& native)
      {
         Float64 x, y;
         com->Location(&x, &y);
         Compare(name + L" x", x, native.X());
         Compare(name + L" y", y, native.Y());
      }

      static void Compare(const std::wstring& name, IPoint2dCollection* com, const std::vector<WBFL::Geometry::Point2d>& native)
      {
         IndexType nPoints;
         com->get_Count(&nPoints);
         Assert::AreEqual((size_t)nPoints, native.size(), name.c_str());
         for (IndexType i = 0; i < nPoints; i++)
         {
            CComPtr<IPoint2d> point;
            com->get_Item(i, &point);
            Compare(name, point, native[i]);
         }
      }

      static void Compare(const std::wstring& name, IShape* com, const WBFL::Geometry::Shape& native)
      {
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         Float64 value;
         properties->get_Area(&value);
         Compare(name + L" area", value, native.GetProperties().GetArea());
         properties->get_Ixx(&value);
         Compare(name + L" Ixx", value, native.GetProperties().GetIxx());
         properties->get_Iyy(&value);
         Compare(name + L" Iyy", value, native.GetProperties().GetIyy());
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         Compare(name + L" centroid", centroid, native.GetProperties().GetCentroid());
      }

      static void ComparePosition(IGirderSection* com, const Native::GirderSection& native)
      {
         CComPtr<IPoint2d> point;
         com->get_WorkPoint(&point);
         Compare(L"work point", point, native.GetWorkPoint());
         CComQIPtr<IShape> shape(com);
         Compare(L"shape", shape, native.GetShape());
      }

#define SAME(question, answer) { Float64 value{ -1 }; Assert::AreEqual(S_OK, com->question, L#question); Compare(L#question, value, native.answer); }
#define SAME_PAIR(question, answer) { Float64 left{ -1 }, right{ -1 }; Assert::AreEqual(S_OK, com->question(&left, &right), L#question); Compare(L#question L" left", left, native.answer().Left); Compare(L#question L" right", right, native.answer().Right); }

      /// @param nWebs number of webs, or parts between voids, the web questions have answers for
      static void CompareAnswers(IGirderSection* com, const Native::GirderSection& native, WebIndexType nWebs)
      {
         IndexType count;
         com->get_VoidCount(&count);
         Assert::AreEqual(count, native.GetVoidCount());
         for (IndexType i = 0; i < count; i++)
         {
            CComPtr<IShape> hole;
            com->get_VoidShape(i, &hole);
            Compare(L"void", hole, *native.CreateVoidShape(i));
         }
         CComPtr<IShape> solid;
         com->get_GirderShape(&solid);
         Compare(L"solid", solid, *native.CreateSolidShape());

         com->get_WebCount(&count);
         Assert::AreEqual(count, native.GetWebCount());
         for (WebIndexType i = 0; i < nWebs; i++)
         {
            SAME(get_WebLocation(i, &value), GetWebLocation(i));
            SAME(get_WebThickness(i, &value), GetWebThickness(i));
            CComPtr<IPlane3d> comPlane;
            com->get_WebPlane(i, &comPlane);
            const auto plane = native.GetWebPlane(i);
            for (Float64 y : { 0.0, -50.0 })
            {
               Float64 x;
               comPlane->GetX(y, 10.0, &x);
               Compare(L"web plane", x, plane.GetX(y, 10.0));
            }
         }
         for (WebIndexType i = 1; i < nWebs; i++)
            SAME(get_WebSpacing(i - 1, &value), GetWebSpacing(i - 1));
         SAME(get_MinWebThickness(&value), GetMinWebThickness());
         SAME(get_EffectiveWebThickness(&value), GetEffectiveWebThickness());
         SAME(get_ShearWidth(&value), GetShearWidth());
         SAME(get_CL2ExteriorWebDistance(qcbLeft, &value), GetExteriorWebDistance());

         com->get_TopFlangeCount(&count);
         Assert::AreEqual(count, native.GetTopFlangeCount());
         for (FlangeIndexType i = 0; i < count; i++)
         {
            SAME(get_TopFlangeLocation(i, &value), GetTopFlangeLocation(i));
            SAME(get_TopFlangeWidth(i, &value), GetTopFlangeWidth(i));
            SAME(get_TopFlangeThickness(i, &value), GetTopFlangeThickness(i));
         }
         if (0 < count) SAME(get_TopFlangeSpacing(0, &value), GetTopFlangeSpacing(0));

         com->get_BottomFlangeCount(&count);
         Assert::AreEqual(count, native.GetBottomFlangeCount());
         for (FlangeIndexType i = 0; i < count; i++)
         {
            SAME(get_BottomFlangeLocation(i, &value), GetBottomFlangeLocation(i));
            SAME(get_BottomFlangeWidth(i, &value), GetBottomFlangeWidth(i));
            if (CComQIPtr<IUGirderSection2>(com) == nullptr) // the COM section has the top width here
               SAME(get_BottomFlangeThickness(i, &value), GetBottomFlangeThickness(i));
         }

         com->get_MatingSurfaceCount(&count);
         Assert::AreEqual(count, native.GetMatingSurfaceCount());
         for (MatingSurfaceIndexType i = 0; i < count; i++)
         {
            for (bool girderOnly : { true, false })
            {
               const VARIANT_BOOL vbGirderOnly = girderOnly ? VARIANT_TRUE : VARIANT_FALSE;
               SAME(get_MatingSurfaceLocation(i, vbGirderOnly, &value), GetMatingSurfaceLocation(i, girderOnly));
               SAME(get_MatingSurfaceWidth(i, vbGirderOnly, &value), GetMatingSurfaceWidth(i, girderOnly));
               CComPtr<IPoint2dCollection> profile;
               if (com->get_MatingSurfaceProfile(i, vbGirderOnly, &profile) == S_OK)
                  Compare(L"mating surface", profile, native.GetMatingSurfaceProfile(i, girderOnly));
               else
                  Assert::IsTrue(native.GetMatingSurfaceProfile(i, girderOnly).empty());
            }
         }

         SAME(get_OverallHeight(&value), GetOverallHeight());
         SAME(get_NominalHeight(&value), GetNominalHeight());
         SAME_PAIR(get_TopWidth, GetTopWidth);
         SAME_PAIR(get_BottomWidth, GetBottomWidth);
         SAME(get_MinTopFlangeThickness(&value), GetMinTopFlangeThickness());
         SAME(get_MinBottomFlangeThickness(&value), GetMinBottomFlangeThickness());

         ComparePrestressed(com, native);
         CompareAbilities(com, native);
      }

      static void ComparePrestressed(IGirderSection* section, const Native::GirderSection& native)
      {
         CComQIPtr<IPrestressedGirderSection> com(section);
         const auto zone = native.GetSplittingZone();
         Float64 dimension;
         com->get_SplittingZoneDimension(&dimension);
         Compare(L"splitting zone", dimension, zone.Dimension);
         SplittingDirection direction;
         com->get_SplittingDirection(&direction);
         Assert::AreEqual(direction == sdVertical, zone.Direction == Native::SplittingDirection::Vertical);

         CComPtr<IDblArray> elevations, widths;
         CComPtr<IBstrArray> descriptions;
         com->GetWebSections(&elevations, &widths, &descriptions);
         const auto webSections = native.GetWebSections();
         IndexType count;
         elevations->get_Count(&count);
         Assert::AreEqual((size_t)count, webSections.size());
         for (IndexType i = 0; i < count; i++)
         {
            Float64 value;
            elevations->get_Item(i, &value);
            Compare(L"web section elevation", value, webSections[i].Elevation);
            widths->get_Item(i, &value);
            Compare(L"web section width", value, webSections[i].Width);
            CComBSTR description;
            descriptions->get_Item(i, &description);
            Assert::AreEqual((LPCWSTR)description, webSections[i].Description.c_str());
         }

         CComPtr<IUnkArray> projections;
         com->GetWebWidthProjectionsForDebonding(&projections);
         count = 0;
         if (projections) projections->get_Count(&count);
         const auto rectangles = native.GetWebWidthProjectionsForDebonding();
         Assert::AreEqual((size_t)count, rectangles.size());
         for (IndexType i = 0; i < count; i++)
         {
            CComPtr<IUnknown> unk;
            projections->get_Item(i, &unk);
            CComQIPtr<IRect2d> rect(unk);
            Float64 left, right, bottom, top;
            rect->GetBounds(&left, &right, &bottom, &top);
            Compare(L"projection left", left, rectangles[i].Left());
            Compare(L"projection right", right, rectangles[i].Right());
            Compare(L"projection bottom", bottom, rectangles[i].Bottom());
            Compare(L"projection top", top, rectangles[i].Top());
         }
      }

      // The optional interfaces
      static void CompareAbilities(IGirderSection* section, const Native::GirderSection& girder)
      {
         CComQIPtr<IAsymmetricSection> asymmetric(section);
         const auto* pAsymmetric = dynamic_cast<const Native::AsymmetricSection*>(&girder);
         Assert::AreEqual(asymmetric != nullptr, pAsymmetric != nullptr);
         if (asymmetric)
         {
            Float64 least, centerline, most;
            asymmetric->GetHeight(&least, &centerline, &most);
            const auto heights = pAsymmetric->GetHeights();
            Compare(L"least height", least, heights.Min);
            Compare(L"centerline height", centerline, heights.Centerline);
            Compare(L"greatest height", most, heights.Max);
            CComPtr<IPoint2dCollection> top, bottom;
            asymmetric->GetStressPoints(spTop, &top);
            asymmetric->GetStressPoints(spBottom, &bottom);
            Compare(L"top stress points", top, pAsymmetric->GetTopStressPoints());
            Compare(L"bottom stress points", bottom, pAsymmetric->GetBottomStressPoints());
         }

         CComQIPtr<IFlangePoints> flanges(section);
         const auto* pFlanges = dynamic_cast<const Native::FlangePoints*>(&girder);
         Assert::AreEqual(flanges != nullptr, pFlanges != nullptr);
         if (flanges)
         {
            CComPtr<IPoint2d> leftTop, leftBottom, centerline, center, rightTop, rightBottom;
            flanges->GetTopFlangePoints(&leftTop, &leftBottom, &centerline, &center, &rightTop, &rightBottom);
            const auto top = pFlanges->GetTopFlangePoints();
            Compare(L"top flange, left top", leftTop, top.LeftTop);
            Compare(L"top flange, left bottom", leftBottom, top.LeftBottom);
            Compare(L"top flange, centerline", centerline, top.Centerline);
            Compare(L"top flange, center", center, top.Center);
            Compare(L"top flange, right top", rightTop, top.RightTop);
            Compare(L"top flange, right bottom", rightBottom, top.RightBottom);
            leftTop.Release(); leftBottom.Release(); rightTop.Release(); rightBottom.Release();
            flanges->GetBottomFlangePoints(&leftTop, &leftBottom, &rightTop, &rightBottom);
            const auto bottom = pFlanges->GetBottomFlangePoints();
            Compare(L"bottom flange, left top", leftTop, bottom.LeftTop);
            Compare(L"bottom flange, left bottom", leftBottom, bottom.LeftBottom);
            Compare(L"bottom flange, right top", rightTop, bottom.RightTop);
            Compare(L"bottom flange, right bottom", rightBottom, bottom.RightBottom);
         }

         CComQIPtr<IFlangedDeckedSection> com(section);
         const auto* pDecked = dynamic_cast<const Native::DeckedSection*>(&girder);
         Assert::AreEqual(com != nullptr, pDecked != nullptr);
         if (com)
         {
            const auto& native = *pDecked;
            SAME_PAIR(GetOverhangs, GetOverhangs);
            SAME_PAIR(GetCrownSlopes, GetCrownSlopes);
            SAME(GetCrown(&value), GetCrownLocation());
            SAME(GetMaxHeight(&value), GetMaxHeight());
            SAME(GetCLHeight(&value), GetCenterlineHeight());
            CComPtr<IPoint2d> bottomCenter;
            com->GetBottomCLPoint(&bottomCenter);
            Compare(L"bottom center", bottomCenter, native.GetBottomCenterPoint());
         }
      }

      // Makes the COM section and the native section of a beam, and compares them
      template <class NativeSection, class ComSection, class ComBeam>
      static void CompareSections(REFCLSID clsid, ComBeam* beam, WebIndexType nWebs)
      {
         CComPtr<ComSection> comSection;
         Assert::AreEqual(S_OK, comSection.CoCreateInstance(clsid));
         comSection->put_Beam(beam);
         CComQIPtr<IGirderSection> com(comSection);

         using NativeBeam = std::remove_cvref_t<decltype(std::declval<const NativeSection&>().GetBeam())>;
         const auto shape = CComQIPtr<INativeShape>(beam)->CreateNativeShape();
         const auto* nativeBeam = dynamic_cast<const NativeBeam*>(shape.get());
         Assert::IsNotNull(nativeBeam);
         NativeSection native(*nativeBeam);

         CompareAnswers(com, native, nWebs);
         ComparePosition(com, native);

         // take off some of the top
         if (CComQIPtr<IPrestressedGirderSection> prestressed(com); native.RemoveSacrificialDepth(0.0))
         {
            native.RemoveSacrificialDepth(0.25);
            Assert::AreEqual(S_OK, prestressed->RemoveSacrificalDepth(0.25));
            CompareAnswers(com, native, nWebs);
            ComparePosition(com, native);
         }

         // move it into the bridge, and rotate it about a point outside of the girder
         CComQIPtr<IXYPosition> position(com);
         position->Offset(12.0, 34.0);
         native.Offset(12.0, 34.0);
         ComparePosition(com, native);
         CompareAbilities(com, native);
         CComPtr<IPoint2d> center;
         center.CoCreateInstance(CLSID_Point2d);
         center->Move(10.0, 20.0);
         position->RotateEx(center, 0.05);
         native.Rotate({ 10.0, 20.0 }, 0.05);
         if (CComQIPtr<IMultiWebSection>(com)) return; // the COM section puts the work point too high when it is rotated, by the height of the girder
         ComparePosition(com, native);
         ComparePosition(com, *native.CreateClone());
      }

      template <class T>
      static CComPtr<T> Create(REFCLSID clsid)
      {
         CComPtr<T> object;
         Assert::AreEqual(S_OK, object.CoCreateInstance(clsid));
         return object;
      }

      static CComPtr<IBulbTee2> BulbTee(Float64 leftOverhang, Float64 n1, Float64 n2)
      {
         auto beam = Create<IBulbTee2>(CLSID_BulbTee2);
         beam->put_D1(6); beam->put_D2(3); beam->put_D3(3); beam->put_D4(5.125); beam->put_D5(4.5); beam->put_D6(3); beam->put_D7(44.375);
         beam->put_W1(18.4375); beam->put_W2(3); beam->put_W3(13.125); beam->put_W4(3); beam->put_W5(leftOverhang); beam->put_W6(30);
         beam->put_T1(6.125); beam->put_T2(6.125); beam->put_C1(1); beam->put_C2(15); beam->put_n1(n1); beam->put_n2(n2);
         return beam;
      }

   public:
      TEST_METHOD(FlangedGirder)
      {
         auto beam = Create<IPrecastBeam>(CLSID_PrecastBeam);
         beam->put_W1(18); beam->put_W2(3); beam->put_W3(13); beam->put_W4(4); beam->put_T1(6); beam->put_T2(7); beam->put_C1(1);
         beam->put_D1(3); beam->put_D2(2.5); beam->put_D3(3.5); beam->put_D4(5); beam->put_D5(4.5); beam->put_D6(2); beam->put_D7(60);
         CompareSections<Native::FlangedGirderSection, IFlangedGirderSection>(CLSID_FlangedGirderSection, beam.p, 1);
      }

      TEST_METHOD(FlangedGirder2)
      {
         auto beam = Create<IPrecastBeam2>(CLSID_PrecastBeam2);
         beam->put_W1(6); beam->put_W2(18.4375); beam->put_W3(3); beam->put_W4(2); beam->put_W5(13.125); beam->put_H(100);
         beam->put_D1(3); beam->put_D2(2); beam->put_D3(2.5); beam->put_D4(3.5); beam->put_D5(4.5); beam->put_D6(5.125);
         beam->put_T1(6.125); beam->put_T2(7); beam->put_C1(1.0);
         CompareSections<Native::FlangedGirderSection, IFlangedGirderSection2>(CLSID_FlangedGirderSection2, beam.p, 1);
      }

      TEST_METHOD(FlangedGirderWithoutFillets)
      {
         auto beam = Create<IPrecastBeam>(CLSID_PrecastBeam);
         beam->put_W1(9); beam->put_W2(0); beam->put_W3(8); beam->put_W4(0); beam->put_T1(6); beam->put_T2(6); beam->put_C1(0);
         beam->put_D1(4); beam->put_D2(3); beam->put_D3(0); beam->put_D4(6); beam->put_D5(5); beam->put_D6(0); beam->put_D7(30);
         CompareSections<Native::FlangedGirderSection, IFlangedGirderSection>(CLSID_FlangedGirderSection, beam.p, 1);
      }

      TEST_METHOD(NUGirder)
      {
         auto beam = Create<INUBeam>(CLSID_NUBeam);
         beam->put_W1(48); beam->put_W2(38); beam->put_D1(2.5); beam->put_D2(1.75); beam->put_D3(79); beam->put_D4(5.5); beam->put_D5(5.25);
         beam->put_T(6); beam->put_R1(8); beam->put_R2(7); beam->put_R3(2); beam->put_R4(2);
         CompareSections<Native::NUGirderSection, INUGirderSection>(CLSID_NUGirderSection, beam.p, 1);
      }

      TEST_METHOD(BulbTeeWithASymmetricFlange)
      {
         CompareSections<Native::BulbTeeSection, IBulbTeeSection>(CLSID_BulbTeeSection, BulbTee(30, 0, 0).p, 1);
      }

      TEST_METHOD(BulbTeeWithACrownedAsymmetricFlange)
      {
         CompareSections<Native::BulbTeeSection, IBulbTeeSection>(CLSID_BulbTeeSection, BulbTee(36, 0.02, -0.03).p, 1);
      }

      TEST_METHOD(BulbTeeWithJoints)
      {
         auto beam = BulbTee(30, 0, 0);
         auto comSection = Create<IBulbTeeSection>(CLSID_BulbTeeSection);
         comSection->put_Beam(beam);
         const auto shape = CComQIPtr<INativeShape>(beam)->CreateNativeShape();
         Native::BulbTeeSection native(dynamic_cast<const WBFL::Geometry::BulbTee&>(*shape));

         // joints of 2 and 3 wide, along the edges of the flange
         auto joint = [](Float64 left, Float64 right)
         {
            auto comJoint = Create<IPolyShape>(CLSID_PolyShape);
            auto nativeJoint = std::make_shared<WBFL::Geometry::Polygon>();
            for (const auto& [x, y] : std::vector<std::pair<Float64, Float64>>{ { left, 69 }, { left, 63 }, { right, 63 }, { right, 69 } })
            {
               comJoint->AddPoint(x, y);
               nativeJoint->AddPoint(x, y);
            }
            return std::pair(comJoint, nativeJoint);
         };
         const auto left = joint(-32, -30);
         const auto right = joint(30, 33);
         CComQIPtr<IJointedSection>(comSection)->SetJointShapes(CComQIPtr<IShape>(left.first), CComQIPtr<IShape>(right.first));
         native.SetJoints(left.second, right.second);

         CComQIPtr<IGirderSection> com(comSection);
         CompareAnswers(com, native, 1);
      }

      static CComPtr<INUDeckedIBeam> NUDeckedBeam()
      {
         auto beam = Create<INUDeckedIBeam>(CLSID_NUDeckedIBeam);
         beam->put_W1(26); beam->put_W2(38); beam->put_W3(1); beam->put_W4(38); beam->put_H(108); beam->put_D1(2); beam->put_D2(6); beam->put_D3(9);
         beam->put_D4(3); beam->put_D5(13); beam->put_D6(5); beam->put_T(4); beam->put_R1(10); beam->put_R2(22.5); beam->put_C1(1);
         return beam;
      }

      // The bottom flange is D6 thick at its edges and D5 at the web. It used to be taken from D4, a dimension of the top flange.
      TEST_METHOD(NUDeckedBulbTeeBottomFlangeThickness)
      {
         auto section = Create<INUDeckedBulbTeeSection>(CLSID_NUDeckedBulbTeeSection);
         section->put_Beam(NUDeckedBeam());
         CComQIPtr<IGirderSection> girder(section);
         Float64 thickness;
         Assert::AreEqual(S_OK, girder->get_MinBottomFlangeThickness(&thickness));
         Assert::AreEqual(5.0, thickness);
         Assert::AreEqual(S_OK, girder->get_BottomFlangeThickness(0, &thickness));
         Assert::AreEqual(13.0, thickness);
      }

      TEST_METHOD(NUDeckedBulbTee)
      {
         auto beam = NUDeckedBeam();
         CompareSections<Native::NUDeckedBulbTeeSection, INUDeckedBulbTeeSection>(CLSID_NUDeckedBulbTeeSection, beam.p, 1);
      }

      TEST_METHOD(PCIDeckedBulbTee)
      {
         auto beam = Create<IPCIDeckedIBeam>(CLSID_PCIDeckedIBeam);
         beam->put_W1(26); beam->put_W2(38.375); beam->put_W3(7.5); beam->put_W4(1); beam->put_W5(5.5); beam->put_W6(38); beam->put_H(54);
         beam->put_D1(8); beam->put_D2(1); beam->put_D3(0.5); beam->put_D4(0.5); beam->put_D5(1); beam->put_D6(9); beam->put_D7(3); beam->put_D8(10); beam->put_D9(3.75);
         beam->put_T(4); beam->put_R1(9); beam->put_R2(12); beam->put_R3(2); beam->put_C1(1);
         CompareSections<Native::PCIDeckedBulbTeeSection, IPCIDeckedBulbTeeSection>(CLSID_PCIDeckedBulbTeeSection, beam.p, 1);
      }

      TEST_METHOD(UGirder)
      {
         auto beam = Create<IUBeam>(CLSID_UBeam);
         beam->put_D1(84); beam->put_D2(6); beam->put_D3(5); beam->put_D4(4.5); beam->put_D5(1.5); beam->put_D6(4); beam->put_D7(2.5); beam->put_T(7);
         beam->put_W1(60); beam->put_W2(92.285714); beam->put_W3(12); beam->put_W4(3); beam->put_W5(5);
         CompareSections<Native::UGirderSection, IUGirderSection>(CLSID_UGirderSection, beam.p, 2);
      }

      TEST_METHOD(UGirder2)
      {
         auto beam = Create<IUBeam2>(CLSID_UBeam2);
         beam->put_C1(0.75); beam->put_D1(54); beam->put_D2(8.25); beam->put_D3(3); beam->put_D4(0.875); beam->put_D5(5.875); beam->put_D6(21.625);
         beam->put_W1(55); beam->put_W2(96); beam->put_W3(3); beam->put_W4(0.375); beam->put_W5(8.25); beam->put_W6(15.75); beam->put_W7(1.75);
         CompareSections<Native::UGirderSection2, IUGirderSection2>(CLSID_UGirderSection2, beam.p, 2);
      }

      TEST_METHOD(MultiWeb)
      {
         auto beam = Create<IMultiWeb>(CLSID_MultiWeb);
         beam->put_D1(8); beam->put_D2(18); beam->put_W1(6); beam->put_W2(18); beam->put_T1(8); beam->put_T2(6); beam->put_WebCount(3);
         CompareSections<Native::MultiWebSection, IMultiWebSection>(CLSID_MultiWebSection, beam.p, 3);
      }

      TEST_METHOD(MultiWeb2)
      {
         for (WebIndexType nWebs : { 2, 3, 5 })
         {
            auto beam = Create<IMultiWeb2>(CLSID_MultiWeb2);
            beam->put_H1(24); beam->put_H2(3); beam->put_H3(6); beam->put_C1(1); beam->put_C2(1); beam->put_F1(3); beam->put_F2(2);
            beam->put_W1(6); beam->put_W2(12); beam->put_T1(1); beam->put_T2(6); beam->put_T3(1.5); beam->put_T4(2); beam->put_T5(8); beam->put_WebCount(nWebs);
            CompareSections<Native::MultiWebSection2, IMultiWebSection2>(CLSID_MultiWebSection2, beam.p, nWebs);
         }
      }

      static CComPtr<IBoxBeam> BoxBeam()
      {
         auto beam = Create<IBoxBeam>(CLSID_BoxBeam);
         beam->put_H1(5.5); beam->put_H2(29.5); beam->put_H3(5); beam->put_H4(4); beam->put_H5(3); beam->put_H6(5); beam->put_H7(17);
         beam->put_W1(3); beam->put_W2(5); beam->put_W3(39.75); beam->put_W4(4); beam->put_F1(2); beam->put_F2(3); beam->put_C1(0.75);
         return beam;
      }

      TEST_METHOD(BoxBeams)
      {
         CompareSections<Native::BoxBeamSection, IBoxBeamSection>(CLSID_BoxBeamSection, BoxBeam().p, 2);
      }

      // Exterior flanges that start or end inside of the interior fillets, in the slabs, and small shear keys
      TEST_METHOD(BoxBeamWebSections)
      {
         struct Case { Float64 W1, W4, H4, H5, H6, H7; };
         for (const auto& c : { Case{ 3, 4, 6.5, 0.4, 0.5, 6 }, Case{ 3, 4, 5, 4, 4, 3 }, Case{ 3, 4, 4, 1, 1, 3 }, Case{ 3, 4, 10, 2, 2, 12 },
            Case{ 1, 1, 4, 1, 1, 34 }, Case{ 1, 1, 34, 1, 1, 4 }, Case{ 1, 1, 10, 2, 2, 12 } })
         {
            auto beam = BoxBeam();
            beam->put_W1(c.W1); beam->put_W4(c.W4); beam->put_H4(c.H4); beam->put_H5(c.H5); beam->put_H6(c.H6); beam->put_H7(c.H7);
            CompareSections<Native::BoxBeamSection, IBoxBeamSection>(CLSID_BoxBeamSection, beam.p, 2);
         }
      }

      TEST_METHOD(BoxBeamWithALeftBlockout)
      {
         auto beam = BoxBeam();
         beam->put_LeftBlockOut(VARIANT_TRUE);
         CompareSections<Native::BoxBeamSection, IBoxBeamSection>(CLSID_BoxBeamSection, beam.p, 2);
      }

      TEST_METHOD(DeckedSlabBeam)
      {
         auto beam = Create<IDeckedSlabBeam>(CLSID_DeckedSlabBeam);
         beam->put_A(95.75); beam->put_B(18); beam->put_C(15); beam->put_F(1.75); beam->put_W(6); beam->put_Tt(8); beam->put_Tb(7);
         CompareSections<Native::DeckedSlabBeamSection, IDeckedSlabBeamSection>(CLSID_DeckedSlabBeamSection, beam.p, 2);
      }

      TEST_METHOD(VoidedSlab)
      {
         for (IndexType nVoids : { 1, 2, 4 })
         {
            auto beam = Create<IVoidedSlab>(CLSID_VoidedSlab);
            beam->put_Height(20); beam->put_Width(54); beam->put_VoidDiameter(9); beam->put_VoidSpacing(12); beam->put_VoidCount(nVoids);
            CompareSections<Native::VoidedSlabSection, IVoidedSlabSection>(CLSID_VoidedSlabSection, beam.p, nVoids + 1);
         }
      }

      TEST_METHOD(VoidedSlab2)
      {
         for (IndexType nVoids : { 1, 2, 3, 4, 5 })
         {
            auto beam = Create<IVoidedSlab2>(CLSID_VoidedSlab2);
            beam->put_Height(24); beam->put_Width(72); beam->put_VoidCount(nVoids);
            beam->put_ExteriorVoidDiameter(8); beam->put_ExteriorVoidSpacing(13); beam->put_ExteriorVoidElevation(11);
            beam->put_InteriorVoidDiameter(10); beam->put_InteriorVoidSpacing(12); beam->put_InteriorVoidElevation(12);
            beam->put_C1(1); beam->put_C2(3); beam->put_C3(4);
            CompareSections<Native::VoidedSlabSection2, IVoidedSlabSection2>(CLSID_VoidedSlabSection2, beam.p, nVoids == 1 ? 1 : nVoids + 1); // with one void, the COM section has the wrong location for the second web
         }
      }

      TEST_METHOD(SolidSlab)
      {
         auto beam = Create<IVoidedSlab>(CLSID_VoidedSlab);
         beam->put_Height(20); beam->put_Width(54); beam->put_VoidDiameter(0); beam->put_VoidSpacing(0); beam->put_VoidCount(0);
         CompareSections<Native::VoidedSlabSection, IVoidedSlabSection>(CLSID_VoidedSlabSection, beam.p, 0);
      }
   };
}
