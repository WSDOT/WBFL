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
#include <GeomModel/Rectangle.h>

using namespace WBFL::GenericBridge;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   // Rectangular barriers 3 high. The exterior barrier is 1 wide with its outside face at the edge of the deck.
   // The interior barrier is 0.6 wide. Sidewalks are 5 wide, 0.5 high at the exterior and 0.4 at the interior.
   TEST_CLASS(TestRailingSystem)
   {
      using Placement = RailingSystem::SidewalkPlacement;

      static Barrier CreateBarrier(Float64 left, Float64 width, const Barrier::Edges& edges, bool isContinuous)
      {
         WBFL::Geometry::Rectangle shape(WBFL::Geometry::Point2d(0, 0), width, 3.0);
         shape.Move(WBFL::Geometry::Shape::LocatorPoint::BottomLeft, { left, 0.0 });
         return Barrier(shape, edges, std::make_shared<StagedMaterial>(), isContinuous);
      }

      static Barrier Exterior(BridgeSide side = BridgeSide::Left, bool isContinuous = false) { return CreateBarrier(side == BridgeSide::Left ? 0.0 : -1.0, 1.0, { 0.1, 0.2, 0.3 }, isContinuous); }
      static Barrier Interior(bool isContinuous = false) { return CreateBarrier(0.0, 0.6, { 0.02, 0.05, 0.1 }, isContinuous); }
      static RailingSystem::Sidewalk Walk(Placement placement, bool isContinuous = false) { return { 0.5, 0.4, 5.0, placement, isContinuous }; }

      static void CheckBox(const WBFL::Geometry::Shape& shape, Float64 left, Float64 right, Float64 bottom, Float64 top)
      {
         const auto box = shape.GetBoundingBox();
         Assert::AreEqual(left, box.Left(), 1.0e-12);
         Assert::AreEqual(right, box.Right(), 1.0e-12);
         Assert::AreEqual(bottom, box.Bottom(), 1.0e-12);
         Assert::AreEqual(top, box.Top(), 1.0e-12);
      }

      static void CheckWidths(const RailingSystem& railing, Float64 curb, Float64 overlayToe)
      {
         Assert::AreEqual(0.9, railing.GetExteriorCurbWidth(), 1.0e-12);
         Assert::AreEqual(curb, railing.GetCurbWidth(), 1.0e-12);
         Assert::AreEqual(overlayToe, railing.GetOverlayToeWidth(), 1.0e-12);
      }

   public:
      TEST_METHOD(BarrierAlone)
      {
         for (auto side : { BridgeSide::Left, BridgeSide::Right })
         {
            const RailingSystem railing(side, Exterior(side));
            Assert::IsFalse(railing.GetSidewalk().has_value());
            Assert::IsFalse(railing.GetInteriorBarrier().has_value());
            CheckWidths(railing, 0.9, 0.8);
         }
      }

      TEST_METHOD(SidewalkStartsAtTheToeOfTheBarrier)
      {
         const RailingSystem left(BridgeSide::Left, Exterior(), Walk(Placement::BetweenBarriers));
         CheckBox(left.GetSidewalkShape(), 0.8, 6.0, 0.0, 0.5);
         Assert::AreEqual(5.2 * 0.45, left.GetSidewalkShape().GetProperties().GetArea(), 1.0e-12);
         CheckWidths(left, 6.0, 6.0);

         const RailingSystem right(BridgeSide::Right, Exterior(BridgeSide::Right), Walk(Placement::BetweenBarriers));
         CheckBox(right.GetSidewalkShape(), -6.0, -0.8, 0.0, 0.5);
         CheckWidths(right, 6.0, 6.0);
      }

      TEST_METHOD(SidewalkBetweenTwoBarriers)
      {
         const RailingSystem railing(BridgeSide::Left, Exterior(), Walk(Placement::BetweenBarriers), Interior());
         CheckBox(railing.GetSidewalkShape(), 0.8, 6.1, 0.0, 0.5);
         CheckBox(railing.GetInteriorBarrier()->GetShape(), 6.0, 6.6, 0.0, 3.0);
         CheckBox(*railing.CreateShape(), 0.0, 6.6, 0.0, 3.0);
         CheckWidths(railing, 6.58, 6.55);
      }

      TEST_METHOD(BarriersOnTheSidewalkAreLifted)
      {
         const RailingSystem railing(BridgeSide::Left, Exterior(), Walk(Placement::BeneathBarriers), Interior());
         CheckBox(railing.GetSidewalkShape(), 0.3, 6.55, 0.0, 0.5);
         CheckBox(railing.GetExteriorBarrier().GetShape(), 0.0, 1.0, 0.5, 3.5);
         CheckBox(railing.GetInteriorBarrier()->GetShape(), 6.0, 6.6, 0.4, 3.4);
      }

      // The COM library lifted the barriers again in every copy
      TEST_METHOD(CopiesAreTheSame)
      {
         const RailingSystem railing(BridgeSide::Left, Exterior(), Walk(Placement::BeneathBarriers), Interior());
         const RailingSystem copy(railing);
         CheckBox(copy.GetExteriorBarrier().GetShape(), 0.0, 1.0, 0.5, 3.5);
         CheckBox(copy.GetInteriorBarrier()->GetShape(), 6.0, 6.6, 0.4, 3.4);
      }

      TEST_METHOD(SidewalkEndsAtTheEdgeOfTheDeck)
      {
         // the barrier hangs 0.4 over the edge of the deck, and its toe 0.1
         const auto barrier = CreateBarrier(-0.4, 1.0, { 0.1, 0.2, 0.3 }, false);
         const RailingSystem railing(BridgeSide::Left, barrier, Walk(Placement::BeneathBarriers));
         CheckBox(railing.GetSidewalkShape(), 0.0, 5.6, 0.0, 0.5);
      }

      TEST_METHOD(OnlyContinuousPartsAreStructural)
      {
         const RailingSystem none(BridgeSide::Left, Exterior(), Walk(Placement::BetweenBarriers), Interior());
         Assert::IsFalse(none.IsStructurallyContinuous());
         Assert::IsNull(none.CreateStructuralShape().get());

         const RailingSystem some(BridgeSide::Left, Exterior(BridgeSide::Left, true), Walk(Placement::BetweenBarriers, true), Interior());
         Assert::IsTrue(some.IsStructurallyContinuous());
         CheckBox(*some.CreateStructuralShape(), 0.0, 6.1, 0.0, 3.0);

         const RailingSystem interior(BridgeSide::Left, Exterior(), Walk(Placement::BetweenBarriers), Interior(true));
         CheckBox(*interior.CreateStructuralShape(), 6.0, 6.6, 0.0, 3.0);
      }

      TEST_METHOD(BadInputIsRefused)
      {
         ExpectThrow<XProgrammingError>([] { RailingSystem(BridgeSide::Left, Exterior(), std::nullopt, Interior()); });
         ExpectThrow<XProgrammingError>([] { RailingSystem(BridgeSide::Left, Exterior(), RailingSystem::Sidewalk{ 0.5, 0.4, -5.0, Placement::BetweenBarriers, false }); });
         ExpectThrow<XProgrammingError>([] { Barrier(Exterior().GetShape(), {}, nullptr, false); });
         ExpectThrow<XProgrammingError>([] { RailingSystem(BridgeSide::Left, Exterior()).GetSidewalkShape(); });
      }
   };
}
