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

namespace GenericBridgeUnitTests
{
   // The pier of these tests, looking ahead on station. The deck slopes 0.1 down each way from the crown at the alignment,
   // to past the ends of the cross beam.
   //
   //    curb line       alignment (Xp = 0)      curb line
   //    Xp = -20              |                 Xp = 20
   //    Xcl = 0            Xcl = 20             Xcl = 40
   //          |-4-|---10---|--2...                         overhang 4, spaces 10 and 14, overhang 5
   //              0        1              2                columns; column 1 is the reference, 2 right of the alignment
   TEST_CLASS(TestPier)
   {
      CComPtr<IPierEx> m_Pier;
      CComPtr<IColumnLayout> m_Columns;
      CComPtr<IBasicCrossBeam> m_CrossBeam;
      CComPtr<IBearingLayout> m_Bearings;

   public:
      TEST_METHOD_INITIALIZE(CreatePier)
      {
         Assert::AreEqual(S_OK, m_Pier.CoCreateInstance(CLSID_Pier));
         m_Pier->put_CurbLineOffset(qcbLeft, -20.0);
         m_Pier->put_CurbLineOffset(qcbRight, 20.0);
         m_Pier->put_DeckThickness(0.5);

         CComPtr<IPoint2dCollection> deck;
         deck.CoCreateInstance(CLSID_Point2dCollection);
         for (const auto& [x, y] : { std::pair(-30.0, 97.0), std::pair(0.0, 100.0), std::pair(30.0, 97.0) })
         {
            CComPtr<IPoint2d> point;
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(x, y);
            deck->Add(point);
         }
         m_Pier->putref_DeckProfile(deck);

         m_Columns.CoCreateInstance(CLSID_ColumnLayout);
         m_Columns->put_Uniform(VARIANT_FALSE);
         m_Columns->put_ColumnCount(3);
         m_Columns->put_Spacing(0, 10.0);
         m_Columns->put_Spacing(1, 14.0);
         m_Columns->put_Overhang(qcbLeft, 4.0);
         m_Columns->put_Overhang(qcbRight, 5.0);
         m_Columns->SetReferenceColumn(1, 2.0);
         m_Pier->putref_ColumnLayout(m_Columns);

         m_CrossBeam.CoCreateInstance(CLSID_BasicCrossBeam);
         m_CrossBeam->put_HU(1.0);
         m_CrossBeam->put_H1L(3.0);
         m_CrossBeam->put_H1R(3.0);
         m_CrossBeam->put_H2L(2.0);
         m_CrossBeam->put_H2R(2.0);
         m_CrossBeam->put_X2L(3.0);
         m_CrossBeam->put_X2R(3.0);
         m_Pier->putref_CrossBeam(m_CrossBeam);

         m_Bearings.CoCreateInstance(CLSID_BearingLayout);
         m_Bearings->put_BearingLineCount(1);
         m_Bearings->put_BearingCount(0, 3);
         m_Bearings->put_Spacing(0, 0, 6.0);
         m_Bearings->put_Spacing(0, 1, 8.0);
         m_Bearings->SetReferenceBearing(0, 1, -1.0);
         m_Pier->putref_BearingLayout(m_Bearings);
      }

      TEST_METHOD(ColumnsAreLaidOutFromTheReferenceColumn)
      {
         const double offset[] = { -8.0, 2.0, 16.0 }; // from the alignment
         const double location[] = { 4.0, 14.0, 28.0 }; // from the left end of the cross beam
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            Float64 value;
            Assert::AreEqual(S_OK, m_Columns->get_ColumnOffset(i, &value));
            Assert::AreEqual(offset[i], value, TOLERANCE);
            Assert::AreEqual(S_OK, m_Columns->get_ColumnLocation(i, &value));
            Assert::AreEqual(location[i], value, TOLERANCE);
         }
         Float64 value;
         Assert::AreEqual(E_INVALIDARG, m_Columns->get_ColumnOffset(3, &value));
         Assert::AreEqual(E_INVALIDARG, m_Columns->get_ColumnLocation(3, &value));
         m_Columns->get_ColumnLayoutWidth(&value);
         Assert::AreEqual(24.0, value, TOLERANCE);
      }

      TEST_METHOD(UniformSpacingLocatesColumns)
      {
         m_Columns->put_Uniform(VARIANT_TRUE);
         m_Columns->put_Spacing(0, 12.0);
         const double offset[] = { -10.0, 2.0, 14.0 };
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            Float64 value;
            m_Columns->get_ColumnOffset(i, &value);
            Assert::AreEqual(offset[i], value, TOLERANCE);
            m_Columns->get_ColumnLocation(i, &value);
            Assert::AreEqual(4.0 + 12.0 * i, value, TOLERANCE);
         }
      }

      TEST_METHOD(ColumnLocationIsFromTheBottomCornerOfATaperedEnd)
      {
         m_CrossBeam->put_X1L(1.0);
         Float64 value;
         m_Columns->get_ColumnLocation(1, &value);
         Assert::AreEqual(13.0, value, TOLERANCE);
      }

      TEST_METHOD(CrossBeamLengths)
      {
         m_CrossBeam->put_X1L(1.0);
         m_CrossBeam->put_X1R(2.0);
         Float64 value;
         m_CrossBeam->get_Length(xblTopUpperXBeam, &value);
         Assert::AreEqual(33.0, value, TOLERANCE); // 4 + 10 + 14 + 5
         m_CrossBeam->get_Length(xblBottomXBeam, &value);
         Assert::AreEqual(30.0, value, TOLERANCE);
      }

      TEST_METHOD(CoordinatesConvertBothWays)
      {
         Float64 value;
         m_Pier->ConvertPierToCurbLineCoordinate(0.0, &value);
         Assert::AreEqual(20.0, value, TOLERANCE);
         m_Pier->ConvertPierToCrossBeamCoordinate(2.0, &value);
         Assert::AreEqual(14.0, value, TOLERANCE); // column 1
         m_Pier->ConvertCrossBeamToPierCoordinate(14.0, &value);
         Assert::AreEqual(2.0, value, TOLERANCE);
         m_Pier->ConvertCrossBeamToCurbLineCoordinate(14.0, &value);
         Assert::AreEqual(22.0, value, TOLERANCE);
         m_Pier->ConvertCurbLineToCrossBeamCoordinate(22.0, &value);
         Assert::AreEqual(14.0, value, TOLERANCE);
      }

      TEST_METHOD(SkewLengthensThePlaneOfThePier)
      {
         CComPtr<IAngle> skew;
         skew.CoCreateInstance(CLSID_Angle);
         skew->put_Value(M_PI / 3);
         m_Pier->putref_SkewAngle(skew);
         Float64 value;
         m_Pier->get_CurbToCurbWidth(clmNormalToAlignment, &value);
         Assert::AreEqual(40.0, value, TOLERANCE);
         m_Pier->get_CurbToCurbWidth(clmPlaneOfPier, &value);
         Assert::AreEqual(80.0, value, TOLERANCE); // 40/cos(60 deg)
      }

      TEST_METHOD(ElevationsFollowTheDeck)
      {
         Float64 value;
         m_Pier->get_CurbLineElevation(qcbLeft, &value);
         Assert::AreEqual(98.0, value, TOLERANCE);
         m_Pier->get_Elevation(20.0, &value); // the crown
         Assert::AreEqual(100.0, value, TOLERANCE);

         // Deck, less the deck's thickness (0.5) and the upper (1) and lower cross beam.
         // The taper's lower corner is H1 + H2 = 5 below the top at the end of the cross beam. The deck rises 0.3 from there to the
         // corner, so the lower cross beam is 5.3 deep at the tapers (3 and 30 from the left end) and 5 at the crown (at 12).
         const double top[] = { 99.2 - 1.5 - (5.0 + 0.3*8/9), 99.8 - 1.5 - (5.0 + 0.3*2/18), 98.4 - 1.5 - (5.0 + 0.3*16/18) };
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            m_Columns->get_TopColumnElevation(i, &value);
            Assert::AreEqual(top[i], value, TOLERANCE);
         }
      }

      TEST_METHOD(ColumnsAreDefinedByHeightOrBaseElevation)
      {
         CComPtr<IColumn> byHeight, byElevation;
         m_Columns->get_Column(0, &byHeight);
         m_Columns->get_Column(1, &byElevation);
         Float64 value;
         Assert::AreEqual(S_OK, byHeight->put_Height(20.0));
         byHeight->get_BaseElevation(&value);
         Assert::AreEqual(97.7 - 5.0 - 0.3*8/9 - 20.0, value, TOLERANCE); // see ElevationsFollowTheDeck
         Assert::AreEqual(S_OK, byElevation->put_BaseElevation(70.0));
         byElevation->get_Height(&value);
         Assert::AreEqual(98.3 - 5.0 - 0.3*2/18 - 70.0, value, TOLERANCE);
         Assert::AreEqual(E_INVALIDARG, byHeight->put_Height(-1.0));
         byHeight->put_BaseOffset(15.0);
         byHeight->get_Length(&value);
         Assert::AreEqual(25.0, value, TOLERANCE); // 15-20-25 triangle
      }

      TEST_METHOD(BearingsAreLaidOutFromTheReferenceBearing)
      {
         const double offset[] = { -7.0, -1.0, 7.0 };
         for (IndexType i = 0; i < 3; i++)
         {
            Float64 value;
            Assert::AreEqual(S_OK, m_Bearings->get_BearingOffset(0, i, &value));
            Assert::AreEqual(offset[i], value, TOLERANCE);
            Assert::AreEqual(S_OK, m_Bearings->get_BearingLocation(0, i, &value));
            Assert::AreEqual(offset[i] + 12.0, value, TOLERANCE); // the alignment is 12 from the end of the cross beam
         }
         Float64 value;
         Assert::AreEqual(E_INVALIDARG, m_Bearings->get_BearingOffset(0, 3, &value));
         m_Bearings->get_BearingElevation(0, 1, &value);
         Assert::AreEqual(98.4, value, TOLERANCE); // deck 99.9, less the deck and the upper cross beam
      }

      TEST_METHOD(ChangingTheNumberOfColumnsKeepsTheOnesOnTheLeft)
      {
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            CComPtr<IColumn> column;
            m_Columns->get_Column(i, &column);
            column->put_Height(10.0 * (i + 1));
         }
         m_Columns->put_ColumnCount(5); // new columns copy the last one
         CheckColumns({ 10.0, 20.0, 30.0, 30.0, 30.0 }, { 10.0, 14.0, 14.0, 14.0 });
         m_Columns->put_ColumnCount(2);
         CheckColumns({ 10.0, 20.0 }, { 10.0 });
         Assert::IsTrue(FAILED(m_Columns->put_ColumnCount(0)));
         CheckColumns({ 10.0, 20.0 }, { 10.0 });
      }

      TEST_METHOD(RemovingColumns)
      {
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            CComPtr<IColumn> column;
            m_Columns->get_Column(i, &column);
            column->put_Height(10.0 * (i + 1));
         }
         Assert::AreEqual(E_INVALIDARG, m_Columns->Remove(2, 2)); // there is only one from there on
         Assert::AreEqual(E_INVALIDARG, m_Columns->Remove(1, 0));
         Assert::AreEqual(GB_E_LESS_THAN_MIN_COLUMNS, m_Columns->Remove(0, 3));
         Assert::AreEqual(S_OK, m_Columns->Remove(1, 1)); // goes with the space on its left
         CheckColumns({ 10.0, 30.0 }, { 14.0 });
         Assert::AreEqual(S_OK, m_Columns->Remove(0, 1));
         CheckColumns({ 30.0 }, {});
      }

      TEST_METHOD(BadColumnInputIsRefused)
      {
         Assert::AreEqual(GB_E_SPACING, m_Columns->put_Spacing(0, 0.0));
         Assert::AreEqual(GB_E_SPACEINDEX, m_Columns->put_Spacing(2, 5.0));
         Assert::AreEqual(GB_E_OVERHANG, m_Columns->put_Overhang(qcbLeft, -1.0));
      }

      TEST_METHOD(TopRebarFollowsTheTopOfTheCrossBeam)
      {
         CComPtr<IRebar> rebar;
         rebar.CoCreateInstance(CLSID_Rebar);
         rebar->Init(CComBSTR("Bar"), 29000.0, 0.490, 90.0, 60.0, 0.5, 0.2, 0);
         CComPtr<IFixedLengthRebarLayoutItem> item;
         item.CoCreateInstance(CLSID_FixedLengthRebarLayoutItem);
         item->put_Start(1.0);
         item->put_End(32.0);
         CComPtr<ICrossBeamRebarPattern> pattern;
         Assert::AreEqual(S_OK, pattern.CoCreateInstance(CLSID_CrossBeamRebarPattern));
         pattern->putref_Rebar(rebar);
         pattern->putref_RebarLayoutItem(item);
         pattern->putref_CrossBeam(m_CrossBeam);
         pattern->put_Datum(xbTop);
         pattern->put_Cover(0.2);
         pattern->put_Count(3);
         pattern->put_Spacing(2.0);
         for (IndexType i = 0; i < 3; i++)
         {
            CComPtr<IPoint2d> point;
            Assert::AreEqual(S_OK, pattern->get_Location(13.0, i, &point)); // 14 from the end of the cross beam, 2 right of the alignment
            Float64 x, y;
            point->Location(&x, &y);
            Assert::AreEqual(2.0 * i - 2.0, x, TOLERANCE);
            Assert::AreEqual(100.0 - 0.2 - 0.5 - 0.45, y, TOLERANCE); // crown, deck slope, deck, cover and half a bar
         }
         CComPtr<IPoint2d> point;
         Assert::AreEqual(E_INVALIDARG, pattern->get_Location(13.0, 3, &point)); // there are bars 0 to 2
      }
   private:
      void CheckColumns(const std::vector<double>& heights, const std::vector<double>& spaces)
      {
         ColumnIndexType nColumns;
         m_Columns->get_ColumnCount(&nColumns);
         Assert::IsTrue(heights.size() == nColumns);
         for (ColumnIndexType i = 0; i < nColumns; i++)
         {
            CComPtr<IColumn> column;
            Assert::AreEqual(S_OK, m_Columns->get_Column(i, &column));
            Float64 height;
            column->get_Height(&height);
            Assert::AreEqual(heights[i], height, TOLERANCE);
            IndexType index;
            column->get_Index(&index);
            Assert::IsTrue(index == i);
         }
         for (SpacingIndexType i = 0; i < spaces.size(); i++)
         {
            Float64 space;
            Assert::AreEqual(S_OK, m_Columns->get_Spacing(i, &space));
            Assert::AreEqual(spaces[i], space, TOLERANCE);
         }
      }
   };
}
