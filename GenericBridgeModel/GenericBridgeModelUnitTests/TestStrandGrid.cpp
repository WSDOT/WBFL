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
   TEST_CLASS(TestStrandGrid)
   {
      using Strands = std::vector<StrandIndexType>;

      // two rows, at 2 and 4. The second row has a place at the center.
      static StrandGrid Grid()
      {
         return StrandGrid({ { 1.0, 2.0 }, { 3.0, 2.0 }, { 0.0, 4.0 }, { 2.0, 4.0 } });
      }

      static void AreEqual(const Point2d& expected, const Point2d& actual)
      {
         Assert::AreEqual(expected.X(), actual.X(), 1.0e-12);
         Assert::AreEqual(expected.Y(), actual.Y(), 1.0e-12);
      }

      TEST_METHOD(PlacesAwayFromTheCenterHaveTwoStrands)
      {
         const auto grid = Grid();
         Assert::AreEqual((StrandIndexType)2, grid.GetMaxStrandCount(0));
         Assert::AreEqual((StrandIndexType)1, grid.GetMaxStrandCount(2));
         Assert::AreEqual((StrandIndexType)7, grid.GetMaxStrandCount());
      }

      TEST_METHOD(GridHasOnlyTheRightHalf)
      {
         ExpectThrow<XProgrammingError>([] { StrandGrid({ { -1.0, 2.0 } }); });
      }

      TEST_METHOD(StrandsAreNumberedInTheOrderOfTheGridLeftFirst)
      {
         const FilledStrandGrid strands(Grid(), { 2, 0, 1, 2 });
         Assert::AreEqual((StrandIndexType)5, strands.GetStrandCount());
         AreEqual({ -1.0, 2.0 }, strands.GetStrands()[0]);
         AreEqual({ 1.0, 2.0 }, strands.GetStrands()[1]);
         AreEqual({ 0.0, 4.0 }, strands.GetStrands()[2]);
         AreEqual({ -2.0, 4.0 }, strands.GetStrands()[3]);
         AreEqual({ 2.0, 4.0 }, strands.GetStrands()[4]);
      }

      TEST_METHOD(StrandsAndGridPointsFindEachOther)
      {
         const FilledStrandGrid strands(Grid(), { 2, 0, 1, 2 });
         Assert::AreEqual((GridIndexType)3, strands.GetGridIndex(4));
         Assert::IsTrue(Strands{ 3, 4 } == strands.GetStrandsAt(3));
         Assert::IsTrue(Strands{} == strands.GetStrandsAt(1));
      }

      TEST_METHOD(OneStrandAtATwoStrandPlaceIsAtTheCenter)
      {
         const FilledStrandGrid strands(Grid(), { 1 });
         AreEqual({ 0.0, 2.0 }, strands.GetStrands().front());
      }

      TEST_METHOD(ShortFillLeavesTheOtherPlacesEmpty)
      {
         const FilledStrandGrid strands(Grid(), { 2 });
         Assert::AreEqual((StrandIndexType)2, strands.GetStrandCount());
         Assert::AreEqual(size_t(4), strands.GetFill().size());
      }

      TEST_METHOD(BundledStrandsAreBothAtTheCenter)
      {
         const FilledStrandGrid filled(StrandGrid({ { 0.0, 3.0 } }), { 2 });
         Assert::AreEqual((size_t)2, filled.GetStrands().size());
         for (const auto& strand : filled.GetStrands())
         {
            Assert::AreEqual(0.0, strand.X());
            Assert::AreEqual(3.0, strand.Y());
         }
      }

      TEST_METHOD(MoreStrandsThanFitAreRefused)
      {
         ExpectThrow<XProgrammingError>([] { FilledStrandGrid(Grid(), { 0, 3 }); });
         ExpectThrow<XProgrammingError>([] { FilledStrandGrid(Grid(), { 0, 0, 0, 0, 1 }); });
      }

      TEST_METHOD(CenterOfGravity)
      {
         const FilledStrandGrid strands(Grid(), { 2, 0, 1, 0 });
         AreEqual({ 0.0, 8.0 / 3.0 }, strands.GetCG());
         AreEqual({ 0.0, 0.0 }, FilledStrandGrid(Grid(), {}).GetCG());
      }

      TEST_METHOD(AdjustmentMovesAllStrands)
      {
         StrandAdjustment adjustment;
         adjustment.dX = 0.5;
         adjustment.dY = 1.0;
         const FilledStrandGrid strands(Grid(), { 2 }, adjustment);
         AreEqual({ -0.5, 3.0 }, strands.GetStrands()[0]);
         AreEqual({ 1.5, 3.0 }, strands.GetStrands()[1]);
      }

      TEST_METHOD(HarpedStrandsMoveAlongASlopedWeb)
      {
         StrandAdjustment adjustment;
         adjustment.dY = 2.0;
         adjustment.Move = [](const Point2d& p, Float64 dY) { return Point2d(p.X() + dY / 4.0, p.Y() + dY); };
         const FilledStrandGrid strands(Grid(), { 2 }, adjustment);
         AreEqual({ -1.5, 4.0 }, strands.GetStrands()[0]);
         AreEqual({ 1.5, 4.0 }, strands.GetStrands()[1]);
      }

      TEST_METHOD(BoundingBox)
      {
         const auto box = FilledStrandGrid(Grid(), { 0, 2, 1 }).GetBoundingBox();
         Assert::AreEqual(-3.0, box.Left());
         Assert::AreEqual(3.0, box.Right());
         Assert::AreEqual(2.0, box.Bottom());
         Assert::AreEqual(4.0, box.Top());
         ExpectThrow<XProgrammingError>([] { FilledStrandGrid(Grid(), {}).GetBoundingBox(); });
      }

      TEST_METHOD(RowsGoFromBottomToTop)
      {
         const StrandGrid grid({ { 1.0, 4.0 }, { 1.0, 2.0 }, { 2.0, 4.00005 }, { 1.0, 6.0 } }); // the third point is within the tolerance
         const FilledStrandGrid strands(grid, { 2, 2, 2, 0 });
         Assert::AreEqual(size_t(2), strands.GetRows().size());
         Assert::AreEqual(2.0, strands.GetRows()[0].Elevation);
         Assert::IsTrue(Strands{ 2, 3 } == strands.GetRows()[0].Strands);
         Assert::IsTrue(Strands{ 0, 1, 4, 5 } == strands.GetRows()[1].Strands);
      }

      TEST_METHOD(DebondedLengths)
      {
         StrandDebonding debonding;
         debonding.Debond(1, 5.0, 8.0);
         Assert::IsTrue(debonding.IsDebonded(1));
         Assert::AreEqual(8.0, debonding.GetLength(1, GirderEnd::End));
         Assert::AreEqual(0.0, debonding.GetLength(0, GirderEnd::End));
         debonding.Debond(1, 0.0, 0.0);
         Assert::IsFalse(debonding.IsDebonded(1));
         ExpectThrow<XProgrammingError>([&] { debonding.Debond(1, -1.0, 0.0); });
      }

      TEST_METHOD(ClearedDebonding)
      {
         StrandDebonding debonding;
         debonding.Debond(3, 5.0, 8.0);
         debonding.Debond(1, 5.0, 8.0);
         Assert::IsTrue(std::vector<GridIndexType>{ 1, 3 } == debonding.GetGridPoints());
         debonding.Clear();
         Assert::IsTrue(debonding.GetGridPoints().empty());
      }

      TEST_METHOD(GridFilledPointByPoint)
      {
         StrandGrid grid;
         grid.AddPoint({ 0, 2 });
         grid.AddPoint({ 1, 2 });
         Assert::IsTrue(StrandIndexType(3) == grid.GetMaxStrandCount());
      }

      TEST_METHOD(DebondingAgainReplacesTheSection)
      {
         StrandDebonding debonding;
         debonding.Debond(1, 5.0, 5.0);
         debonding.Debond(1, 6.0, 6.0);
         Assert::IsTrue(std::vector<Float64>{ 6.0 } == debonding.GetSections(GirderEnd::Start));
      }

      TEST_METHOD(SectionsAreInOrderAlongTheGirder)
      {
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 5.0);
         debonding.Debond(1, 3.0, 8.0);
         Assert::IsTrue(std::vector<Float64>{ 3.0, 5.0 } == debonding.GetSections(GirderEnd::Start));
         Assert::IsTrue(std::vector<Float64>{ 8.0, 5.0 } == debonding.GetSections(GirderEnd::End));
         const FilledStrandGrid strands(Grid(), { 2, 2 });
         Assert::IsTrue(Strands{ 2, 3 } == debonding.GetStrandsAtSection(strands, GirderEnd::End, 8.0));
      }

      TEST_METHOD(DebondedStrandsAtALocation)
      {
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 0.0);
         debonding.Debond(1, 0.0, 8.0);
         const FilledStrandGrid strands(Grid(), { 2, 2 });
         Assert::IsTrue(Strands{ 0, 1 } == debonding.GetDebondedStrands(strands, 4.9, 100.0));
         Assert::IsTrue(Strands{} == debonding.GetDebondedStrands(strands, 5.0, 100.0));
         Assert::IsTrue(Strands{ 2, 3 } == debonding.GetDebondedStrands(strands, 92.1, 100.0));
         ExpectThrow<XProgrammingError>([&] { debonding.GetDebondedStrands(strands, 101.0, 100.0); });
      }

      TEST_METHOD(BondedLengths)
      {
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 8.0);
         const auto inside = debonding.GetBondedLengths(0, 20.0, 100.0);
         Assert::AreEqual(15.0, inside.Left);
         Assert::AreEqual(72.0, inside.Right);
         Assert::AreEqual(0.0, debonding.GetBondedLengths(0, 4.0, 100.0).Right);
         Assert::AreEqual(0.0, debonding.GetBondedLengths(0, 95.0, 100.0).Left);
         Assert::AreEqual(4.0, debonding.GetBondedLengths(1, 4.0, 100.0).Left);
         ExpectThrow<XProgrammingError>([&] { debonding.GetBondedLengths(0, 101.0, 100.0); });
      }

      TEST_METHOD(DebondedStrandCounts)
      {
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 0.0);
         debonding.Debond(2, 5.0, 5.0);
         debonding.Debond(3, 5.0, 5.0); // no strands there
         const FilledStrandGrid strands(Grid(), { 2, 2, 1 });
         Assert::AreEqual((StrandIndexType)3, debonding.GetStrandCount(strands, GirderEnd::Start));
         Assert::AreEqual((StrandIndexType)1, debonding.GetStrandCount(strands, GirderEnd::End));
         Assert::AreEqual((StrandIndexType)2, debonding.GetStrandCountInRow(strands, 0));
      }

      TEST_METHOD(ExteriorStrandOfARow)
      {
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 5.0);
         Assert::IsFalse(debonding.IsExteriorStrandDebonded(FilledStrandGrid(Grid(), { 2, 2 }), 0));
         Assert::IsTrue(debonding.IsExteriorStrandDebonded(FilledStrandGrid(Grid(), { 2, 0 }), 0));
      }

      TEST_METHOD(ConfigurationsOfARow)
      {
         const StrandGrid grid({ { 1.0, 2.0 }, { 2.0, 2.0 }, { 3.0, 2.0 }, { 4.0, 2.0 } });
         StrandDebonding debonding;
         debonding.Debond(0, 5.0, 5.0);
         debonding.Debond(1, 5.0, 6.0);
         debonding.Debond(3, 5.0, 5.0);
         const auto configurations = debonding.GetConfigurations(FilledStrandGrid(grid, { 2, 2, 2, 2 }), 0);
         Assert::AreEqual(size_t(2), configurations.size());
         Assert::IsTrue(Strands{ 0, 1, 6, 7 } == configurations[0].Strands);
         Assert::IsTrue(Strands{ 2, 3 } == configurations[1].Strands);
         Assert::AreEqual(6.0, configurations[1].End);
      }
   };
}
