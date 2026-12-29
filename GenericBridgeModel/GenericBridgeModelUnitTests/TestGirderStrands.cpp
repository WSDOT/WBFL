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
   TEST_CLASS(TestGirderStrands)
   {
      using Alignment = StrandPath::Alignment;
      using Reference = HarpingPoints::Reference;
      using Measure = HarpingPoints::Measure;

      static WBFL::Geometry::PrecastBeam Beam()
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(10); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(10);
         beam.SetD1(5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(5);
         beam.SetHeight(50); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         return beam;
      }

      // 100 long
      static PrismaticSegment Segment()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         return PrismaticSegment({ 102.0, 1.0, 1.0 }, FlangedGirderSection(Beam()), material);
      }

      static StrandPath Harped()
      {
         return StrandPath({ { 0.0, { { 0.0, -10.0 } } }, { 40.0, { { 1.0, -46.0 } } }, { 60.0, { { 1.0, -46.0 } } }, { 100.0, { { 0.0, -10.0 } } } }, Alignment::Straight);
      }

      static StrandPath Level(const std::vector<Point2d>& strands, Alignment alignment = Alignment::FollowsGirder)
      {
         return StrandPath({ { 0.0, strands }, { 100.0, strands } }, alignment);
      }

      static void AreEqual(const Point2d& expected, const Point2d& actual)
      {
         Assert::AreEqual(expected.X(), actual.X(), 1.0e-9);
         Assert::AreEqual(expected.Y(), actual.Y(), 1.0e-9);
      }

      TEST_METHOD(HarpingPointsFromTheEnds)
      {
         const auto [start, end] = HarpingPoints{ 0.4, 0.3, Reference::EndOfGirder, Measure::FractionOfGirderLength }.GetLocations(100.0, 2.0, 3.0);
         Assert::AreEqual(40.0, start, 1.0e-9);
         Assert::AreEqual(70.0, end, 1.0e-9);
      }

      TEST_METHOD(HarpingPointsFromTheCenter)
      {
         const auto [start, end] = HarpingPoints{ 0.1, 0.2, Reference::CenterOfGirder, Measure::FractionOfSpanLength }.GetLocations(100.0, 2.0, 3.0);
         Assert::AreEqual(50.0 - 9.5, start, 1.0e-9);
         Assert::AreEqual(50.0 + 19.0, end, 1.0e-9);
      }

      TEST_METHOD(HarpingPointsFromTheBearings)
      {
         const auto [start, end] = HarpingPoints{ 30.0, 20.0, Reference::Bearing }.GetLocations(100.0, 2.0, 3.0);
         Assert::AreEqual(32.0, start, 1.0e-9);
         Assert::AreEqual(77.0, end, 1.0e-9);
      }

      TEST_METHOD(HarpingPointsHaveASmallestDistance)
      {
         const auto [start, end] = HarpingPoints{ 0.1, 8.0, Reference::CenterOfGirder, Measure::Distance, 5.0 }.GetLocations(100.0, 0.0, 0.0);
         Assert::AreEqual(45.0, start, 1.0e-9);
         Assert::AreEqual(58.0, end, 1.0e-9);
      }

      TEST_METHOD(HarpingPointsStayOnTheGirder)
      {
         const auto [start, end] = HarpingPoints{ 60.0, 60.0, Reference::CenterOfGirder }.GetLocations(100.0, 0.0, 0.0);
         Assert::AreEqual(0.0, start);
         Assert::AreEqual(100.0, end);
         ExpectThrow<XProgrammingError>([] { HarpingPoints{ -1.0 }.GetLocations(100.0, 0.0, 0.0); });
      }

      TEST_METHOD(EvenStrandsAreTheSameAtTheHarpingPoints)
      {
         Assert::IsTrue(StrandFill{ 2, 2, 0 } == CreateHarpingPointFill({ 2, 2, 0 }, false));
      }

      TEST_METHOD(OddStrandsUseBothPlacesAtTheHarpingPoints)
      {
         Assert::IsTrue(StrandFill{ 2, 2, 1 } == CreateHarpingPointFill({ 1, 2, 2 }, false));
         Assert::IsTrue(StrandFill{ 1, 2, 2 } == CreateHarpingPointFill({ 1, 2, 2 }, true));
         Assert::IsTrue(StrandFill{ 2, 2, 1, 0 } == CreateHarpingPointFill({ 1, 2, 2, 0 }, false));
      }

      TEST_METHOD(HarpedStrandsAreStraightBetweenTheHarpingPoints)
      {
         const auto segment = Segment();
         AreEqual({ 0.5, -28.0 }, Harped().GetStrands(segment, 20.0).front());
         AreEqual({ 1.0, -46.0 }, Harped().GetStrands(segment, 50.0).front());
         AreEqual({ 0.0, -10.0 }, Harped().GetStrands(segment, 100.0).front());
      }

      TEST_METHOD(StrandsAreLevelPastTheLastSection)
      {
         const StrandPath path({ { 5.0, { { 0.0, -10.0 } } }, { 50.0, { { 0.0, -20.0 } } } }, Alignment::Straight);
         const auto segment = Segment();
         AreEqual({ 0.0, -10.0 }, path.GetStrands(segment, 2.0).front());
         AreEqual({ 0.0, -20.0 }, path.GetStrands(segment, 80.0).front());
      }

      TEST_METHOD(StraightStrandsAreLowerInAPrecamberedGirder)
      {
         auto segment = Segment();
         segment.SetPrecamber(3.0);
         AreEqual({ 0.0, -43.0 }, Level({ { 0.0, -40.0 } }, Alignment::Straight).GetStrands(segment, 50.0).front());
         AreEqual({ 0.0, -40.0 }, Level({ { 0.0, -40.0 } }, Alignment::FollowsGirder).GetStrands(segment, 50.0).front());
      }

      TEST_METHOD(SectionsMustMatch)
      {
         ExpectThrow<XProgrammingError>([] { StrandPath({ { 0.0, { { 0.0, 0.0 } } }, { 1.0, {} } }, Alignment::Straight); });
         ExpectThrow<XProgrammingError>([] { StrandPath({ { 1.0, {} }, { 0.0, {} } }, Alignment::Straight); });
         ExpectThrow<XProgrammingError>([] { StrandPath({}, Alignment::Straight); });
      }

      TEST_METHOD(Slopes)
      {
         const auto segment = Segment();
         GirderStrands strands(segment);
         strands.SetStrands(StrandType::Harped, StrandPath({ { 0.0, { { 0.0, -10.0 }, { 0.0, -20.0 } } }, { 40.0, { { 0.0, -46.0 }, { 0.0, -48.0 } } }, { 60.0, { { 0.0, -46.0 }, { 0.0, -48.0 } } } }, Alignment::Straight));
         Assert::AreEqual(-36.0 / 40.0, strands.GetMaxSlope(StrandType::Harped, 40.0), 1.0e-9);
         Assert::AreEqual(-32.0 / 40.0, strands.GetAverageSlope(StrandType::Harped, 10.0), 1.0e-9);
         Assert::AreEqual(0.0, strands.GetMaxSlope(StrandType::Harped, 50.0));
         Assert::AreEqual(0.0, strands.GetMaxSlope(StrandType::Straight, 10.0));
      }

      // two strands at -45, debonded for 10 at the start and 20 at the end, and one at -42
      static GirderStrands Debonded(const GirderSegment& segment)
      {
         GirderStrands strands(segment);
         strands.SetStrands(StrandType::Straight, Level({ { -1.0, -45.0 }, { 1.0, -45.0 }, { 0.0, -42.0 } }), { { 10.0, 20.0 }, { 10.0, 20.0 }, {} });
         return strands;
      }

      TEST_METHOD(DebondedStrandsAreNotInTheCG)
      {
         const auto segment = Segment();
         const auto strands = Debonded(segment);
         AreEqual({ 0.0, -44.0 }, *strands.GetCG(StrandType::Straight, 50.0));
         AreEqual({ 0.0, -42.0 }, *strands.GetCG(StrandType::Straight, 5.0));
         AreEqual({ 0.0, -42.0 }, *strands.GetCG(StrandType::Straight, 95.0));
         Assert::IsFalse(strands.GetCG(StrandType::Harped, 50.0).has_value());
      }

      TEST_METHOD(DebondingAtTheEndOnly)
      {
         const auto segment = Segment();
         GirderStrands strands(segment);
         strands.SetStrands(StrandType::Straight, Level({ { -1.0, -45.0 }, { 0.0, -42.0 } }), { { 0.0, 20.0 }, {} });
         Assert::AreEqual(-42.0, strands.GetCG(StrandType::Straight, 95.0)->Y(), 1.0e-9);
         Assert::IsTrue(strands.IsBonded(StrandType::Straight, 0, 0.0));
      }

      TEST_METHOD(StrandIsBondedWhereItsDebondingEnds)
      {
         const auto segment = Segment();
         const auto strands = Debonded(segment);
         Assert::IsFalse(strands.IsBonded(StrandType::Straight, 0, 9.9));
         Assert::IsTrue(strands.IsBonded(StrandType::Straight, 0, 10.0)); // its debonding ends here
         Assert::IsTrue(strands.IsBonded(StrandType::Straight, 0, 10.1));
         Assert::IsTrue(strands.IsBonded(StrandType::Straight, 0, 80.0));
         Assert::IsFalse(strands.IsBonded(StrandType::Straight, 0, 80.1));
         Assert::IsTrue(strands.IsBonded(StrandType::Straight, 2, 0.0));
      }

      TEST_METHOD(CGOfAllTypes)
      {
         const auto segment = Segment();
         auto strands = Debonded(segment);
         strands.SetStrands(StrandType::Harped, Harped());
         Assert::AreEqual((-45.0 * 2 - 42.0 - 46.0) / 4, strands.GetCG({ StrandType::Straight, StrandType::Harped }, 50.0)->Y(), 1.0e-9);
      }

      TEST_METHOD(DebondingIsForEachStrand)
      {
         const auto segment = Segment();
         GirderStrands strands(segment);
         ExpectThrow<XProgrammingError>([&] { strands.SetStrands(StrandType::Straight, Level({ { 0.0, 0.0 } }), { {}, {} }); });
         ExpectThrow<XProgrammingError>([&] { strands.SetStrands(StrandType::Straight, Level({ { 0.0, 0.0 } }), { { -1.0, 0.0 } }); });
      }

      TEST_METHOD(ProfileOfADebondedStrand)
      {
         const auto segment = Segment();
         const auto profile = Debonded(segment).CreateProfile(StrandType::Straight, 0);
         Assert::AreEqual(size_t(2), profile.size());
         AreEqual({ 10.0, -45.0 }, profile.front());
         AreEqual({ 80.0, -45.0 }, profile.back());
      }

      TEST_METHOD(ProfileOfAHarpedStrand)
      {
         const auto segment = Segment();
         GirderStrands strands(segment);
         strands.SetStrands(StrandType::Harped, Harped());
         const auto profile = strands.CreateProfile(StrandType::Harped, 0);
         Assert::AreEqual(size_t(4), profile.size());
         AreEqual({ 40.0, -46.0 }, profile[1]);
      }

      TEST_METHOD(ProfileFollowsThePrecamber)
      {
         auto segment = Segment();
         segment.SetPrecamber(3.0);
         GirderStrands strands(segment);
         strands.SetStrands(StrandType::Straight, Level({ { 0.0, -45.0 } }));
         strands.SetStrands(StrandType::Temporary, Level({ { 0.0, -2.0 } }, Alignment::Straight));
         const auto profile = strands.CreateProfile(StrandType::Straight, 0);
         Assert::AreEqual(size_t(21), profile.size());
         AreEqual({ 50.0, -42.0 }, profile[10]);
         const auto straight = strands.CreateProfile(StrandType::Temporary, 0);
         Assert::AreEqual(size_t(2), straight.size());
         AreEqual({ 100.0, -2.0 }, straight.back());
      }

      TEST_METHOD(CGProfileStepsWhereStrandsBecomeBonded)
      {
         const auto segment = Segment();
         const auto profile = Debonded(segment).CreateCGProfile({ StrandType::Straight });
         Assert::AreEqual(size_t(6), profile.size());
         AreEqual({ 0.0, -42.0 }, profile[0]);
         AreEqual({ 10.0, -42.0 }, profile[1]);
         AreEqual({ 10.0, -44.0 }, profile[2]);
         AreEqual({ 80.0, -44.0 }, profile[3]);
         AreEqual({ 80.0, -42.0 }, profile[4]);
         AreEqual({ 100.0, -42.0 }, profile[5]);
      }
   };
}
