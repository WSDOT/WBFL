#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestPlane3d)
	{
	public:
		
		TEST_METHOD(XYPlane)
		{
			Plane3d plane;

			// XY Plane at Altitude = 10.0
			plane.ThroughAltitude(10.0);
			Assert::IsTrue(IsEqual(plane.GetZ(5, 5), 10.0));

			Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.GetX(5, 5); });
			Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.GetY(5, 5); });
		}

		TEST_METHOD(ThreePointConstruction)
		{
			Point3d p1(0, 0, 0), p2(0, 0, 10), p3(10, 10, 0);
			Plane3d plane(p1, p2, p3);

			Assert::IsTrue(IsEqual(plane.GetX(5, 5), 5.0));
			Assert::IsTrue(IsEqual(plane.GetY(5, 5), 5.0));
			Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.GetZ(5, 5); });
		}

		TEST_METHOD(ThroughLine)
		{
         Line2d line; // Line on the X axis
         line.Rotate(Point2d(0, 0), PI_OVER_2); // Line is now in the pos Y direction
         Point3d p(10, 0, 10);
         Plane3d plane(line, p);

         Assert::IsTrue(IsEqual(plane.GetX(5, 5), 5.0));
         Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.GetY(5, 5); });
         Assert::IsTrue(IsEqual(plane.GetZ(5, 5), 5.0));

         p.Move(0, 10, 0); // point is now on the line
			Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.ThroughLine(line, p); });
      }

		TEST_METHOD(ArbitraryPlane)
		{
         Point3d p1(10, 0, 0);
         Point3d p2(0, 10, 0);
         Point3d p3(0, 0, 10);
         Plane3d plane;
         plane.ThroughPoints(p1, p2, p3);

         Assert::IsTrue(IsEqual(plane.GetX(5, 5), 0.0));
         Assert::IsTrue(IsEqual(plane.GetY(5, 5), 0.0));
         Assert::IsTrue(IsEqual(plane.GetZ(5, 5), 0.0));


         p1.Move(1, 0, 0);
         p2.Move(0, 1, 0);
         p3.Move(0, 0, 1);
         plane.ThroughPoints(p1, p2, p3);

         Point3d A(0, 0, 0);
         Point3d B(10, 10, 10);
         LineSegment3d seg(A, B);

         Point3d intersect = plane.LineSegmentIntersect(seg);
         Assert::IsTrue(intersect == Point3d(1. / 3., 1. / 3., 1. / 3.));

         B.Move(10, 10, 0);
         seg.ThroughPoints(A, B);
         intersect = plane.LineSegmentIntersect(seg);
         Assert::IsTrue(intersect == Point3d(0.5, 0.5, 0.0));

         B.Move(0, 10, 10);
         seg.ThroughPoints(A, B);
         intersect = plane.LineSegmentIntersect(seg);
         Assert::IsTrue(intersect == Point3d(0.0, 0.5, 0.5));

         B.Move(10, 0, 10);
         seg.ThroughPoints(A, B);
         intersect = plane.LineSegmentIntersect(seg);
         Assert::IsTrue(intersect == Point3d(0.5, 0.0, 0.5));

         // Parallel to YZ at X = 1
         p1.Move(1, 0, 0);
         p2.Move(1, 1, 0);
         p3.Move(1, 0, 1);
         plane.ThroughPoints(p1, p2, p3);

         B.Move(10, 0, 0);
         seg.ThroughPoints(A, B);
         intersect = plane.LineSegmentIntersect(seg);
         Assert::IsTrue(intersect == Point3d(1.0, 0.0, 0.0));

         // parallel to the plane
         B.Move(0, 10, 10);
         seg.ThroughPoints(A, B);
         Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.LineSegmentIntersect(seg); });

         // in the plane
         A.Move(1, 0, 0);
         B.Move(1, 10, 10);
         seg.ThroughPoints(A, B);
         Assert::ExpectException<WBFL::Geometry::XGeometry>([&]() {plane.LineSegmentIntersect(seg); });

         p1.Move(1, -2, 0);
         p2.Move(3, 1, 4);
         p3.Move(0, -1, 2);
         plane.ThroughPoints(p1, p2, p3);
         auto v = plane.NormalVector();
         Assert::IsTrue(IsEqual(v.X(), 2.0));
         Assert::IsTrue(IsEqual(v.Y(), -8.0));
         Assert::IsTrue(IsEqual(v.Z(), 5.0));

         plane.Init(p1, v);
         Float64 a, b, c, d;
         std::tie(a, b, c, d) = plane.GetConstants();
         Assert::IsTrue(IsEqual(a, 2.0));
         Assert::IsTrue(IsEqual(b, -8.0));
         Assert::IsTrue(IsEqual(c, 5.0));
         Assert::IsTrue(IsEqual(d, -18.0));
      }

      TEST_METHOD(ConstructorsAndConstants)
      {
         Plane3d byNormal(Point3d(0, 0, 5), Vector3d(0, 0, 1)); // z = 5
         Assert::IsTrue(IsEqual(byNormal.GetZ(3, 4), 5.0));
         auto [a, b, c, d] = byNormal.GetConstants();
         Assert::IsTrue(a == 0 && b == 0 && c == 1 && d == -5);

         Plane3d byConstants(1, 0, 0, -2); // x = 2
         Assert::IsTrue(IsEqual(byConstants.GetX(7, 8), 2.0));

         Plane3d byAltitude(3.0);
         Assert::IsTrue(IsEqual(byAltitude.GetZ(1, 1), 3.0));

         Plane3d byLine(Line2d(Point2d(0, 0), Point2d(1, 0)), Point3d(0, 1, 1)); // contains the x axis and (0,1,1): z = y
         Assert::IsTrue(IsEqual(byLine.GetZ(5, 2), 2.0));

         Plane3d byPoints(Point3d(0, 0, 0), Point3d(1, 0, 0), Point3d(0, 1, 1));
         Assert::IsTrue(IsEqual(byPoints.GetZ(5, 2), 2.0));
      }

      TEST_METHOD(CoordinatePlanes)
      {
         Plane3d plane;
         plane.XZ(4); // y = 4
         Assert::IsTrue(IsEqual(plane.GetY(10, 20), 4.0));
         Assert::ExpectException<XGeometry>([&plane]() { plane.GetX(1, 1); });
         Assert::ExpectException<XGeometry>([&plane]() { plane.GetZ(1, 1); });

         plane.YZ(-2); // x = -2
         Assert::IsTrue(IsEqual(plane.GetX(10, 20), -2.0));
         Assert::ExpectException<XGeometry>([&plane]() { plane.GetY(1, 1); });
      }

      TEST_METHOD(DistancesAndNearestPoints)
      {
         Plane3d plane;
         plane.XY(5); // z = 5, normal (0,0,-1)
         Assert::IsTrue(IsEqual(plane.ShortestDistance(Point3d(1, 2, 0)), 5.0)); // the origin side is the normal's side
         Assert::IsTrue(IsEqual(plane.ShortestDistance(Point3d(1, 2, 8)), -3.0));

         // the nearest point is on the plane (it used to be mirrored to z = -5)
         Assert::IsTrue(plane.PointOnPlaneNearest(Point3d(0, 0, 0)) == Point3d(0, 0, 5));
         Assert::IsTrue(plane.PointOnPlaneNearest(Point3d(1, 2, 8)) == Point3d(1, 2, 5));

         Plane3d slope(Point3d(1, 1, 1), Vector3d(1, 1, 1));
         auto p = slope.PointOnPlaneNearest(Point3d(0, 0, 0));
         Assert::IsTrue(p == Point3d(1, 1, 1));
         Assert::IsTrue(IsZero(slope.ShortestDistance(p)));

         Assert::IsTrue(slope.NormalVector() == Vector3d(1, 1, 1));
      }

      TEST_METHOD(SegmentIntersection)
      {
         Plane3d plane;
         plane.XY(5);
         Assert::IsTrue(plane.LineSegmentIntersect(LineSegment3d(1, 1, 0, 1, 1, 10)) == Point3d(1, 1, 5));
         // parallel to the plane
         Assert::ExpectException<XGeometry>([&plane]() { plane.LineSegmentIntersect(LineSegment3d(0, 0, 0, 10, 0, 0)); });
         // the segment stops short of the plane
         Assert::ExpectException<XGeometry>([&plane]() { plane.LineSegmentIntersect(LineSegment3d(0, 0, 0, 0, 0, 2)); });
         Assert::ExpectException<XGeometry>([&plane]() { plane.LineSegmentIntersect(LineSegment3d(0, 0, 8, 0, 0, 10)); });
      }

      TEST_METHOD(ThroughLineAndPointInXYPlane)
      {
         Plane3d plane;
         plane.ThroughLine(Line2d(Point2d(0, 0), Point2d(1, 1)), Point3d(5, 0, 0)); // the point isn't on the line
         Assert::IsTrue(IsZero(plane.GetZ(3, -4)));
         Assert::IsTrue(IsEqual(plane.ShortestDistance(Point3d(3, -4, 10)), 10.0) || IsEqual(plane.ShortestDistance(Point3d(3, -4, 10)), -10.0));
      }

      TEST_METHOD(UndefinedPlaneAndCopies)
      {
         // a default plane is all zeros; Z is taken as D (GetX and GetY throw)
         Plane3d plane;
         Assert::IsTrue(IsZero(plane.GetZ(10, 20)));
         plane.Init(0, 0, 0, 5);
         Assert::IsTrue(IsEqual(plane.GetZ(10, 20), 5.0));

         Plane3d slope(Point3d(0, 0, 0), Point3d(1, 0, 1), Point3d(0, 1, 2)); // z = x + 2y
         Plane3d copy(slope);
         plane = slope;
         slope.ThroughAltitude(100);
         Assert::IsTrue(IsEqual(copy.GetZ(3, 4), 11.0));
         Assert::IsTrue(IsEqual(plane.GetZ(3, 4), 11.0));
      }
	};
}
