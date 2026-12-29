#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestPolygon)
	{
	public:
		
		TEST_METHOD(Test)
		{
         WBFL::Geometry::Polygon anglep;
         anglep.AddPoint(Point2d(0, 0));
         anglep.AddPoint(Point2d(0, 50));
         anglep.AddPoint(Point2d(10, 50));
         anglep.AddPoint(Point2d(10, 10));
         anglep.AddPoint(Point2d(40, 10));
         anglep.AddPoint(Point2d(40, 0));  // don't close polygon

         ShapeProperties aprops = anglep.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 181666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 101666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), -75000., 10.));
         Assert::IsTrue(anglep.GetBoundingBox() == Rect2d(0, 0, 40, 50));

         // test assignment
         auto anglec = anglep;
         aprops = anglec.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 181666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 101666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), -75000., 10.));
         Assert::IsTrue(anglep.GetBoundingBox() == Rect2d(0, 0, 40, 50));

         // try translation
         Point2d center = anglec.GetLocatorPoint(Shape::LocatorPoint::CenterCenter);
         Assert::IsTrue(center == Point2d(20, 25));
         Point2d top_right = anglec.GetLocatorPoint(Shape::LocatorPoint::TopRight);
         Assert::IsTrue(top_right == Point2d(40, 50));

         anglec.Move(center, top_right);
         aprops = anglec.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 181666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 101666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), -75000., 10.));
         Assert::IsTrue(anglec.GetBoundingBox() == Rect2d(20, 25, 60, 75));

         // turn shape into a rectangle
         anglec.RemovePoint(4);
         anglec.RemovePoint(3);
         anglec.ReplacePoint(2, Point2d(60, 75));
         aprops = anglec.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 2000.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 416666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 266666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), 0., 1.));
         Assert::IsTrue(anglec.GetBoundingBox() == Rect2d(20, 25, 60, 75));

         // rotate to principal axes
         anglep.Rotate(center, -0.54105);
         aprops = anglep.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 226666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 56666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), 107., 10.));

         // create a line and find farthest point
         Line2d down_left(Point2d(25, 25), Vector2d(Size2d(1, -1)));
         Float64 dist = anglec.GetFurthestDistance(down_left, Line2d::Side::Left);
         Assert::IsTrue(IsEqual(60.1, dist, .1));
         dist = anglec.GetFurthestDistance(down_left, Line2d::Side::Right);
         Assert::IsTrue(IsEqual(3.53, dist, .01));

         // create a rectangle and clip it into a triangle
         WBFL::Geometry::Polygon rect;
         rect.AddPoint(Point2d(0, 0));
         rect.AddPoint(Point2d(0, 50));
         rect.AddPoint(Point2d(40, 50));
         rect.AddPoint(Point2d(40, 0));
         Line2d up_left(Point2d(0, 0), Vector2d(Size2d(1, 1)));
         Line2d up_rgt(Point2d(40, 0), Vector2d(Size2d(-3, 5)));
         std::unique_ptr<Shape> pfirst(rect.CreateClippedShape(up_left, Line2d::Side::Left));
         aprops = pfirst->GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetCentroid().X(), 26.666666667));
         Assert::IsTrue(IsEqual(aprops.GetCentroid().Y(), 13.333333333));

         std::unique_ptr<Shape> ptriang(pfirst->CreateClippedShape(up_rgt, Line2d::Side::Right));
         aprops = ptriang->GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 500.));
         Assert::IsTrue(ptriang->GetBoundingBox() == Rect2d(0, 0, 40, 25));

         // clip triangle into a right triangle
         Rect2d clip_box(0, 5, 20, 25);
         std::unique_ptr<Shape> prtri(ptriang->CreateClippedShape(clip_box));
         aprops = prtri->GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 112.5));
         Assert::IsTrue(prtri->GetBoundingBox() == Rect2d(5, 5, 20, 20));

         auto hookPnt = rect.GetHookPoint();
         Assert::IsTrue(*hookPnt == Point2d(0, 0));
         hookPnt->Move(10, 10);
         auto points = rect.GetPolyPoints();
         Assert::IsTrue(points[0] == Point2d(10, 10));
         Assert::IsTrue(points[1] == Point2d(10, 60));
         Assert::IsTrue(points[2] == Point2d(50, 60));
         Assert::IsTrue(points[3] == Point2d(50, 10));

         // Test hook point behavior
         Assert::IsTrue(TestHookPoint(anglep));

         // Test X-axis Symmetry (shape defined above Y=0)
         //
         //  (0,10) +=============+ (10,10)
         //         |             |
         //         |             |
         //         |             |  Input
         //         |             |
         //  (0,0)  +=============+ (10,0)
         //         :             :
         //         :             :
         //         :             :  Assumed from symmetry
         //         :             :
         // (0,-10) +-------------+ (10,-10)
         WBFL::Geometry::Polygon sym_shape;
         sym_shape.SetSymmetry(Polygon::Symmetry::X);
         // shape is symmetric about the Y=0 axis so don't define an edge on that axis
         sym_shape.AddPoint(10, 0);
         sym_shape.AddPoint(10, 10);
         sym_shape.AddPoint(0, 10);
         sym_shape.AddPoint(0, 0);

         WBFL::Geometry::Polygon shape;
         shape.AddPoint(0, -10);
         shape.AddPoint(10, -10);
         shape.AddPoint(10, 10);
         shape.AddPoint(0, 10);

         Assert::IsTrue(sym_shape.GetProperties() == shape.GetProperties());
         Assert::IsTrue(sym_shape.GetBoundingBox() == shape.GetBoundingBox());
         Assert::IsTrue(IsEqual(sym_shape.GetPerimeter(), shape.GetPerimeter()));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, 5)) == shape.PointInShape(Point2d(5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, -5)) == shape.PointInShape(Point2d(5, -5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, 5)) == shape.PointInShape(Point2d(-5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, -5)) == shape.PointInShape(Point2d(-5, -5)));

         Line2d line(Point2d(-10, 20), Point2d(20, 20));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Right), shape.GetFurthestDistance(line, Line2d::Side::Right)));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Left), shape.GetFurthestDistance(line, Line2d::Side::Left)));

         line.ThroughPoints(shape.GetBoundingBox().TopLeft(), shape.GetBoundingBox().BottomRight()); // diagonal line from top-left to bottom-right
         auto clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Left);
         auto clip2 = shape.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Right);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Right);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         Rect2d clipRect(-15, -5, 15, 5);
         clip1 = sym_shape.CreateClippedShape(clipRect);
         clip2 = shape.CreateClippedShape(clipRect);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         // Test X-axis Symmetry (shape defined below Y=0)
         //
         //  (0,10) +-------------+ (10,10)
         //         :             :
         //         :             :
         //         :             :  Assumed by symmetry
         //         :             :
         //  (0,0)  +=============+ (10,0)
         //         |             |
         //         |             |
         //         |             |  Input
         //         |             |
         // (0,-10) +=============+ (10,-10)
         sym_shape.Clear();
         sym_shape.SetSymmetry(Polygon::Symmetry::X);
         // shape is symmetric about the Y=0 axis so don't define an edge on that axis
         sym_shape.AddPoint(0, 0);
         sym_shape.AddPoint(0, -10);
         sym_shape.AddPoint(10, -10);
         sym_shape.AddPoint(10, 0);

         Assert::IsTrue(sym_shape.GetProperties() == shape.GetProperties());
         Assert::IsTrue(sym_shape.GetBoundingBox() == shape.GetBoundingBox());
         Assert::IsTrue(IsEqual(sym_shape.GetPerimeter(), shape.GetPerimeter()));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, 5)) == shape.PointInShape(Point2d(5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, -5)) == shape.PointInShape(Point2d(5, -5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, 5)) == shape.PointInShape(Point2d(-5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, -5)) == shape.PointInShape(Point2d(-5, -5)));

         line.ThroughPoints(Point2d(-10, 20), Point2d(20, 20));
         Point2d sym_furthestPoint, furthestPoint;
         Float64 sym_furthestDistance, furthestDistance;
         std::tie(sym_furthestPoint,sym_furthestDistance) = sym_shape.GetFurthestPoint(line, Line2d::Side::Right);
         std::tie(furthestPoint, furthestDistance) = shape.GetFurthestPoint(line, Line2d::Side::Right);
         Assert::IsTrue(IsEqual(sym_furthestDistance, furthestDistance));
         Assert::IsTrue(sym_furthestPoint == furthestPoint);
         Assert::IsTrue(sym_furthestPoint == Point2d(0, -10));

         std::tie(sym_furthestPoint, sym_furthestDistance) = sym_shape.GetFurthestPoint(line, Line2d::Side::Left);
         std::tie(furthestPoint, furthestDistance) = shape.GetFurthestPoint(line, Line2d::Side::Left);
         Assert::IsTrue(IsEqual(sym_furthestDistance, furthestDistance));
         // NOTE: there are two valid solutions.... shape and sym_shape each get one of them
         Assert::IsTrue(furthestPoint == Point2d(10, 10));
         Assert::IsTrue(sym_furthestPoint == Point2d(0, 10));

         line.ThroughPoints(shape.GetBoundingBox().TopLeft(), shape.GetBoundingBox().BottomRight()); // diagonal line from top-left to bottom-right
         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Left);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Right);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Right);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clipRect.Set(-15, -5, 15, 5);
         clip1 = sym_shape.CreateClippedShape(clipRect);
         clip2 = shape.CreateClippedShape(clipRect);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         // Test Y axis symmetry (shape defined right of X=0)
         //  (-10,10)    (0,10)         (10,10)
         //  +------------+=============+
         //  :            |             |
         //  :            |             |
         //  :            |             |  Input
         //  :            |             |
         //  +------------+=============+
         // (-10,0)     (0,0)          (10,0)
         sym_shape.Clear();
         sym_shape.SetSymmetry(Polygon::Symmetry::Y);
         // shape is symmetric about the X=0 axis so don't define an edge on that axis
         sym_shape.AddPoint(0, 0);
         sym_shape.AddPoint(10, 0);
         sym_shape.AddPoint(10, 10);
         sym_shape.AddPoint(0, 10);

         shape.Clear();
         shape.AddPoint(-10, 0);
         shape.AddPoint(10, 0);
         shape.AddPoint(10, 10);
         shape.AddPoint(-10, 10);

         Assert::IsTrue(sym_shape.GetProperties() == shape.GetProperties());
         Assert::IsTrue(sym_shape.GetBoundingBox() == shape.GetBoundingBox());
         Assert::IsTrue(IsEqual(sym_shape.GetPerimeter(), shape.GetPerimeter()));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, 5)) == shape.PointInShape(Point2d(5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, -5)) == shape.PointInShape(Point2d(5, -5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, 5)) == shape.PointInShape(Point2d(-5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, -5)) == shape.PointInShape(Point2d(-5, -5)));

         line.ThroughPoints(Point2d(-20, -20), Point2d(-20, 20));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Right), shape.GetFurthestDistance(line, Line2d::Side::Right)));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Left), shape.GetFurthestDistance(line, Line2d::Side::Left)));

         line.ThroughPoints(shape.GetBoundingBox().TopLeft(), shape.GetBoundingBox().BottomRight()); // diagonal line from top-left to bottom-right
         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Left);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Right);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Right);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clipRect.Set(-15, 2, 15, 8);
         clip1 = sym_shape.CreateClippedShape(clipRect);
         clip2 = shape.CreateClippedShape(clipRect);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());


         // Test Y axis symmetry (shape defined left of X=0)
         //  (-10,10)    (0,10)         (10,10)
         //  +============+-------------+
         //  |            |             :
         //  |            |             :
         //  |            |             :  Input
         //  |            |             :
         //  +============+-------------+
         // (-10,0)     (0,0)          (10,0)
         sym_shape.Clear();
         sym_shape.SetSymmetry(Polygon::Symmetry::Y);
         // shape is symmetric about the X=0 axis so don't define an edge on that axis
         sym_shape.AddPoint(0, 10);
         sym_shape.AddPoint(-10, 10);
         sym_shape.AddPoint(-10, 0);
         sym_shape.AddPoint(0, 0);

         shape.Clear();
         shape.AddPoint(-10, 0);
         shape.AddPoint(10, 0);
         shape.AddPoint(10, 10);
         shape.AddPoint(-10, 10);

         Assert::IsTrue(sym_shape.GetProperties() == shape.GetProperties());
         Assert::IsTrue(sym_shape.GetBoundingBox() == shape.GetBoundingBox());
         Assert::IsTrue(IsEqual(sym_shape.GetPerimeter(), shape.GetPerimeter()));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, 5)) == shape.PointInShape(Point2d(5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(5, -5)) == shape.PointInShape(Point2d(5, -5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, 5)) == shape.PointInShape(Point2d(-5, 5)));
         Assert::IsTrue(sym_shape.PointInShape(Point2d(-5, -5)) == shape.PointInShape(Point2d(-5, -5)));

         line.ThroughPoints(Point2d(-20, -20), Point2d(-20, 20));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Right), shape.GetFurthestDistance(line, Line2d::Side::Right)));
         Assert::IsTrue(IsEqual(sym_shape.GetFurthestDistance(line, Line2d::Side::Left), shape.GetFurthestDistance(line, Line2d::Side::Left)));

         line.ThroughPoints(shape.GetBoundingBox().TopLeft(), shape.GetBoundingBox().BottomRight()); // diagonal line from top-left to bottom-right
         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Left);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clip1 = sym_shape.CreateClippedShape(line, Line2d::Side::Right);
         clip2 = shape.CreateClippedShape(line, Line2d::Side::Right);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());

         clipRect.Set(-15, 2, 15, 8);
         clip1 = sym_shape.CreateClippedShape(clipRect);
         clip2 = shape.CreateClippedShape(clipRect);
         Assert::IsTrue(clip1->GetProperties() == clip2->GetProperties());
         Assert::IsTrue(clip1->GetBoundingBox() == clip2->GetBoundingBox());
         Assert::IsTrue(clip1->GetPerimeter() == clip2->GetPerimeter());
		}

		// GetCount and GetPoint follow GetPolyPoints, without its closing point
		static void CheckIndicesMatchPolyPoints(const WBFL::Geometry::Polygon& polygon)
		{
			auto points = polygon.GetPolyPoints();
			IndexType nPoints = points.size();
			if (1 < nPoints && points.front() == points.back())
				nPoints--; // the closing point has no index

			Assert::AreEqual(nPoints, polygon.GetCount());
			for (IndexType i = 0; i < nPoints; i++)
			{
				Assert::IsTrue(points[i] == polygon.GetPoint(i));
			}
		}

		TEST_METHOD(AddPoints_AfterTheOnesAlreadyThere)
		{
			// the first point is the hook point, so it has to stay the first
			WBFL::Geometry::Polygon polygon;
			polygon.AddPoints({ Point2d(10, 5), Point2d(14, 5) });
			polygon.AddPoints({ Point2d(14, 2), Point2d(10, 2) });
			const auto points = polygon.GetPolyPoints();
			Assert::AreEqual((size_t)4, points.size());
			Assert::IsTrue(points[0] == Point2d(10, 5));
			Assert::IsTrue(points[3] == Point2d(10, 2));
			Assert::IsTrue(polygon.GetProperties().GetCentroid() == Point2d(12, 3.5));
		}

		TEST_METHOD(SymmetricIndices_BothEndsOnTheAxis)
		{
			// a mirror image of a point on the axis is the point itself, so it isn't counted twice
			WBFL::Geometry::Polygon polygon;
			polygon.AddPoint(0, 0);
			polygon.AddPoint(-5, 0);
			polygon.AddPoint(-5, 10);
			polygon.AddPoint(0, 10);
			polygon.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::Y);
			Assert::AreEqual((IndexType)6, polygon.GetCount());
			Assert::IsTrue(polygon.GetPoint(4) == Point2d(5, 10));
			Assert::IsTrue(polygon.GetPoint(5) == Point2d(5, 0)); // the last index used to read before the first point
			CheckIndicesMatchPolyPoints(polygon);
			WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { polygon.GetPoint(6); });

			// moved, the axis and the indices move with it
			polygon.Offset(Size2d(3, 4));
			Assert::IsTrue(polygon.GetPoint(5) == Point2d(8, 4));
			CheckIndicesMatchPolyPoints(polygon);

			// moving the hook point moves the polygon, and the axis with it
			*polygon.GetHookPoint() = Point2d(10, 10);
			Assert::IsTrue(polygon.GetPoint(0) == Point2d(10, 10));
			Assert::IsTrue(polygon.GetPoint(5) == Point2d(15, 10));
			Assert::AreEqual(10.0, polygon.GetSymmetryAxis());
			CheckIndicesMatchPolyPoints(polygon);
		}

		TEST_METHOD(SymmetricIndices_OneEndOnTheAxis)
		{
			WBFL::Geometry::Polygon polygon;
			polygon.AddPoint(0, 0);
			polygon.AddPoint(-5, 0);
			polygon.AddPoint(-5, 10);
			polygon.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::Y);
			Assert::AreEqual((IndexType)5, polygon.GetCount());
			Assert::IsTrue(polygon.GetPoint(3) == Point2d(5, 10));
			Assert::IsTrue(polygon.GetPoint(4) == Point2d(5, 0));
			CheckIndicesMatchPolyPoints(polygon);
		}

		TEST_METHOD(SymmetricIndices_NoPointOnTheAxis)
		{
			WBFL::Geometry::Polygon polygon;
			polygon.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::X, 2.0);
			polygon.AddPoint(0, 3);
			polygon.AddPoint(10, 3);
			Assert::AreEqual((IndexType)4, polygon.GetCount());
			Assert::IsTrue(polygon.GetPoint(2) == Point2d(10, 1));
			Assert::IsTrue(polygon.GetPoint(3) == Point2d(0, 1));
			CheckIndicesMatchPolyPoints(polygon);
		}

		TEST_METHOD(SymmetricIndices_KeptByARotation)
		{
			// a rotation turns a symmetric polygon into a full one (with a closing point); the indices don't change
			WBFL::Geometry::Polygon polygon;
			polygon.AddPoint(0, 0);
			polygon.AddPoint(-5, 0);
			polygon.AddPoint(-5, 10);
			polygon.AddPoint(0, 10);
			polygon.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::Y);

			auto rotated(polygon);
			rotated.Rotate(Point2d(0, 0), PI_OVER_2);
			Assert::IsTrue(rotated.GetSymmetry() == WBFL::Geometry::Polygon::Symmetry::None);
			Assert::AreEqual(polygon.GetCount() + 1, rotated.GetCount());
			for (IndexType i = 0; i < polygon.GetCount(); i++)
			{
				auto expected = polygon.GetPoint(i);
				expected.Rotate(Point2d(0, 0), PI_OVER_2);
				Assert::IsTrue(expected == rotated.GetPoint(i));
			}
		}

		TEST_METHOD(RemovePoint_Symmetric)
		{
			WBFL::Geometry::Polygon polygon;
			polygon.AddPoint(0, 0);
			polygon.AddPoint(-5, 0);
			polygon.AddPoint(-5, 10);
			polygon.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::Y);
			polygon.RemovePoint(1);
			Assert::AreEqual((IndexType)3, polygon.GetCount()); // (0,0), (-5,10), (5,10)
			Assert::IsTrue(polygon.GetPoint(1) == Point2d(-5, 10));
			Assert::IsTrue(polygon.GetPoint(2) == Point2d(5, 10));

			// removing the first point moves the hook point to the new first point
			polygon.RemovePoint(0);
			Assert::IsTrue(*polygon.GetHookPoint() == Point2d(-5, 10));
			Assert::AreEqual((IndexType)2, polygon.GetCount());

			// replacing the first point moves the hook point with it
			polygon.ReplacePoint(0, Point2d(-6, 11));
			Assert::IsTrue(*polygon.GetHookPoint() == Point2d(-6, 11));

			// removing the last point puts the hook point back at the origin
			polygon.RemovePoint(0);
			Assert::AreEqual((IndexType)0, polygon.GetCount());
			Assert::IsTrue(*polygon.GetHookPoint() == Point2d(0, 0));
		}

      TEST_METHOD(PointInMovedSymmetricShape)
      {
         // the left half of a 10 x 10 square, symmetric about x = 0
         WBFL::Geometry::Polygon half;
         half.AddPoint(0, 0);
         half.AddPoint(-5, 0);
         half.AddPoint(-5, 10);
         half.AddPoint(0, 10);
         half.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::Y);
         Assert::IsTrue(half.PointInShape(Point2d(3, 5))); // in the mirrored half

         // moved: the points of the mirrored half are mirrored about the moved axis (they used to be mirrored about x = 0)
         half.Offset(100, 0);
         Assert::IsTrue(half.PointInShape(Point2d(103, 5)));
         Assert::IsTrue(half.PointInShape(Point2d(97, 5)));
         Assert::IsFalse(half.PointInShape(Point2d(-103, 5)));

         // the same about a horizontal axis
         WBFL::Geometry::Polygon bottom;
         bottom.AddPoint(0, 0);
         bottom.AddPoint(10, 0);
         bottom.AddPoint(10, -5);
         bottom.AddPoint(0, -5);
         bottom.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::X);
         bottom.Offset(0, 50);
         Assert::IsTrue(bottom.PointInShape(Point2d(5, 53)));
         Assert::IsTrue(bottom.PointInShape(Point2d(5, 47)));
         Assert::IsFalse(bottom.PointInShape(Point2d(5, -53)));
      }

      // Every side of this polygon is seen under a very small angle. The angles were taken as zero, so points inside weren't in the shape.
      // The fillets of girders have such short sides.
      TEST_METHOD(PointInShape_ManyShortSides)
      {
         WBFL::Geometry::Polygon circle;
         constexpr int n = 2000;
         for (int i = 0; i < n; i++) circle.AddPoint(3 + 10 * cos(2 * M_PI * i / n), -2 + 10 * sin(2 * M_PI * i / n));
         for (Float64 r : { 0., 2., 5., 9., 9.9 })
         {
            for (Float64 angle : { 0.3, 1.7, 3.1, 5.2 }) Assert::IsTrue(circle.PointInShape(Point2d(3 + r * cos(angle), -2 + r * sin(angle))));
         }
         for (Float64 r : { 10.1, 11., 20., 500. })
         {
            for (Float64 angle : { 0.3, 1.7, 3.1, 5.2 }) Assert::IsFalse(circle.PointInShape(Point2d(3 + r * cos(angle), -2 + r * sin(angle))));
         }
      }

      TEST_METHOD(FewPoints)
      {
         auto hook = std::make_shared<Point2d>(0, 0);
         WBFL::Geometry::Polygon poly(hook);
         Assert::IsTrue(poly.GetBoundingBox().IsNull());
         Assert::IsNull(poly.CreateClippedShape(Rect2d(0, 0, 1, 1)).get());

         poly.AddPoint(1, 2);
         poly.AddPoint(4, -1);
         Assert::IsTrue(poly.GetBoundingBox() == Rect2d(1, -1, 4, 2)); // two points: a box, but no area
         Assert::AreEqual(0.0, poly.GetProperties().GetArea());
      }

      TEST_METHOD(NotEnoughPoints)
      {
         Line2d line(Point2d(-10, 1), Point2d(10, 1));
         WBFL::Geometry::Polygon segment; // two points don't enclose anything
         segment.AddPoint(0, 0);
         segment.AddPoint(5, 5);
         Assert::IsFalse(segment.PointInShape(Point2d(2, 2)));
         Assert::IsNull(segment.CreateClippedShape(line, Line2d::Side::Left).get());

         WBFL::Geometry::Polygon point; // three points in one place don't either
         for (int i = 0; i < 3; i++) point.AddPoint(3, 4);
         Assert::IsFalse(point.PointInShape(Point2d(3, 4)));
      }

      TEST_METHOD(ClipAlongAnEdge)
      {
         // the top edge is on the clipping line but for round-off, which puts its ends on different sides
         WBFL::Geometry::Polygon box;
         box.AddPoint(0, 1.0e-12);
         box.AddPoint(10, -1.0e-12);
         box.AddPoint(10, -5);
         box.AddPoint(0, -5);
         Line2d line(Point2d(-10, 0), Point2d(20, 0)); // its left is up
         auto below = box.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsNotNull(below.get());
         Assert::IsTrue(IsEqual(below->GetProperties().GetArea(), 50.0));
         Assert::IsTrue(below->GetBoundingBox() == Rect2d(0, -5, 10, 0));
      }

      // An L: 1 wide on the right and 1 high at the bottom. The rectangle is in the space the L leaves open.
      // The bottom edge of the rectangle clips the last of the shape away, before the left edge has its turn.
      TEST_METHOD(ClipWithARectangleBesideTheShape)
      {
         WBFL::Geometry::Polygon shape;
         shape.AddPoints({ { 0, 0 }, { 0, 1 }, { 9, 1 }, { 9, 10 }, { 10, 10 }, { 10, 0 } });
         Assert::IsNull(shape.CreateClippedShape(Rect2d(5, 5, 8, 8)).get());
      }

      // The same for an L with its open space at the bottom right. Here only the last edge clips the rest away.
      TEST_METHOD(ClipWithARectangleBelowTheShape)
      {
         WBFL::Geometry::Polygon shape;
         shape.AddPoints({ { 0, 0 }, { 0, 10 }, { 10, 10 }, { 10, 9 }, { 1, 9 }, { 1, 0 } });
         Assert::IsNull(shape.CreateClippedShape(Rect2d(5, 5, 8, 8)).get());
      }

      // The lower part of this shape is a line without a width. A slice there has nothing in it.
      TEST_METHOD(ClipWherePartOfTheShapeHasNoWidth)
      {
         WBFL::Geometry::Polygon shape;
         shape.AddPoints({ { 4, 0 }, { 4, 8 }, { 0, 8 }, { 0, 3 }, { 4, 3 } });
         Assert::IsNull(shape.CreateClippedShape(Rect2d(2, 1, 9, 2)).get());
      }
	};
}
