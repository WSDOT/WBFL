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
#include "FakeGirderLine.h"
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <GeomModel/ElasticProperties.h>
#include <GeomModel/MassProperties.h>
#include <LRFD/RebarPool.h>
#include <WBFLGeometry/NativeShape.h>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeUnitTests
{
   // The native segments have the same sections, quantities and materials as the COM ones, from end to end
   TEST_CLASS(TestNativeSegments)
   {
      static constexpr Float64 Length = 1200.0;
      static constexpr Native::SegmentLayout Layout{ Length + 2.0, 1.0, 1.0 }; // the same as the fake girder line
      CComPtr<IGirderLine> m_GirderLine = CFakeGirderLine::Create(Length);

      static void Compare(const std::wstring& name, Float64 com, Float64 native)
      {
         auto message = name + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Assert::IsTrue(fabs(native - com) <= 1.0e-10 * (std::max)(1.0, fabs(com)), message.c_str());
      }

      static void Compare(const std::wstring& name, IShape* com, const WBFL::Geometry::Shape& native)
      {
         Float64 value;
         com->get_Perimeter(&value);
         Compare(name + L" perimeter", value, native.GetPerimeter());
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         properties->get_Area(&value);
         Compare(name + L" area", value, native.GetProperties().GetArea());
         properties->get_Ixx(&value);
         Compare(name + L" Ixx", value, native.GetProperties().GetIxx());
         properties->get_Iyy(&value);
         Compare(name + L" Iyy", value, native.GetProperties().GetIyy());
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         Float64 x, y;
         centroid->Location(&x, &y);
         Compare(name + L" centroid x", x, native.GetProperties().GetCentroid().X());
         Compare(name + L" centroid y", y, native.GetProperties().GetCentroid().Y());
      }

      static CComPtr<IMaterial> ComConcrete()
      {
         auto material = Create<IMaterial>(CLSID_Material);
         material->put_E(1, 5000.0);
         material->put_Density(1, 0.16);
         return material;
      }

      static std::shared_ptr<const Native::Material> Concrete()
      {
         auto material = std::make_shared<Native::StagedMaterial>();
         material->SetE(1, 5000.0);
         material->SetDensity(1, 0.16);
         return material;
      }

      template <class T>
      static CComPtr<T> Create(REFCLSID clsid)
      {
         CComPtr<T> object;
         Assert::AreEqual(S_OK, object.CoCreateInstance(clsid));
         return object;
      }

      template <class NativeSection, class ComBeam>
      static NativeSection ToNative(ComBeam* beam)
      {
         using NativeBeam = std::remove_cvref_t<decltype(std::declval<const NativeSection&>().GetBeam())>;
         const auto shape = CComQIPtr<INativeShape>(beam)->CreateNativeShape();
         return NativeSection(dynamic_cast<const NativeBeam&>(*shape));
      }

      template <class ComSection, class ComBeam>
      static CComPtr<IShape> ToShape(REFCLSID clsid, ComBeam* beam)
      {
         auto section = Create<ComSection>(clsid);
         section->put_Beam(beam);
         return CComPtr<IShape>(CComQIPtr<IShape>(section));
      }

      /// @param withSections false for a COM segment that needs its neighbors to make a section
      static void CompareSegments(ISuperstructureMemberSegment* com, const Native::GirderSegment& native, bool withSections = true)
      {
         Float64 length;
         com->get_Length(&length);
         Compare(L"length", length, native.GetLength());

         if (withSections)
         {
            for (Float64 Xs : { 0.0, 20.0, 60.0, 90.0, 120.0, 121.0, 500.0, 600.0, 1000.0, 1080.0, 1100.0, 1150.0, 1200.0 })
            {
               for (auto bias : { sbLeft, sbRight })
               {
                  const auto nativeBias = bias == sbLeft ? Native::SectionBias::Left : Native::SectionBias::Right;
                  const auto name = L"section at " + std::to_wstring(Xs) + (bias == sbLeft ? L" left" : L" right");
                  CComPtr<IShape> shape;
                  Assert::AreEqual(S_OK, com->get_GirderShape(Xs, bias, cstGirder, &shape));
                  Compare(name, shape, native.CreateGirderSection(Xs, nativeBias)->GetShape());

                  CComPtr<ISection> section;
                  Assert::AreEqual(S_OK, com->get_Section(1, Xs, bias, cstGirder, &section));
                  const auto nativeSection = native.CreateSection(1, Xs, nativeBias);
                  Float64 value;
                  CComPtr<IElasticProperties> elastic;
                  section->get_ElasticProperties(&elastic);
                  elastic->get_EA(&value);
                  Compare(name + L" EA", value, nativeSection.GetElasticProperties().GetEA());
                  CComPtr<IMassProperties> mass;
                  section->get_MassProperties(&mass);
                  mass->get_MassPerLength(&value);
                  Compare(name + L" mass", value, nativeSection.GetMassProperties().GetMassPerLength());
               }
            }
            Float64 volume, surface;
            com->GetVolumeAndSurfaceArea(&volume, &surface);
            Compare(L"volume", volume, native.GetVolumeAndSurfaceArea().Volume);
            Compare(L"surface area", surface, native.GetVolumeAndSurfaceArea().SurfaceArea);
         }

         CComPtr<IShape> profile;
         Assert::AreEqual(S_OK, com->get_Profile(VARIANT_FALSE, &profile));
         CComPtr<IRect2d> box;
         profile->get_BoundingBox(&box);
         Float64 left, right, bottom, top;
         box->GetBounds(&left, &right, &bottom, &top);
         const auto nativeBox = native.CreateProfile()->GetBoundingBox();
         Compare(L"profile left", left, Layout.StartOffset + nativeBox.Left()); // COM measures from the pier
         Compare(L"profile right", right, Layout.StartOffset + nativeBox.Right());
         Compare(L"profile bottom", bottom, nativeBox.Bottom());
         Compare(L"profile top", top, nativeBox.Top());
      }

      static void CompareVoids(ISuperstructureMemberSegment* com, const Native::GirderSegment& native)
      {
         Float64 surface;
         com->get_InternalSurfaceAreaOfVoids(&surface);
         Compare(L"voids", surface, native.GetVoidSurfaceArea());
      }

      static CComPtr<IPrecastBeam> IBeam(Float64 webDepth)
      {
         auto beam = Create<IPrecastBeam>(CLSID_PrecastBeam);
         beam->put_W1(18); beam->put_W2(3); beam->put_W3(13); beam->put_W4(4); beam->put_T1(6); beam->put_T2(7); beam->put_C1(1);
         beam->put_D1(3); beam->put_D2(2.5); beam->put_D3(3.5); beam->put_D4(5); beam->put_D5(4.5); beam->put_D6(2); beam->put_D7(webDepth);
         return beam;
      }

      static CComPtr<IPrecastBeam2> IBeam2()
      {
         auto beam = Create<IPrecastBeam2>(CLSID_PrecastBeam2);
         beam->put_W1(6); beam->put_W2(18.4375); beam->put_W3(3); beam->put_W4(2); beam->put_W5(13.125); beam->put_H(100);
         beam->put_D1(3); beam->put_D2(2); beam->put_D3(2.5); beam->put_D4(3.5); beam->put_D5(4.5); beam->put_D6(5.125);
         beam->put_T1(6.125); beam->put_T2(7); beam->put_C1(1.0);
         return beam;
      }

      static CComPtr<IVoidedSlab2> Slab()
      {
         auto beam = Create<IVoidedSlab2>(CLSID_VoidedSlab2);
         beam->put_Height(24); beam->put_Width(72); beam->put_VoidCount(4);
         beam->put_ExteriorVoidDiameter(8); beam->put_ExteriorVoidSpacing(13); beam->put_ExteriorVoidElevation(11);
         beam->put_InteriorVoidDiameter(10); beam->put_InteriorVoidSpacing(12); beam->put_InteriorVoidElevation(12);
         beam->put_C1(1); beam->put_C2(3); beam->put_C3(4);
         return beam;
      }

      CComPtr<IPrismaticSuperstructureMemberSegment> Prismatic(IShape* shape)
      {
         auto segment = Create<IPrismaticSuperstructureMemberSegment>(CLSID_PrismaticSuperstructureMemberSegment);
         segment->putref_GirderLine(m_GirderLine);
         segment->AddShape(shape, ComConcrete(), nullptr);
         return segment;
      }

      template <class T>
      CComPtr<T> SolidEnds(REFCLSID clsid, IShape* shape)
      {
         auto segment = Create<T>(clsid);
         segment->putref_GirderLine(m_GirderLine);
         segment->AddShape(shape, ComConcrete(), nullptr);
         segment->put_EndBlockLength(etStart, 60.0);
         segment->put_EndBlockLength(etEnd, 100.0);
         return segment;
      }

      template <class Section>
      static Native::SolidEndBlockSegment NativeSolidEnds(const Section& section)
      {
         return Native::SolidEndBlockSegment(Layout, section, Concrete(), 60.0, 100.0);
      }

   public:
      TEST_METHOD(PrismaticSegments)
      {
         auto beam = IBeam(60);
         auto com = Prismatic(ToShape<IFlangedGirderSection>(CLSID_FlangedGirderSection, beam.p));
         Native::PrismaticSegment native(Layout, ToNative<Native::FlangedGirderSection>(beam.p), Concrete());
         CompareSegments(com, native);
         CompareVoids(com, native);
         com->put_Precamber(3.0);
         native.SetPrecamber(3.0);
         CompareSegments(com, native);

         auto slab = Create<IVoidedSlab>(CLSID_VoidedSlab);
         slab->put_Height(20); slab->put_Width(54); slab->put_VoidDiameter(9); slab->put_VoidSpacing(12); slab->put_VoidCount(4);
         auto comSlab = Prismatic(ToShape<IVoidedSlabSection>(CLSID_VoidedSlabSection, slab.p));
         const Native::PrismaticSegment nativeSlab(Layout, ToNative<Native::VoidedSlabSection>(slab.p), Concrete());
         CompareSegments(comSlab, nativeSlab);
         CompareVoids(comSlab, nativeSlab);
      }

      // The end blocks go into the fillets, the slopes and the flat part of the flanges, and past them, at different widths for the top and the bottom
      TEST_METHOD(WideWebEndBlocks)
      {
         for (bool general : { false, true })
         {
            CComPtr<IShape> shape = general ? ToShape<IFlangedGirderSection2>(CLSID_FlangedGirderSection2, IBeam2().p) : ToShape<IFlangedGirderSection>(CLSID_FlangedGirderSection, IBeam(60).p);
            const auto section = general ? ToNative<Native::FlangedGirderSection>(IBeam2().p) : ToNative<Native::FlangedGirderSection>(IBeam(60).p);
            for (Float64 width : { 4.0, 6.5, 9.0, 12.125, 15.0, 20.0, 37.25, 41.0, 48.0, 60.0 })
            {
               for (Float64 transition : { 0.0, 30.0 })
               {
                  auto com = Create<IFlangedGirderEndBlockSegment>(CLSID_FlangedGirderEndBlockSegment);
                  com->putref_GirderLine(m_GirderLine);
                  com->AddShape(shape, ComConcrete(), nullptr);
                  Native::EndBlocks endBlocks;
                  endBlocks.Start = { 90.0, transition, width };
                  endBlocks.End = { 120.0, 2 * transition, width };
                  for (const auto& [end, block] : { std::pair(etStart, endBlocks.Start), std::pair(etEnd, endBlocks.End) })
                  {
                     com->put_EndBlockLength(end, block.Length);
                     com->put_EndBlockTransitionLength(end, block.TransitionLength);
                     com->put_EndBlockWidth(end, block.Width);
                  }
                  CompareSegments(com, Native::WideWebEndBlockSegment(Layout, section, Concrete(), endBlocks));
               }
            }
         }
      }

      TEST_METHOD(SolidEndBlocks)
      {
         auto slab = Slab();
         auto comSlab = SolidEnds<IVoidedSlabEndBlockSegment>(CLSID_VoidedSlabEndBlockSegment, ToShape<IVoidedSlabSection2>(CLSID_VoidedSlabSection2, slab.p));
         const auto nativeSlab = NativeSolidEnds(ToNative<Native::VoidedSlabSection2>(slab.p));
         CompareSegments(comSlab, nativeSlab);
         CompareVoids(comSlab, nativeSlab);

         auto box = Create<IBoxBeam>(CLSID_BoxBeam);
         box->put_H1(5.5); box->put_H2(29.5); box->put_H3(5); box->put_H4(4); box->put_H5(3); box->put_H6(5); box->put_H7(17);
         box->put_W1(3); box->put_W2(5); box->put_W3(39.75); box->put_W4(4); box->put_F1(2); box->put_F2(3); box->put_C1(0.75);
         auto comBox = SolidEnds<IBoxBeamEndBlockSegment>(CLSID_BoxBeamEndBlockSegment, ToShape<IBoxBeamSection>(CLSID_BoxBeamSection, box.p));
         const auto nativeBox = NativeSolidEnds(ToNative<Native::BoxBeamSection>(box.p));
         CompareSegments(comBox, nativeBox);
         Float64 surface;
         comBox->get_InternalSurfaceAreaOfVoids(&surface);
         Compare(L"voids of the box beam", surface * (Length - 160) / Length, nativeBox.GetVoidSurfaceArea()); // COM has the void in the end blocks too

         // The COM segment multiplies the length by the area of the void instead of its perimeter
         auto decked = Create<IDeckedSlabBeam>(CLSID_DeckedSlabBeam);
         decked->put_A(95.75); decked->put_B(18); decked->put_C(15); decked->put_F(1.75); decked->put_W(6); decked->put_Tt(8); decked->put_Tb(7);
         auto comDecked = SolidEnds<IDeckedSlabBeamEndBlockSegment>(CLSID_DeckedSlabBeamEndBlockSegment, ToShape<IDeckedSlabBeamSection>(CLSID_DeckedSlabBeamSection, decked.p));
         const auto nativeDecked = NativeSolidEnds(ToNative<Native::DeckedSlabBeamSection>(decked.p));
         CompareSegments(comDecked, nativeDecked);

         auto u = Create<IUBeam2>(CLSID_UBeam2);
         u->put_C1(0.75); u->put_D1(54); u->put_D2(8.25); u->put_D3(3); u->put_D4(0.875); u->put_D5(5.875); u->put_D6(21.625);
         u->put_W1(55); u->put_W2(96); u->put_W3(3); u->put_W4(0.375); u->put_W5(8.25); u->put_W6(15.75); u->put_W7(1.75);
         auto comU = SolidEnds<IUGirderSection2EndBlockSegment>(CLSID_UGirderSection2EndBlockSegment, ToShape<IUGirderSection2>(CLSID_UGirderSection2, u.p));
         const auto nativeU = NativeSolidEnds(ToNative<Native::UGirderSection2>(u.p));
         CompareSegments(comU, nativeU);
         CompareVoids(comU, nativeU);
      }

      static void CompareRebarRows(ISuperstructureMemberSegment* com, const Native::GirderSegment& native, bool withBottom)
      {
         auto item = Create<IFixedLengthRebarLayoutItem>(CLSID_FixedLengthRebarLayoutItem);
         item->put_Start(100.0);
         item->put_End(900.0);
         auto row = Create<IRebarRowFacePattern>(CLSID_RebarRowFacePattern);
         row->putref_RebarLayoutItem(item);
         row->putref_Segment(com);
         row->put_Count(4);
         row->put_Spacing(5.0);
         row->put_Offset(2.0);
         row->put_Orientation(rroHCenter);

         using WBFL::Materials::Rebar;
         const auto* bar = WBFL::LRFD::RebarPool::GetInstance()->GetRebar(Rebar::Type::A615, Rebar::Grade::Grade60, Rebar::Size::bs5);
         const Native::RebarRow::Bars bars{ std::make_shared<Native::Rebar>(*bar, 0), 4, 5.0 };

         using Face = Native::GirderRebarRow::Face;
         for (const auto& [comFace, face] : { std::pair(ftTopFace, Face::Top), std::pair(ftBottomFace, Face::Bottom) })
         {
            if (face == Face::Bottom && !withBottom) continue;
            row->put_Face(comFace);
            const Native::GirderRebarRow nativeRow(native, 100.0, 900.0, face, 2.0, bars);
            Float64 x, y;
            for (Float64 distFromStart : { 0.0, 300.0, 800.0 })
            {
               for (IndexType i = 0; i < 4; i++)
               {
                  CComPtr<IPoint2d> point;
                  Assert::AreEqual(S_OK, row->get_Location(distFromStart, i, &point));
                  point->Location(&x, &y);
                  const auto location = nativeRow.GetBarLocation(100.0 + distFromStart, i);
                  Compare(L"bar X", x, location.X());
                  Compare(L"bar Y", y, location.Y());
               }
            }

            CComPtr<IPoint2dCollection> points;
            row->get_Profile(0, &points);
            const auto profile = nativeRow.GetProfile();
            for (IndexType i = 0; i < profile.size(); i++)
            {
               CComPtr<IPoint2d> point;
               Assert::AreEqual(S_OK, points->get_Item(i, &point));
               point->Location(&x, &y);
               Compare(L"profile X", x, profile[i].X());
               Compare(L"profile Y", y, profile[i].Y());
            }
         }
      }

      TEST_METHOD(TaperedSegments)
      {
         auto start = IBeam(60), end = IBeam(35);
         end->put_W1(15); end->put_T1(8); end->put_D4(7);
         auto com = Create<ITaperedGirderSegment>(CLSID_TaperedGirderSegment);
         com->putref_GirderLine(m_GirderLine);
         com->AddShape(ToShape<IFlangedGirderSection>(CLSID_FlangedGirderSection, start.p), ToShape<IFlangedGirderSection>(CLSID_FlangedGirderSection, end.p), ComConcrete(), nullptr);
         Native::TaperedSegment native(Layout, ToNative<Native::FlangedGirderSection>(start.p), ToNative<Native::FlangedGirderSection>(end.p), Concrete());
         CompareSegments(com, native);
         com->put_Precamber(4.0);
         native.SetPrecamber(4.0);
         CompareRebarRows(com, native, true);
      }

      TEST_METHOD(ThickenedFlangeSegments)
      {
         auto beam = Create<IBulbTee2>(CLSID_BulbTee2);
         beam->put_D1(6); beam->put_D2(3); beam->put_D3(3); beam->put_D4(5.125); beam->put_D5(4.5); beam->put_D6(3); beam->put_D7(44.375);
         beam->put_W1(18.4375); beam->put_W2(3); beam->put_W3(13.125); beam->put_W4(3); beam->put_W5(36); beam->put_W6(30);
         beam->put_T1(6.125); beam->put_T2(6.125); beam->put_C1(1); beam->put_C2(15); beam->put_n1(0.02); beam->put_n2(-0.03);
         for (auto type : { ttEnds, ttCenter })
         {
            for (Float64 thickening : { 0.0, 2.5 })
            {
               auto com = Create<IThickenedFlangeSegment>(CLSID_ThickenedFlangeBulbTeeSegment);
               com->putref_GirderLine(m_GirderLine);
               com->put_FlangeThickeningType(type);
               com->put_FlangeThickening(thickening);
               com->AddShape(ToShape<IBulbTeeSection>(CLSID_BulbTeeSection, beam.p), ComConcrete(), nullptr);
               Native::ThickenedFlangeSegment native(Layout, ToNative<Native::BulbTeeSection>(beam.p), Concrete(),
                  type == ttEnds ? Native::ThickenedFlangeSegment::Thickening::Ends : Native::ThickenedFlangeSegment::Thickening::Center, thickening);
               for (Float64 precamber : { 0.0, 4.0 })
               {
                  com->put_Precamber(precamber);
                  native.SetPrecamber(precamber);
                  CompareSegments(com, native, false);
                  CompareRebarRows(com, native, false); // for the bottom, the COM segment needs its neighbors in a bridge
               }
               Float64 value;
               com->get_TopFlangeSlope(&value);
               Compare(L"slope", value, native.GetTopFlangeSlope());
               for (Float64 Xs : { 0.0, 100.0, 600.0, 1200.0 })
               {
                  com->get_TopFlangeThickening(Xs, &value);
                  Compare(L"thickening", value, native.GetThickening(Xs));
                  CComPtr<IShape> shape;
                  com->get_BeamShape(Xs, cstGirder, &shape);
                  Compare(L"girder", shape, native.CreateGirderSection(Xs, Native::SectionBias::Left)->GetShape());
               }
            }
         }
      }
   };
}
