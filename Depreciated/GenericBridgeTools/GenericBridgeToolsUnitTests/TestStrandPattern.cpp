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
#include "TestHelpers.h"

namespace GenericBridgeToolsUnitTests
{
   TEST_CLASS(TestStrandPattern)
   {
   public:
      TEST_METHOD(PropertiesAndErrors);
   };

void TestStrandPattern::PropertiesAndErrors()
{
   CComPtr<IStrandGrid> strand_grid;
   Assert::AreEqual(S_OK, strand_grid.CoCreateInstance(CLSID_StrandGrid));


   Assert::AreEqual(E_INVALIDARG, strand_grid->AddGridPoint(nullptr));
   /////////////////////////////////////////////////////////
   // Create a simple strand pattern... 2" x 2" grid
   // three rows of 5 strands
   for ( int row = 0; row < 3; row++ )
   {
      Float64 y = (row+1)*2;
      for ( int strand = 0; strand < 3; strand++ )
      {
         Float64 x = strand*2;
         CComPtr<IPoint2d> p;
         p.CoCreateInstance(CLSID_Point2d);
         p->Move(x,y);
         Assert::AreEqual(S_OK, strand_grid->AddGridPoint(p));
      }
   }

   GridIndexType gridCount;
   Assert::AreEqual(E_POINTER, strand_grid->get_GridPointCount(nullptr));
   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 9);

   CComPtr<IPoint2dCollection> points;
   Assert::AreEqual(E_POINTER, strand_grid->get_GridPoints(nullptr));
   Assert::AreEqual(S_OK, strand_grid->get_GridPoints(&points));

   Assert::AreEqual(S_OK, strand_grid->ClearGridPoints());
   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 0);

   Assert::AreEqual(E_INVALIDARG, strand_grid->AddGridPoints(nullptr));
   Assert::AreEqual(S_OK, strand_grid->AddGridPoints(points));
   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 9);

   CComPtr<IPoint2d> p;
   Assert::AreEqual(E_INVALIDARG, strand_grid->get_GridPoint(-1,&p));
   Assert::AreEqual(E_INVALIDARG, strand_grid->get_GridPoint(10000,&p));
   Assert::AreEqual(E_POINTER, strand_grid->get_GridPoint(0,nullptr));
   int i = 0;
   for ( int row = 0; row < 3; row++ )
   {
      Float64 y = (row+1)*2;
      for ( int strand = 0; strand < 3; strand++ )
      {
         Float64 x = strand*2;

         p.Release();
         Assert::AreEqual(S_OK, strand_grid->get_GridPoint(i++,&p));

         Float64 _x,_y;
         p->get_X(&_x);
         p->get_Y(&_y);

         Assert::AreEqual(_x, x, TOLERANCE);
         Assert::AreEqual(_y, y, TOLERANCE);
      }
   }

   Assert::AreEqual(E_INVALIDARG, strand_grid->RemoveGridPoint(-1));
   Assert::AreEqual(E_INVALIDARG, strand_grid->RemoveGridPoint(1000));
   Assert::AreEqual(S_OK, strand_grid->RemoveGridPoint(0));
   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 8);

   strand_grid->ClearGridPoints();
   strand_grid->AddGridPoints(points);

   Assert::AreEqual(E_POINTER, strand_grid->get_GridPointCount(nullptr));
   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 9);

   CComPtr<IRect2d> box;
   Assert::AreEqual(S_OK, strand_grid->GridBoundingBox(&box));

   Float64 dval;
   box->get_Top(&dval);
   Assert::IsTrue(dval == 6.0);
   box->get_Bottom(&dval);
   Assert::IsTrue(dval == 2.0);

   // this should be the full strand pattern... strand pattern point and strand point will always
   // be the same for this case because point reflection is enabled
   i = 0;
   for ( int row = 0; row < 3; row++ )
   {
      Float64 y = (row+1)*2;
      for ( int strand = 0; strand < 3; strand++ )
      {
         Float64 x = strand*2;

         p.Release();
         Assert::AreEqual(S_OK, strand_grid->get_GridPoint(i,&p));

         Float64 _x,_y;
         p->get_X(&_x);
         p->get_Y(&_y);

         Assert::AreEqual(_x, x, TOLERANCE);
         Assert::AreEqual(_y, y, TOLERANCE);

         i++;

      }
   }

   CComQIPtr<IStrandGridFiller> strand_filler(strand_grid);

   StrandIndexType nStrands;
   Assert::AreEqual(E_POINTER, strand_filler->get_MaxStrandCount(nullptr));
   Assert::AreEqual(S_OK, strand_filler->get_MaxStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 15);

   Assert::AreEqual(E_POINTER, strand_filler->GetMaxStrandFill(nullptr));
   CComPtr<IIndexArray> fill_array;
   Assert::AreEqual(S_OK, strand_filler->GetMaxStrandFill(&fill_array));

   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(fill_array));

   Assert::AreEqual(E_POINTER, strand_filler->GetStrandCount(nullptr));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 15);

   fill_array->put_Item(0,0);
   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(fill_array));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 14);

   fill_array->put_Item(0,2);
   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(fill_array));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 16);

   Assert::AreEqual(S_OK, strand_filler->RemoveAllStrands());
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 0);

   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(fill_array));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 16);

   CComPtr<IIndexArray> new_array;
   new_array.CoCreateInstance(CLSID_IndexArray);
   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(new_array));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 0);

   Assert::AreEqual(S_OK, strand_filler->putref_StrandFill(fill_array));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 16);

   points.Release();
   IndexType count;
   Assert::AreEqual(E_POINTER, strand_filler->GetStrandPositions(nullptr));
   Assert::AreEqual(S_OK, strand_filler->GetStrandPositions(&points));
   points->get_Count(&count);
   Assert::IsTrue(count == 16);

   Assert::AreEqual(E_POINTER, strand_filler->get_StrandBoundingBox(nullptr));
   box.Release();
   Assert::AreEqual(S_OK, strand_filler->get_StrandBoundingBox(&box));
   box->get_Top(&dval);
   Assert::IsTrue(dval == 6.0);
   box->get_Bottom(&dval);
   Assert::IsTrue(dval == 2.0);
   box->get_Left(&dval);
   Assert::IsTrue(dval == -4.0);
   box->get_Right(&dval);
   Assert::IsTrue(dval == 4.0);

   Float64 x, y;
   Assert::AreEqual(S_OK, strand_filler->get_CG(&x,&y));
   Assert::IsTrue(x == 0.0);
   Assert::IsTrue(y == 3.875);

   Assert::AreEqual(S_OK, strand_filler->get_FilledGridBounds(&x,&y));
   Assert::IsTrue(x == 2.0);
   Assert::IsTrue(y == 6.0);

   Assert::AreEqual(E_POINTER, strand_filler->StrandIndexToGridIndex(3, nullptr));
   Assert::AreEqual(S_OK, strand_filler->StrandIndexToGridIndex(3, &gridCount));
   Assert::IsTrue(gridCount == 1);
   Assert::AreEqual(S_OK, strand_filler->StrandIndexToGridIndex(11, &gridCount));
   Assert::IsTrue(gridCount == 6);

   RowIndexType nRows;
   Assert::AreEqual(E_POINTER, strand_filler->get_RowsWithStrand(nullptr));
   Assert::AreEqual(S_OK, strand_filler->get_RowsWithStrand(&nRows));
   Assert::IsTrue(nRows == 3);

   Assert::AreEqual(E_INVALIDARG, strand_filler->get_NumStrandsInRow(-1,&nStrands));
   Assert::AreEqual(E_INVALIDARG, strand_filler->get_NumStrandsInRow(10,&nStrands));
   Assert::AreEqual(E_POINTER, strand_filler->get_NumStrandsInRow( 0,nullptr));
   Assert::AreEqual(S_OK, strand_filler->get_NumStrandsInRow( 0,&nStrands));
   Assert::IsTrue(nStrands == 6);
   Assert::AreEqual(S_OK, strand_filler->get_NumStrandsInRow( 1,&nStrands));
   Assert::IsTrue(nStrands == 5);
   Assert::AreEqual(S_OK, strand_filler->get_NumStrandsInRow( 2,&nStrands));
   Assert::IsTrue(nStrands == 5);

   // Ex functions
   new_array->Add(1);
   new_array->Add(2);
   new_array->Add(0);
   new_array->Add(1);
   new_array->Add(2);

   Assert::AreEqual(S_OK, strand_filler->SetStrandAdjustment( 0.0, 2.5));
   Assert::AreEqual(E_POINTER, strand_filler->GetStrandAdjustment(&dval, nullptr));
   Assert::AreEqual(E_POINTER, strand_filler->GetStrandAdjustment(nullptr,&dval));
   Assert::AreEqual(S_OK, strand_filler->GetStrandAdjustment( &dval,&dval));
   Assert::IsTrue(dval == 2.5);


   Assert::AreEqual(E_POINTER, strand_filler->GetStrandCountEx( new_array,nullptr));
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetStrandCountEx( nullptr,&nStrands));
   Assert::AreEqual(S_OK, strand_filler->GetStrandCountEx( new_array,&nStrands));
   Assert::IsTrue(nStrands == 6);

   points.Release();
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetStrandPositionsEx(nullptr,&points));
   Assert::AreEqual(E_POINTER, strand_filler->GetStrandPositionsEx(new_array,nullptr));
   Assert::AreEqual(S_OK, strand_filler->GetStrandPositionsEx(new_array,&points));
   points->get_Count(&count);
   Assert::IsTrue(count == 6);

   box.Release();
   Assert::AreEqual(E_INVALIDARG, strand_filler->get_StrandBoundingBoxEx(nullptr,&box));
   Assert::AreEqual(E_POINTER, strand_filler->get_StrandBoundingBoxEx(new_array,nullptr));
   Assert::AreEqual(S_OK, strand_filler->get_StrandBoundingBoxEx(new_array,&box));
   box->get_Top(&dval);
   Assert::IsTrue(dval == 6.5);
   box->get_Bottom(&dval);
   Assert::IsTrue(dval == 4.5);
   box->get_Left(&dval);
   Assert::IsTrue(dval == -2.0);
   box->get_Right(&dval);
   Assert::IsTrue(dval == 2.0);

   Assert::AreEqual(E_INVALIDARG, strand_filler->get_CGEx(nullptr,&x,&y));
   Assert::AreEqual(S_OK, strand_filler->get_CGEx(new_array,&x,&y));
   Assert::IsTrue(x == 0.0);
   Assert::IsTrue(y == 5.5);

   Assert::AreEqual(E_POINTER, strand_filler->StrandIndexToGridIndexEx(new_array,3, nullptr));
   Assert::AreEqual(S_OK, strand_filler->StrandIndexToGridIndexEx(new_array,4, &gridCount));
   Assert::IsTrue(gridCount == 4);
   Assert::AreEqual(E_INVALIDARG, strand_filler->StrandIndexToGridIndexEx(new_array,11, &gridCount));

   Assert::AreEqual(S_OK, strand_filler->GetStrandDebondCount(wdblEither,&nStrands));
   Assert::IsTrue(nStrands == 0);

   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondedStrandsByGridIndex(&fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 0);

   Assert::AreEqual(S_OK, strand_grid->get_GridPointCount(&gridCount));
   Assert::IsTrue(gridCount == 9);


   Float64 dl, dr;
   for (IndexType is = 0; is < count; is++)
   {
      Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByGridIndex(is,&x,&y,&dl, &dr));
      Assert::IsTrue(dl == 0.0);
      Assert::IsTrue(dr == 0.0);

      Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByGridIndex(is,1.0, 20.0, &x, &y, &dl, &dr));
      Assert::IsTrue(dl == 1.0);
      Assert::IsTrue(dr == 19.0);
   }

   Assert::AreEqual(E_INVALIDARG, strand_filler->GetDebondLengthByGridIndex(55, &x, &y,&dl, &dr));

   Assert::AreEqual(S_OK, strand_filler->GetStrandCount(&nStrands));
   Assert::IsTrue(nStrands == 16);
   for (StrandIndexType is = 0; is<nStrands; is++)
   {
      Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(is, &x, &y,&dl, &dr));
      Assert::IsTrue(dl == 0.0);
      Assert::IsTrue(dr == 0.0);

      Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(is, 1.0, 20.0, &x, &y, &dl, &dr));
      Assert::IsTrue(dl == 1.0);
      Assert::IsTrue(dr == 19.0);
   }

   Assert::AreEqual(S_OK, strand_filler->get_RowsWithStrand(&nRows));
   Assert::IsTrue(nRows == 3);

   Assert::AreEqual(S_OK, strand_filler->get_StrandDebondInRow(2, &nStrands));
   Assert::IsTrue(nStrands == 0);

   VARIANT_BOOL bDebonded;
   Assert::AreEqual(S_OK, strand_filler->IsExteriorStrandDebondedInRow(1, &bDebonded));
   Assert::IsTrue(bDebonded == VARIANT_FALSE);

   Assert::AreEqual(E_INVALIDARG, strand_filler->IsExteriorStrandDebondedInRow(4, &bDebonded));


   CComPtr<IDblArray> alft, argt;
   Assert::AreEqual(S_OK, strand_filler->GetDebondSections(&alft, &argt));
   Assert::AreEqual(S_OK, alft->get_Count(&count));
   Assert::IsTrue(count == 0);
   Assert::AreEqual(S_OK, argt->get_Count(&count));
   Assert::IsTrue(count == 0);

   fill_array.Release();
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetDebondAtLeftSection(0, &fill_array));
   fill_array.Release();
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetDebondAtRightSection(0, &fill_array));

   // this can result in unsymmetrical debonding... only one strand is debonded
   Assert::AreEqual(E_INVALIDARG, strand_filler->DebondStrandByGridIndex(50,2.0,3.0));
   Assert::AreEqual(S_OK, strand_filler->DebondStrandByGridIndex(3,2.0,3.0));
   Assert::AreEqual(S_OK, strand_filler->DebondStrandByGridIndex(5,3.0,4.0));
   Assert::AreEqual(S_OK, strand_filler->DebondStrandByGridIndex(8,5.0,6.0));

   Assert::AreEqual(S_OK, strand_filler->GetStrandDebondCount(wdblEither,&nStrands));
   Assert::IsTrue(nStrands == 5);

   Float64 l1, l2;
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetDebondLengthByGridIndex(50, &x, &y,&l1,&l2));
   Assert::AreEqual(E_POINTER, strand_filler->GetDebondLengthByGridIndex(0, &x, &y,nullptr,&l2));
   Assert::AreEqual(E_POINTER, strand_filler->GetDebondLengthByGridIndex(0, &x, &y,&l1,nullptr));
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByGridIndex(0, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByGridIndex(1, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByGridIndex(3, &x, &y,&l1,&l2));
   Assert::AreEqual(2.0, l1, TOLERANCE);
   Assert::AreEqual(3.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByGridIndex(4, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByGridIndex(5, &x, &y,&l1,&l2));
   Assert::AreEqual(3.0, l1, TOLERANCE);
   Assert::AreEqual(4.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByGridIndex(8, &x, &y,&l1,&l2));
   Assert::AreEqual(5.0, l1, TOLERANCE);
   Assert::AreEqual(6.0, l2, TOLERANCE);

   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(0, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(1, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(2, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(3, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(4, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(5, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByPositionIndex(6, &x, &y,&l1,&l2));
   Assert::AreEqual(2.0, l1, TOLERANCE);
   Assert::AreEqual(3.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(7, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(8, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByPositionIndex(9, &x, &y,&l1,&l2));
   Assert::AreEqual(3.0, l1, TOLERANCE);
   Assert::AreEqual(4.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByPositionIndex(10, &x, &y,&l1,&l2));
   Assert::AreEqual(3.0, l1, TOLERANCE);
   Assert::AreEqual(4.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(11, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(12, &x, &y,&l2,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetDebondLengthByPositionIndex(13, &x, &y,&l1,&l2)); // not debonded
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByPositionIndex(14, &x, &y,&l1,&l2));
   Assert::AreEqual(5.0, l1, TOLERANCE);
   Assert::AreEqual(6.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetDebondLengthByPositionIndex(15, &x, &y,&l1,&l2));
   Assert::AreEqual(5.0, l1, TOLERANCE);
   Assert::AreEqual(6.0, l2, TOLERANCE);
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetDebondLengthByPositionIndex(16, &x, &y,&l1,&l2));

   Assert::AreEqual(E_INVALIDARG, strand_filler->get_StrandDebondInRow(-1,&nStrands));
   Assert::AreEqual(E_INVALIDARG, strand_filler->get_StrandDebondInRow(4,&nStrands));
   Assert::AreEqual(E_POINTER, strand_filler->get_StrandDebondInRow(0,nullptr));
   Assert::AreEqual(S_OK, strand_filler->get_StrandDebondInRow(0,&nStrands));
   Assert::IsTrue(nStrands == 0);
   Assert::AreEqual(S_OK, strand_filler->get_StrandDebondInRow(1,&nStrands));
   Assert::IsTrue(nStrands == 3);
   Assert::AreEqual(S_OK, strand_filler->get_StrandDebondInRow(2,&nStrands));
   Assert::IsTrue(nStrands == 2);

   Assert::AreEqual(E_INVALIDARG, strand_filler->IsExteriorStrandDebondedInRow(-1,&bDebonded));
   Assert::AreEqual(E_INVALIDARG, strand_filler->IsExteriorStrandDebondedInRow(10,&bDebonded));
   Assert::AreEqual(E_POINTER, strand_filler->IsExteriorStrandDebondedInRow(0,nullptr));
   Assert::AreEqual(S_OK, strand_filler->IsExteriorStrandDebondedInRow(0,&bDebonded));
   Assert::IsTrue(bDebonded == VARIANT_FALSE);
   Assert::AreEqual(S_OK, strand_filler->IsExteriorStrandDebondedInRow(1,&bDebonded));
   Assert::IsTrue(bDebonded == VARIANT_TRUE);
   Assert::AreEqual(S_OK, strand_filler->IsExteriorStrandDebondedInRow(2,&bDebonded));
   Assert::IsTrue(bDebonded == VARIANT_TRUE);

   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(0, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 5);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(2, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 4); // a strand is bonded at the very end of its debonded length
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(2.5, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 4);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(3, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(3.5, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(6, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 0);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(14, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 0);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(24, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 0);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(35, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetStrandsDebondedByPositionIndex(40, 40.0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 5);
   fill_array.Release();
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetStrandsDebondedByPositionIndex(41, 40.0, &fill_array));
   Assert::AreEqual(E_INVALIDARG, strand_filler->GetStrandsDebondedByPositionIndex(-1, 40.0, &fill_array));


   Assert::AreEqual(E_INVALIDARG, strand_filler->GetBondedLengthByPositionIndex(16,4.0,40, &x, &y,&l1,&l2));

   Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(1,0.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(40.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(1,4.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(4.0, l1, TOLERANCE);
   Assert::AreEqual(36.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(6,4.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(2.0, l1, TOLERANCE);
   Assert::AreEqual(33.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(6,1.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(6,24.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(22.0, l1, TOLERANCE);
   Assert::AreEqual(13.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(7,24.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(24.0, l1, TOLERANCE);
   Assert::AreEqual(16.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(7,40.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(40.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_FALSE, strand_filler->GetBondedLengthByPositionIndex(7,20.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(20.0, l1, TOLERANCE);
   Assert::AreEqual(20.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(9,40.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(9,38.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(0.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);
   Assert::AreEqual(S_OK, strand_filler->GetBondedLengthByPositionIndex(9,36.0,40, &x, &y,&l1,&l2));
   Assert::AreEqual(33.0, l1, TOLERANCE);
   Assert::AreEqual(0.0, l2, TOLERANCE);

   alft.Release();
   argt.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondSections(&alft, &argt));
   Assert::AreEqual(S_OK, alft->get_Count(&count));
   Assert::IsTrue(count == 3);
   Assert::AreEqual(S_OK, argt->get_Count(&count));
   Assert::IsTrue(count == 3);
   Assert::AreEqual(S_OK, alft->get_Item(0, &l1));
   Assert::IsTrue(l1 == 2.0);
   Assert::AreEqual(S_OK, alft->get_Item(1, &l1));
   Assert::IsTrue(l1 == 3.0);
   Assert::AreEqual(S_OK, alft->get_Item(2, &l1));
   Assert::IsTrue(l1 == 5.0);
   Assert::AreEqual(S_OK, argt->get_Item(0, &l1));
   Assert::IsTrue(l1 == 6.0);
   Assert::AreEqual(S_OK, argt->get_Item(1, &l1));
   Assert::IsTrue(l1 == 4.0);
   Assert::AreEqual(S_OK, argt->get_Item(2, &l1));
   Assert::IsTrue(l1 == 3.0);

   fill_array.Release();
   IndexType item;
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtLeftSection(0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 1);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 6);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtLeftSection(1, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 9);
   Assert::AreEqual(S_OK, fill_array->get_Item(1, &item));
   Assert::IsTrue(item == 10);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtLeftSection(2, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 14);
   Assert::AreEqual(S_OK, fill_array->get_Item(1, &item));
   Assert::IsTrue(item == 15);

   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtRightSection(0, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 14);
   Assert::AreEqual(S_OK, fill_array->get_Item(1, &item));
   Assert::IsTrue(item == 15);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtRightSection(1, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 2);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 9);
   Assert::AreEqual(S_OK, fill_array->get_Item(1, &item));
   Assert::IsTrue(item == 10);
   fill_array.Release();
   Assert::AreEqual(S_OK, strand_filler->GetDebondAtRightSection(2, &fill_array));
   Assert::AreEqual(S_OK, fill_array->get_Count(&count));
   Assert::IsTrue(count == 1);
   Assert::AreEqual(S_OK, fill_array->get_Item(0, &item));
   Assert::IsTrue(item == 6);

   ///////////////////////////////////////
   // Test Error Info
   CComQIPtr<ISupportErrorInfo> eInfo(strand_filler);
   Assert::IsTrue(eInfo != 0);

   // Interfaces that should be supported
   Assert::AreEqual(S_OK, eInfo->InterfaceSupportsErrorInfo( IID_IStrandGrid ));

   // Interface that is not supported
   Assert::AreEqual(S_FALSE, eInfo->InterfaceSupportsErrorInfo( IID_ISupportErrorInfo ));

   // Test IObjectSafety
   Assert::IsTrue(TestIObjectSafety(strand_grid,IID_IStrandGrid,INTERFACESAFE_FOR_UNTRUSTED_CALLER | INTERFACESAFE_FOR_UNTRUSTED_DATA));

}
}
