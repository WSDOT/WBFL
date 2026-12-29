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
   // Three bars at 6, from 10 to 110 along the member. The row moves from x = 0 to x = 10 on the way, at a height of 5.
   TEST_CLASS(TestRebarLayout)
   {
      static RebarRow::Bars Bars()
      {
         using MyRebar = WBFL::Materials::Rebar;
         RebarRow::Bars bars;
         bars.Rebar = std::make_shared<Rebar>(MyRebar(_T("#5"), MyRebar::Grade60, MyRebar::Type::A615, MyRebar::Size::bs5), 2); // installed in stage 2
         bars.Count = 3;
         bars.Spacing = 6.0;
         bars.LeftHook = HookType::Hook90;
         return bars;
      }

      static StraightRebarRow Row(const RebarRow::Bars& bars)
      {
         return StraightRebarRow(10.0, 110.0, Point2d(0.0, 5.0), Point2d(10.0, 5.0), bars);
      }

      static void CheckRow(RowArrangement arrangement, const std::vector<Point2d>& expected)
      {
         auto bars = Bars();
         bars.Arrangement = arrangement;
         const auto row = Row(bars);
         for (IndexType i = 0; i < expected.size(); i++)
         {
            const auto point = row.GetBarLocation(60.0, i);
            Assert::AreEqual(expected[i].X(), point.X(), 1.0e-9);
            Assert::AreEqual(expected[i].Y(), point.Y(), 1.0e-9);
         }
      }

   public:
      TEST_METHOD(ArrangementPlacesTheBars)
      {
         // half way, the anchor point is at (5,5)
         CheckRow(RowArrangement::AnchorAtLeft, { {5, 5}, {11, 5}, {17, 5} });
         CheckRow(RowArrangement::HorizontallyCentered, { {-1, 5}, {5, 5}, {11, 5} });
         CheckRow(RowArrangement::AnchorAtRight, { {5, 5}, {-1, 5}, {-7, 5} });
         CheckRow(RowArrangement::AnchorAtBottom, { {5, 5}, {5, 11}, {5, 17} });
         CheckRow(RowArrangement::VerticallyCentered, { {5, -1}, {5, 5}, {5, 11} });
         CheckRow(RowArrangement::AnchorAtTop, { {5, 5}, {5, -1}, {5, -7} });
      }

      TEST_METHOD(UnknownArrangement)
      {
         auto bars = Bars();
         bars.Arrangement = static_cast<RowArrangement>(99);
         WBFL::System::ExpectThrow<XProgrammingError>([&] { Row(bars).GetBarLocation(60.0, 0); });
      }

      TEST_METHOD(AssignedRowIsACopy)
      {
         auto bars = Bars();
         const auto row = Row(bars);
         bars.Count = 2;
         auto other = Row(bars);
         other = row;
         Assert::IsTrue(IndexType(3) == other.GetBars().Count);
      }

      TEST_METHOD(ProfileIsAlongTheMember)
      {
         const auto profile = StraightRebarRow(10.0, 110.0, Point2d(0.0, 5.0), Point2d(10.0, 7.0), Bars()).GetProfile();
         Assert::AreEqual((size_t)2, profile.size());
         Assert::IsTrue(profile[0] == Point2d(10.0, 5.0));
         Assert::IsTrue(profile[1] == Point2d(110.0, 7.0));
      }

      TEST_METHOD(RowWithoutLength)
      {
         const StraightRebarRow row(10.0, 10.0, Point2d(1.0, 2.0), Point2d(3.0, 4.0), Bars());
         Assert::IsTrue(row.GetAnchorPoint(10.0) == Point2d(1.0, 2.0));
      }

      TEST_METHOD(RowWithoutBars)
      {
         auto bars = Bars();
         bars.Count = 0;
         RebarLayout layout;
         layout.AddRow(std::make_shared<StraightRebarRow>(Row(bars)));
         Assert::IsTrue(layout.CreateSection(60.0).empty());
         Assert::AreEqual(5.0, layout.GetRows().front()->GetAnchorPoint(60.0).Y()); // the row still has a place
      }

      TEST_METHOD(SectionHasTheBarsAtTheCut)
      {
         RebarLayout layout;
         layout.AddRow(std::make_shared<StraightRebarRow>(Row(Bars())));
         const auto section = layout.CreateSection(35.0, 2);
         Assert::AreEqual((size_t)3, section.size());
         const auto& bar = section[2];
         Assert::AreEqual(8.5, bar.Location.X(), 1.0e-9);
         Assert::AreEqual(5.0, bar.Location.Y(), 1.0e-9);
         Assert::AreEqual(25.0, bar.LeftExtension);
         Assert::AreEqual(75.0, bar.RightExtension);
         Assert::IsTrue(bar.LeftHook == HookType::Hook90);
         Assert::IsTrue(bar.RightHook == HookType::None);
         Assert::IsTrue(bar.Rebar == layout.GetRows().front()->GetBars().Rebar);
         Assert::IsTrue(bar.Row == layout.GetRows().front());
      }

      TEST_METHOD(SectionLeavesOutBarsThatArentThere)
      {
         RebarLayout layout;
         layout.AddRow(std::make_shared<StraightRebarRow>(Row(Bars())));
         Assert::AreEqual((size_t)0, layout.CreateSection(5.0, 2).size()); // before the bars start
         Assert::AreEqual((size_t)0, layout.CreateSection(110.5, 2).size()); // after they end
         Assert::AreEqual((size_t)3, layout.CreateSection(10.0, 2).size()); // right at the start
         Assert::AreEqual((size_t)3, layout.CreateSection(110.0, 2).size()); // right at the end
         Assert::AreEqual((size_t)0, layout.CreateSection(60.0, 1).size()); // not installed yet
         Assert::AreEqual((size_t)3, layout.CreateSection(60.0, 3).size());
         Assert::AreEqual((size_t)3, layout.CreateSection(60.0).size()); // whatever the stage
      }

      TEST_METHOD(BadInput)
      {
         const Point2d point;
         WBFL::System::ExpectThrow<XProgrammingError>([&] { StraightRebarRow(10.0, 9.0, point, point, Bars()); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { StraightRebarRow(10.0, 11.0, point, point, RebarRow::Bars()); }); // no rebar
         WBFL::System::ExpectThrow<XProgrammingError>([&] { Row(Bars()).GetBarLocation(60.0, 3); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { Row(Bars()).GetBarLocation(9.0, 0); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { RebarLayout().AddRow(nullptr); });
      }
   };
}
