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
#include <LRFD/StrandPool.h>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point3d;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestTendon)
   {
      using FlatEnd = ParabolicTendonSegment::FlatEnd;

      static std::shared_ptr<const PrestressingStrand> Strand()
      {
         using PsStrand = WBFL::Materials::PsStrand;
         return std::make_shared<PrestressingStrand>(*WBFL::LRFD::StrandPool::GetInstance()->GetStrand(PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524), 0);
      }

      static Tendon CreateTendon()
      {
         return Tendon({ 4.0, 3.0, 3.5 }, Strand(), 19, Tendon::JackingEnd::Both);
      }

      static std::shared_ptr<const TendonSegment> Line(const Point3d& start, const Point3d& end)
      {
         return std::make_shared<LinearTendonSegment>(start, end);
      }

      static std::shared_ptr<const TendonSegment> Parabola(const Point3d& start, const Point3d& end, FlatEnd flatEnd)
      {
         return std::make_shared<ParabolicTendonSegment>(start, end, flatEnd);
      }

      static void Check(const TendonSegment& segment, Float64 z, Float64 x, Float64 y, Float64 slopeX, Float64 slopeY)
      {
         const auto position = segment.GetPosition(z);
         Assert::AreEqual(x, position.X(), 1.0e-9);
         Assert::AreEqual(y, position.Y(), 1.0e-9);
         Assert::AreEqual(z, position.Z(), 1.0e-9);
         const auto slope = segment.GetSlope(z);
         Assert::AreEqual(slopeX, slope.X(), 1.0e-9);
         Assert::AreEqual(slopeY, slope.Y(), 1.0e-9);
         Assert::AreEqual(1.0, slope.Z(), 1.0e-9);
      }

   public:
      TEST_METHOD(LinearSegments)
      {
         const LinearTendonSegment segment({ 0, 5, 10 }, { 3, 1, 22 }); // 3-4-12-13
         Check(segment, 10, 0, 5, 0.25, -1.0 / 3);
         Check(segment, 16, 1.5, 3, 0.25, -1.0 / 3);
         Assert::AreEqual(13.0, segment.GetLength(), 1.0e-9);
         Assert::AreEqual(Float64_Max, segment.GetMinimumRadiusOfCurvature());
         Assert::IsTrue(segment.GetCenterline().size() == 2);
      }

      TEST_METHOD(ParabolicSegments)
      {
         // drops 4 and moves 1 across in 20
         const ParabolicTendonSegment flatEnd({ 0, 5, 10 }, { 1, 1, 30 }, FlatEnd::End);
         Check(flatEnd, 10, 0, 5, 0.1, -0.4); // twice the slope of the chord
         Check(flatEnd, 20, 0.75, 2, 0.05, -0.2);
         Check(flatEnd, 30, 1, 1, 0, 0);
         Assert::AreEqual(200.0 / sqrt(17.0), flatEnd.GetMinimumRadiusOfCurvature(), 1.0e-9); // 1/(2A), A = sqrt(4^2 + 1^2)/20^2

         const ParabolicTendonSegment flatStart({ 0, 5, 10 }, { 1, 1, 30 }, FlatEnd::Start);
         Check(flatStart, 10, 0, 5, 0, 0);
         Check(flatStart, 20, 0.25, 4, 0.05, -0.2);
         Check(flatStart, 30, 1, 1, 0.1, -0.4);

         Assert::AreEqual(Float64_Max, ParabolicTendonSegment({ 0, 5, 0 }, { 0, 5, 9 }, FlatEnd::End).GetMinimumRadiusOfCurvature()); // it is a line
         Assert::AreEqual(50.0, ParabolicTendonSegment({ 1, 5, 10 }, { 1, 1, 30 }, FlatEnd::End).GetMinimumRadiusOfCurvature(), 1.0e-9); // in a vertical web
         Assert::AreEqual(50.0, ParabolicTendonSegment({ 5, 1, 10 }, { 1, 1, 30 }, FlatEnd::End).GetMinimumRadiusOfCurvature(), 1.0e-9); // the same curve, lying down
      }

      TEST_METHOD(LengthOfAParabola)
      {
         // the exact length of y = Az^2 is s/2*sqrt(1 + 4A^2 s^2) + asinh(2As)/(4A). Ten straight parts are a little shorter.
         const Float64 A = 0.01, s = 20;
         const Float64 exact = s / 2 * sqrt(1 + 4 * A * A * s * s) + asinh(2 * A * s) / (4 * A);
         const Float64 length = ParabolicTendonSegment({ 0, 0, 0 }, { 0, 4, 20 }, FlatEnd::Start).GetLength();
         Assert::IsTrue(length < exact);
         Assert::AreEqual(exact, length, 0.01);
      }

      TEST_METHOD(PathOfSeveralSegments)
      {
         auto tendon = CreateTendon();
         tendon.AddSegment(Parabola({ 0, 5, 0 }, { 0, 1, 20 }, FlatEnd::End));
         tendon.AddSegment(Line({ 0, 1, 20 }, { 0, 1, 30 }));
         tendon.AddSegment(Line({ 0, 1, 30 }, { 3, 5, 42 }));
         Assert::IsTrue(tendon.GetSegments().size() == 3);
         Assert::IsTrue(tendon.GetStart() == Point3d(0, 5, 0));
         Assert::IsTrue(tendon.GetEnd() == Point3d(3, 5, 42));
         Assert::AreEqual(2.0, tendon.GetPosition(10).Y(), 1.0e-9);
         Assert::AreEqual(1.0, tendon.GetPosition(25).Y(), 1.0e-9);
         Assert::AreEqual(3.0, tendon.GetPosition(36).Y(), 1.0e-9);
         Assert::AreEqual(0.0, tendon.GetSlope(30).Y(), 1.0e-9); // the first of the two segments that meet here
         Assert::AreEqual(tendon.GetSegments()[0]->GetLength() + 10 + 13, tendon.GetLength(), 1.0e-9);
         Assert::IsTrue(tendon.GetCenterline().size() == 13); // 11, and one for each line
         Assert::IsTrue(tendon.ContainsLocation(42));
         Assert::IsFalse(tendon.ContainsLocation(43));
      }

      TEST_METHOD(SlopeInPlanIsPositiveToTheRight)
      {
         auto tendon = CreateTendon();
         tendon.AddSegment(Line({ 0, 0, 0 }, { 10, 5, 10 })); // 45 degrees to the right
         Assert::AreEqual(1.0, tendon.GetSlope(5).X(), 1.0e-9);
         Assert::AreEqual(0.5, tendon.GetSlope(5).Y(), 1.0e-9);
         Assert::AreEqual(tan(ToRadians(55.0)), tendon.GetSlope(5, ToRadians(10.0)).X(), 1.0e-9);
      }

      TEST_METHOD(RadiusWhereTwoLinesMeet)
      {
         auto tendon = CreateTendon();
         tendon.AddSegment(Line({ 0, 5, 0 }, { 0, 1, 20 }));
         Assert::AreEqual(Float64_Max, tendon.GetMinimumRadiusOfCurvature());
         tendon.AddSegment(Line({ 0, 1, 20 }, { 0, -1, 30 })); // the same slope
         Assert::AreEqual(Float64_Max, tendon.GetMinimumRadiusOfCurvature());
         tendon.AddSegment(Line({ 0, -1, 30 }, { 0, 1, 40 })); // from -0.2 to 0.2 in 10, level on average
         Assert::AreEqual(25.0, tendon.GetMinimumRadiusOfCurvature(), 1.0e-9);

         auto inSlopedWeb = CreateTendon(); // the same change of slope, in a plane that leans 3 across for 4 up
         inSlopedWeb.AddSegment(Line({ 0, 0, 0 }, { -1.2, -1.6, 10 }));
         inSlopedWeb.AddSegment(Line({ -1.2, -1.6, 10 }, { 0, 0, 20 }));
         Assert::AreEqual(25.0, inSlopedWeb.GetMinimumRadiusOfCurvature(), 1.0e-9);
      }

      TEST_METHOD(DuctAndStrands)
      {
         const auto tendon = CreateTendon();
         Assert::AreEqual(4.0 * M_PI, tendon.GetOutsideDuctArea(), 1.0e-9);
         Assert::AreEqual(2.25 * M_PI, tendon.GetInsideDuctArea(), 1.0e-9);
         Assert::AreEqual(3.0625 * M_PI, tendon.GetNominalDuctArea(), 1.0e-9);
         Assert::AreEqual(3.5, tendon.GetDuct().NominalDiameter);
         Assert::AreEqual(19 * tendon.GetStrand()->GetNominalArea(), tendon.GetArea(), 1.0e-12);
         Assert::IsTrue(tendon.GetStrandCount() == 19);
         Assert::IsTrue(tendon.GetJackingEnd() == Tendon::JackingEnd::Both);
      }

      TEST_METHOD(CopiedSegments)
      {
         const LinearTendonSegment line({ 0, 5, 0 }, { 0, 1, 20 });
         LinearTendonSegment copy(line);
         Assert::AreEqual(3.0, copy.GetPosition(10).Y(), 1.0e-9);
         copy = LinearTendonSegment({ 0, 5, 0 }, { 0, 5, 20 });
         Assert::AreEqual(5.0, copy.GetPosition(10).Y(), 1.0e-9);
         Assert::AreEqual(3.0, line.GetPosition(10).Y(), 1.0e-9);
      }

      TEST_METHOD(BadTendonsAreRefused)
      {
         ExpectThrow<XProgrammingError>([] { LinearTendonSegment({ 0, 0, 5 }, { 0, 1, 5 }); }); // no length along the girder
         ExpectThrow<XProgrammingError>([] { ParabolicTendonSegment({ 0, 0, 5 }, { 0, 1, 4 }, FlatEnd::Start); });
         ExpectThrow<XProgrammingError>([] { LinearTendonSegment({ 0, 0, 0 }, { 0, 1, 5 }).GetPosition(6); });
         ExpectThrow<XProgrammingError>([] { Tendon({ 4.0, 3.0, 3.5 }, nullptr, 1, Tendon::JackingEnd::Left); });
         ExpectThrow<XProgrammingError>([] { Tendon({ 4.0, -3.0, 3.5 }, Strand(), 1, Tendon::JackingEnd::Left); });

         auto tendon = CreateTendon();
         ExpectThrow<XProgrammingError>([&] { tendon.GetStart(); });
         ExpectThrow<XProgrammingError>([&] { tendon.GetPosition(0); });
         ExpectThrow<XProgrammingError>([&] { tendon.AddSegment(nullptr); });
         tendon.AddSegment(Line({ 0, 5, 0 }, { 0, 1, 20 }));
         ExpectThrow<XProgrammingError>([&] { tendon.AddSegment(Line({ 0, 2, 20 }, { 0, 1, 30 })); }); // a jump of 1
         ExpectThrow<XProgrammingError>([&] { tendon.GetSlope(21); });
      }
   };
}
