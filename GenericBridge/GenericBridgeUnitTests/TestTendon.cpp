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
#include <cfloat>

namespace GenericBridgeUnitTests
{
   TEST_CLASS(TestTendon)
   {
      static CComPtr<IPoint3d> Point(Float64 x, Float64 y, Float64 z)
      {
         CComPtr<IPoint3d> point;
         point.CoCreateInstance(CLSID_Point3d);
         point->Move(x, y, z);
         return point;
      }

      static CComPtr<ILinearTendonSegment> Line(IPoint3d* start, IPoint3d* end)
      {
         CComPtr<ILinearTendonSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_LinearTendonSegment));
         segment->put_Start(start);
         segment->put_End(end);
         return segment;
      }

      static CComPtr<IParabolicTendonSegment> Parabola(IPoint3d* start, IPoint3d* end, DirectionType flatEnd)
      {
         CComPtr<IParabolicTendonSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_ParabolicTendonSegment));
         segment->put_Start(start);
         segment->put_End(end);
         segment->put_Slope(0.0);
         segment->put_SlopeEnd(flatEnd);
         return segment;
      }

      static void CheckPosition(ITendonSegment* segment, Float64 z, Float64 x, Float64 y)
      {
         CComPtr<IPoint3d> point;
         Assert::AreEqual(S_OK, segment->get_Position(tmPath, z, &point));
         Float64 X, Y, Z;
         point->Location(&X, &Y, &Z);
         Assert::AreEqual(x, X, TOLERANCE);
         Assert::AreEqual(y, Y, TOLERANCE);
         Assert::AreEqual(z, Z, TOLERANCE);
      }

      static void CheckSlope(IVector3d* slope, Float64 sx, Float64 sy)
      {
         Float64 x, y, z;
         slope->get_X(&x);
         slope->get_Y(&y);
         slope->get_Z(&z);
         Assert::AreEqual(sx, x, TOLERANCE);
         Assert::AreEqual(sy, y, TOLERANCE);
         Assert::AreEqual(1.0, z, TOLERANCE);
      }

   public:
      TEST_METHOD(LinearSegment)
      {
         auto segment = Line(Point(0, 0, 0), Point(3, 4, 12));
         Float64 value;
         segment->get_Length(&value);
         Assert::AreEqual(13.0, value, TOLERANCE); // 3-4-12-13
         CheckPosition(segment, 6.0, 1.5, 2.0);
         CComPtr<IVector3d> slope;
         segment->get_Slope(6.0, &slope);
         CheckSlope(slope, 0.25, 1.0 / 3.0);
         segment->get_MinimumRadiusOfCurvature(&value);
         Assert::AreEqual(DBL_MAX, value);
      }

      TEST_METHOD(ParabolicSegmentFlatAtTheRight)
      {
         auto segment = Parabola(Point(0, 10, 0), Point(0, 0, 100), qcbRight); // y = 0.001(100-z)^2
         CheckPosition(segment, 0.0, 0.0, 10.0);
         CheckPosition(segment, 50.0, 0.0, 2.5);
         CheckPosition(segment, 100.0, 0.0, 0.0);
         CComPtr<IVector3d> slope;
         static_cast<ITendonSegment*>(segment)->get_Slope(0.0, &slope); // IParabolicTendonSegment has a get_Slope of its own
         CheckSlope(slope, 0.0, -0.2);
         Float64 value;
         segment->get_MinimumRadiusOfCurvature(&value);
         Assert::AreEqual(500.0, value, TOLERANCE); // 1/(2*0.001)
         segment->get_Length(&value);
         Assert::AreEqual(100.6627, value, 0.005); // 100 + the integral of y'^2/2 - y'^4/8. The length is of ten chords.
      }

      TEST_METHOD(ParabolicSegmentFlatAtTheLeft)
      {
         auto segment = Parabola(Point(2, 0, 100), Point(6, 10, 200), qcbLeft);
         CheckPosition(segment, 150.0, 3.0, 2.5);
         CheckPosition(segment, 200.0, 6.0, 10.0);
      }

      TEST_METHOD(ParabolaIsUpToDateAfterTheFlatEndChanges)
      {
         auto segment = Parabola(Point(0, 10, 0), Point(0, 0, 100), qcbRight);
         CheckPosition(segment, 50.0, 0.0, 2.5);
         segment->put_SlopeEnd(qcbLeft); // y = 10 - 0.001z^2
         CheckPosition(segment, 50.0, 0.0, 7.5);
      }

      TEST_METHOD(TendonOfTwoSegments)
      {
         CComPtr<ITendon> tendon;
         Assert::AreEqual(S_OK, tendon.CoCreateInstance(CLSID_Tendon));
         auto parabola = Parabola(Point(0, 10, 0), Point(0, 0, 100), qcbRight);
         auto line = Line(Point(0, 0, 100), Point(3, 4, 112));
         tendon->AddSegment(parabola);
         tendon->AddSegment(line);

         IndexType count;
         tendon->get_Count(&count);
         Assert::IsTrue(count == 2);

         Float64 first, second, total;
         parabola->get_Length(&first);
         line->get_Length(&second);
         tendon->get_Length(&total);
         Assert::AreEqual(first + second, total, TOLERANCE);

         CComPtr<IPoint3d> cg;
         Assert::AreEqual(S_OK, tendon->get_CG(106.0, tmPath, &cg));
         Float64 x, y, z;
         cg->Location(&x, &y, &z);
         Assert::AreEqual(1.5, x, TOLERANCE);
         Assert::AreEqual(2.0, y, TOLERANCE);
         cg.Release();
         Assert::AreEqual(E_FAIL, tendon->get_CG(113.0, tmPath, &cg)); // past the end

         // The horizontal slope changes sign when the segment is in a tendon. This is today's behaviour, not a decision.
         CComPtr<IVector3d> slope;
         tendon->get_Slope(106.0, tmPath, &slope);
         CheckSlope(slope, -0.25, 1.0 / 3.0);

         CComPtr<IPoint3dCollection> centerline;
         tendon->get_Centerline(tmPath, &centerline);
         centerline->get_Count(&count);
         Assert::IsTrue(count == 12); // 11 on the parabola and the end of the line. The shared point is there once.

         Float64 radius;
         tendon->get_MinimumRadiusOfCurvature(&radius);
         Assert::AreEqual(500.0, radius, TOLERANCE);
      }

      TEST_METHOD(DuctAndStrands)
      {
         CComPtr<ITendon> tendon;
         tendon.CoCreateInstance(CLSID_Tendon);
         Float64 area;
         tendon->put_OutsideDiameter(4.0);
         tendon->put_InsideDiameter(3.0);
         tendon->put_NominalDiameter(2.0);
         tendon->get_OutsideDuctArea(&area);
         Assert::AreEqual(4 * M_PI, area, TOLERANCE);
         tendon->get_InsideDuctArea(&area);
         Assert::AreEqual(2.25 * M_PI, area, TOLERANCE);
         tendon->get_NominalDuctArea(&area);
         Assert::AreEqual(M_PI, area, TOLERANCE);
         Assert::AreEqual(E_INVALIDARG, tendon->put_OutsideDiameter(-1.0));
         Assert::AreEqual(E_INVALIDARG, tendon->put_InsideDiameter(-1.0));
         Assert::AreEqual(E_INVALIDARG, tendon->put_NominalDiameter(-1.0));

         CComPtr<IPrestressingStrand> strand;
         strand.CoCreateInstance(CLSID_PrestressingStrand);
         strand->put_Grade(Grade270);
         strand->put_Type(LowRelaxation);
         strand->put_Size(D6000);
         tendon->putref_Material(strand);
         tendon->put_StrandCount(19);
         tendon->get_TendonArea(&area);
         Assert::AreEqual(19 * 0.217 * 0.0254 * 0.0254, area, 1.0e-7); // 0.6 in strand, 0.217 in^2 each, in m^2
      }
      TEST_METHOD(OffsetTendonIsMeasuredFromItsReferenceTendon)
      {
         CComPtr<ITendon> reference;
         reference.CoCreateInstance(CLSID_Tendon);
         reference->AddSegment(Line(Point(0, 0, 0), Point(0, 0, 120)));

         CComPtr<IOffsetTendon> tendon;
         Assert::AreEqual(S_OK, tendon.CoCreateInstance(CLSID_OffsetTendon));
         tendon->putref_RefTendon(reference);
         tendon->AddOffset(0.0, 0.0, 0.0);
         tendon->AddOffset(40.0, 2.0, 4.0);
         tendon->AddOffset(100.0, 5.0, -2.0);

         const double expected[][3] = { {20, 1, 2}, {40, 2, 4}, {70, 3.5, 1}, {100, 5, -2}, {110, 5, -2} }; // z, x, y
         for (const auto& [z, x, y] : expected)
         {
            CComPtr<IPoint3d> cg;
            Assert::AreEqual(S_OK, tendon->get_CG(z, tmPath, &cg));
            Float64 X, Y, Z;
            cg->Location(&X, &Y, &Z);
            Assert::AreEqual(x, X, TOLERANCE);
            Assert::AreEqual(y, Y, TOLERANCE);
         }

         CComPtr<IVector3d> slope;
         tendon->get_Slope(70.0, tmPath, &slope);
         Float64 x, y, z;
         slope->get_X(&x);
         slope->get_Y(&y);
         slope->get_Z(&z);
         Assert::AreEqual(0.05, x / z, TOLERANCE); // 3 in 60
         Assert::AreEqual(-0.1, y / z, TOLERANCE); // -6 in 60
      }
   };
}
