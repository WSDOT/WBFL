///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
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
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <random>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeToolsUnitTests
{
   // Compares the native strand grid with the COM one, for many grids, fills and debonded lengths
   TEST_CLASS(TestNativeStrandGrid)
   {
      using Indices = std::vector<IndexType>;

      static Indices ToVector(IIndexArray* array)
      {
         IndexType count;
         array->get_Count(&count);
         Indices indices(count);
         for (IndexType i = 0; i < count; i++) array->get_Item(i, &indices[i]);
         return indices;
      }

      static std::vector<Float64> ToVector(IDblArray* array)
      {
         IndexType count;
         array->get_Count(&count);
         std::vector<Float64> values(count);
         for (IndexType i = 0; i < count; i++) array->get_Item(i, &values[i]);
         return values;
      }

      struct Case
      {
         CComPtr<IStrandGrid> Grid;
         CComQIPtr<IStrandGridFiller> Com;
         std::unique_ptr<Native::FilledStrandGrid> Strands;
         Native::StrandDebonding Debonding;
         bool HasSingleAwayFromCenter = false;
      };

      static constexpr Float64 Length = 40.0;

      static Case Create(unsigned seed)
      {
         std::mt19937 random(seed);
         auto pick = [&](int n) { return (int)(random() % n); };
         Case test;
         Assert::AreEqual(S_OK, test.Grid.CoCreateInstance(CLSID_StrandGrid));
         test.Com = test.Grid;

         Native::StrandGrid grid;
         Native::StrandFill fill;
         CComPtr<IIndexArray> comFill;
         comFill.CoCreateInstance(CLSID_IndexArray);
         const int nPoints = 1 + pick(30);
         for (int i = 0; i < nPoints; i++)
         {
            const Float64 x = 0.05 * pick(8);
            const Float64 y = -1.5 + 0.05 * pick(6);
            CComPtr<IPoint2d> point;
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(x, y);
            Assert::AreEqual(S_OK, test.Grid->AddGridPoint(point));
            grid.AddPoint({ x, y });
            fill.push_back(pick((int)grid.GetMaxStrandCount(i) + 1));
            if (0.0 < x && fill.back() == 1)
            {
               if (seed % 2 == 0) fill.back() = 2;
               else test.HasSingleAwayFromCenter = true;
            }
            comFill->Add(fill.back());
         }
         const Native::StrandAdjustment adjustment{ 0.01 * pick(3), 0.02 * pick(4) };
         Assert::AreEqual(S_OK, test.Com->putref_StrandFill(comFill));
         Assert::AreEqual(S_OK, test.Com->SetStrandAdjustment(adjustment.dX, adjustment.dY));
         for (int i = 0; i < nPoints; i++)
         {
            if (pick(3) != 0) continue;
            const Float64 start = 1.0 + pick(5);
            const Float64 end = pick(4) == 0 ? 0.0 : 1.0 + pick(5);
            Assert::AreEqual(S_OK, test.Com->DebondStrandByGridIndex(i, start, end));
            test.Debonding.Debond(i, start, end);
         }
         test.Strands = std::make_unique<Native::FilledStrandGrid>(grid, fill, adjustment);
         return test;
      }

      static constexpr unsigned nCases = 200;

      TEST_METHOD(Strands)
      {
         for (unsigned seed = 0; seed < nCases; seed++)
         {
            const auto test = Create(seed);
            const auto& strands = *test.Strands;
            StrandIndexType count;
            test.Com->get_MaxStrandCount(&count);
            Assert::AreEqual(count, strands.GetGrid().GetMaxStrandCount());
            test.Com->GetStrandCount(&count);
            Assert::AreEqual(count, strands.GetStrandCount());

            CComPtr<IPoint2dCollection> points;
            test.Com->GetStrandPositions(&points);
            for (StrandIndexType i = 0; i < count; i++)
            {
               CComPtr<IPoint2d> point;
               points->get_Item(i, &point);
               Float64 x, y;
               point->Location(&x, &y);
               Assert::AreEqual(x, strands.GetStrands()[i].X(), 1.0e-14);
               Assert::AreEqual(y, strands.GetStrands()[i].Y(), 1.0e-14);
               GridIndexType gridIdx;
               test.Com->StrandIndexToGridIndex(i, &gridIdx);
               Assert::AreEqual(gridIdx, strands.GetGridIndex(i));
            }

            Float64 x, y;
            test.Com->get_CG(&x, &y);
            Assert::AreEqual(x, strands.GetCG().X(), 1.0e-14);
            Assert::AreEqual(y, strands.GetCG().Y(), 1.0e-14);

            if (count == 0) continue;
            CComPtr<IRect2d> rect;
            test.Com->get_StrandBoundingBox(&rect);
            Float64 left, right, bottom, top;
            rect->get_Left(&left);
            rect->get_Right(&right);
            rect->get_Bottom(&bottom);
            rect->get_Top(&top);
            const auto box = strands.GetBoundingBox();
            Assert::AreEqual(left, box.Left(), 1.0e-14);
            Assert::AreEqual(right, box.Right(), 1.0e-14);
            Assert::AreEqual(bottom, box.Bottom(), 1.0e-14);
            Assert::AreEqual(top, box.Top(), 1.0e-14);
         }
      }

      TEST_METHOD(Rows)
      {
         for (unsigned seed = 0; seed < nCases; seed++)
         {
            const auto test = Create(seed);
            const auto& rows = test.Strands->GetRows();
            RowIndexType nRows;
            test.Com->get_RowsWithStrand(&nRows);
            Assert::AreEqual(nRows, (RowIndexType)rows.size());
            for (RowIndexType i = 0; i < nRows; i++)
            {
               Float64 elevation;
               test.Com->get_StrandRowElevation(i, &elevation);
               Assert::AreEqual(elevation, rows[i].Elevation, 1.0e-14);
               CComPtr<IIndexArray> strands;
               test.Com->get_StrandsInRow(i, &strands);
               Assert::IsTrue(ToVector(strands) == rows[i].Strands);
            }
         }
      }

      TEST_METHOD(DebondedStrands)
      {
         for (unsigned seed = 0; seed < nCases; seed++)
         {
            const auto test = Create(seed);
            const auto& strands = *test.Strands;
            const auto& debonding = test.Debonding;

            CComPtr<IIndexArray> gridPoints;
            test.Com->GetDebondedStrandsByGridIndex(&gridPoints);
            Assert::IsTrue(ToVector(gridPoints) == debonding.GetGridPoints());

            StrandIndexType left, right;
            test.Com->GetStrandDebondCount(wdblLeft, &left);
            test.Com->GetStrandDebondCount(wdblRight, &right);
            Assert::AreEqual(left, debonding.GetStrandCount(strands, Native::GirderEnd::Start));
            Assert::AreEqual(right, debonding.GetStrandCount(strands, Native::GirderEnd::End));

            for (const Float64 Xs : { 0.0, 1.0, 2.5, 19.0, 20.0, 36.0, 38.5, 40.0 })
            {
               CComPtr<IIndexArray> debonded;
               test.Com->GetStrandsDebondedByPositionIndex(Xs, Length, &debonded);
               Assert::IsTrue(ToVector(debonded) == debonding.GetDebondedStrands(strands, Xs, Length));

               for (GridIndexType i = 0; i < strands.GetFill().size(); i++)
               {
                  Float64 x, y, before, after;
                  test.Com->GetBondedLengthByGridIndex(i, Xs, Length, &x, &y, &before, &after);
                  const auto bonded = debonding.GetBondedLengths(i, Xs, Length);
                  Assert::AreEqual(before, bonded.Left, 1.0e-14);
                  Assert::AreEqual(after, bonded.Right, 1.0e-14);
               }
            }
         }
      }

      TEST_METHOD(DebondSections)
      {
         for (unsigned seed = 0; seed < nCases; seed++)
         {
            const auto test = Create(seed);
            CComPtr<IDblArray> start, end;
            test.Com->GetDebondSections(&start, &end);
            const auto startSections = test.Debonding.GetSections(Native::GirderEnd::Start);
            const auto endSections = test.Debonding.GetSections(Native::GirderEnd::End);
            Assert::IsTrue(ToVector(start) == startSections);
            Assert::IsTrue(ToVector(end) == endSections);
            for (SectionIndexType i = 0; i < startSections.size(); i++)
            {
               CComPtr<IIndexArray> strands;
               test.Com->GetDebondAtLeftSection(i, &strands);
               Assert::IsTrue(ToVector(strands) == test.Debonding.GetStrandsAtSection(*test.Strands, Native::GirderEnd::Start, startSections[i]));
            }
            for (SectionIndexType i = 0; i < endSections.size(); i++)
            {
               CComPtr<IIndexArray> strands;
               test.Com->GetDebondAtRightSection(i, &strands);
               Assert::IsTrue(ToVector(strands) == test.Debonding.GetStrandsAtSection(*test.Strands, Native::GirderEnd::End, endSections[i]));
            }
         }
      }

      TEST_METHOD(DebondedRows)
      {
         unsigned nCompared = 0;
         for (unsigned seed = 0; seed < nCases; seed++)
         {
            const auto test = Create(seed);
            const auto& strands = *test.Strands;
            for (RowIndexType rowIdx = 0; rowIdx < strands.GetRows().size(); rowIdx++)
            {
               StrandIndexType count;
               test.Com->get_StrandDebondInRow(rowIdx, &count);
               Assert::AreEqual(count, test.Debonding.GetStrandCountInRow(strands, rowIdx));
               VARIANT_BOOL isDebonded;
               test.Com->IsExteriorStrandDebondedInRow(rowIdx, &isDebonded);
               Assert::AreEqual(isDebonded == VARIANT_TRUE, test.Debonding.IsExteriorStrandDebonded(strands, rowIdx));

               const auto configurations = test.Debonding.GetConfigurations(strands, rowIdx);
               IndexType nConfigurations;
               test.Com->GetDebondedConfigurationCountByRow(rowIdx, &nConfigurations);
               Assert::AreEqual(nConfigurations, (IndexType)configurations.size());
               for (IndexType i = 0; i < nConfigurations; i++)
               {
                  Float64 start, end, x, y;
                  IndexType nStrands;
                  test.Com->GetDebondConfigurationByRow(rowIdx, i, &start, &end, &x, &y, &nStrands);
                  Assert::AreEqual(start, configurations[i].Start);
                  Assert::AreEqual(end, configurations[i].End);
                  Assert::AreEqual(nStrands, (IndexType)configurations[i].Strands.size());
                  if (test.HasSingleAwayFromCenter) continue; // COM has a single strand at X here, but at the center in GetStrandPositions
                  Float64 sumX = 0.0;
                  Float64 sumY = 0.0;
                  for (const auto strandIdx : configurations[i].Strands)
                  {
                     sumX += strands.GetStrands()[strandIdx].X();
                     sumY += strands.GetStrands()[strandIdx].Y();
                  }
                  Assert::AreEqual(x, sumX / nStrands, 1.0e-14);
                  Assert::AreEqual(y, sumY / nStrands, 1.0e-14);
                  nCompared++;
               }
            }
         }
         Assert::IsTrue(10 < nCompared);
      }
   };
}
