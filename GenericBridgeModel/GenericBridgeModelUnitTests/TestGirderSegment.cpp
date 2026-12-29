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
#include <GeomModel/MassProperties.h>
#include <functional>

using namespace WBFL::GenericBridge;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   // A segment from outside of the library: the girder has a dapped end, the first 10 are only half as deep.
   // It shows what a program has to supply to add its own segment.
   class DappedEndSegment : public GirderSegment
   {
   public:
      using GirderSegment::GirderSegment;
      DappedEndSegment(const SegmentLayout& layout, const VoidedSlabSection& section, std::shared_ptr<const Material> material) : GirderSegment(layout, section, std::move(material)) {}

   protected:
      std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override
      {
         auto slab = dynamic_cast<const VoidedSlabSection&>(GetBaseSection()).GetBeam();
         if (bias == SectionBias::Left ? IsLE(Xs, 10.0) : IsLT(Xs, 10.0)) slab.SetHeight(slab.GetHeight() / 2);
         auto section = std::make_unique<VoidedSlabSection>(slab);
         section->Move(WBFL::Geometry::Shape::LocatorPoint::TopCenter, { 0, 0 });
         return section;
      }
      std::vector<Float64> GetChangePoints() const override { return { 10.0 }; }
   };

   // Segments 100 long
   TEST_CLASS(TestGirderSegment)
   {
      static constexpr SegmentLayout Layout{ 103.0, 1.0, 2.0 };

      static std::shared_ptr<const Material> Concrete()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(1, 4000.0);
         material->SetDensity(1, 0.15);
         return material;
      }

      // Flanges 26 x 5 and a web of 6, without fillets. The area is 260 + 40w for a web of w that is 40 deep.
      static FlangedGirderSection IShaped(Float64 height = 50.0)
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(10); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(10);
         beam.SetD1(5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(5);
         beam.SetHeight(height); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         return FlangedGirderSection(beam);
      }

      // Three voids with a diameter of 10
      static VoidedSlabSection Slab(IndexType nVoids = 3)
      {
         WBFL::Geometry::VoidedSlab slab;
         slab.SetHeight(20); slab.SetWidth(54); slab.SetVoidDiameter(10); slab.SetVoidSpacing(14); slab.SetVoidCount(nVoids);
         return VoidedSlabSection(slab);
      }

      static BulbTeeSection DeckedTee(Float64 crown = 10, Float64 n1 = 0, Float64 n2 = 0)
      {
         WBFL::Geometry::BulbTee beam;
         beam.SetW1(2); beam.SetW2(2); beam.SetW3(5); beam.SetW4(2); beam.SetW5(10); beam.SetW6(20);
         beam.SetD1(5); beam.SetD2(2); beam.SetD3(2); beam.SetD4(6); beam.SetD5(3); beam.SetD6(2); beam.SetD7(30);
         beam.SetT1(6); beam.SetT2(6); beam.SetC1(0); beam.SetC2(crown); beam.SetN1(n1); beam.SetN2(n2);
         return BulbTeeSection(beam);
      }

      static Float64 Area(const GirderSegment& segment, Float64 Xs, SectionBias bias = SectionBias::Left)
      {
         return segment.CreateGirderSection(Xs, bias)->GetShape().GetProperties().GetArea();
      }

      static void CheckQuantities(const GirderSegment& segment, Float64 volume, Float64 surfaceArea)
      {
         const auto quantities = segment.GetVolumeAndSurfaceArea();
         Assert::AreEqual(volume, quantities.Volume, 1.0e-6);
         Assert::AreEqual(surfaceArea, quantities.SurfaceArea, 1.0e-6);
      }

   public:
      TEST_METHOD(PrismaticSegmentIsTheSameEverywhere)
      {
         const PrismaticSegment segment(Layout, IShaped(), Concrete());
         Assert::AreEqual(100.0, segment.GetLength());
         for (Float64 Xs : { -1.0, 0.0, 50.0, 100.0 }) Assert::AreEqual(500.0, Area(segment, Xs), 1.0e-9);
         CheckQuantities(segment, 50000.0, 100 * 192.0 + 2 * 500.0); // the perimeter is 2(26 + 50) + 4 x 10
         Assert::AreEqual(0.0, segment.GetVoidSurfaceArea());
         const auto box = segment.CreateGirderSection(50.0, SectionBias::Left)->GetShape().GetBoundingBox();
         Assert::AreEqual(0.0, box.Top(), 1.0e-9);
         Assert::AreEqual(-13.0, box.Left(), 1.0e-9);
      }

      TEST_METHOD(SectionHasTheMaterialOfTheStage)
      {
         const auto properties = PrismaticSegment(Layout, IShaped(), Concrete()).CreateSection(1, 50.0, SectionBias::Left);
         Assert::AreEqual(500 * 4000.0, properties.GetElasticProperties().GetEA(), 1.0e-6);
         Assert::AreEqual(500 * 0.15, properties.GetMassProperties().GetMassPerLength(), 1.0e-9);
      }

      TEST_METHOD(WideWebWithATransition)
      {
         EndBlocks endBlocks;
         endBlocks.Start = { 5.0, 10.0, 26.0 };
         endBlocks.End = { 4.0, 0.0, 16.0 };
         const WideWebEndBlockSegment segment(Layout, IShaped(), Concrete(), endBlocks);
         Assert::AreEqual(1300.0, Area(segment, 5.0), 1.0e-9);
         Assert::AreEqual(900.0, Area(segment, 10.0), 1.0e-9); // half way through the transition
         Assert::AreEqual(10.0, segment.GetEndBlocks().Start.TransitionLength);
         Assert::AreEqual(500.0, Area(segment, 15.0), 1.0e-9);
         Assert::AreEqual(500.0, Area(segment, 96.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(900.0, Area(segment, 96.0, SectionBias::Right), 1.0e-9);
         // perimeter 152 for the solid block, 172 with a web of 16
         CheckQuantities(segment, 5 * 1300.0 + 10 * 900.0 + 81 * 500.0 + 4 * 900.0, 5 * 152.0 + 10 * (152 + 192) / 2.0 + 81 * 192.0 + 4 * 172.0 + 1300.0 + 900.0);
      }

      TEST_METHOD(EndBlockWithoutALengthIsNotThere)
      {
         EndBlocks endBlocks;
         endBlocks.Start.Width = 26.0;
         Assert::AreEqual(500.0, Area(WideWebEndBlockSegment(Layout, IShaped(), Concrete(), endBlocks), 0.0, SectionBias::Left), 1.0e-9);
      }

      TEST_METHOD(SolidEnds)
      {
         const SolidEndBlockSegment segment(Layout, Slab(), Concrete(), 5.0, 8.0);
         const Float64 voids = 3 * M_PI * 25;
         Assert::AreEqual(5.0, segment.GetStartLength());
         Assert::AreEqual(8.0, segment.GetEndLength());
         Assert::AreEqual(1080.0, Area(segment, 5.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(1080.0 - voids, Area(segment, 5.0, SectionBias::Right), 1.0e-9);
         Assert::AreEqual(1080.0 - voids, Area(segment, 92.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(1080.0, Area(segment, 92.0, SectionBias::Right), 1.0e-9);
         CheckQuantities(segment, 100 * 1080.0 - 87 * voids, 100 * 148.0 + 2 * 1080.0);
         Assert::AreEqual(87 * 3 * M_PI * 10, segment.GetVoidSurfaceArea(), 1.0e-6);
      }

      TEST_METHOD(TaperedSegmentIsHalfWayInTheMiddle)
      {
         const TaperedSegment segment(Layout, IShaped(50), IShaped(70), Concrete());
         Assert::AreEqual(500.0, Area(segment, 0.0), 1.0e-9);
         Assert::AreEqual(560.0, Area(segment, 50.0), 1.0e-9);
         Assert::AreEqual(620.0, Area(segment, 100.0), 1.0e-9);
         CheckQuantities(segment, 56000.0, 100 * (192.0 + 232.0) / 2 + 500.0 + 620.0);
         const auto profile = segment.CreateProfile();
         Assert::AreEqual(100 * 60.0, profile->GetProperties().GetArea(), 1.0e-6);
         Assert::AreEqual(-70.0, profile->GetBoundingBox().Bottom(), 1.0e-9);
      }

      TEST_METHOD(ThickenedFlangeIsAParabola)
      {
         using Thickening = ThickenedFlangeSegment::Thickening;
         const ThickenedFlangeSegment ends(Layout, DeckedTee(), Concrete(), Thickening::Ends, 2.0);
         const ThickenedFlangeSegment center(Layout, DeckedTee(), Concrete(), Thickening::Center, 2.0);
         Assert::IsTrue(center.GetThickeningType() == Thickening::Center);
         Assert::AreEqual(2.0, center.GetThickening());
         for (const auto& [Xs, atEnds, atCenter] : { std::tuple(0.0, 2.0, 0.0), std::tuple(25.0, 0.5, 1.5), std::tuple(50.0, 0.0, 2.0), std::tuple(100.0, 2.0, 0.0) })
         {
            Assert::AreEqual(atEnds, ends.GetThickening(Xs), 1.0e-9);
            Assert::AreEqual(atCenter, center.GetThickening(Xs), 1.0e-9);
         }
         const Float64 area = PrismaticSegment(Layout, DeckedTee(), Concrete()).GetVolumeAndSurfaceArea().Volume / 100;
         Assert::AreEqual(area + 2.0 * 30, Area(ends, 0.0), 1.0e-9); // the flange is 30 wide
         Assert::AreEqual(area, Area(ends, 50.0), 1.0e-9);
         // the average of the parabola is 2/3 of its height; ten straight parts give 0.66
         Assert::AreEqual(100 * (area + 0.66 * 2 * 30), center.GetVolumeAndSurfaceArea().Volume, 1.0e-6);
         Assert::AreEqual(100 * (area + 0.34 * 2 * 30), ends.GetVolumeAndSurfaceArea().Volume, 1.0e-6);

         // the top goes down 2 to the middle, or up 2; the bottom is 52 or 50 below the ends
         const auto endBox = ends.CreateProfile()->GetBoundingBox();
         Assert::AreEqual(0.0, endBox.Top(), 1.0e-9);
         Assert::AreEqual(-52.0, endBox.Bottom(), 1.0e-9);
         const auto centerBox = center.CreateProfile()->GetBoundingBox();
         Assert::AreEqual(2.0, centerBox.Top(), 1.0e-9);
         Assert::AreEqual(-50.0, centerBox.Bottom(), 1.0e-9);
      }

      TEST_METHOD(TopFlangeSlope)
      {
         using Thickening = ThickenedFlangeSegment::Thickening;
         const auto slope = [](Float64 crown) { return ThickenedFlangeSegment(Layout, DeckedTee(crown, 0.02, -0.04), Concrete(), Thickening::Ends, 0.0).GetTopFlangeSlope(); };
         Assert::AreEqual(-0.04, slope(0), 1.0e-9);
         Assert::AreEqual(-0.01, slope(10), 1.0e-9);
         Assert::AreEqual(0.02, slope(30), 1.0e-9);
      }

      TEST_METHOD(JointsAreInTheSectionWhenTheyHaveStiffness)
      {
         ThickenedFlangeSegment segment(Layout, DeckedTee(), Concrete(), ThickenedFlangeSegment::Thickening::Ends, 0.0);
         auto section = segment.CreateGirderSection(50.0, SectionBias::Left);
         auto joint = std::make_shared<WBFL::Geometry::Polygon>();
         joint->AddPoints({ { 20, 0 }, { 20, -5 }, { 22, -5 }, { 22, 0 } });
         dynamic_cast<JointedSection&>(*section).SetJoints(nullptr, joint);
         const Float64 girder = 4000.0 * section->GetShape().GetProperties().GetArea();
         const auto EA = [&](Float64 E)
         {
            auto material = std::make_shared<StagedMaterial>();
            material->SetE(1, E);
            material->SetDensity(1, 0.15);
            segment.SetLongitudinalJoint({ LongitudinalJoint::CrossSection::FromAdjacentGirders, 0.0, material });
            return segment.CreateSection(1, 50.0, *section).GetElasticProperties().GetEA();
         };
         Assert::AreEqual(girder, segment.CreateSection(1, 50.0, *section).GetElasticProperties().GetEA(), 1.0e-6); // without a joint material
         Assert::AreEqual(girder, EA(0.0), 1.0e-6);
         Assert::AreEqual(girder + 3000.0 * 10, EA(3000.0), 1.0e-6);
         Assert::IsTrue(segment.GetLongitudinalJoint()->Type == LongitudinalJoint::CrossSection::FromAdjacentGirders);
      }

      TEST_METHOD(TiltedSegment)
      {
         const auto concrete = Concrete();
         PrismaticSegment segment(Layout, IShaped(), concrete);
         Assert::IsTrue(segment.GetMaterial() == concrete);
         segment.SetOrientation(0.05);
         Assert::AreEqual(0.05, segment.GetOrientation());
      }

      TEST_METHOD(PrecamberAndProfile)
      {
         PrismaticSegment segment(Layout, IShaped(), Concrete());
         Assert::AreEqual(5000.0, segment.CreateProfile()->GetProperties().GetArea(), 1.0e-6);
         segment.SetPrecamber(4.0);
         Assert::AreEqual(0.0, segment.GetPrecamber(0.0), 1.0e-9);
         Assert::AreEqual(3.0, segment.GetPrecamber(25.0), 1.0e-9);
         Assert::AreEqual(4.0, segment.GetPrecamber(50.0), 1.0e-9);
         const auto profile = segment.CreateProfile();
         Assert::AreEqual(5000.0, profile->GetProperties().GetArea(), 1.0e-6);
         Assert::AreEqual(4.0, profile->GetBoundingBox().Top(), 1.0e-9);
         Assert::AreEqual(-50.0, profile->GetBoundingBox().Bottom(), 1.0e-9);
      }

      TEST_METHOD(PrecamberOfASegmentThatIsNotModeled)
      {
         Assert::AreEqual(0.0, GirderSegment::GetPrecamber(0.0, 20.0, 0.1), 1e-12);
         Assert::AreEqual(0.075, GirderSegment::GetPrecamber(5.0, 20.0, 0.1), 1e-12);
         Assert::AreEqual(0.1, GirderSegment::GetPrecamber(10.0, 20.0, 0.1), 1e-12);
         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([] { GirderSegment::GetPrecamber(0.0, 0.0, 0.1); });
      }

      TEST_METHOD(Haunch)
      {
         PrismaticSegment segment(Layout, IShaped(), Concrete());
         Assert::AreEqual(0.0, segment.GetHaunchDepth(50.0));
         segment.SetHaunchDepthFunction(std::make_shared<SimpleHaunchDepthFunction>(0.0, 100.0, std::vector<Float64>{ 2.0, 6.0 }));
         Assert::AreEqual(4.0, segment.GetHaunchDepth(50.0), 1.0e-9);
         segment.SetFillet(0.75, FilletShape::Square);
         Assert::AreEqual(0.75, segment.GetFillet());
         Assert::IsTrue(segment.GetFilletShape() == FilletShape::Square);
      }

      TEST_METHOD(SegmentFromOutsideOfTheLibrary)
      {
         const DappedEndSegment segment(Layout, Slab(0), Concrete());
         Assert::AreEqual(540.0, Area(segment, 10.0, SectionBias::Left), 1.0e-9);
         Assert::AreEqual(1080.0, Area(segment, 10.0, SectionBias::Right), 1.0e-9);
         CheckQuantities(segment, 10 * 540.0 + 90 * 1080.0, 10 * 128.0 + 90 * 148.0 + 540.0 + 1080.0);
      }

      TEST_METHOD(EndBlocksThatDoNotFit)
      {
         EndBlocks endBlocks;
         endBlocks.Start = { 40.0, 20.0, 26.0 };
         endBlocks.End = { 40.0, 0.0, 26.0 };
         Assert::AreEqual(1300.0, Area(WideWebEndBlockSegment(Layout, IShaped(), Concrete(), endBlocks), 70.0), 1.0e-9); // exactly the length
         endBlocks.End.Length = 40.1;
         for (const auto& create : std::vector<std::function<void()>>{ [&] { WideWebEndBlockSegment(Layout, IShaped(), Concrete(), endBlocks); }, [] { SolidEndBlockSegment(Layout, Slab(), Concrete(), 60.0, 40.1); } })
         {
            try
            {
               create();
               Assert::Fail();
            }
            catch (const XGenericBridge& e)
            {
               Assert::IsTrue(e.GetReasonCode() == XGenericBridge::Reason::EndBlocks);
            }
         }
      }

      TEST_METHOD(BadSegmentsAreRefused)
      {
         ExpectThrow<XProgrammingError>([] { PrismaticSegment({ 3.0, 1.0, 2.0 }, IShaped(), Concrete()); });
         ExpectThrow<XProgrammingError>([] { PrismaticSegment(Layout, IShaped(), nullptr); });
         ExpectThrow<XProgrammingError>([] { WideWebEndBlockSegment(Layout, Slab(), Concrete(), {}); }); // a slab doesn't have a web
         ExpectThrow<XProgrammingError>([] { SolidEndBlockSegment(Layout, IShaped(), Concrete(), 1.0, 1.0); }); // nothing to fill
         ExpectThrow<XProgrammingError>([] { SolidEndBlockSegment(Layout, Slab(), Concrete(), -1.0, 1.0); });
         ExpectThrow<XProgrammingError>([] { ThickenedFlangeSegment(Layout, IShaped(), Concrete(), ThickenedFlangeSegment::Thickening::Ends, 1.0); });
         ExpectThrow<XProgrammingError>([] { ThickenedFlangeSegment(Layout, DeckedTee(), Concrete(), ThickenedFlangeSegment::Thickening::Ends, -1.0); });
      }
   };
}
