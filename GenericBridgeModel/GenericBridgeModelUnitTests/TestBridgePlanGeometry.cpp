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
#include <GeomModel/Rectangle.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
namespace COGO = WBFL::COGO;

namespace GenericBridgeModelUnitTests
{
   using namespace ThreeGirderBridge;

   TEST_CLASS(TestBridgePlanGeometry)
   {
      using Side = BridgeSide;
      static constexpr Float64 Tolerance = 1.0e-9;

      static void Check(const LeftRight& width, Float64 left, Float64 right)
      {
         Assert::AreEqual(left, width.Left, Tolerance);
         Assert::AreEqual(right, width.Right, Tolerance);
      }

      TEST_METHOD(EdgesOfTheDeck)
      {
         const auto bridge = CreateBridge(OneFlange());
         const BridgePlanGeometry geometry(*bridge);
         const auto left = geometry.GetDeckEdgeOffset(Side::Left, 30.0);
         Assert::AreEqual(30.0, left.Station.GetValue(), Tolerance);
         Assert::AreEqual(-14.0, left.Offset, Tolerance);

         // at 45 degrees, the edge is as far along the alignment as it is from it
         const auto right = geometry.GetDeckEdgeOffset(Side::Right, 30.0, COGO::Direction(M_PI / 4));
         Assert::AreEqual(16.0, right.Station.GetValue(), Tolerance);
         Assert::AreEqual(14.0, right.Offset, Tolerance);
      }

      TEST_METHOD(CurbLines)
      {
         auto bridge = CreateBridge(OneFlange());
         WBFL::Geometry::Rectangle shape(WBFL::Geometry::Point2d(0, 0), 1.0, 3.0);
         shape.Move(WBFL::Geometry::Shape::LocatorPoint::BottomLeft, { 0.0, 0.0 });
         const Barrier barrier(shape, { 0.1, 0.2, 0.3 }, std::make_shared<StagedMaterial>(), false);
         bridge->SetRailingSystem(Side::Left, std::make_shared<RailingSystem>(Side::Left, barrier, RailingSystem::Sidewalk{ 0.5, 0.4, 5.0, RailingSystem::SidewalkPlacement::BetweenBarriers, false }));
         const BridgePlanGeometry geometry(*bridge);
         Assert::AreEqual(-13.1, geometry.GetCurbOffset(Side::Left, BridgePlanGeometry::CurbLine::Exterior, 30.0).Offset, Tolerance);
         Assert::AreEqual(-8.0, geometry.GetCurbOffset(Side::Left, BridgePlanGeometry::CurbLine::Roadway, 30.0).Offset, Tolerance); // the edge of the sidewalk
         ExpectThrow<XProgrammingError>([&] { geometry.GetCurbOffset(Side::Right, BridgePlanGeometry::CurbLine::Roadway, 30.0); });
      }

      TEST_METHOD(Girders)
      {
         const auto bridge = CreateBridge(OneFlange());
         const BridgePlanGeometry geometry(*bridge);
         const auto location = geometry.GetStationAndOffset(2, { 1, 20.0 });
         Assert::AreEqual(70.0, location.Station.GetValue(), Tolerance);
         Assert::AreEqual(10.0, location.Offset, Tolerance);
         Assert::AreEqual(-10.0, geometry.GetSegmentOffset(0, 0, 30.0), Tolerance);

         // segment 0 ends at 50
         Assert::IsFalse(geometry.FindSegmentPoint(0, 0, 60.0, std::nullopt, false).has_value());
         const auto point = geometry.FindSegmentPoint(0, 0, 60.0, std::nullopt, true);
         Assert::AreEqual(60.0, point->X(), Tolerance);
         Assert::AreEqual(10.0, point->Y(), Tolerance);
      }

      TEST_METHOD(Overhangs)
      {
         const auto bridge = CreateBridge(OneFlange());
         const BridgePlanGeometry geometry(*bridge);
         for (const Float64 station : { 30.0, 80.0, 120.0 }) // in each segment, and past the end of the girder
         {
            Assert::AreEqual(4.0, geometry.GetDeckOverhangAtStation(Side::Left, 0, station), Tolerance);
            Assert::AreEqual(24.0, geometry.GetDeckOverhangAtStation(Side::Right, 0, station), Tolerance);
         }
         Assert::AreEqual(4.0 * sqrt(2.0), geometry.GetDeckOverhang(Side::Left, 0, { 1, 20.0 }, COGO::Direction(M_PI / 4)), Tolerance);
      }

      TEST_METHOD(SpacingToAnotherSegment)
      {
         const auto bridge = CreateBridge(OneFlange());
         const BridgePlanGeometry geometry(*bridge);
         for (const Float64 Xs : { -10.0, 0.0, 30.0, 70.0, 120.0 }) Assert::AreEqual(20.0, geometry.GetGirderSpacing(0, { 0, Xs }, 2).value(), Tolerance);
      }

      TEST_METHOD(TributaryWidths)
      {
         const auto bridge = CreateBridge(OneFlange());
         const BridgePlanGeometry geometry(*bridge);
         Check(geometry.GetTributaryWidth(0, { 0, 10.0 }), 4.0, 5.0);
         Check(geometry.GetTributaryWidth(1, { 0, 10.0 }), 5.0, 5.0);
         Check(geometry.GetTributaryWidth(2, { 0, 10.0 }), 5.0, 4.0);
      }

      TEST_METHOD(DeckThatDoesNotCoverTheExteriorGirder)
      {
         const auto beside = CreateBridge(OneFlange(), -8.0); // 2 inside of girder 0
         Assert::AreEqual(-2.0, BridgePlanGeometry(*beside).GetDeckOverhang(Side::Left, 0, { 0, 10.0 }), Tolerance);
         Check(BridgePlanGeometry(*beside).GetTributaryWidth(0, { 0, 10.0 }), 0.0, 3.0);
         const auto away = CreateBridge(OneFlange(), -4.0); // more than half way to the next girder
         Check(BridgePlanGeometry(*away).GetTributaryWidth(0, { 0, 10.0 }), 0.0, 0.0);
      }

      TEST_METHOD(FlangeWidthOfOneFlange)
      {
         const auto bridge = CreateBridge(OneFlange());
         const EffectiveFlangeWidth interior(*bridge, 1, { 0, 10.0 });
         Assert::AreEqual(12.5, interior.GetSpanLimit(), Tolerance); // 50/4
         Assert::AreEqual(7.0, interior.GetSlabLimit(), Tolerance); // 12(0.5) + 2/2
         Assert::AreEqual(10.0, interior.GetSlabWidth(), Tolerance);
         Assert::AreEqual(7.0, interior.GetWidth(), Tolerance);
         Assert::AreEqual(50.0, interior.GetSpanLength(), Tolerance);
         Assert::AreEqual(0.5, interior.GetSlabDepth(), Tolerance);

         // twice the overhang
         Assert::AreEqual(8.0, EffectiveFlangeWidth(*bridge, 0, { 0, 10.0 }).GetSlabWidth(), Tolerance);
         Assert::AreEqual(8.0, EffectiveFlangeWidth(*bridge, 2, { 0, 10.0 }).GetSlabWidth(), Tolerance);
      }

      // The slab is divided half way between the flanges
      TEST_METHOD(FlangeWidthOfTwoFlanges)
      {
         WBFL::Geometry::UBeam beam;
         beam.SetW1(2); beam.SetW2(4); beam.SetW3(1); beam.SetW4(0.25); beam.SetW5(0.25);
         beam.SetD1(5); beam.SetD2(0.5); beam.SetD3(0.5); beam.SetD4(0.25); beam.SetD5(0); beam.SetD6(0.25); beam.SetD7(0); beam.SetT(0.5);
         const UGirderSection section(beam);
         const auto bridge = CreateBridge(section, -15.0);
         const Float64 flange = section.GetTopFlangeLocation(1);
         const Float64 inside = section.GetTopFlangeSpacing(0) / 2;
         for (GirderIDType id = 0; id < 3; id++)
         {
            const EffectiveFlangeWidth width(*bridge, id, { 0, 10.0 });
            Assert::IsTrue(2 == width.GetFlanges().size());
            Check(width.GetFlanges()[0].SlabWidth, 5.0 - flange, inside);
            Check(width.GetFlanges()[1].SlabWidth, inside, (id == 2 ? 4.0 : 5.0) - flange);
            Assert::AreEqual(2 * (6.0 + section.GetEffectiveWebThickness()), width.GetSlabLimit(), Tolerance);
         }
      }

      TEST_METHOD(FlangeWidthNeedsCompositeDeck)
      {
         auto bridge = CreateBridge(OneFlange());
         auto deck = std::make_shared<CastSlab>(0.5);
         deck->SetComposite(false);
         bridge->SetDeck(deck);
         ExpectThrow<XProgrammingError>([&] { EffectiveFlangeWidth(*bridge, 1, { 0, 10.0 }); });
         bridge->SetDeck(nullptr);
         ExpectThrow<XProgrammingError>([&] { EffectiveFlangeWidth(*bridge, 1, { 0, 10.0 }); });
      }

      // Segments from 1 to 47 and from 51 to 99. There are bars in the segments, and other bars in the joint, from 46 to 50 of the first segment.
      TEST_METHOD(ClosureJointReinforcement)
      {
         SuperstructureMember member(0);
         member.AddSegment(std::make_unique<PrismaticSegment>(SegmentLayout{ 50.0, 1.0, 3.0 }, OneFlange(), Concrete()));
         member.AddSegment(std::make_unique<PrismaticSegment>(SegmentLayout{ 50.0, 1.0, 1.0 }, OneFlange(), Concrete()));
         using Bar = WBFL::Materials::Rebar;
         const auto bar = std::make_shared<Rebar>(Bar(_T("#5"), Bar::Grade60, Bar::Type::A706, Bar::Size::bs5), 0);
         auto create_layout = [&](Float64 start, Float64 end, IndexType nBars)
         {
            RebarLayout layout;
            RebarRow::Bars bars{ bar, nBars, 0.1 };
            layout.AddRow(std::make_shared<StraightRebarRow>(start, end, WBFL::Geometry::Point2d(0, -1), WBFL::Geometry::Point2d(0, -1), bars));
            return layout;
         };
         SegmentReinforcement first, second;
         first.Rebar = create_layout(0.0, 46.0, 1);
         first.ClosureJointRebar = create_layout(46.0, 50.0, 2);
         second.Rebar = create_layout(0.0, 48.0, 3);
         member.SetReinforcement(0, first);
         member.SetReinforcement(1, second);

         auto count = [&](SegmentIndexType segIdx, Float64 Xs) { return member.CreateRebarSection({ segIdx, Xs }, 0).size(); };
         Assert::IsTrue(1 == count(0, 20.0));
         Assert::IsTrue(2 == count(0, 48.0));
         Assert::IsTrue(2 == count(1, -2.0));
         Assert::IsTrue(3 == count(1, 20.0));
         Assert::IsTrue(0 == count(0, -0.5));
         Assert::IsTrue(0 == count(1, 48.5));
         Assert::AreEqual(2.0, member.CreateRebarSection({ 1, -2.0 }, 0).front().LeftExtension, Tolerance); // 48 - 46
      }
   };
}
