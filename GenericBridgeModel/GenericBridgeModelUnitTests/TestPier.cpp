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
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   // A cross beam that isn't in the library, deepest at the first column. It shows what a program has to supply to add its own.
   class VCrossBeam : public CrossBeam
   {
   public:
      VCrossBeam(const Dimensions& dimensions, Float64 depth) : CrossBeam(dimensions), m_Depth(depth) {}

      Bottom CreateBottom(const std::vector<Point2d>& top, const ColumnLayout& columns) const override
      {
         const Float64 x = columns.GetLayout().GetOffset(0);
         const WBFL::Math::PiecewiseFunction topElevation(top);
         return { { GetLeftCorner(top), { x, topElevation.Evaluate(x) - m_Depth }, GetRightCorner(top) }, {} };
      }

   private:
      Float64 m_Depth;
   };

   // The pier of these tests, looking ahead on station. The deck slopes 0.1 down each way from the crown at the alignment.
   //
   //    curb line       alignment (Xp = 0)      curb line
   //    Xp = -20              |                 Xp = 20
   //          |-4-|---10---|--2...                         overhang 4, spaces 10 and 14, overhang 5
   //              0        1              2                columns; column 1 is the reference, 2 right of the alignment
   //
   // Upper cross beam 1 high and 3 wide, lower cross beam 3 high at the ends and 6 wide.
   // The bottom slopes down 2 more in the 3 next to the ends.
   TEST_CLASS(TestPier)
   {
      static CrossBeam::Dimensions Dimensions(const LeftRight& endTaper = { 0.0, 0.0 })
      {
         return { 1.0, 3.0, 6.0, { 3.0, 3.0 }, endTaper };
      }

      static ColumnLayout Columns(const Column& column = Column::FromHeight(20.0))
      {
         return ColumnLayout({ column, column, column }, TransverseLayout({ 10.0, 14.0 }, 1, 2.0), { 4.0, 5.0 });
      }

      static Pier CreatePier(const LeftRight& endTaper = { 0.0, 0.0 })
      {
         Pier pier;
         pier.SetCurbLineOffset({ -20.0, 20.0 });
         pier.SetDeck({ { -30.0, 97.0 }, { 0.0, 100.0 }, { 30.0, 97.0 } }, 0.5);
         pier.SetColumnLayout(Columns());
         pier.SetCrossBeam(std::make_shared<BasicCrossBeam>(Dimensions(endTaper), LeftRight{ 2.0, 2.0 }, LeftRight{ 3.0, 3.0 }));
         pier.SetBearingLines({ { 0.0, TransverseLayout({ 6.0, 8.0 }, 1, -1.0) } });
         return pier;
      }

      // Under a level deck at 100 and 0.5 thick, so the top of the lower cross beam is at 98.5. The cross beam is 30 long, centered on
      // the alignment, with columns at 5, 15 and 25.
      static Pier CreateLevelPier(std::shared_ptr<const CrossBeam> crossBeam)
      {
         Pier pier;
         pier.SetDeck({ { -30.0, 100.0 }, { 30.0, 100.0 } }, 0.5);
         const auto column = Column::FromHeight(20.0);
         pier.SetColumnLayout(ColumnLayout({ column, column, column }, TransverseLayout({ 10.0, 10.0 }, 1, 0.0), { 5.0, 5.0 }));
         pier.SetCrossBeam(crossBeam);
         return pier;
      }

      static CrossBeam::Dimensions LevelDimensions(Float64 endHeight)
      {
         return { 1.0, 3.0, 6.0, { endHeight, endHeight }, { 0.0, 0.0 } };
      }

      static void CheckDepths(const Pier& pier, const std::vector<std::pair<Float64, Float64>>& expected)
      {
         for (const auto& [Xxb, depth] : expected)
         {
            Assert::AreEqual(depth, pier.GetCrossBeamGeometry().GetDepth(Xxb, CrossBeamParts::Lower), 1.0e-9);
            Assert::AreEqual(depth + 1.0, pier.GetCrossBeamGeometry().GetDepth(Xxb, CrossBeamParts::All), 1.0e-9);
         }
      }

      static void CheckPoints(const std::vector<Point2d>& expected, const std::vector<Point2d>& points)
      {
         Assert::AreEqual(expected.size(), points.size());
         for (size_t i = 0; i < points.size(); i++)
         {
            Assert::AreEqual(expected[i].X(), points[i].X(), 1.0e-9);
            Assert::AreEqual(expected[i].Y(), points[i].Y(), 1.0e-9);
         }
      }

      static void ExpectMisfit(const Pier& pier, XGenericBridge::Reason reason)
      {
         try
         {
            pier.GetCrossBeamGeometry();
         }
         catch (const XGenericBridge& e)
         {
            Assert::IsTrue(e.GetReasonCode() == reason);
            Assert::IsFalse(e.GetReasonText().empty());
            return;
         }
         Assert::Fail(L"the cross beam should not fit");
      }

      static RebarRow::Bars Bars()
      {
         using MyRebar = WBFL::Materials::Rebar;
         RebarRow::Bars bars;
         bars.Rebar = std::make_shared<Rebar>(MyRebar(_T("#5"), MyRebar::Grade60, MyRebar::Type::A615, MyRebar::Size::bs5), 0);
         bars.Count = 3;
         bars.Spacing = 2.0;
         return bars;
      }

   public:
      TEST_METHOD(LayoutIsMeasuredFromTheReference)
      {
         const TransverseLayout layout({ 10.0, 14.0 }, 1, 2.0);
         Assert::IsTrue(layout.GetCount() == 3);
         Assert::AreEqual(14.0, layout.GetSpacing(1));
         Assert::AreEqual(24.0, layout.GetWidth());
         Assert::AreEqual(-8.0, layout.GetOffset(0));
         Assert::AreEqual(2.0, layout.GetOffset(1));
         Assert::AreEqual(16.0, layout.GetOffset(2));
         Assert::AreEqual(0.0, TransverseLayout().GetOffset(0)); // one item at the alignment
      }

      TEST_METHOD(BadLayoutsAreRefused)
      {
         ExpectThrow<XProgrammingError>([] { TransverseLayout({ 10.0, 0.0 }); });
         ExpectThrow<XProgrammingError>([] { TransverseLayout({ 10.0 }, 2); });
         ExpectThrow<XProgrammingError>([] { TransverseLayout({ 10.0 }).GetOffset(2); });
         ExpectThrow<XProgrammingError>([] { TransverseLayout({ 10.0 }).GetSpacing(1); });
         ExpectThrow<XProgrammingError>([] { Column::FromHeight(-1.0); });
         ExpectThrow<XProgrammingError>([] { ColumnLayout({ Column::FromHeight(1.0) }, TransverseLayout({ 10.0 }), { 1.0, 1.0 }); }); // two places, one column
         ExpectThrow<XProgrammingError>([] { ColumnLayout({ Column::FromHeight(1.0) }, TransverseLayout(), { -1.0, 1.0 }); });
      }

      TEST_METHOD(ColumnsHaveAHeightOrABaseElevation)
      {
         const auto byHeight = Column::FromHeight(20.0, 15.0);
         Assert::AreEqual(20.0, byHeight.GetHeight(95.0));
         Assert::AreEqual(75.0, byHeight.GetBaseElevation(95.0));
         Assert::AreEqual(25.0, byHeight.GetLength(95.0), 1.0e-9); // 15-20-25 triangle
         const auto byElevation = Column::FromBaseElevation(70.0);
         Assert::AreEqual(25.0, byElevation.GetHeight(95.0));
         Assert::AreEqual(70.0, byElevation.GetBaseElevation(95.0));
      }

      TEST_METHOD(CoordinatesConvertBothWays)
      {
         const auto pier = CreatePier();
         Assert::AreEqual(20.0, pier.ConvertPierToCurbLine(0.0), 1.0e-9);
         Assert::AreEqual(0.0, pier.ConvertCurbLineToPier(20.0), 1.0e-9);
         Assert::AreEqual(14.0, pier.ConvertPierToCrossBeam(2.0), 1.0e-9); // column 1
         Assert::AreEqual(2.0, pier.ConvertCrossBeamToPier(14.0), 1.0e-9);
      }

      // The COM pier remembered the distance between the curb line and the cross beam
      TEST_METHOD(CurbLineToCrossBeam_FollowsLaterChanges)
      {
         auto pier = CreatePier();
         const auto getDistance = [&] { return pier.ConvertPierToCrossBeam(pier.ConvertCurbLineToPier(0.0)); };
         Assert::AreEqual(-8.0, getDistance(), 1.0e-9); // the curb line is at -20 and the cross beam starts at -12

         pier.SetCurbLineOffset({ -25.0, 20.0 });
         Assert::AreEqual(-13.0, getDistance(), 1.0e-9);

         const auto column = Column::FromHeight(20.0);
         pier.SetColumnLayout(ColumnLayout({ column, column, column }, TransverseLayout({ 12.0, 14.0 }, 1, 2.0), { 4.0, 5.0 }));
         Assert::AreEqual(-11.0, getDistance(), 1.0e-9); // the first column moved 2 to the left
      }

      TEST_METHOD(LocationsAreFromTheBottomCornerOfATaperedEnd)
      {
         const auto pier = CreatePier({ 1.0, 2.0 });
         Assert::AreEqual(3.0, pier.GetColumnLocation(0), 1.0e-9);
         Assert::AreEqual(13.0, pier.GetColumnLocation(1), 1.0e-9);
         Assert::AreEqual(10.0, pier.GetBearingLocation(0, 1), 1.0e-9); // 3 left of column 1
         const auto& crossBeam = pier.GetCrossBeamGeometry();
         Assert::AreEqual(33.0, crossBeam.GetLength(CrossBeamSurface::LowerTop), 1.0e-9); // 4 + 10 + 14 + 5
         Assert::AreEqual(30.0, crossBeam.GetLength(CrossBeamSurface::Bottom), 1.0e-9);
      }

      TEST_METHOD(IntegralUpperCrossBeamContinuesTheTaper)
      {
         auto pier = CreatePier({ 1.5, 3.0 });
         Assert::AreEqual(33.0, pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Top), 1.0e-9);
         pier.SetType(PierType::Integral);
         Assert::AreEqual(33.0 + 0.5 + 1.0, pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Top), 1.0e-9); // 1 high, tapers 1.5 in 3 and 3 in 3
         Assert::AreEqual(33.0, pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::LowerTop), 1.0e-9);
      }

      TEST_METHOD(SkewLengthensThePlaneOfThePier)
      {
         auto pier = CreatePier();
         pier.SetSkewAngle(M_PI / 3);
         Assert::AreEqual(-20.0, pier.GetCurbLineOffset().Left);
         Assert::AreEqual(-40.0, pier.GetSkewedCurbLineOffset().Left, 1.0e-9); // 20/cos(60 deg)
         Assert::AreEqual(40.0, pier.ConvertPierToCurbLine(0.0), 1.0e-9);
      }

      TEST_METHOD(ElevationsFollowTheDeck)
      {
         const auto pier = CreatePier();
         Assert::AreEqual(98.0, pier.GetDeckElevation(-20.0), 1.0e-9);
         Assert::AreEqual(97.0, pier.GetDeckElevation(-50.0), 1.0e-9); // level past the ends of the profile
         Assert::AreEqual(98.4, pier.GetBearingElevation(0, 1), 1.0e-9); // deck 99.9, less the deck and the upper cross beam

         // Deck, less the deck's thickness (0.5) and the upper (1) and lower cross beam.
         // The slope's lower corner is 3 + 2 = 5 below the top at the end of the cross beam. The deck rises 0.3 from there to the
         // corner, so the lower cross beam is 5.3 deep at the corners (3 and 30 from the left end) and 5 at the crown (at 12).
         const double top[] = { 99.2 - 1.5 - (5.0 + 0.3 * 8 / 9), 99.8 - 1.5 - (5.0 + 0.3 * 2 / 18), 98.4 - 1.5 - (5.0 + 0.3 * 16 / 18) };
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            Assert::AreEqual(top[i], pier.GetTopOfColumnElevation(i), 1.0e-9);
            Assert::AreEqual(top[i] - 20.0, pier.GetBaseOfColumnElevation(i), 1.0e-9);
            Assert::AreEqual(20.0, pier.GetColumnHeight(i), 1.0e-9);
            Assert::AreEqual(20.0, pier.GetColumnLength(i), 1.0e-9);
         }
      }

      // COM remembered these after the first question
      TEST_METHOD(EveryAnswerFollowsAChange)
      {
         auto pier = CreatePier();
         Assert::AreEqual(14.0, pier.GetColumnLocation(1), 1.0e-9);
         const Float64 base = 70.0;
         pier.SetColumnLayout(Columns(Column::FromBaseElevation(base)));
         const Float64 height = pier.GetColumnHeight(1);

         pier.SetDeck({ { -30.0, 102.0 }, { 0.0, 105.0 }, { 30.0, 102.0 } }, 0.5); // up 5
         Assert::AreEqual(height + 5.0, pier.GetColumnHeight(1), 1.0e-9);

         pier.SetColumnLayout(ColumnLayout({ Column::FromHeight(20.0) }, TransverseLayout(), { 6.0, 6.0 }));
         Assert::AreEqual(6.0, pier.GetColumnLocation(0), 1.0e-9);
         Assert::AreEqual(12.0, pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Bottom), 1.0e-9);

         pier.SetCrossBeam(std::make_shared<BasicCrossBeam>(Dimensions()));
         Assert::AreEqual(3.0, pier.GetCrossBeamGeometry().GetDepth(6.0, CrossBeamParts::Lower), 1.0e-9);
      }

      TEST_METHOD(CopiesArePiersOfTheirOwn)
      {
         auto pier = CreatePier();
         const auto length = pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Bottom);
         auto copy = pier;
         copy.SetColumnLayout(ColumnLayout({ Column::FromHeight(20.0) }, TransverseLayout(), { 6.0, 6.0 }));
         Assert::AreEqual(12.0, copy.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Bottom), 1.0e-9);
         Assert::AreEqual(length, pier.GetCrossBeamGeometry().GetLength(CrossBeamSurface::Bottom), 1.0e-9);
      }

      TEST_METHOD(OnlyAnIntegralPierWorksTogether)
      {
         auto pier = CreatePier();
         for (auto type : { PierType::Continuous, PierType::Integral, PierType::Expansion })
         {
            pier.SetType(type);
            Assert::IsTrue(pier.GetStructuralParts(0) == CrossBeamParts::Lower);
            Assert::IsTrue((pier.GetStructuralParts(1) == CrossBeamParts::All) == (type == PierType::Integral));
         }
      }

      TEST_METHOD(Sections)
      {
         auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(LevelDimensions(4.0)));
         const auto lower = pier.GetCrossBeamGeometry().CreateSection(10.0, CrossBeamParts::Lower);
         Assert::AreEqual(24.0, lower->GetProperties().GetArea(), 1.0e-9); // 6 x 4
         Assert::AreEqual(96.5, lower->GetProperties().GetCentroid().Y(), 1.0e-9);
         const auto all = pier.GetCrossBeamGeometry().CreateSection(10.0, CrossBeamParts::All);
         Assert::AreEqual(27.0, all->GetProperties().GetArea(), 1.0e-9); // and 3 x 1
         Assert::AreEqual(99.5, all->GetBoundingBox().Top(), 1.0e-9);

         // the halves of the upper cross beam of an expansion pier are at the bearing lines
         pier.SetType(PierType::Expansion);
         pier.SetBearingLines({ { -2.0, TransverseLayout() }, { 1.0, TransverseLayout() } });
         const auto expansion = pier.GetCrossBeamGeometry().CreateSection(10.0, CrossBeamParts::All);
         Assert::AreEqual(27.0, expansion->GetProperties().GetArea(), 1.0e-9);
         Assert::AreEqual((-2.0 + 1.0) * 1.5 / 27.0, expansion->GetProperties().GetCentroid().X(), 1.0e-9);
      }

      TEST_METHOD(ProfileOfTheCrossBeam)
      {
         const auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(LevelDimensions(4.0)));
         Assert::AreEqual(120.0, pier.GetCrossBeamGeometry().CreateProfile(CrossBeamParts::Lower)->GetProperties().GetArea(), 1.0e-9); // 30 x 4
         Assert::AreEqual(150.0, pier.GetCrossBeamGeometry().CreateProfile(CrossBeamParts::All)->GetProperties().GetArea(), 1.0e-9);
      }

      TEST_METHOD(BottomDoesntBreakAboveATaper)
      {
         // the deck breaks 1 from the end, the end tapers 2
         auto dimensions = LevelDimensions(4.0);
         dimensions.EndTaper = { 2.0, 2.0 };
         auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(dimensions));
         pier.SetDeck({ { -30.0, 100.0 }, { -14.0, 100.0 }, { 0.0, 101.4 }, { 14.0, 100.0 }, { 30.0, 100.0 } }, 0.5);
         CheckPoints({ { -13.0, 94.5 }, { 0.0, 95.9 }, { 13.0, 94.5 } }, pier.GetCrossBeamGeometry().GetSurface(CrossBeamSurface::Bottom));
      }

      TEST_METHOD(OffsetSurfacesEndAtTheEnds)
      {
         // 1 above the bottom of a slope from 4 to 6 deep in 3: the sloped line runs to the end at 95.5
         const auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(LevelDimensions(4.0), LeftRight{ 2.0, 2.0 }, LeftRight{ 3.0, 3.0 }));
         CheckPoints({ { -15.0, 95.5 }, { -12.0, 93.5 }, { 12.0, 93.5 }, { 15.0, 95.5 } }, pier.GetCrossBeamGeometry().CreateOffsetSurface(CrossBeamSurface::Bottom, 1.0));

         // 5 below the top of the lower cross beam it runs into the slope halfway
         CheckPoints({ { -13.5, 93.5 }, { 13.5, 93.5 } }, pier.GetCrossBeamGeometry().CreateOffsetSurface(CrossBeamSurface::LowerTop, -5.0));

         // A line 2 below the top of a lower cross beam with ends that taper 2 in 4. It is cut off at the line from the bottom corner to the corner
         // of the upper cross beam, 2 in 5, also when the upper cross beam isn't tapered.
         auto dimensions = LevelDimensions(4.0);
         dimensions.EndTaper = { 2.0, 2.0 };
         const auto tapered = CreateLevelPier(std::make_shared<BasicCrossBeam>(dimensions));
         CheckPoints({ { -13.8, 96.5 }, { 13.8, 96.5 } }, tapered.GetCrossBeamGeometry().CreateOffsetSurface(CrossBeamSurface::LowerTop, -2.0));
      }

      TEST_METHOD(ScallopsRiseBetweenTheColumns)
      {
         const auto pier = CreateLevelPier(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), std::vector<Float64>(3, 4.0), std::vector<Float64>{ 6.5, 13.0, 13.0, 6.5 }));
         // 13 - 12 = 1 up in the middle of a bay of 10 (5-12-13), 6.5 - 6 = 0.5 in an overhang of 5 (2.5-6-6.5)
         CheckDepths(pier, { {0, 4}, {2.5, 3.5}, {5, 4}, {10, 3}, {15, 4}, {20, 3}, {25, 4}, {27.5, 3.5}, {30, 4} });
      }

      TEST_METHOD(ScallopsHaveToFit)
      {
         ExpectThrow<XProgrammingError>([] { ScallopedCrossBeam(LevelDimensions(4.0), { 4.0, 0.0 }, { 6.5, 6.5, 6.5 }); });
         ExpectThrow<XProgrammingError>([] { ScallopedCrossBeam(LevelDimensions(4.0), { 4.0, 4.0 }, { 6.5, -1.0, 6.5 }); });
         using Radii = std::vector<Float64>;
         const std::vector<Float64> depths(3, 4.0);
         ExpectMisfit(CreateLevelPier(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), std::vector<Float64>(2, 4.0), Radii(4, 13.0))), XGenericBridge::Reason::ScallopCount); // there are three columns
         ExpectMisfit(CreateLevelPier(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), depths, Radii(3, 13.0))), XGenericBridge::Reason::ScallopCount);
         ExpectMisfit(CreateLevelPier(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), depths, Radii{ 6.5, 4.0, 13.0, 6.5 })), XGenericBridge::Reason::CrossBeamArc); // 10 apart, diameter 8
         ExpectMisfit(CreateLevelPier(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), depths, Radii{ 6.5, 5.0, 13.0, 6.5 })), XGenericBridge::Reason::CrossBeamArc); // 5 up, through the top
      }

      TEST_METHOD(ScallopStartsAtAColumnAtTheEnd)
      {
         Pier pier;
         pier.SetDeck({ { 0.0, 100.0 } }, 0.5);
         const auto column = Column::FromHeight(20.0);
         pier.SetColumnLayout(ColumnLayout({ column, column }, TransverseLayout({ 10.0 }), { 0.0, 0.0 }));
         pier.SetCrossBeam(std::make_shared<ScallopedCrossBeam>(LevelDimensions(4.0), std::vector<Float64>(2, 4.0), std::vector<Float64>{ 1.0, 13.0, 1.0 }));
         CheckDepths(pier, { {0, 4}, {5, 3}, {10, 4} });
      }

      TEST_METHOD(PointsAreJoinedByStraightLinesOrArcs)
      {
         using Beam = PointDefinedCrossBeam;
         const std::vector<Beam::BottomPoint> points{ { 10.0, 4.0 }, { 20.0, 4.0 } };
         CheckDepths(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), points)), { {0, 2}, {5, 3}, {10, 4}, {15, 4}, {20, 4}, {25, 3}, {30, 2} });
         const std::vector<Beam::Line> upward{ {}, { Beam::LineType::ArcUpward, 13.0 }, {} };
         CheckDepths(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), points, upward)), { {5, 3}, {10, 4}, {15, 3}, {20, 4}, {25, 3} });
         const std::vector<Beam::Line> downward{ {}, { Beam::LineType::ArcDownward, 13.0 }, {} };
         CheckDepths(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), points, downward)), { {5, 3}, {10, 4}, {15, 5}, {20, 4}, {25, 3} });
      }

      TEST_METHOD(PointsHaveToFit)
      {
         using Beam = PointDefinedCrossBeam;
         ExpectThrow<XProgrammingError>([] { Beam(LevelDimensions(2.0), { { 10.0, 4.0 } }, { {} }); }); // needs two lines
         ExpectThrow<XProgrammingError>([] { Beam(LevelDimensions(2.0), {}, { { Beam::LineType::ArcUpward, 0.0 } }); });
         ExpectMisfit(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), std::vector<Beam::BottomPoint>{ { 20.0, 4.0 }, { 10.0, 4.0 } })), XGenericBridge::Reason::CrossBeamPoints);
         ExpectMisfit(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), std::vector<Beam::BottomPoint>{ { 31.0, 4.0 } })), XGenericBridge::Reason::CrossBeamPoints); // past the end
         const std::vector<Beam::BottomPoint> points{ { 10.0, 0.5 }, { 20.0, 0.5 } };
         for (Float64 radius : { 4.0, 13.0 }) // 10 apart, diameter 8; and 1 up, through the top
            ExpectMisfit(CreateLevelPier(std::make_shared<Beam>(LevelDimensions(2.0), points, std::vector<Beam::Line>{ {}, { Beam::LineType::ArcUpward, radius }, {} })), XGenericBridge::Reason::CrossBeamArc);
      }

      TEST_METHOD(ProgramsCanAddACrossBeam)
      {
         CheckDepths(CreateLevelPier(std::make_shared<VCrossBeam>(LevelDimensions(2.0), 7.0)), { {0, 2}, {5, 7}, {30, 2} });
      }

      TEST_METHOD(BadCrossBeamsAreRefused)
      {
         ExpectThrow<XProgrammingError>([] { BasicCrossBeam({ -1.0, 3.0, 6.0, { 3.0, 3.0 }, { 0.0, 0.0 } }); });
         ExpectThrow<XProgrammingError>([] { BasicCrossBeam({ 1.0, 3.0, 6.0, { 0.0, 3.0 }, { 1.0, 0.0 } }); }); // a taper without a height
         ExpectThrow<XProgrammingError>([] { BasicCrossBeam(LevelDimensions(3.0), { -1.0, 0.0 }); });
      }

      TEST_METHOD(MissingPartsAreReported)
      {
         Pier pier;
         ExpectThrow<XProgrammingError>([&] { pier.GetDeckElevation(0.0); });
         ExpectThrow<XProgrammingError>([&] { pier.GetColumnLayout(); });
         ExpectThrow<XProgrammingError>([&] { pier.GetCrossBeam(); });
         ExpectThrow<XProgrammingError>([&] { pier.GetCrossBeamGeometry(); });
         ExpectThrow<XProgrammingError>([&] { pier.GetBearingLocation(0, 0); });
         ExpectThrow<XProgrammingError>([&] { pier.SetCrossBeam(nullptr); });
         ExpectThrow<XProgrammingError>([&] { pier.SetDeck({}, 0.5); });
         ExpectThrow<XProgrammingError>([&] { pier.SetDeck({ { 1.0, 0.0 }, { 0.0, 0.0 } }, 0.5); });
         ExpectThrow<XProgrammingError>([&] { pier.SetSkewAngle(M_PI / 2); });
         ExpectThrow<XProgrammingError>([&] { pier.SetCurbLineOffset({ 1.0, -1.0 }); });
      }

      TEST_METHOD(RebarFollowsTheTopOfTheCrossBeam)
      {
         const auto pier = CreatePier();
         const auto bars = Bars();
         const Float64 radius = bars.Rebar->GetNominalDiameter() / 2;
         const CrossBeamRebarRow row(pier, 1.0, 32.0, CrossBeamSurface::Top, 0.2, bars);
         for (IndexType i = 0; i < 3; i++)
         {
            const auto point = row.GetBarLocation(14.0, i); // 2 right of the alignment
            Assert::AreEqual(2.0 * i - 2.0, point.X(), 1.0e-9);
            Assert::AreEqual(100.0 - 0.2 - 0.5 - 0.2 - radius, point.Y(), 1.0e-9); // crown, deck slope, deck and cover
         }
         const Float64 crown = 100.0 - 0.5 - 0.2 - radius;
         CheckPoints({ { 1.0, crown - 1.1 }, { 12.0, crown }, { 32.0, crown - 2.0 } }, row.GetProfile());
      }

      TEST_METHOD(HooksTurnIntoTheCrossBeam)
      {
         const auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(LevelDimensions(4.0)));
         auto bars = Bars();
         bars.LeftHook = HookType::Hook135;
         bars.RightHook = HookType::Hook135;
         const Float64 leg = sqrt(0.5);
         const Float64 distance = 0.2 + bars.Rebar->GetNominalDiameter() / 2;
         const CrossBeamRebarRow top(pier, 5.0, 25.0, CrossBeamSurface::Top, 0.2, bars);
         Float64 y = 99.5 - distance;
         CheckPoints({ { 5.0 + leg, y - leg }, { 5.0, y }, { 25.0, y }, { 25.0 - 2 * leg, y - 2 * leg } }, top.GetHookedProfile({ 1.0, 2.0 }));
         const CrossBeamRebarRow bottom(pier, 5.0, 25.0, CrossBeamSurface::Bottom, 0.2, bars);
         y = 94.5 + distance;
         CheckPoints({ { 5.0 + leg, y + leg }, { 5.0, y }, { 25.0, y }, { 25.0 - 2 * leg, y + 2 * leg } }, bottom.GetHookedProfile({ 1.0, 2.0 }));
      }

      // Bars don't turn all the way: a hook shows how the bar ends
      TEST_METHOD(OtherHooks)
      {
         const auto pier = CreateLevelPier(std::make_shared<BasicCrossBeam>(LevelDimensions(4.0)));
         auto bars = Bars();
         bars.LeftHook = HookType::Hook90;
         bars.RightHook = HookType::Hook180;
         const auto profile = CrossBeamRebarRow(pier, 5.0, 25.0, CrossBeamSurface::Top, 0.2, bars).GetHookedProfile({ 1.0, 2.0 });
         const Float64 y = 99.5 - 0.2 - bars.Rebar->GetNominalDiameter() / 2;
         const Float64 angle = M_PI / 12; // 15 degrees: from vertical on the left, from horizontal on the right
         CheckPoints({ { 5.0 + sin(angle), y - cos(angle) }, { 5.0, y }, { 25.0, y }, { 25.0 - 2 * cos(angle), y - 2 * sin(angle) } }, profile);

         bars.LeftHook = static_cast<HookType>(99);
         ExpectThrow<XProgrammingError>([&] { CrossBeamRebarRow(pier, 5.0, 25.0, CrossBeamSurface::Top, 0.2, bars).GetHookedProfile({ 1.0, 2.0 }); });
         ExpectThrow<XProgrammingError>([&] { CrossBeamRebarRow(pier, 5.0, 25.0, static_cast<CrossBeamSurface>(99), 0.2, bars).GetProfile(); });
      }

      TEST_METHOD(PartsOfAPier)
      {
         auto pier = CreatePier();
         pier.SetSkewAngle(0.3);
         Assert::AreEqual(0.3, pier.GetSkewAngle());
         Assert::AreEqual(1.5, Column::FromBaseElevation(50.0, 1.5).GetBaseOffset());

         const BasicCrossBeam crossBeam(LevelDimensions(4.0));
         BasicCrossBeam copy(crossBeam);
         copy = BasicCrossBeam(LevelDimensions(5.0));
         Assert::AreEqual(5.0, copy.GetDimensions().EndHeight.Left);
         Assert::AreEqual(4.0, crossBeam.GetDimensions().EndHeight.Left);
      }

      TEST_METHOD(ChangingThePierRemovesItsRebar)
      {
         auto pier = CreatePier();
         auto layout = std::make_shared<RebarLayout>();
         layout->AddRow(std::make_shared<CrossBeamRebarRow>(pier, 1.0, 32.0, CrossBeamSurface::Top, 0.2, Bars()));
         pier.SetRebarLayout(layout);
         Assert::IsTrue(pier.GetRebarLayout() == layout);
         Assert::IsTrue(pier.GetRebarLayout()->CreateSection(14.0).size() == 3);
         pier.SetType(PierType::Integral);
         Assert::IsTrue(pier.GetRebarLayout() == nullptr);
      }
   };
}
