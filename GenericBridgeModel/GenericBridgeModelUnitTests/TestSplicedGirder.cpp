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
#include <GeomModel/ElasticProperties.h>
#include <array>
#include <functional>

using namespace WBFL::GenericBridge;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestSplicedGirder)
   {
      using Type = DepthVariation::Type;
      using Segment = SplicedGirderProfile::Segment;

      // Supports 100 apart, the ends of the segments are 1 from them. Bottom flanges are a tenth of the height.
      static Segment Depths(Type type, const std::array<Float64, 4>& lengths, const std::array<Float64, 4>& heights)
      {
         const auto zone = [&](int i) { return DepthVariation::Zone{ lengths[i], heights[i], heights[i] / 10 }; };
         return { { 100.0, 1.0, 1.0 }, { type, zone(0), zone(1), zone(2), zone(3) } };
      }

      static void Check(const SplicedGirderProfile& profile, const std::vector<std::pair<Float64, Float64>>& heights)
      {
         for (const auto& [Xgp, height] : heights)
         {
            Assert::AreEqual(height, profile.GetHeight(Xgp), 1.0e-9, std::to_wstring(Xgp).c_str());
            Assert::AreEqual(height / 10, profile.GetBottomFlangeDepth(Xgp), 1.0e-9, std::to_wstring(Xgp).c_str());
         }
      }

      static std::shared_ptr<const Material> Concrete(Float64 E = 4000.0)
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(1, E);
         material->SetDensity(1, 0.15);
         return material;
      }

      // Flanges 26 x 5 and a web of 6
      static FlangedGirderSection IShaped()
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(10); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(10);
         beam.SetD1(5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(5);
         beam.SetHeight(50); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         return FlangedGirderSection(beam);
      }

      static std::shared_ptr<const SplicedGirderProfile> Constant(IndexType nSegments = 2)
      {
         return std::make_shared<SplicedGirderProfile>(std::vector<Segment>(nSegments, Depths(Type::None, {}, { 50, 0, 0, 0 })));
      }

      static Float64 Area(const GirderSegment& segment, Float64 Xs, SectionBias bias = SectionBias::Left)
      {
         return segment.CreateGirderSection(Xs, bias)->GetShape().GetProperties().GetArea();
      }

   public:
      TEST_METHOD(ConstantDepths)
      {
         const SplicedGirderProfile profile({ Depths(Type::None, {}, { 50, 0, 0, 0 }), Depths(Type::None, {}, { 60, 0, 0, 0 }) });
         Check(profile, { { 1, 50 }, { 99, 50 }, { 101, 60 }, { 199, 60 } });
         Check(profile, { { 0, 50 }, { 205, 60 } }); // past the ends of the girder
         Assert::AreEqual(1.0, profile.GetSegmentLocation(0));
         Assert::AreEqual(101.0, profile.GetSegmentLocation(1));
         Assert::IsTrue(profile.GetSegmentCount() == 2);
         Assert::IsTrue(profile.GetChangePoints(0).empty());
      }

      TEST_METHOD(LinearDepth)
      {
         // The first segment is measured from its end, at 1. The second one from the support, at 100.
         const SplicedGirderProfile profile({ Depths(Type::Linear, { 9, 0, 0, 40 }, { 50, 0, 0, 100 }), Depths(Type::Linear, { 20, 0, 0, 29 }, { 100, 0, 0, 50 }) });
         Check(profile, { { 1, 50 }, { 10, 50 }, { 35, 75 }, { 60, 100 }, { 120, 100 }, { 145, 75 }, { 170, 50 }, { 199, 50 } });
         Assert::IsTrue(profile.GetChangePoints(0) == std::vector<Float64>{ 9, 59 });
         Assert::IsTrue(profile.GetChangePoints(1) == std::vector<Float64>{ 19, 69 });
      }

      TEST_METHOD(DoubleLinearDepth)
      {
         const SplicedGirderProfile profile({ Depths(Type::DoubleLinear, { 9, 20, 10, 18 }, { 50, 70, 80, 100 }) }); // one segment, 98 long
         Check(profile, { { 10, 50 }, { 20, 60 }, { 30, 70 }, { 50.5, 75 }, { 71, 80 }, { 76, 90 }, { 81, 100 }, { 99, 100 } });
      }

      TEST_METHOD(ParabolaIsLevelWhereTheGirderIsTheLeastDeep)
      {
         Check(SplicedGirderProfile({ Depths(Type::Parabolic, { 9, 0, 0, 69 }, { 60, 0, 0, 100 }) }), { { 10, 60 }, { 20, 70 }, { 30, 100 } });
         Check(SplicedGirderProfile({ Depths(Type::Parabolic, { 9, 0, 0, 69 }, { 100, 0, 0, 60 }) }), { { 10, 100 }, { 20, 70 }, { 30, 60 } });
      }

      TEST_METHOD(ParabolaThroughTwoSegments)
      {
         // from 60 at 10 to 156 at 170: 60 + 96(x/160)^2
         const SplicedGirderProfile profile({ Depths(Type::Parabolic, { 9, 0, 0, 0 }, { 60, 0, 0, 0 }), Depths(Type::Parabolic, { 0, 0, 0, 29 }, { 0, 0, 0, 156 }) });
         Check(profile, { { 10, 60 }, { 90, 84 }, { 130, 114 }, { 170, 156 }, { 199, 156 } });
         Assert::AreEqual(0.0, profile.GetChangePoints(1).front()); // none in the closure joint
      }

      TEST_METHOD(ParabolaEndsWhereASegmentHasAConstantDepth)
      {
         const SplicedGirderProfile profile({ Depths(Type::Parabolic, { 9, 0, 0, 0 }, { 60, 0, 0, 100 }), Depths(Type::Parabolic, { 20, 0, 0, 29 }, { 100, 0, 0, 60 }) });
         Check(profile, { { 10, 60 }, { 55, 70 }, { 100, 100 }, { 120, 100 }, { 145, 70 }, { 170, 60 } });
      }

      TEST_METHOD(ParabolasInTheTaperedParts)
      {
         // The line between the parabolas goes from 80 to 60.
         const SplicedGirderProfile profile({ Depths(Type::DoubleParabolic, { 9, 20, 20, 9 }, { 100, 80, 60, 100 }) });
         Check(profile, { { 10, 100 }, { 20, 85 }, { 30, 80 }, { 50, 70 }, { 70, 60 }, { 90, 100 } });
         // the last parabola continues the line, with a slope of -20/40: 60 - 0.5x + 0.125x^2
         Check(profile, { { 80, 67.5 } });
      }

      TEST_METHOD(FallingParabolaContinuesTheNextLine)
      {
         // from 100 at 80 to 60 at 100, then a line to 40 at 170. Its slope is -20/70.
         const SplicedGirderProfile profile({ Depths(Type::DoubleParabolic, { 9, 20, 20, 0 }, { 100, 100, 100, 60 }), Depths(Type::Linear, { 0, 0, 0, 29 }, { 60, 0, 0, 40 }) });
         const Float64 slope = -20.0 / 70;
         Check(profile, { { 80, 100 }, { 90, 60 - 10 * slope + (40 + 20 * slope) / 4 }, { 100, 60 }, { 135, 50 } });
      }

      TEST_METHOD(DepthChangesAtTheEndsOfTheTapers)
      {
         const SplicedGirderProfile profile({ Depths(Type::DoubleLinear, { 10, 20, 20, 10 }, { 50, 60, 70, 80 }) });
         Assert::IsTrue(std::vector<Float64>{ 10, 30, 68, 88 } == profile.GetChangePoints(0)); // the segment is 98 long
      }

      TEST_METHOD(SegmentWithAChangingDepth)
      {
         const auto profile = std::make_shared<SplicedGirderProfile>(std::vector<Segment>{ Depths(Type::Linear, { 9, 0, 0, 29 }, { 50, 0, 0, 110 }) });
         const SplicedGirderSegment segment(IShaped(), Concrete(), profile, 0);
         Assert::AreEqual(98.0, segment.GetLength());
         Assert::AreEqual(80.0, segment.GetHeight(39.0), 1.0e-9);
         Assert::AreEqual(8.0, segment.GetBottomFlangeDepth(39.0), 1.0e-9);
         Assert::IsTrue(segment.GetProfile() == profile);
         // flanges 26 x (5 + b), a web of 6
         const auto area = [](Float64 height) { return 26 * (5 + height / 10) + 6 * (height - 5 - height / 10); };
         Assert::AreEqual(area(80), Area(segment, 39.0), 1.0e-9);
         Assert::AreEqual(9 * area(50) + 60 * area(80) + 29 * area(110), segment.GetVolumeAndSurfaceArea().Volume, 1.0e-6);
         const auto profileShape = segment.CreateProfile();
         Assert::AreEqual(9 * 50 + 60 * 80 + 29 * 110.0, profileShape->GetProperties().GetArea(), 1.0e-6);
      }

      TEST_METHOD(ClosureJointsHaveTheirOwnMaterial)
      {
         SplicedGirderSegment segment(IShaped(), Concrete(4000), Constant(), 0);
         const auto E = [&](Float64 Xs) { return segment.CreateSection(1, Xs, SectionBias::Left).GetElasticProperties().GetEA() / 500; };
         Assert::AreEqual(4000.0, E(98.5), 1.0e-9);
         segment.SetClosureJointMaterials(Concrete(2000), Concrete(3000));
         Assert::AreEqual(2000.0, E(-0.5), 1.0e-9);
         Assert::AreEqual(4000.0, E(0.0), 1.0e-9);
         Assert::AreEqual(4000.0, E(98.0), 1.0e-9);
         Assert::AreEqual(3000.0, E(98.5), 1.0e-9);
      }

      TEST_METHOD(ClosureJointQuantities)
      {
         EndBlocks endBlocks;
         endBlocks.Start = { 5.0, 0.0, 26.0 };
         const SplicedGirderSegment left(IShaped(), Concrete(), Constant(), 0), right(IShaped(), Concrete(), Constant(), 1, endBlocks);
         Assert::AreEqual(26.0, right.GetEndBlocks().Start.Width);
         const auto [volume, surfaceArea] = GetClosureJointVolumeAndSurfaceArea(left, right);
         Assert::AreEqual(2 * (500.0 + 1300.0) / 2, volume, 1.0e-9);
         Assert::AreEqual(2 * (192.0 + 152.0) / 2, surfaceArea, 1.0e-9);
      }

      TEST_METHOD(DuctsAreHoles)
      {
         const SplicedGirderSegment segment(IShaped(), Concrete(), Constant(), 0);
         const auto solid = segment.GetVolumeAndSurfaceArea();
         const auto withDucts = segment.GetVolumeAndSurfaceArea(12.0);
         Assert::AreEqual(98 * 488.0, withDucts.Volume, 1.0e-6);
         Assert::AreEqual(solid.SurfaceArea - 24.0, withDucts.SurfaceArea, 1.0e-6); // two ends
      }

      TEST_METHOD(ThickerWebAtAPier)
      {
         SplicedGirderSegment segment(IShaped(), Concrete(), Constant(1), 0);
         segment.SetWebThickening(WebThickening{ 50.0, 12.0, 5.0, 10.0 });
         Assert::AreEqual(12.0, segment.GetWebThickening()->Width);
         Assert::AreEqual(740.0, Area(segment, 50.0), 1.0e-9); // 260 + 40 x 12
         Assert::AreEqual(740.0, Area(segment, 45.0), 1.0e-9);
         Assert::AreEqual(620.0, Area(segment, 60.0), 1.0e-9); // halfway between 12 and the 6 of the web: 9 wide
         Assert::AreEqual(620.0, Area(segment, 40.0), 1.0e-9);
         Assert::AreEqual(500.0, Area(segment, 65.0), 1.0e-9); // 6 wide, as the web
         Assert::AreEqual(500.0, Area(segment, 70.0), 1.0e-9);
         Assert::AreEqual(98 * 500.0 + 10 * 240 + 2 * 10 * 120, segment.GetVolumeAndSurfaceArea().Volume, 1.0e-6);

         Assert::AreEqual(3.0, segment.GetAddedWebWidthPerFace(50.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(1.5, segment.GetAddedWebWidthPerFace(60.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(0.0, segment.GetAddedWebWidthPerFace(70.0, SectionBias::Left), 1.0e-9);

         segment.SetWebThickening(WebThickening{ 50.0, 12.0, 5.0, 0.0 });
         Assert::AreEqual(500.0, Area(segment, 45.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(740.0, Area(segment, 45.0, SectionBias::Right), 1.0e-9);
         Assert::AreEqual(740.0, Area(segment, 55.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(500.0, Area(segment, 55.0, SectionBias::Right), 1.0e-9);
      }

      TEST_METHOD(DepthsThatDoNotFit)
      {
         const auto reason = [](const std::function<void()>& create)
         {
            try
            {
               create();
            }
            catch (const XGenericBridge& e)
            {
               return e.GetReasonCode();
            }
            Assert::Fail();
         };
         Assert::IsTrue(reason([] { SplicedGirderProfile({ Depths(Type::Linear, { 50, 0, 0, 49 }, { 50, 0, 0, 50 }) }); }) == XGenericBridge::Reason::DepthVariation); // the segment is 98 long
         Assert::IsTrue(reason([] { IShaped().SetDepths(9.0, 5.0); }) == XGenericBridge::Reason::GirderDepth);
      }

      TEST_METHOD(BadInputIsRefused)
      {
         ExpectThrow<XProgrammingError>([] { SplicedGirderProfile(std::vector<Segment>{}); });
         ExpectThrow<XProgrammingError>([] { SplicedGirderProfile({ Depths(Type::Linear, { -1, 0, 0, 1 }, { 50, 0, 0, 50 }) }); });
         ExpectThrow<XProgrammingError>([] { SplicedGirderSegment(IShaped(), Concrete(), nullptr, 0); });
         ExpectThrow<XProgrammingError>([] { SplicedGirderSegment(IShaped(), Concrete(), Constant(2), 2); });
         WBFL::Geometry::VoidedSlab slab;
         slab.SetHeight(20); slab.SetWidth(54); slab.SetVoidDiameter(0); slab.SetVoidSpacing(0); slab.SetVoidCount(0);
         const auto varying = std::make_shared<SplicedGirderProfile>(std::vector<Segment>{ Depths(Type::Linear, {}, { 50, 0, 0, 60 }) });
         ExpectThrow<XProgrammingError>([&] { SplicedGirderSegment(VoidedSlabSection(slab), Concrete(), varying, 0); });
         SplicedGirderSegment constant(VoidedSlabSection(slab), Concrete(), Constant(), 0);
         ExpectThrow<XProgrammingError>([&] { constant.SetWebThickening(WebThickening{ 50.0, 12.0, 5.0, 0.0 }); });
      }

      TEST_METHOD(WidthOfAThickenedWeb)
      {
         const WebWidth web{ 0.2, 0.1 };
         auto IsWidth = [&web](Float64 top, Float64 bottom, const WebThickening& thickening, Float64 Xs, SectionBias bias)
         {
            const auto width = thickening.GetWebWidth(Xs, bias, web);
            Assert::AreEqual(top, width.Top, 1e-12);
            Assert::AreEqual(bottom, width.Bottom, 1e-12);
         };

         const WebThickening tapered{ 10.0, 0.4, 2.0, 1.0 };
         IsWidth(0.4, 0.4, tapered, 10.0, SectionBias::Left);
         IsWidth(0.4, 0.4, tapered, 8.0, SectionBias::Left);
         IsWidth(0.25, 0.175, tapered, 12.75, SectionBias::Left); // 3/4 of the way to the web
         IsWidth(0.25, 0.175, tapered, 7.25, SectionBias::Left);
         IsWidth(0.2, 0.1, tapered, 13.0, SectionBias::Left);
         IsWidth(0.2, 0.1, tapered, 13.5, SectionBias::Left);

         // the width changes suddenly
         const WebThickening sudden{ 10.0, 0.4, 2.0, 0.0 };
         IsWidth(0.2, 0.1, sudden, 8.0, SectionBias::Left);
         IsWidth(0.4, 0.4, sudden, 8.0, SectionBias::Right);
         IsWidth(0.4, 0.4, sudden, 12.0, SectionBias::Left);
         IsWidth(0.2, 0.1, sudden, 12.0, SectionBias::Right);
      }
   };
}
