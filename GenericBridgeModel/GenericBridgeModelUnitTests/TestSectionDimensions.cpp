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
#include <numbers>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   // Every answer of the girder sections, calculated by hand from the dimensions of the beams. Many of the beams have parts with
   // slopes of 3 to 4 and a length of 5, so the numbers are simple.
   TEST_CLASS(TestSectionDimensions)
   {
      static void Same(Float64 expected, Float64 actual)
      {
         Assert::AreEqual(expected, actual, 1e-9);
      }

      static void Same(const Point2d& expected, const Point2d& actual)
      {
         Same(expected.X(), actual.X());
         Same(expected.Y(), actual.Y());
      }

      static void Same(const LeftRight& expected, const LeftRight& actual)
      {
         Same(expected.Left, actual.Left);
         Same(expected.Right, actual.Right);
      }

      static void Same(const SplittingZone& expected, const SplittingZone& actual)
      {
         Same(expected.Dimension, actual.Dimension);
         Assert::IsTrue(expected.Direction == actual.Direction);
      }

      // elevation and width of each level
      static void Same(const std::vector<std::pair<Float64, Float64>>& expected, const std::vector<WebSection>& actual)
      {
         Assert::AreEqual(expected.size(), actual.size());
         for (size_t i = 0; i < expected.size(); i++)
         {
            Same(expected[i].first, actual[i].Elevation);
            Same(expected[i].second, actual[i].Width);
         }
      }

      struct Box { Float64 Left, Bottom, Right, Top; };
      static void Same(const std::vector<Box>& expected, const std::vector<WBFL::Geometry::Rect2d>& actual)
      {
         Assert::AreEqual(expected.size(), actual.size());
         for (size_t i = 0; i < expected.size(); i++)
         {
            Same(expected[i].Left, actual[i].Left());
            Same(expected[i].Bottom, actual[i].Bottom());
            Same(expected[i].Right, actual[i].Right());
            Same(expected[i].Top, actual[i].Top());
         }
      }

      static Float64 Area(const WBFL::Geometry::Shape& shape)
      {
         return shape.GetProperties().GetArea();
      }

      struct Flange { Float64 Location, Width, Thickness; };
      static void TopFlange(const Flange& expected, const GirderSection& section, FlangeIndexType flangeIdx = 0)
      {
         Same(expected.Location, section.GetTopFlangeLocation(flangeIdx));
         Same(expected.Width, section.GetTopFlangeWidth(flangeIdx));
         Same(expected.Thickness, section.GetTopFlangeThickness(flangeIdx));
      }

      static void BottomFlange(const Flange& expected, const GirderSection& section)
      {
         Assert::AreEqual(FlangeIndexType(1), section.GetBottomFlangeCount());
         Same(expected.Location, section.GetBottomFlangeLocation(0));
         Same(expected.Width, section.GetBottomFlangeWidth(0));
         Same(expected.Thickness, section.GetBottomFlangeThickness(0));
      }

      static void NoBottomFlange(const GirderSection& section)
      {
         Assert::AreEqual(FlangeIndexType(0), section.GetBottomFlangeCount());
         Refused([&] { section.GetBottomFlangeLocation(0); });
         Refused([&] { section.GetBottomFlangeWidth(0); });
         Refused([&] { section.GetBottomFlangeThickness(0); });
      }

      template <class Function> static void Refused(Function function)
      {
         WBFL::System::ExpectThrow<XProgrammingError>(function);
      }

      // a web of 6 thick, on the centerline
      static void OneWeb(const GirderSection& section)
      {
         Assert::AreEqual(WebIndexType(1), section.GetWebCount());
         Same(0.0, section.GetWebLocation(0));
         Same(6.0, section.GetWebThickness(0));
         Same(6.0, section.GetMinWebThickness());
         Same(0.0, section.GetWebSpacing(0));
         Same(0.0, section.GetExteriorWebDistance());
         Assert::AreEqual(FlangeIndexType(1), section.GetTopFlangeCount());
         Same(0.0, section.GetTopFlangeSpacing(0));
      }

      // two webs with the same distance to the centerline
      static void TwoWebs(Float64 location, Float64 thickness, const GirderSection& section)
      {
         Assert::AreEqual(WebIndexType(2), section.GetWebCount());
         Same(-location, section.GetWebLocation(0));
         Same(location, section.GetWebLocation(1));
         Same(thickness, section.GetWebThickness(0));
         Same(2 * location, section.GetWebSpacing(0));
         Same(location, section.GetExteriorWebDistance());
      }

      // 50 high, a web of 6. The top flange is 46 or 40 wide, with and without fillets.
      static WBFL::Geometry::PrecastBeam IBeam(bool fillets)
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(15); beam.SetW2(2); beam.SetW3(fillets ? 3 : 0); beam.SetW4(fillets ? 4 : 0); beam.SetW5(7);
         beam.SetD1(4); beam.SetD2(2); beam.SetD3(fillets ? 1 : 0); beam.SetD4(fillets ? 3 : 0); beam.SetD5(5); beam.SetD6(6);
         beam.SetHeight(50); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         return beam;
      }

      // 75 high. The sloped parts of the flanges are 20 wide and 15 deep, and 16 wide and 12 deep. They meet the web at an angle with a
      // tangent of 4/3, so the tangent of half the angle is 1/2: a fillet touches the web half its radius from the corner.
      static WBFL::Geometry::NUBeam NU()
      {
         WBFL::Geometry::NUBeam beam;
         beam.SetW1(46); beam.SetW2(38); beam.SetD1(3); beam.SetD2(15); beam.SetD3(40); beam.SetD4(12); beam.SetD5(5);
         beam.SetT(6); beam.SetR1(8); beam.SetR2(6); beam.SetR3(1); beam.SetR4(1); beam.SetC1(0);
         return beam;
      }

      // 75 high, with the same bottom flange. The top is 26 + 2(38 + 1) = 104 wide.
      static WBFL::Geometry::NUDeckedIBeam NUDecked()
      {
         WBFL::Geometry::NUDeckedIBeam beam;
         beam.SetW1(26); beam.SetW2(38); beam.SetW3(1); beam.SetW4(38); beam.SetH(75);
         beam.SetD1(2); beam.SetD2(6); beam.SetD3(9); beam.SetD4(3); beam.SetD5(17); beam.SetD6(5);
         beam.SetT(6); beam.SetR1(8); beam.SetR2(6); beam.SetC1(0);
         return beam;
      }

      // 75 high, with the same bottom flange. 26 + 2(38) = 102 wide at the bottom of the top flange.
      static WBFL::Geometry::PCIDeckedIBeam PCIDecked()
      {
         WBFL::Geometry::PCIDeckedIBeam beam;
         beam.SetW1(26); beam.SetW2(38); beam.SetW3(7.5); beam.SetW4(1); beam.SetW5(5); beam.SetW6(38); beam.SetH(75);
         beam.SetD1(8); beam.SetD2(1); beam.SetD3(0.5); beam.SetD4(0.5); beam.SetD5(1); beam.SetD6(9); beam.SetD7(3); beam.SetD8(17); beam.SetD9(5);
         beam.SetT(6); beam.SetR1(8); beam.SetR2(6); beam.SetR3(1); beam.SetC1(0);
         return beam;
      }

      // 50 high, 10 to the left and 20 to the right. n1 and n2 are the slopes left and right of the crown.
      static WBFL::Geometry::BulbTee DeckedTee(Float64 n1 = 0, Float64 n2 = 0)
      {
         WBFL::Geometry::BulbTee beam;
         beam.SetW1(2); beam.SetW2(2); beam.SetW3(5); beam.SetW4(2); beam.SetW5(10); beam.SetW6(20);
         beam.SetD1(5); beam.SetD2(2); beam.SetD3(2); beam.SetD4(6); beam.SetD5(3); beam.SetD6(2); beam.SetD7(30);
         beam.SetT1(6); beam.SetT2(6); beam.SetC1(0); beam.SetC2(10); beam.SetN1(n1); beam.SetN2(n2);
         return beam;
      }

      // 45 high. The outside of the webs goes from 25 at the bottom to 55 at 40 up: 30 to 40. A web is 8 thick, 10 measured horizontally.
      static WBFL::Geometry::UBeam U()
      {
         WBFL::Geometry::UBeam beam;
         beam.SetD1(45); beam.SetD2(6); beam.SetD3(4); beam.SetD4(4); beam.SetD5(1); beam.SetD6(5); beam.SetD7(3); beam.SetT(8);
         beam.SetW1(50); beam.SetW2(120); beam.SetW3(4); beam.SetW4(2); beam.SetW5(5);
         return beam;
      }

      // The same webs. Their inside is 22.5 from the centerline at 10 up and 37.5 at 30 up.
      static WBFL::Geometry::UBeam2 U2()
      {
         WBFL::Geometry::UBeam2 beam;
         beam.SetD1(45); beam.SetD2(6); beam.SetD3(4); beam.SetD4(1); beam.SetD5(4); beam.SetD6(15); beam.SetC1(0);
         beam.SetW1(50); beam.SetW2(120); beam.SetW3(4); beam.SetW4(1); beam.SetW5(4); beam.SetW6(19.5); beam.SetW7(3);
         return beam;
      }

      static WBFL::Geometry::MultiWeb Tee(WebIndexType nWebs)
      {
         WBFL::Geometry::MultiWeb beam;
         beam.SetD1(8); beam.SetD2(18); beam.SetW1(6); beam.SetW2(18); beam.SetT1(8); beam.SetT2(6); beam.SetWebCount(nWebs);
         return beam;
      }

      // Exterior webs of 1 + 6 + 1.5 at the top, interior webs of 2 + 8 + 2, with 12 between them
      static WBFL::Geometry::MultiWeb2 Tee2(WebIndexType nWebs)
      {
         WBFL::Geometry::MultiWeb2 beam;
         beam.SetH1(24); beam.SetH2(3); beam.SetH3(6); beam.SetC1(1); beam.SetC2(1); beam.SetF1(3); beam.SetF2(2);
         beam.SetW1(6); beam.SetW2(12); beam.SetT1(1); beam.SetT2(6); beam.SetT3(1.5); beam.SetT4(2); beam.SetT5(8); beam.SetWebCount(nWebs);
         return beam;
      }

      // 35 high, webs of 5 with 30 between them, an exterior flange of 3 at the top and 4 at the bottom
      static WBFL::Geometry::BoxBeam BoxGirder()
      {
         WBFL::Geometry::BoxBeam beam;
         beam.SetW1(3); beam.SetW2(5); beam.SetW3(30); beam.SetW4(4); beam.SetF1(2); beam.SetF2(3); beam.SetC1(0);
         beam.SetH1(6); beam.SetH2(24); beam.SetH3(5); beam.SetH4(8); beam.SetH5(3); beam.SetH6(4); beam.SetH7(10);
         return beam;
      }

      // 23 high, 96 wide at the top and 60 at the bottom
      static WBFL::Geometry::DeckedSlabBeam DeckedSlab()
      {
         WBFL::Geometry::DeckedSlabBeam beam;
         beam.SetA(96); beam.SetB(18); beam.SetC(15); beam.SetF(2); beam.SetW(6); beam.SetTt(8); beam.SetTb(7);
         return beam;
      }

      // Voids of 10, 12 apart. With 4 of them, there is (54 - 3*12 - 10)/2 = 4 beside them.
      static WBFL::Geometry::VoidedSlab Slab(IndexType nVoids)
      {
         WBFL::Geometry::VoidedSlab beam;
         beam.SetHeight(20); beam.SetWidth(54); beam.SetVoidDiameter(10); beam.SetVoidSpacing(12); beam.SetVoidCount(nVoids);
         return beam;
      }

      // With 5 voids, their centers are at 0, 12 and 12 + 13 = 25. The last one is 36 - 25 - 4 = 7 from the edge, 6 without the shear key.
      static WBFL::Geometry::VoidedSlab2 Slab2(IndexType nVoids)
      {
         WBFL::Geometry::VoidedSlab2 beam;
         beam.SetHeight(24); beam.SetWidth(72); beam.SetVoidCount(nVoids); beam.SetC1(1); beam.SetC2(3); beam.SetC3(4);
         beam.SetExteriorVoidDiameter(8); beam.SetExteriorVoidSpacing(13); beam.SetExteriorVoidElevation(11);
         beam.SetInteriorVoidDiameter(10); beam.SetInteriorVoidSpacing(12); beam.SetInteriorVoidElevation(12);
         return beam;
      }

   public:
      TEST_METHOD(IBeamDimensions)
      {
         FlangedGirderSection section(IBeam(true));
         OneWeb(section);
         Same(50.0, section.GetOverallHeight());
         Same({ 23, 23 }, section.GetTopWidth());
         Same({ 14, 14 }, section.GetBottomWidth());
         Same(4.0, section.GetMinTopFlangeThickness());
         Same(6.0, section.GetMinBottomFlangeThickness());
         TopFlange({ 0, 46, 4 }, section);
         BottomFlange({ 0, 28, 11 }, section);
         Same({ { -3, -50, 3, -36 } }, section.GetWebWidthProjectionsForDebonding());
         Same(SplittingZone{ 50, SplittingDirection::Vertical }, section.GetSplittingZone());
         Same(6.0, section.GetWebWidth().Top);
         Same(6.0, section.GetWebWidth().Bottom);
         Same(6.0, section.GetEffectiveWebThickness());
      }

      TEST_METHOD(WebSectionsOfAnIBeamWithoutFillets)
      {
         Same({ { -4, 40 }, { -6, 6 }, { -39, 6 }, { -44, 20 } }, FlangedGirderSection(IBeam(false)).GetWebSections());
      }

      TEST_METHOD(WebPlaneOfAVerticalWeb)
      {
         const auto plane = MultiWebSection(Tee(3)).GetWebPlane(2);
         Same(26.0, plane.GetX(0, 0));
         Same(26.0, plane.GetX(-30, 50));
      }

      TEST_METHOD(NUGirderDimensions)
      {
         NUGirderSection section(NU());
         OneWeb(section);
         Same(75.0, section.GetNominalHeight());
         TopFlange({ 0, 46, 3 }, section);
         BottomFlange({ 0, 38, 17 }, section);
         Same({ { -22, 6 }, { -55, 6 } }, section.GetWebSections());
         Same({ { -3, -75, 3, -55 } }, section.GetWebWidthProjectionsForDebonding());
         Same(6.0, section.GetWebWidth().Top);
      }

      // The web covers part of the fillets, 3 x 1 at the top and 4 x 3 at the bottom. What is left keeps its angle.
      TEST_METHOD(WebAsWideAsPartOfTheFillets)
      {
         FlangedGirderSection section(IBeam(true));
         section.WidenWeb({ 9, 10 });
         Same(9.0, section.GetWebWidth().Top);
         Same(10.0, section.GetWebWidth().Bottom);
         Same(46.0, section.GetTopFlangeWidth(0));
         Same(28.0, section.GetBottomFlangeWidth(0));
         Same({ { -6, 12 }, { -6.5, 9 }, { -37.5, 10 }, { -39, 14 } }, section.GetWebSections());
      }

      // The web covers the fillets, and half of the slope of 2 x 2 above the top one. The web still starts at the same depth.
      TEST_METHOD(WebAsWideAsPartOfTheSlopes)
      {
         FlangedGirderSection section(IBeam(true));
         section.WidenWeb({ 14, 6 });
         Same(46.0, section.GetTopFlangeWidth(0));
         Same({ { -5, 14 }, { -7, 14 }, { -36, 6 }, { -39, 14 } }, section.GetWebSections());
      }

      TEST_METHOD(NUGirderChanges)
      {
         NUGirderSection section(NU());
         section.SetDepths(85, 7);
         Same(85.0, section.GetNominalHeight());
         Same(7.0, section.GetMinBottomFlangeThickness());
         section.SetDepths(75, 0); // the bottom flange stays as it is
         Same(38.0, section.GetBeam().GetD3());
         WBFL::System::ExpectThrow<XGenericBridge>([&] { section.SetDepths(36, 0); });

         const auto before = Area(section.GetShape());
         section.WidenWeb({ 5, 5 }); // the web has this width already
         Same(before, Area(section.GetShape()));
         section.WidenWeb({ 10, 10 });
         Same(10.0, section.GetWebThickness(0));
         Assert::IsTrue(before < Area(section.GetShape()));
      }

      TEST_METHOD(SectionWithoutVoidsIsSolid)
      {
         FlangedGirderSection section(IBeam(true));
         Assert::AreEqual(IndexType(0), section.GetVoidCount());
         Same(Area(section.GetShape()), Area(*section.CreateSolidShape()));
      }

      TEST_METHOD(BulbTeeDimensions)
      {
         BulbTeeSection section(DeckedTee());
         OneWeb(section);
         Same({ 10, 20 }, section.GetTopWidth());
         BottomFlange({ -5, 20, 9 }, section); // the location is that of the top flange, as in the COM library. Kept until it is decided what it should be.
         Same({ { -7, 10 }, { -9, 6 }, { -39, 6 }, { -41, 10 } }, section.GetWebSections());
         Same({ { -3, -50, 3, -39 } }, section.GetWebWidthProjectionsForDebonding());
         Same(0.0, section.GetMatingSurfaceLocation(0, true));
         Same(10.0, section.GetCrownLocation());
      }

      TEST_METHOD(BulbTeeWithASlopedTop)
      {
         BulbTeeSection section(DeckedTee(0.1, 0.2));
         const auto heights = section.GetHeights();
         Same(section.GetNominalHeight(), heights.Centerline);
         Same(section.GetOverallHeight(), heights.Max);
         Same(section.GetMaxHeight(), heights.Max);
         Same(section.GetCenterlineHeight(), heights.Centerline);
         Same(50.0, heights.Min); // the dimensions give the height at the left edge
         Same(51.0, heights.Centerline);
         Same(55.0, heights.Max);
         Same({ 0.1, 0.2 }, section.GetCrownSlopes());

         // the crown is on the centerline, 10 from the left edge
         const auto top = section.GetTopStressPoints();
         Assert::AreEqual(size_t(3), top.size());
         Same({ -10, 50 }, top[0]);
         Same({ 0, 51 }, top[1]);
         Same({ 20, 55 }, top[2]);
         Same({ 0, 51 }, section.GetTopFlangePoints().Center);

         const auto bottom = section.GetBottomStressPoints();
         Same({ -10, 0 }, bottom.front());
         Same({ 10, 0 }, bottom.back());
         Same({ 0, 0 }, section.GetBottomCenterPoint());
         Assert::IsFalse(section.IgnoreBiaxialBending());
      }

      // The top falls from the crown to both edges. The dimensions give the height at the lowest edge, here the right one.
      TEST_METHOD(BulbTeeWithACrownedTop)
      {
         BulbTeeSection section(DeckedTee(0.1, -0.2));
         const auto heights = section.GetHeights();
         Same(50.0, heights.Min);
         Same(54.0, heights.Centerline);
         Same(54.0, heights.Max);
         const auto top = section.GetTopStressPoints();
         Assert::AreEqual(size_t(3), top.size());
         Same({ -10, 53 }, top[0]);
         Same({ 0, 54 }, top[1]);
         Same({ 20, 50 }, top[2]);
      }

      TEST_METHOD(JointsTurnWithTheSection)
      {
         BulbTeeSection section(DeckedTee());
         auto joint = std::make_shared<WBFL::Geometry::Polygon>();
         joint->AddPoints({ { -12, 50 }, { -12, 45 }, { -10, 45 }, { -10, 50 } });
         section.SetJoints(joint, nullptr);
         section.Rotate({ 0, 0 }, PI_OVER_2);
         Same({ -50, -12 }, section.GetLeftJoint()->GetPoint(0));
      }

      TEST_METHOD(NUDeckedBulbTeeDimensions)
      {
         NUDeckedBulbTeeSection section(NUDecked());
         OneWeb(section);
         Same({ 52, 52 }, section.GetTopWidth());
         Same({ 52, 52 }, section.GetOverhangs());
         Same(52.0, section.GetCrownLocation());
         Same({ 0, 0 }, section.GetCrownSlopes());
         Same(75.0, section.GetMaxHeight());
         Same(75.0, section.GetCenterlineHeight());
         Same({ 0, 0 }, section.GetBottomCenterPoint());
         Same({ 0, 75 }, section.GetWorkPoint());
         TopFlange({ 0, 104, 2 }, section);
         BottomFlange({ 0, 38, 17 }, section);
         Same({ { -17, 6 }, { -55, 6 } }, section.GetWebSections());
         Same({ { -3, -75, 3, -55 } }, section.GetWebWidthProjectionsForDebonding());
         Same({ -52, 75 }, section.GetTopFlangePoints().LeftTop);
         Same({ 19, 0 }, section.GetBottomFlangePoints().RightBottom);
      }

      TEST_METHOD(PCIDeckedBulbTeeDimensions)
      {
         PCIDeckedBulbTeeSection section(PCIDecked());
         OneWeb(section);
         Same({ 51, 51 }, section.GetTopWidth());
         Same({ 0, 75 }, section.GetWorkPoint());
         // The width is that between the keyways, 5 in from each edge, as in the COM library. Kept until it is decided what it should be.
         TopFlange({ 0, 92, 3 }, section);
         BottomFlange({ 0, 38, 17 }, section);
         Same({ { -17, 6 }, { -55, 6 } }, section.GetWebSections());
         Same({ { -3, -75, 3, -55 } }, section.GetWebWidthProjectionsForDebonding());
         Same({ -47, 75 }, section.GetTopFlangePoints().LeftTop);
         Same({ -19, 0 }, section.GetBottomFlangePoints().LeftBottom);
      }

      // The girder keeps its height, as in the COM library. Kept until it is decided what it should be.
      TEST_METHOD(DeckedBulbTeesWearDown)
      {
         NUDeckedBulbTeeSection nu(NUDecked());
         Assert::IsTrue(nu.RemoveSacrificialDepth(0.5));
         Same(1.5, nu.GetMinTopFlangeThickness());

         PCIDeckedBulbTeeSection pci(PCIDecked());
         Assert::IsTrue(pci.RemoveSacrificialDepth(0.5));
         Same(7.5, pci.GetBeam().GetD1());
         Same(0.5, pci.GetBeam().GetD2());
      }

      TEST_METHOD(UGirderDimensions)
      {
         UGirderSection section(U());
         TwoWebs(53.75, 10, section); // outside of the web at the top: 25 + 45(3/4)
         Same(45.0, section.GetNominalHeight());
         Same({ 60, 60 }, section.GetTopWidth());
         Same({ 25, 25 }, section.GetBottomWidth());
         Assert::AreEqual(FlangeIndexType(2), section.GetTopFlangeCount());
         TopFlange({ -50.375, 19.25, 4 }, section); // 2 + 8(3/4) inside of the web, 5 - 5(3/4) outside
         Same(50.375, section.GetTopFlangeLocation(1));
         Same(107.5, section.GetTopFlangeSpacing(0));
         BottomFlange({ 0, 50, 6 }, section);
         Same({ { -8, 20 }, { -35, 20 } }, section.GetWebSections());
         Same({ { -25, -45, -15, -37 }, { 15, -45, 25, -37 } }, section.GetWebWidthProjectionsForDebonding());
      }

      TEST_METHOD(WebPlaneOfASlopedWeb)
      {
         const auto plane = UGirderSection(U()).GetWebPlane(0);
         Same(-53.75, plane.GetX(0, 0));
         Same(-20.0, plane.GetX(-45, 10));
      }

      // The slope of the web is infinite. The COM section has an infinite thickness here.
      TEST_METHOD(UGirderWithVerticalWebs)
      {
         auto beam = U();
         beam.SetW2(60); // 25 + 5 from the centerline
         TwoWebs(21, 8, UGirderSection(beam));
      }

      TEST_METHOD(SplittingZoneOfUGirders)
      {
         auto beam = U();
         Same(SplittingZone{ 45, SplittingDirection::Vertical }, UGirderSection(beam).GetSplittingZone());
         beam.SetD1(60);
         Same(SplittingZone{ 50, SplittingDirection::Horizontal }, UGirderSection(beam).GetSplittingZone());
      }

      TEST_METHOD(UGirderWearsDown)
      {
         UGirderSection section(U());
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(3.0, section.GetBeam().GetD4());
         Refused([&] { section.RemoveSacrificialDepth(3); });
      }

      TEST_METHOD(SecondUGirderDimensions)
      {
         UGirderSection2 section(U2());
         TwoWebs(53.75, 10, section);
         TopFlange({ -50.25, 19.5, 4 }, section);
         BottomFlange({ 0, 50, 6 }, section);
         Same({ { -25, -45, -15, -37 }, { 15, -45, 25, -37 } }, section.GetWebWidthProjectionsForDebonding());
      }

      TEST_METHOD(WebSectionsOfTheSecondUGirder)
      {
         // The inside of the web changes at 15 down. The flange ends at 5 down: the outside face is 55 from the centerline there and
         // the inside face 39.5, so each web is 15.5
         auto beam = U2();
         Same({ { -5, 31 }, { -15, 20 }, { -35, 20 } }, UGirderSection2(beam).GetWebSections());

         // the inside of the web doesn't change below the flange. It is 14.25 from the centerline at 10 up: 32.5 - 14.25 = 18.25 thick
         beam.SetD6(4);
         Same({ { -5, 36.5 }, { -35, 36.5 } }, UGirderSection2(beam).GetWebSections());
      }

      TEST_METHOD(SecondUGirderWearsDown)
      {
         UGirderSection2 section(U2());
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(44.0, section.GetNominalHeight());
         Same(3.0, section.GetMinTopFlangeThickness());
      }

      TEST_METHOD(FilledUGirder)
      {
         UGirderSection2 section(U2());
         section.Fill();
         // from the bottom: a trapezoid 50 to 110 wide and 40 high, one of 110 to 118 and 1 high, and one of 118 to 120 and 4 high
         Same(80 * 40 + 114 + 119 * 4, Area(section.GetShape()));
      }

      TEST_METHOD(MultiWebDimensions)
      {
         MultiWebSection section(Tee(3));
         Same(26.0, section.GetNominalHeight());
         Assert::AreEqual(WebIndexType(3), section.GetWebCount());
         Same(-26.0, section.GetWebLocation(0));
         Same(0.0, section.GetWebLocation(1));
         Same(6.0, section.GetWebThickness(1));
         Same(26.0, section.GetWebSpacing(1));
         Same(26.0, section.GetExteriorWebDistance());
         Same({ 36, 36 }, section.GetTopWidth());
         Same({ 29, 29 }, section.GetBottomWidth());
         Same(0.0, section.GetMinBottomFlangeThickness());
         Assert::AreEqual(FlangeIndexType(1), section.GetTopFlangeCount());
         Same(0.0, section.GetTopFlangeSpacing(0));
         TopFlange({ 0, 72, 8 }, section);
         NoBottomFlange(section);
         Same({ { -8, 24 } }, section.GetWebSections());
         Assert::IsTrue(section.GetWebWidthProjectionsForDebonding().empty());
         Same(SplittingZone{ 26, SplittingDirection::Vertical }, section.GetSplittingZone());
      }

      TEST_METHOD(MultiWebWearsDown)
      {
         MultiWebSection section(Tee(3));
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(25.0, section.GetNominalHeight());

         MultiWebSection2 section2(Tee2(4));
         Assert::IsTrue(section2.RemoveSacrificialDepth(1));
         Same(32.0, section2.GetNominalHeight());
         Refused([&] { section2.RemoveSacrificialDepth(5); });
      }

      TEST_METHOD(SingleTeeHasNoWebSpacing)
      {
         Same(0.0, MultiWebSection(Tee(1)).GetWebSpacing(0));
         Same(0.0, MultiWebSection(Tee(1)).GetExteriorWebDistance());
      }

      TEST_METHOD(SecondMultiWebDimensions)
      {
         MultiWebSection2 section(Tee2(4));
         Same({ 44.5, 44.5 }, section.GetTopWidth()); // 2(6 + 8.5 + 12) + 3(12)
         Same({ 37.5, 37.5 }, section.GetBottomWidth());
         Same(6.0, section.GetMinTopFlangeThickness());
         Same(-34.5, section.GetWebLocation(0));
         Same(-12.0, section.GetWebLocation(1));
         Same(12.0, section.GetWebLocation(2));
         Same(7.25, section.GetWebThickness(0));
         Same(10.0, section.GetWebThickness(1));
         Same(7.25, section.GetMinWebThickness());
         Same(34.5, section.GetShearWidth());
         Same(22.5, section.GetWebSpacing(0));
         Same(24.0, section.GetWebSpacing(1));
         Same(34.5, section.GetExteriorWebDistance());
         Same({ { -9, 57 }, { -12, 41 } }, section.GetWebSections());
      }

      TEST_METHOD(WebSectionsOfADoubleTee)
      {
         Same({ { -9, 29 }, { -12, 17 } }, MultiWebSection2(Tee2(2)).GetWebSections());
      }

      TEST_METHOD(WebSpacingOfADoubleTee)
      {
         MultiWebSection2 section(Tee2(2));
         Same(10.5, section.GetWebLocation(1));
         Same(21.0, section.GetWebSpacing(0));
         Same(10.5, section.GetExteriorWebDistance());
      }

      TEST_METHOD(BoxBeamDimensions)
      {
         BoxBeamSection section(BoxGirder());
         TwoWebs(17.5, 5, section);
         Same(35.0, section.GetNominalHeight());
         Same({ 23, 23 }, section.GetTopWidth());
         Same({ 24, 24 }, section.GetBottomWidth());
         Same(10.0, section.GetShearWidth());
         Same(40.0, section.GetEffectiveWebThickness());
         Assert::AreEqual(FlangeIndexType(1), section.GetTopFlangeCount());
         Same(0.0, section.GetTopFlangeSpacing(0));
         TopFlange({ 0, 46, 6 }, section);
         BottomFlange({ 0, 48, 5 }, section);
         Same({ { -20, -35, -15, -28.5 }, { 15, -35, 20, -28.5 } }, section.GetWebWidthProjectionsForDebonding());
      }

      TEST_METHOD(WebSectionsOfABoxBeam)
      {
         Same({ { -6, 20 }, { -8, 16 }, { -11, 10 }, { -21, 10 }, { -25, 18 }, { -27, 18 }, { -30, 24 } }, BoxBeamSection(BoxGirder()).GetWebSections());
      }

      TEST_METHOD(BoxBeamWithATaperedFlangeBesideTheBottomSlab)
      {
         // The bottom flange is 4 wide up to 3, and tapers to nothing at 7. At the top of the slab, 5 up, it is 2 wide.
         auto beam = BoxGirder();
         beam.SetH7(3); beam.SetH6(4);
         const BoxBeamSection section(beam);
         const auto sections = section.GetWebSections();
         const auto slab = std::find_if(sections.begin(), sections.end(), [](const auto& s) { return IsEqual(s.Elevation, 5.0 - 35.0); });
         Assert::IsTrue(slab != sections.end());
         Same(2 * (5.0 + 3 + 2), slab->Width); // web, fillet and flange

         // The outline agrees: in the 1 above the slab, each web loses 1 of the fillet and 1 of the flange, half of it on average
         const auto slice = section.GetShape().CreateClippedShape(WBFL::Geometry::Rect2d(-100, 5, 100, 6));
         Assert::AreEqual(slab->Width - 2, Area(*slice), 1e-6);
      }

      // The exterior flange is as high as the web, and becomes part of it
      TEST_METHOD(BoxBeamWithASmallShearKey)
      {
         auto beam = BoxGirder();
         beam.SetW1(1); beam.SetW4(1);
         beam.SetH4(4); beam.SetH7(28); beam.SetH5(1); beam.SetH6(1);
         Same(6.0, BoxBeamSection(beam).GetWebThickness(0));
         Same(12.0, BoxBeamSection(beam).GetShearWidth());
         beam.SetH4(28); beam.SetH7(4);
         Same(6.0, BoxBeamSection(beam).GetWebThickness(1));
      }

      TEST_METHOD(SplittingZoneOfBoxBeams)
      {
         auto beam = BoxGirder();
         Same(SplittingZone{ 35, SplittingDirection::Vertical }, BoxBeamSection(beam).GetSplittingZone());
         beam.SetH2(40);
         Same(SplittingZone{ 40, SplittingDirection::Horizontal }, BoxBeamSection(beam).GetSplittingZone());
      }

      TEST_METHOD(BoxBeamWearsDown)
      {
         BoxBeamSection section(BoxGirder());
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(34.0, section.GetNominalHeight());
         Same(7.0, section.GetBeam().GetH4());
      }

      TEST_METHOD(CornersOfABoxBeam)
      {
         BoxBeamSection section(BoxGirder());
         Same(35.0, section.GetHeights().Min);
         Same(35.0, section.GetHeights().Max);
         Same({ -23, 35 }, section.GetTopStressPoints().front());
         Same({ 23, 35 }, section.GetTopStressPoints().back());
         Same({ -24, 0 }, section.GetBottomStressPoints().front());
         Same({ 24, 0 }, section.GetBottomStressPoints().back());
      }

      TEST_METHOD(VoidOfABoxBeam)
      {
         BoxBeamSection section(BoxGirder());
         Assert::AreEqual(IndexType(1), section.GetVoidCount());
         const auto voidArea = 30.0 * 24 - 2 * 2 - 3 * 3; // less the fillets
         Same(voidArea, Area(*section.CreateVoidShape(0)));
         const auto solidArea = Area(*section.CreateSolidShape());
         Same(solidArea - voidArea, Area(section.GetShape()));
         section.Fill();
         Assert::AreEqual(IndexType(0), section.GetVoidCount());
         Same(solidArea, Area(section.GetShape()));
      }

      TEST_METHOD(DeckedSlabBeamDimensions)
      {
         DeckedSlabBeamSection section(DeckedSlab());
         TwoWebs(27, 6, section);
         Same(23.0, section.GetNominalHeight());
         Same({ 48, 48 }, section.GetTopWidth());
         Same({ 30, 30 }, section.GetBottomWidth());
         Same(0.0, section.GetMinBottomFlangeThickness());
         TopFlange({ 0, 96, 8 }, section);
         BottomFlange({ 0, 60, 7 }, section);
         Same({ { -8, 12 }, { -16, 12 } }, section.GetWebSections());
         Same({ { -30, -23, -24, -16 }, { 24, -23, 30, -16 } }, section.GetWebWidthProjectionsForDebonding());
         Same(SplittingZone{ 60, SplittingDirection::Horizontal }, section.GetSplittingZone());
      }

      TEST_METHOD(VoidOfADeckedSlabBeam)
      {
         DeckedSlabBeamSection section(DeckedSlab());
         Assert::AreEqual(IndexType(1), section.GetVoidCount());
         const auto solidArea = Area(*section.CreateSolidShape());
         Same(solidArea - Area(*section.CreateVoidShape(0)), Area(section.GetShape()));
         section.Fill();
         Same(solidArea, Area(section.GetShape()));
      }

      TEST_METHOD(DeckedSlabBeamWearsDown)
      {
         DeckedSlabBeamSection section(DeckedSlab());
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(22.0, section.GetNominalHeight());
      }

      TEST_METHOD(VoidedSlabDimensions)
      {
         VoidedSlabSection section(Slab(4));
         Same(20.0, section.GetNominalHeight());
         Same({ 27, 27 }, section.GetBottomWidth());
         Same(5.0, section.GetMinTopFlangeThickness());
         Same(5.0, section.GetMinBottomFlangeThickness());
         Same(-25.0, section.GetWebLocation(0));
         Same(-12.0, section.GetWebLocation(1));
         Same(0.0, section.GetWebLocation(2));
         Same(25.0, section.GetWebLocation(4));
         Same(4.0, section.GetWebThickness(0));
         Same(2.0, section.GetWebThickness(1));
         Same(2.0, section.GetMinWebThickness());
         Same(14.0, section.GetShearWidth());
         Same({ { -5, 54 }, { -15, 54 } }, section.GetWebSections());
         Same({ { -27, -20, -23, -15 }, { -13, -20, -11, -15 }, { -1, -20, 1, -15 }, { 11, -20, 13, -15 }, { 23, -20, 27, -15 } },
            section.GetWebWidthProjectionsForDebonding());
         Same(SplittingZone{ 54, SplittingDirection::Horizontal }, section.GetSplittingZone());
         Assert::AreEqual(MatingSurfaceIndexType(1), section.GetMatingSurfaceCount());
         Same(0.0, section.GetMatingSurfaceLocation(0, true));
         Same(54.0, section.GetMatingSurfaceWidth(0, true));
      }

      // The exterior webs are wider than the others, so they are farther away than the voids are from each other
      TEST_METHOD(WebSpacingOfVoidedSlabs)
      {
         VoidedSlabSection section(Slab(4));
         Same(13.0, section.GetWebSpacing(0));
         Same(12.0, section.GetWebSpacing(1));
         Same(25.0, section.GetExteriorWebDistance());

         VoidedSlabSection2 section2(Slab2(5));
         Same(13.5, section2.GetWebSpacing(0));
         Same(12.0, section2.GetWebSpacing(2));
         Same(13.5, section2.GetWebSpacing(4));
         Same(32.5, section2.GetExteriorWebDistance());
      }

      TEST_METHOD(SlabsHaveNoFlanges)
      {
         VoidedSlabSection section(Slab(4));
         Assert::AreEqual(FlangeIndexType(0), section.GetTopFlangeCount());
         Refused([&] { section.GetTopFlangeLocation(0); });
         Refused([&] { section.GetTopFlangeWidth(0); });
         Refused([&] { section.GetTopFlangeThickness(0); });
         Refused([&] { section.GetTopFlangeSpacing(0); });
         NoBottomFlange(section);
      }

      TEST_METHOD(VoidsOfASlab)
      {
         VoidedSlabSection section(Slab(4));
         Assert::AreEqual(1080.0, Area(*section.CreateSolidShape()), 1e-6);
         const auto voidArea = Area(*section.CreateVoidShape(0));
         Assert::AreEqual(25 * std::numbers::pi, voidArea, 0.5);
         Assert::AreEqual(1080 - 4 * voidArea, Area(section.GetShape()), 1e-6);
         section.Fill();
         Assert::AreEqual(IndexType(0), section.GetVoidCount());
      }

      TEST_METHOD(SolidSlabDimensions)
      {
         for (const auto& section : { std::shared_ptr<GirderSection>(std::make_shared<VoidedSlabSection>(Slab(0))), std::shared_ptr<GirderSection>(std::make_shared<VoidedSlabSection2>(Slab2(0))) })
         {
            const auto width = section->GetTopWidth().Total();
            Same(width, section->GetWebThickness(0));
            Same(width, section->GetMinWebThickness());
            Same(width, section->GetShearWidth());
            Same(0.0, section->GetWebLocation(0));
            Same(0.0, section->GetWebSpacing(0));
            Same(0.0, section->GetExteriorWebDistance());
            Assert::IsTrue(section->GetWebSections().empty());
            Assert::IsTrue(section->GetWebWidthProjectionsForDebonding().empty());
         }
      }

      TEST_METHOD(SecondVoidedSlabDimensions)
      {
         VoidedSlabSection2 section(Slab2(5));
         Same(24.0, section.GetNominalHeight());
         Same(7.0, section.GetMinTopFlangeThickness());
         Same(7.0, section.GetMinBottomFlangeThickness());
         const std::vector<Float64> locations{ -32.5, -19, -6, 6, 19, 32.5 };
         for (WebIndexType i = 0; i < locations.size(); i++) Same(locations[i], section.GetWebLocation(i));
         Same(6.0, section.GetWebThickness(0));
         Same(2.0, section.GetWebThickness(2));
         Same(2.0, section.GetMinWebThickness());
         Same(20.0, section.GetShearWidth());
         Same({ { -7, 72 }, { -17, 72 } }, section.GetWebSections());
         // 7 high: the exterior and the interior voids both start 7 above the bottom
         Same({ { -36, -24, -29, -17 }, { -21, -24, -17, -17 }, { -7, -24, -5, -17 }, { 5, -24, 7, -17 }, { 17, -24, 21, -17 }, { 29, -24, 36, -17 } },
            section.GetWebWidthProjectionsForDebonding());
      }

      TEST_METHOD(SecondVoidedSlabWithFewVoids)
      {
         VoidedSlabSection2 one(Slab2(1));
         Same(31.0, one.GetWebThickness(0));
         Same(31.0, one.GetMinWebThickness());
         Same(22.0, VoidedSlabSection(Slab(1)).GetMinWebThickness());

         VoidedSlabSection2 two(Slab2(2));
         Same(24.5, two.GetWebThickness(0));
         Same(5.0, two.GetWebThickness(1));
         Same(0.0, two.GetWebLocation(1));
         Same({ { -36, -24, -10.5, -17 }, { -2.5, -24, 2.5, -17 }, { 10.5, -24, 36, -17 } }, two.GetWebWidthProjectionsForDebonding());

         VoidedSlabSection2 three(Slab2(3));
         Same(18.0, three.GetWebThickness(0));
         Same(4.0, three.GetWebThickness(1));
      }

      TEST_METHOD(DebondingZonesEndAtTheLowestVoid)
      {
         auto Top = [](const WBFL::Geometry::VoidedSlab2& beam) { return VoidedSlabSection2(beam).GetWebWidthProjectionsForDebonding().front().Top(); };
         auto beam = Slab2(5);
         beam.SetInteriorVoidElevation(11); // 6 to 16
         Same(-18.0, Top(beam));
         beam.SetInteriorVoidElevation(14); // above the exterior voids, which start at 7
         Same(-17.0, Top(beam));

         // without interior voids, their dimensions don't count
         beam = Slab2(2);
         beam.SetInteriorVoidElevation(0);
         beam.SetInteriorVoidDiameter(0);
         Same(-17.0, Top(beam));
      }

      TEST_METHOD(SlabWithoutInteriorVoidsIgnoresTheirDimensions)
      {
         // the exterior voids are from 7 to 15, the slab is 24 high
         auto beam = Slab2(2);
         beam.SetInteriorVoidElevation(0);
         beam.SetInteriorVoidDiameter(0);
         Same(9.0, VoidedSlabSection2(beam).GetMinTopFlangeThickness());
         Same(7.0, VoidedSlabSection2(beam).GetMinBottomFlangeThickness());

         beam.SetInteriorVoidElevation(12);
         beam.SetInteriorVoidDiameter(20); // from 2 to 22
         Same(9.0, VoidedSlabSection2(beam).GetMinTopFlangeThickness());
         Same(7.0, VoidedSlabSection2(beam).GetMinBottomFlangeThickness());

         beam.SetVoidCount(3);
         Same(2.0, VoidedSlabSection2(beam).GetMinTopFlangeThickness());
         Same(2.0, VoidedSlabSection2(beam).GetMinBottomFlangeThickness());
      }

      TEST_METHOD(VoidsOfTheSecondSlab)
      {
         VoidedSlabSection2 section(Slab2(5));
         const auto solidArea = Area(*section.CreateSolidShape());
         Float64 voidArea = 0;
         for (IndexType i = 0; i < section.GetVoidCount(); i++) voidArea += Area(*section.CreateVoidShape(i));
         Assert::AreEqual((2 * 16 + 3 * 25) * std::numbers::pi, voidArea, 2.0);
         Assert::AreEqual(solidArea - voidArea, Area(section.GetShape()), 1e-6);
         section.Fill();
         Assert::AreEqual(solidArea, Area(section.GetShape()), 1e-6);
      }

      TEST_METHOD(SecondVoidedSlabWearsDown)
      {
         VoidedSlabSection2 section(Slab2(5));
         Assert::IsTrue(section.RemoveSacrificialDepth(1));
         Same(23.0, section.GetNominalHeight());
         Same(2.0, section.GetBeam().GetC2()); // the shear key starts at the same place
         Refused([&] { section.RemoveSacrificialDepth(23); });
      }

      TEST_METHOD(AssignedSectionIsACopy)
      {
         MultiWebSection section(Tee(3)), other(Tee(2));
         other.Offset(10, 0);
         section = other;
         section.Offset(5, 0);
         Same({ 15, 0 }, section.GetWorkPoint());
         Same({ 10, 0 }, other.GetWorkPoint());
         Assert::AreEqual(WebIndexType(2), section.GetWebCount());
         const auto& same = section;
         section = same;
         Same({ 15, 0 }, section.GetWorkPoint());
      }

      // The COM multi web section has it too high, by the height of the girder
      TEST_METHOD(WorkPointsTurnWithTheGirder)
      {
         const FlangedGirderSection i(IBeam(true));
         const NUGirderSection nu(NU());
         const BulbTeeSection tee(DeckedTee(0.1, 0.2));
         const NUDeckedBulbTeeSection nuDecked(NUDecked());
         const PCIDeckedBulbTeeSection pciDecked(PCIDecked());
         const UGirderSection u(U());
         const UGirderSection2 u2(U2());
         const MultiWebSection multiWeb(Tee(3));
         const MultiWebSection2 multiWeb2(Tee2(4));
         const BoxBeamSection box(BoxGirder());
         const DeckedSlabBeamSection deckedSlab(DeckedSlab());
         const VoidedSlabSection slab(Slab(4));
         const VoidedSlabSection2 slab2(Slab2(5));
         for (const GirderSection* original : std::initializer_list<const GirderSection*>{ &i, &nu, &tee, &nuDecked, &pciDecked, &u, &u2, &multiWeb, &multiWeb2, &box, &deckedSlab, &slab, &slab2 })
         {
            auto section = original->CreateClone();
            section->Offset(3, 4);
            const auto [x, y] = section->GetWorkPoint().GetLocation();
            Same(3.0, x);
            section->Rotate({ 1, 2 }, PI_OVER_2);
            Same({ 1 - (y - 2), 2 + (x - 1) }, section->GetWorkPoint());
         }
      }
   };
}
