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
#include <System/ExpectThrow.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestHarpedStrandMover)
   {
      // Two webs, 50 high. They lean out 1 for each 5 up.
      static HarpedStrandMover SlopedWebs()
      {
         auto web = [](Float64 side) 
         {
            auto polygon = std::make_shared<WBFL::Geometry::Polygon>();
            polygon->AddPoint(Point2d(side * 20, -50));
            polygon->AddPoint(Point2d(side * 30, 0));
            polygon->AddPoint(Point2d(side * 24, 0));
            polygon->AddPoint(Point2d(side * 14, -50));
            return polygon;
         };
         HarpedStrandMover mover;
         mover.AddRegion(web(-1), -0.2);
         mover.AddRegion(web(1), 0.2);
         return mover;
      }

      static constexpr HarpedStrandMover::Range Limits{ -47.0, -3.0 };

      TEST_METHOD(StrandsFollowTheirWeb)
      {
         const auto mover = SlopedWebs();
         const auto right = mover.Move({ 18, -45 }, 10);
         Assert::AreEqual(20.0, right.X(), 1.0e-9);
         Assert::AreEqual(-35.0, right.Y(), 1.0e-9);
         Assert::AreEqual(-20.0, mover.Move({ -18, -45 }, 10).X(), 1.0e-9);
         Assert::AreEqual(17.0, mover.Move({ 18, -40 }, -5).X(), 1.0e-9);
      }

      TEST_METHOD(OtherStrandsMoveVertically)
      {
         const auto mover = SlopedWebs();
         Assert::IsFalse(mover.Contains({ 0, -45 }));
         Assert::AreEqual(0.0, mover.Move({ 0, -45 }, 10).X());
         Assert::AreEqual(-35.0, mover.Move({ 0, -45 }, 10).Y(), 1.0e-9);
         Assert::IsFalse(mover.CanMove({ 0, -45 }, 10, Limits));
      }

      TEST_METHOD(MovesUpToTheLimits)
      {
         const auto mover = SlopedWebs();
         Assert::IsTrue(mover.CanMove({ 18, -45 }, -2, Limits));
         Assert::IsFalse(mover.CanMove({ 18, -45 }, -2.1, Limits));
         Assert::IsTrue(mover.CanMove({ 18, -45 }, 42, Limits));
         Assert::IsFalse(mover.CanMove({ 18, -45 }, 42.1, Limits));
      }

      TEST_METHOD(GridWithSlopedWebs)
      {
         const FilledStrandGrid strands(StrandGrid({ { 18, -45 }, { 18, -43 } }), { 2, 2 }, SlopedWebs().CreateAdjustment(10));
         Assert::AreEqual(-20.0, strands.GetStrands()[0].X(), 1.0e-9);
         Assert::AreEqual(20.0, strands.GetStrands()[3].X(), 1.0e-9);
         Assert::AreEqual(-33.0, strands.GetStrands()[3].Y(), 1.0e-9);
      }

      TEST_METHOD(AdjustmentRange)
      {
         const StrandGrid grid({ { 18, -45 }, { 18, -41 } });
         const auto range = HarpedStrandMover::GetAdjustmentRange(FilledStrandGrid(grid, { 2, 2 }), Limits);
         Assert::AreEqual(-2.0, range->Bottom, 1.0e-9);
         Assert::AreEqual(38.0, range->Top, 1.0e-9);
         Assert::AreEqual(42.0, HarpedStrandMover::GetAdjustmentRange(FilledStrandGrid(grid, { 2 }), Limits)->Top, 1.0e-9);
         Assert::IsFalse(HarpedStrandMover::GetAdjustmentRange(FilledStrandGrid(grid, {}), Limits).has_value());
      }

      TEST_METHOD(BadInput)
      {
         HarpedStrandMover mover;
         ExpectThrow<XProgrammingError>([&] { mover.AddRegion(nullptr); });
         ExpectThrow<XProgrammingError>([] { HarpedStrandMover::GetAdjustmentRange(FilledStrandGrid(StrandGrid({ { 0, 0 } }), { 1 }), { 1.0, 0.0 }); });
      }
   };
}
