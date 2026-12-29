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
#include "ThreeGirderBridge.h"
#include <GeomModel/ElasticProperties.h>
#include <GeomModel/PCIDeckedIBeam.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;

namespace GenericBridgeModelUnitTests
{
   // The girders are 10 apart
   TEST_CLASS(TestLongitudinalJointModel)
   {
      using CrossSection = LongitudinalJoint::CrossSection;
      static constexpr Float64 Tolerance = 1.0e-9;

      static std::shared_ptr<const Material> JointConcrete()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 0.0);
         material->SetE(1, 2.0);
         material->SetDensity(0, 0.0);
         material->SetDensity(1, 1.0);
         return material;
      }

      // the flange is 1 deep
      static BulbTeeSection BulbTee(Float64 flangeWidth, Float64 slope = 0.0)
      {
         WBFL::Geometry::BulbTee beam;
         beam.SetW1(0.5); beam.SetW2(0.5); beam.SetW3(0); beam.SetW4(0.5); beam.SetW5(flangeWidth / 2); beam.SetW6(flangeWidth / 2);
         beam.SetD1(1); beam.SetD2(0.1); beam.SetD3(0.1); beam.SetD4(0.1); beam.SetD5(1); beam.SetD6(1); beam.SetD7(5);
         beam.SetT1(0.5); beam.SetT2(0.5); beam.SetC1(0); beam.SetC2(flangeWidth / 2); beam.SetN1(slope); beam.SetN2(-slope);
         beam.Offset(0, -beam.GetCLHeight());
         return BulbTeeSection(beam);
      }

      // The upper part of the flange is behind the lip by the lip less the upper part, and the total width is 9 + 2 * upper
      static PCIDeckedBulbTeeSection PciBulbTee(Float64 lip, Float64 upper)
      {
         WBFL::Geometry::PCIDeckedIBeam beam;
         beam.SetD1(1.2); beam.SetD2(0.2); beam.SetD3(0.1); beam.SetD4(0.1); beam.SetD5(0.2); beam.SetD6(0.2); beam.SetD7(0.2); beam.SetD8(0.2); beam.SetD9(0.5);
         beam.SetW1(1); beam.SetW2(4); beam.SetW3(lip - upper); beam.SetW4(upper); beam.SetW5(lip); beam.SetW6(1); beam.SetH(5); beam.SetT(0.5); beam.SetR1(0); beam.SetR2(0); beam.SetR3(0); beam.SetC1(0);
         return PCIDeckedBulbTeeSection(beam);
      }

      static std::unique_ptr<Bridge> Create(const GirderSection& section, CrossSection type, Float64 depth = 0.0, Float64 orientation = 0.0)
      {
         auto bridge = std::make_unique<Bridge>(ThreeGirderBridge::CreateGeometry(-14.0, ThreeGirderBridge::LevelRoadway));
         for (GirderIDType id = 0; id < 3; id++)
         {
            auto member = std::make_unique<SuperstructureMember>(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1);
            for (int i = 0; i < 2; i++)
            {
               auto segment = std::make_unique<ThickenedFlangeSegment>(SegmentLayout{ 50.0, 0.0, 0.0 }, section, ThreeGirderBridge::Concrete(), ThickenedFlangeSegment::Thickening::Ends, 0.0);
               segment->SetLongitudinalJoint({ type, depth, JointConcrete() });
               segment->SetOrientation(orientation);
               member->AddSegment(std::move(segment));
            }
            bridge->AddMember(std::move(member), { 10 * id, 10 * id + 1 });
         }
         return bridge;
      }

      static std::unique_ptr<GirderSection> Cut(const Bridge& bridge, GirderIDType memberID, SectionCoordinates coordinates = SectionCoordinates::Girder)
      {
         return GirderSectionModel(bridge).CreateGirder({ memberID, { 0, 10.0 }, SectionBias::Left, coordinates });
      }

      static const JointedSection& Joints(const GirderSection& section) { return dynamic_cast<const JointedSection&>(section); }
      static Float64 Area(const std::shared_ptr<const WBFL::Geometry::Polygon>& joint) { return joint->GetProperties().GetArea(); }

      TEST_METHOD(EachGirderHasHalfOfTheJoint)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::FromAdjacentGirders);
         const auto girder = Cut(*bridge, 1);
         const auto left = Joints(*girder).GetLeftJoint()->GetBoundingBox();
         Assert::AreEqual(-5.0, left.Left(), Tolerance);
         Assert::AreEqual(-4.5, left.Right(), Tolerance);
         Assert::AreEqual(0.0, left.Top(), Tolerance);
         Assert::AreEqual(-1.0, left.Bottom(), Tolerance);
         const auto right = Joints(*girder).GetRightJoint()->GetBoundingBox();
         Assert::AreEqual(4.5, right.Left(), Tolerance);
         Assert::AreEqual(5.0, right.Right(), Tolerance);
      }

      TEST_METHOD(NoJointAtTheEdgesOfTheBridge)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::FromAdjacentGirders);
         const auto left = Cut(*bridge, 0);
         Assert::IsNull(Joints(*left).GetLeftJoint().get());
         Assert::IsNotNull(Joints(*left).GetRightJoint().get());
         const auto right = Cut(*bridge, 2);
         Assert::IsNotNull(Joints(*right).GetLeftJoint().get());
         Assert::IsNull(Joints(*right).GetRightJoint().get());
      }

      TEST_METHOD(JointInTheBridge)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::FromAdjacentGirders);
         const auto girder = Cut(*bridge, 2, SectionCoordinates::Bridge); // 10 right of the alignment
         Assert::AreEqual(5.0, Joints(*girder).GetLeftJoint()->GetBoundingBox().Left(), Tolerance);
         Assert::AreEqual(5.5, Joints(*girder).GetLeftJoint()->GetBoundingBox().Right(), Tolerance);
      }

      TEST_METHOD(JointWithAConstantDepth)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::ConstantDepth, 0.4);
         const auto girder = Cut(*bridge, 1);
         Assert::AreEqual(0.5 * 0.4, Area(Joints(*girder).GetLeftJoint()), Tolerance);
         Assert::AreEqual(0.5 * 0.4, Area(Joints(*girder).GetRightJoint()), Tolerance);
      }

      TEST_METHOD(NoJointBetweenGirdersThatTouch)
      {
         const auto bridge = Create(BulbTee(10.0), CrossSection::FromAdjacentGirdersWithKeyway);
         const auto girder = Cut(*bridge, 1);
         Assert::IsNull(Joints(*girder).GetLeftJoint().get());
         Assert::IsNull(Joints(*girder).GetRightJoint().get());
      }

      // The tops are 9 wide and the lips stick out 0.5 from the keyway and 0.3 from the top, so the girders are 9.6 wide and the gap between the lips is 0.4.
      // Half of the joint at the lip is 0.2 wide and 1.2 deep, and the keyway adds the space above the lip, from the bottom up:
      // 0.1 with a slope to 0.5, 1.2-0.2-0.1-0.2-0.1 = 0.6 with 0.5, 0.1 with a slope to 0.3, and 0.2 with 0.3
      TEST_METHOD(JointFillsTheKeyway)
      {
         const auto section = PciBulbTee(0.5, 0.2);
         const auto overhang = dynamic_cast<const DeckedSection&>(section).GetOverhangs().Left;
         const Float64 halfGap = 5.0 - overhang;
         const auto bridge = Create(section, CrossSection::FromAdjacentGirders);
         const auto girder = Cut(*bridge, 1);
         const Float64 keyway = 0.1 * 0.25 + 0.6 * 0.5 + 0.1 * 0.4 + 0.2 * 0.3;
         Assert::AreEqual(1.2 * halfGap + keyway, Area(Joints(*girder).GetLeftJoint()), Tolerance);
         Assert::AreEqual(1.2 * halfGap + keyway, Area(Joints(*girder).GetRightJoint()), Tolerance);
      }

      TEST_METHOD(KeywayOfGirdersThatTouch)
      {
         Assert::IsTrue(PciBulbTee(0.5, 0.2).IsKeywayOpen());
         Assert::IsFalse(PciBulbTee(0.5, 0.5).IsKeywayOpen());
         Assert::IsFalse(BulbTee(10.0).IsKeywayOpen());
      }

      TEST_METHOD(JointIsPartOfTheSection)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::FromAdjacentGirders);
         const GirderSectionModel model(*bridge);
         const GirderSectionModel::Cut cut{ 1, { 0, 10.0 } };
         const auto before = model.CreateGirderSection(cut, 0, SectionProperties::Gross);
         const auto after = model.CreateGirderSection(cut, 1, SectionProperties::Gross);
         Assert::AreEqual(IndexType(1), before.GetComponentCount());
         Assert::AreEqual(IndexType(3), after.GetComponentCount());
         Assert::AreEqual(before.GetElasticProperties().GetEA() + 2 * 0.5 * 2.0, after.GetElasticProperties().GetEA(), Tolerance);
      }

      // The corners of the flanges of a crowned girder are lower than its top. The joint of a rotated girder starts at that corner.
      TEST_METHOD(JointOfARotatedGirder)
      {
         const auto bridge = Create(BulbTee(9.0), CrossSection::FromAdjacentGirders, 0.0, 0.02);
         auto& neighbor = bridge->GetMember(0).GetSegment(0);
         neighbor.SetOrientation(0.0);
         const auto girder = Cut(*bridge, 1);
         Assert::AreEqual(0.0, Joints(*girder).GetLeftJoint()->GetPoint(0).Y(), Tolerance);
      }

      TEST_METHOD(NoJointBesideAGirderWithoutADeck)
      {
         auto bridge = std::make_unique<Bridge>(ThreeGirderBridge::CreateGeometry(-14.0, ThreeGirderBridge::LevelRoadway));
         for (GirderIDType id = 0; id < 3; id++)
         {
            auto member = std::make_unique<SuperstructureMember>(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1);
            for (int i = 0; i < 2; i++)
            {
               if (id != 1)
               {
                  member->AddSegment(std::make_unique<PrismaticSegment>(SegmentLayout{ 50.0, 0.0, 0.0 }, ThreeGirderBridge::OneFlange(), ThreeGirderBridge::Concrete()));
                  continue;
               }
               auto segment = std::make_unique<ThickenedFlangeSegment>(SegmentLayout{ 50.0, 0.0, 0.0 }, BulbTee(9.0), ThreeGirderBridge::Concrete(), ThickenedFlangeSegment::Thickening::Ends, 0.0);
               segment->SetLongitudinalJoint({ CrossSection::FromAdjacentGirders, 0.0, JointConcrete() });
               member->AddSegment(std::move(segment));
            }
            bridge->AddMember(std::move(member), { 10 * id, 10 * id + 1 });
         }
         const auto girder = Cut(*bridge, 1);
         Assert::IsNull(Joints(*girder).GetLeftJoint().get());
         Assert::IsNull(Joints(*girder).GetRightJoint().get());
      }
   };
}
