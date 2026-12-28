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

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   // A girder that isn't in the library: a single tee with a flange that extends farther to the right, a sloped top, and joints.
   // It shows what a program has to supply to add its own section.
   class LopsidedTee : public GirderSection, public AsymmetricSection
   {
   public:
      LopsidedTee() : GirderSection(CreateTee()) {}
      std::unique_ptr<GirderSection> CreateClone() const override { return std::make_unique<LopsidedTee>(*this); }

      Float64 GetNominalHeight() const override { return 30; }
      Float64 GetOverallHeight() const override { return 32; }
      LeftRight GetTopWidth() const override { return { 10, 20 }; }
      LeftRight GetBottomWidth() const override { return { 3, 3 }; }
      Float64 GetMinTopFlangeThickness() const override { return 4; }
      Float64 GetMinBottomFlangeThickness() const override { return 0; }
      WebIndexType GetWebCount() const override { return 1; }
      Float64 GetWebLocation(WebIndexType) const override { return 0; }
      Float64 GetWebThickness(WebIndexType) const override { return 6; }
      Float64 GetWebSpacing(SpacingIndexType) const override { return 0; }
      Float64 GetExteriorWebDistance() const override { return 0; }
      std::vector<WebSection> GetWebSections() const override { return { { -4, 6, _T("Flange - Web") } }; }
      std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const override { return {}; }
      FlangeIndexType GetTopFlangeCount() const override { return 1; }
      Float64 GetTopFlangeLocation(FlangeIndexType) const override { return 5; }
      Float64 GetTopFlangeWidth(FlangeIndexType) const override { return 30; }
      Float64 GetTopFlangeThickness(FlangeIndexType) const override { return 4; }
      Float64 GetTopFlangeSpacing(SpacingIndexType) const override { return 0; }
      FlangeIndexType GetBottomFlangeCount() const override { return 0; }
      Float64 GetBottomFlangeLocation(FlangeIndexType) const override { return 0; }
      Float64 GetBottomFlangeWidth(FlangeIndexType) const override { return 0; }
      Float64 GetBottomFlangeThickness(FlangeIndexType) const override { return 0; }
      SplittingZone GetSplittingZone() const override { return { 30, SplittingDirection::Vertical }; }

      Heights GetHeights() const override { return { 29, 30, 32 }; }
      std::vector<Point2d> GetTopStressPoints() const override { return { { -10, 29 }, { 20, 32 } }; }
      std::vector<Point2d> GetBottomStressPoints() const override { return { { -3, 0 }, { 3, 0 } }; }

   private:
      static std::shared_ptr<WBFL::Geometry::Shape> CreateTee()
      {
         auto tee = std::make_shared<WBFL::Geometry::Polygon>();
         tee->AddPoints({ { -3, 0 }, { -3, 25 }, { -10, 25 }, { -10, 29 }, { 20, 32 }, { 20, 28 }, { 3, 25 }, { 3, 0 } });
         tee->SetHookPoint(Point2d(0, 0));
         return tee;
      }
   };

   TEST_CLASS(TestGirderSections)
   {
      // 50 high, a web of 6, a top flange of 6 + 2(15 + 2 + 3) = 46 and a bottom flange of 6 + 2(4 + 7) = 28
      static WBFL::Geometry::PrecastBeam IBeam()
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(15); beam.SetW2(2); beam.SetW3(3); beam.SetW4(4); beam.SetW5(7);
         beam.SetD1(4); beam.SetD2(2); beam.SetD3(1); beam.SetD4(3); beam.SetD5(5); beam.SetD6(6);
         beam.SetHeight(50); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         return beam;
      }

      // 50 high at the centerline, 10 to the left and 20 to the right
      static WBFL::Geometry::BulbTee DeckedTee()
      {
         WBFL::Geometry::BulbTee beam;
         beam.SetW1(2); beam.SetW2(2); beam.SetW3(5); beam.SetW4(2); beam.SetW5(10); beam.SetW6(20);
         beam.SetD1(5); beam.SetD2(2); beam.SetD3(2); beam.SetD4(6); beam.SetD5(3); beam.SetD6(2); beam.SetD7(30);
         beam.SetT1(6); beam.SetT2(6); beam.SetC1(0); beam.SetC2(10); beam.SetN1(0); beam.SetN2(0);
         return beam;
      }

      static std::shared_ptr<WBFL::Geometry::Polygon> Joint(Float64 left, Float64 right)
      {
         auto joint = std::make_shared<WBFL::Geometry::Polygon>();
         joint->AddPoints({ { left, 50 }, { left, 45 }, { right, 45 }, { right, 50 } });
         return joint;
      }

      static void AreEqual(const Point2d& expected, const Point2d& actual)
      {
         Assert::AreEqual(expected.X(), actual.X(), 1e-9);
         Assert::AreEqual(expected.Y(), actual.Y(), 1e-9);
      }

   public:
      TEST_METHOD(SectionHasItsOwnBeam)
      {
         auto beam = IBeam();
         FlangedGirderSection section(beam);
         beam.SetHeight(80);
         Assert::AreEqual(50.0, section.GetNominalHeight());
      }

      TEST_METHOD(CopyMovesSeparately)
      {
         FlangedGirderSection section(IBeam());
         auto copy = section.CreateClone();
         copy->Offset(100, 200);
         AreEqual({ 0, 50 }, section.GetWorkPoint());
         AreEqual({ 100, 250 }, copy->GetWorkPoint());
      }

      TEST_METHOD(MoveTheTopCenter)
      {
         FlangedGirderSection section(IBeam());
         section.Move(WBFL::Geometry::Shape::LocatorPoint::TopCenter, { 7, 0 });
         AreEqual({ 7, 0 }, section.GetWorkPoint());
      }

      TEST_METHOD(WorkPointTurnsWithTheGirder)
      {
         FlangedGirderSection section(IBeam());
         section.Rotate({ 0, 0 }, PI_OVER_2); // about its bottom: the top points to the left
         AreEqual({ -50, 0 }, section.GetWorkPoint());
         AreEqual({ -50, 0 }, section.CreateClone()->GetWorkPoint());
      }

      // The COM box beam forgets that it is rotated when it is copied
      TEST_METHOD(CopyOfARotatedBoxBeamKeepsItsWorkPoint)
      {
         WBFL::Geometry::BoxBeam beam;
         beam.SetW2(5); beam.SetW3(30); beam.SetH1(5); beam.SetH2(20); beam.SetH3(5); beam.SetH4(30);
         BoxBeamSection section(beam);
         section.Rotate(section.GetShape().GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::BottomCenter), PI_OVER_2);
         AreEqual(section.GetWorkPoint(), section.CreateClone()->GetWorkPoint());
      }

      TEST_METHOD(WidthsOfAnIBeam)
      {
         FlangedGirderSection section(IBeam());
         Assert::AreEqual(46.0, section.GetTopWidth().Total());
         Assert::AreEqual(23.0, section.GetTopWidth().Left);
         Assert::AreEqual(28.0, section.GetBottomFlangeWidth(0));
         Assert::AreEqual(6.0, section.GetShearWidth());
      }

      TEST_METHOD(WebSectionsOfAnIBeam)
      {
         const auto sections = FlangedGirderSection(IBeam()).GetWebSections();
         const std::vector<std::pair<Float64, Float64>> expected{ { -6, 12 }, { -7, 6 }, { -36, 6 }, { -39, 14 } }; // elevation and width
         Assert::AreEqual(expected.size(), sections.size());
         for (size_t i = 0; i < expected.size(); i++)
         {
            Assert::AreEqual(expected[i].first, sections[i].Elevation, 1e-9);
            Assert::AreEqual(expected[i].second, sections[i].Width, 1e-9);
         }
      }

      TEST_METHOD(IBeamCantLoseDepth)
      {
         FlangedGirderSection section(IBeam());
         Assert::IsFalse(section.RemoveSacrificialDepth(1));
         Assert::AreEqual(50.0, section.GetNominalHeight());
      }

      TEST_METHOD(OverhangsOfADeckedTee)
      {
         BulbTeeSection section(DeckedTee());
         Assert::AreEqual(10.0, section.GetOverhangs().Left);
         Assert::AreEqual(20.0, section.GetOverhangs().Right);
         Assert::AreEqual(50.0, section.GetNominalHeight());
      }

      TEST_METHOD(JointsWidenTheMatingSurface)
      {
         BulbTeeSection section(DeckedTee());
         section.SetJoints(Joint(-12, -10), Joint(20, 23));
         Assert::AreEqual(30.0, section.GetMatingSurfaceWidth(0, true), 1e-9);
         Assert::AreEqual(35.0, section.GetMatingSurfaceWidth(0, false), 1e-9);
      }

      // Joint 20 to 23 with a keyway 4 deep and 1 wide in the edge of the girder. Wear takes 1 from its top, which is 3 wide.
      TEST_METHOD(JointsWithAKeyway)
      {
         auto joint = std::make_shared<WBFL::Geometry::Polygon>();
         joint->AddPoints({ { 20, 50 }, { 20, 48 }, { 19, 48 }, { 19, 44 }, { 23, 44 }, { 23, 50 } });
         BulbTeeSection section(DeckedTee());
         section.SetJoints(nullptr, joint);
         Assert::AreEqual(33.0, section.GetMatingSurfaceWidth(0, false), 1e-9);
         Assert::AreEqual(22.0, section.GetRightJoint()->GetProperties().GetArea(), 1e-9);
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Assert::AreEqual(19.0, section.GetRightJoint()->GetProperties().GetArea(), 1e-9);
      }

      TEST_METHOD(JointsMoveWithTheSection)
      {
         BulbTeeSection section(DeckedTee());
         section.SetJoints(Joint(-12, -10), nullptr);
         section.Offset(100, 200);
         AreEqual({ 88, 250 }, section.GetLeftJoint()->GetPoint(0));
         Assert::IsNull(section.GetRightJoint().get());
      }

      // The COM library stopped doing this in 2023, when points of a shape became copies
      TEST_METHOD(JointsWearDownWithTheSection)
      {
         BulbTeeSection section(DeckedTee());
         section.SetJoints(Joint(-12, -10), Joint(20, 23));
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Assert::AreEqual(49.0, section.GetNominalHeight());
         Assert::AreEqual(2 * 4.0, section.GetLeftJoint()->GetProperties().GetArea(), 1e-9);
         Assert::AreEqual(3 * 4.0, section.GetRightJoint()->GetProperties().GetArea(), 1e-9);
      }

      TEST_METHOD(CopiesDontShareJoints)
      {
         BulbTeeSection section(DeckedTee());
         section.SetJoints(Joint(-12, -10), nullptr);
         auto copy = section.CreateClone();
         copy->Offset(100, 0);
         AreEqual({ -12, 50 }, section.GetLeftJoint()->GetPoint(0));
      }

      TEST_METHOD(JointNeedsFourCorners)
      {
         BulbTeeSection section(DeckedTee());
         auto triangle = std::make_shared<WBFL::Geometry::Polygon>();
         triangle->AddPoints({ { 0, 0 }, { 1, 0 }, { 0, 1 } });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { section.SetJoints(triangle, nullptr); });
      }

      // The COM section reports the top width of the girder
      TEST_METHOD(BottomFlangeThicknessOfTheSecondUGirder)
      {
         WBFL::Geometry::UBeam2 beam;
         beam.SetD1(54); beam.SetD2(8.25); beam.SetD3(3); beam.SetD4(0.875); beam.SetD5(5.875); beam.SetD6(21.625); beam.SetC1(0.75);
         beam.SetW1(55); beam.SetW2(96); beam.SetW3(3); beam.SetW4(0.375); beam.SetW5(8.25); beam.SetW6(15.75); beam.SetW7(1.75);
         Assert::AreEqual(8.25, UGirderSection2(beam).GetBottomFlangeThickness(0));
      }

      // The COM section has the second web in the wrong place
      TEST_METHOD(WebsBesideASingleVoid)
      {
         WBFL::Geometry::VoidedSlab2 slab;
         slab.SetHeight(24); slab.SetWidth(72); slab.SetVoidCount(1); slab.SetExteriorVoidDiameter(8); slab.SetExteriorVoidElevation(12);
         VoidedSlabSection2 section(slab);
         Assert::AreEqual(-20.0, section.GetWebLocation(0));
         Assert::AreEqual(20.0, section.GetWebLocation(1));
         Assert::AreEqual(32.0, section.GetWebThickness(1));
      }

      TEST_METHOD(SolidSlab)
      {
         WBFL::Geometry::VoidedSlab slab;
         slab.SetHeight(20); slab.SetWidth(54); slab.SetVoidCount(0);
         VoidedSlabSection section(slab);
         Assert::AreEqual(WebIndexType(0), section.GetWebCount());
         Assert::AreEqual(54.0, section.GetShearWidth());
         Assert::AreEqual(0.0, section.GetWebLocation(0));
         Assert::IsTrue(section.GetWebSections().empty());
      }

      TEST_METHOD(IndexOutOfRange)
      {
         FlangedGirderSection beam(IBeam());
         WBFL::System::ExpectThrow<XProgrammingError>([&] { beam.GetWebThickness(1); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { beam.GetTopFlangeWidth(1); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { beam.CreateVoidShape(0); });
      }

      TEST_METHOD(MoreDepthThanTheFlangeHas)
      {
         BulbTeeSection section(DeckedTee());
         WBFL::System::ExpectThrow<XProgrammingError>([&] { section.RemoveSacrificialDepth(-1); });
         MultiWebSection tee{ WBFL::Geometry::MultiWeb{} };
         WBFL::System::ExpectThrow<XProgrammingError>([&] { tee.RemoveSacrificialDepth(1000); });
      }

      TEST_METHOD(SectionFromOutsideTheLibrary)
      {
         std::unique_ptr<GirderSection> section = LopsidedTee().CreateClone();
         section->Offset(100, 0);
         section->Rotate({ 100, 0 }, PI_OVER_2);
         AreEqual({ 70, 0 }, section->GetWorkPoint()); // 30 up the centerline, not at the highest point
         Assert::AreEqual(6.0, section->GetShearWidth());
         Assert::AreEqual(5.0, section->GetMatingSurfaceLocation(0, true));

         const auto* asymmetric = dynamic_cast<const AsymmetricSection*>(section.get());
         Assert::IsNotNull(asymmetric);
         Assert::AreEqual(32.0, asymmetric->GetHeights().Max);
         Assert::IsNull(dynamic_cast<const JointedSection*>(section.get()));
      }
   };
}
