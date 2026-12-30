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
#include <WBFLGeometry/NativeShape.h>
#include <array>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeUnitTests
{
   // Spliced girders with three segments have the same sections and quantities as the COM ones, in the segments and in the closure joints
   TEST_CLASS(TestNativeSplicedGirders)
   {
      static constexpr Float64 Length = 1200.0;
      static constexpr Native::SegmentLayout Layout{ Length + 2.0, 1.0, 1.0 }; // the same as the fake girder line

      static void Compare(const std::wstring& name, Float64 com, Float64 native)
      {
         auto message = name + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Assert::IsTrue(fabs(native - com) <= 1.0e-10 * (std::max)(1.0, fabs(com)), message.c_str());
      }

      template <class T>
      static CComPtr<T> Create(REFCLSID clsid)
      {
         CComPtr<T> object;
         Assert::AreEqual(S_OK, object.CoCreateInstance(clsid));
         return object;
      }

      static CComPtr<IMaterial> ComMaterial(Float64 E)
      {
         auto material = Create<IMaterial>(CLSID_Material);
         material->put_E(1, E);
         material->put_Density(1, E / 30000);
         return material;
      }

      static std::shared_ptr<const Native::Material> NativeMaterial(Float64 E)
      {
         auto material = std::make_shared<Native::StagedMaterial>();
         material->SetE(1, E);
         material->SetDensity(1, E / 30000);
         return material;
      }

      static CComPtr<IPrecastBeam> IBeam()
      {
         auto beam = Create<IPrecastBeam>(CLSID_PrecastBeam);
         beam->put_W1(18); beam->put_W2(3); beam->put_W3(13); beam->put_W4(4); beam->put_T1(6); beam->put_T2(7); beam->put_C1(1);
         beam->put_D1(3); beam->put_D2(2.5); beam->put_D3(3.5); beam->put_D4(5); beam->put_D5(4.5); beam->put_D6(2); beam->put_D7(60);
         return beam;
      }

      static CComPtr<INUBeam> NUBeam()
      {
         auto beam = Create<INUBeam>(CLSID_NUBeam);
         beam->put_W1(48); beam->put_W2(38); beam->put_D1(2.5); beam->put_D2(1.75); beam->put_D3(79); beam->put_D4(5.5); beam->put_D5(5.25);
         beam->put_T(6); beam->put_R1(8); beam->put_R2(7); beam->put_R3(2); beam->put_R4(2);
         return beam;
      }

      template <class NativeSection, class ComBeam>
      static NativeSection ToNative(ComBeam* beam)
      {
         using NativeBeam = std::remove_cvref_t<decltype(std::declval<const NativeSection&>().GetBeam())>;
         const auto shape = CComQIPtr<INativeShape>(beam)->CreateNativeShape();
         return NativeSection(dynamic_cast<const NativeBeam&>(*shape));
      }

      static SegmentVariationType ToCom(Native::DepthVariation::Type type)
      {
         switch (type)
         {
         case Native::DepthVariation::Type::Linear: return svtLinear;
         case Native::DepthVariation::Type::Parabolic: return svtParabolic;
         case Native::DepthVariation::Type::DoubleLinear: return svtDoubleLinear;
         case Native::DepthVariation::Type::DoubleParabolic: return svtDoubleParabolic;
         default: return svtNone;
         }
      }

      struct Girder
      {
         std::vector<Native::SplicedGirderProfile::Segment> Depths;
         Native::EndBlocks EndBlocks;
         std::optional<Native::WebThickening> Thickening;
         bool CompareVolume = true;
      };

      template <class NativeSection, class ComSection, class ComBeam>
      static void CompareGirders(REFCLSID segmentType, REFCLSID sectionType, ComBeam* beam, const Girder& girder)
      {
         auto bridge = Create<IGenericBridge>(CLSID_GenericBridge);
         CComPtr<ISuperstructureMember> member;
         Assert::AreEqual(S_OK, bridge->CreateSuperstructureMember(1, INVALID_ID, INVALID_ID, &member));
         const auto profile = std::make_shared<Native::SplicedGirderProfile>(girder.Depths);
         std::vector<CComPtr<ISplicedGirderSegment>> comSegments;
         std::vector<std::unique_ptr<Native::SplicedGirderSegment>> segments;
         for (const auto& [layout, depth] : girder.Depths)
         {
            auto segment = Create<ISplicedGirderSegment>(segmentType);
            segment->putref_GirderLine(CFakeGirderLine::Create(Length));
            auto section = Create<ComSection>(sectionType);
            section->put_Beam(beam);
            segment->AddShape(CComQIPtr<IShape>(section), ComMaterial(5000), nullptr);
            segment->put_ClosureJointForegroundMaterial(etStart, ComMaterial(3000));
            segment->put_ClosureJointForegroundMaterial(etEnd, ComMaterial(4000));
            segment->put_VariationType(ToCom(depth.Variation));
            for (const auto& [type, zone] : { std::pair(sztLeftPrismatic, depth.LeftConstant), std::pair(sztLeftTapered, depth.LeftTapered), std::pair(sztRightTapered, depth.RightTapered), std::pair(sztRightPrismatic, depth.RightConstant) })
               segment->SetVariationParameters(type, zone.Length, zone.Height, zone.BottomFlangeDepth);
            for (const auto& [end, block] : { std::pair(etStart, girder.EndBlocks.Start), std::pair(etEnd, girder.EndBlocks.End) })
            {
               segment->put_EndBlockLength(end, block.Length);
               segment->put_EndBlockTransitionLength(end, block.TransitionLength);
               segment->put_EndBlockWidth(end, block.Width);
            }
            if (girder.Thickening)
            {
               segment->put_InteriorPierXs(girder.Thickening->PierLocation);
               segment->put_WebThickeningWidth(girder.Thickening->Width);
               segment->put_WebThickeningLength(girder.Thickening->Length);
               segment->put_WebThickeningTransitionLength(girder.Thickening->TransitionLength);
            }
            member->AddSegment(segment);
            comSegments.push_back(segment);

            segments.push_back(std::make_unique<Native::SplicedGirderSegment>(ToNative<NativeSection>(beam), NativeMaterial(5000), profile, segments.size(), girder.EndBlocks));
            segments.back()->SetClosureJointMaterials(NativeMaterial(3000), NativeMaterial(4000));
            segments.back()->SetWebThickening(girder.Thickening);
         }
         CompareLocations(member, girder);

         for (size_t i = 0; i < segments.size(); i++)
         {
            for (Float64 Xs : { -1.0, -0.5, 0.0, 20.0, 60.0, 90.0, 120.0, 250.0, 500.0, 555.0, 600.0, 640.0, 700.0, 725.0, 1000.0, 1080.0, 1110.0, 1200.0, 1200.5, 1201.0 })
            {
               if ((i == 0 && Xs < 0) || (i == segments.size() - 1 && Length < Xs)) continue; // there are no closure joints at the ends of the girder
               for (auto bias : { sbLeft, sbRight })
                  CompareSections(L"segment " + std::to_wstring(i) + L" at " + std::to_wstring(Xs) + (bias == sbLeft ? L" left" : L" right"), comSegments[i], *segments[i], Xs, bias);
            }

            if (girder.CompareVolume)
            {
               Float64 volume, surface;
               comSegments[i]->GetVolumeAndSurfaceArea(&volume, &surface);
               Compare(L"volume", volume, segments[i]->GetVolumeAndSurfaceArea().Volume);
               Compare(L"surface area", surface, segments[i]->GetVolumeAndSurfaceArea().SurfaceArea);
            }
         }
      }

      static void CompareLocations(ISuperstructureMember* com, const Girder& girder)
      {
         Native::SuperstructureMember native(1);
         for (const auto& depth : girder.Depths) native.AddSegment(std::make_unique<Native::PrismaticSegment>(depth.Layout, ToNative<Native::FlangedGirderSection>(IBeam().p), NativeMaterial(5000)));
         for (Float64 Xg : { -5.0, 0.0, 600.0, 1200.0, 1200.5, 1201.0, 1201.5, 1202.0, 2000.0, 2403.0, 2404.0, 3000.0, 3604.0 })
         {
            Float64 Xs, comXg;
            SegmentIndexType segIdx;
            CComPtr<ISuperstructureMemberSegment> segment;
            com->GetDistanceFromStartOfSegment(Xg, &Xs, &segIdx, &segment);
            const auto location = native.FindSegment(Xg);
            Assert::IsTrue(segIdx == location.Segment, std::to_wstring(Xg).c_str());
            Compare(L"Xs at " + std::to_wstring(Xg), Xs, location.Xs);
            com->GetDistanceFromStart(segIdx, Xs, &comXg);
            Compare(L"Xg at " + std::to_wstring(Xg), comXg, native.GetLocation(location));
         }
      }

      static void CompareSections(const std::wstring& name, ISplicedGirderSegment* com, const Native::SplicedGirderSegment& native, Float64 Xs, SectionBias bias)
      {
         const auto nativeBias = bias == sbLeft ? Native::SectionBias::Left : Native::SectionBias::Right;
         Float64 value;
         com->GetSegmentHeight(Xs, &value);
         Compare(name + L" height", value, native.GetHeight(Xs));

         CComPtr<IShape> shape;
         Assert::AreEqual(S_OK, com->get_GirderShape(Xs, bias, cstGirder, &shape));
         const auto girderSection = native.CreateGirderSection(Xs, nativeBias);
         shape->get_Perimeter(&value);
         Compare(name + L" perimeter", value, girderSection->GetShape().GetPerimeter());
         const auto nativeProperties = girderSection->GetShape().GetProperties();
         CComPtr<IShapeProperties> properties;
         shape->get_ShapeProperties(&properties);
         properties->get_Area(&value);
         Compare(name + L" area", value, nativeProperties.GetArea());
         properties->get_Ixx(&value);
         Compare(name + L" Ixx", value, nativeProperties.GetIxx());
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         centroid->get_Y(&value);
         Compare(name + L" centroid", value, nativeProperties.GetCentroid().Y());

         CComPtr<ISection> section;
         Assert::AreEqual(S_OK, com->get_Section(1, Xs, bias, cstGirder, &section));
         const auto nativeSection = native.CreateSection(1, Xs, nativeBias);
         CComPtr<IElasticProperties> elastic;
         section->get_ElasticProperties(&elastic);
         elastic->get_EA(&value);
         Compare(name + L" EA", value, nativeSection.GetElasticProperties().GetEA());
         CComPtr<IMassProperties> mass;
         section->get_MassProperties(&mass);
         mass->get_MassPerLength(&value);
         Compare(name + L" mass", value, nativeSection.GetMassProperties().GetMassPerLength());
      }

      static void CompareIBeams(const Girder& girder)
      {
         CompareGirders<Native::FlangedGirderSection, IFlangedGirderSection>(CLSID_FlangedSplicedGirderSegment, CLSID_FlangedGirderSection, IBeam().p, girder);
      }

      static void CompareNUBeams(const Girder& girder)
      {
         CompareGirders<Native::NUGirderSection, INUGirderSection>(CLSID_NUSplicedGirderSegment, CLSID_NUGirderSection, NUBeam().p, girder);
      }

      using Type = Native::DepthVariation::Type;

      static Native::SplicedGirderProfile::Segment Depths(Type type, const std::array<Float64, 4>& lengths, const std::array<Float64, 4>& heights)
      {
         const auto zone = [&](int i) { return Native::DepthVariation::Zone{ lengths[i], heights[i], heights[i] / 15 }; };
         return { Layout, { type, zone(0), zone(1), zone(2), zone(3) } };
      }

      static Girder Constant()
      {
         return { std::vector<Native::SplicedGirderProfile::Segment>(3, Depths(Type::None, {}, { 94, 0, 0, 0 })) };
      }

   public:
      TEST_METHOD(ConstantDepthAndEndBlocks)
      {
         auto girder = Constant();
         CompareIBeams(girder);
         CompareNUBeams(girder);
         girder.EndBlocks.Start = { 90.0, 30.0, 20.0 };
         girder.EndBlocks.End = { 60.0, 60.0, 24.0 };
         CompareIBeams(girder);
         CompareNUBeams(girder);
         girder.EndBlocks.Start.TransitionLength = 0.0; // the COM NU segment is solid on both sides of the face
         CompareIBeams(girder);
      }

      TEST_METHOD(LinearDepths)
      {
         const Girder girder{ { Depths(Type::Linear, { 100, 0, 0, 300 }, { 80, 0, 0, 120 }), Depths(Type::Linear, { 200, 0, 0, 250 }, { 120, 0, 0, 110 }), Depths(Type::DoubleLinear, { 100, 200, 300, 150 }, { 110, 90, 100, 80 }) } };
         CompareIBeams(girder);
         CompareNUBeams(girder);
      }

      TEST_METHOD(ParabolicDepths)
      {
         const Girder girder{ { Depths(Type::Parabolic, { 100, 0, 0, 300 }, { 80, 0, 0, 120 }), Depths(Type::DoubleParabolic, { 200, 250, 300, 150 }, { 120, 90, 90, 130 }), Depths(Type::Parabolic, { 100, 0, 0, 150 }, { 130, 0, 0, 80 }) } };
         CompareIBeams(girder);
         CompareNUBeams(girder);
      }

      // The line between the parabolas goes up in the first segment, and down in the last one
      TEST_METHOD(SlopedLineBetweenParabolas)
      {
         const Girder girder{ { Depths(Type::DoubleParabolic, { 100, 250, 300, 200 }, { 120, 85, 95, 130 }), Depths(Type::None, {}, { 130, 0, 0, 0 }), Depths(Type::DoubleParabolic, { 200, 250, 300, 100 }, { 130, 100, 90, 110 }) } };
         CompareIBeams(girder);
         CompareNUBeams(girder);
      }

      // The parabolas go through the closure joints. The COM volume has parts of the closure joints in it.
      TEST_METHOD(ParabolasThroughClosureJoints)
      {
         Girder girder{ { Depths(Type::Parabolic, { 100, 0, 0, 0 }, { 80, 0, 0, 100 }), Depths(Type::Parabolic, { 0, 0, 0, 0 }, { 100, 0, 0, 110 }), Depths(Type::DoubleParabolic, { 0, 300, 200, 100 }, { 110, 130, 130, 90 }) } };
         girder.CompareVolume = false;
         CompareIBeams(girder);
         CompareNUBeams(girder);
      }

      // The COM volume doesn't follow the thicker web
      TEST_METHOD(ThickerWebs)
      {
         auto girder = Constant();
         girder.CompareVolume = false;
         for (Float64 transition : { 0.0, 80.0 })
         {
            girder.Thickening = Native::WebThickening{ 600.0, 11.0, 100.0, transition };
            CompareIBeams(girder);
            CompareNUBeams(girder);
         }
      }

      TEST_METHOD(ClosureJointQuantities)
      {
         auto bridge = Create<IGenericBridge>(CLSID_GenericBridge);
         CComPtr<ISuperstructureMember> member;
         bridge->CreateSuperstructureMember(1, INVALID_ID, INVALID_ID, &member);
         std::vector<CComPtr<ISplicedGirderSegment>> comSegments;
         for (int i = 0; i < 2; i++)
         {
            auto segment = Create<ISplicedGirderSegment>(CLSID_FlangedSplicedGirderSegment);
            segment->putref_GirderLine(CFakeGirderLine::Create(Length));
            auto section = Create<IFlangedGirderSection>(CLSID_FlangedGirderSection);
            section->put_Beam(IBeam());
            segment->AddShape(CComQIPtr<IShape>(section), ComMaterial(5000), nullptr);
            segment->put_VariationType(svtNone);
            segment->SetVariationParameters(sztLeftPrismatic, 0.0, 94.0, 6.0);
            member->AddSegment(segment);
            comSegments.push_back(segment);
         }
         Native::DepthVariation depth;
         depth.LeftConstant = { 0.0, 94.0, 6.0 };
         const auto profile = std::make_shared<Native::SplicedGirderProfile>(std::vector<Native::SplicedGirderProfile::Segment>(2, { Layout, depth }));
         const auto section = ToNative<Native::FlangedGirderSection>(IBeam().p);
         const Native::SplicedGirderSegment left(section, NativeMaterial(5000), profile, 0), right(section, NativeMaterial(5000), profile, 1);
         const auto native = Native::GetClosureJointVolumeAndSurfaceArea(left, right);
         Float64 volume, surface;
         Assert::AreEqual(S_OK, comSegments[0]->GetClosureJointVolumeAndSurfaceArea(etEnd, &volume, &surface));
         Compare(L"closure joint volume", volume, native.Volume);
         Compare(L"closure joint surface area", surface, native.SurfaceArea);
      }
   };
}
