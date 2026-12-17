#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	GenericShape GetTestShape()
	{
      return GenericShape(5, Point2d(10, 20), 1, 2, 0, 0, 0, 0, 0, 10);
   }

	TEST_CLASS(TestGenericShape)
	{
	public:

      TEST_METHOD(Basic)
      {
         GenericShape shape;
         Assert::IsTrue(IsZero(shape.GetArea()));
         Assert::IsTrue(IsZero(shape.GetIxx()));
         Assert::IsTrue(IsZero(shape.GetIyy()));
         Assert::IsTrue(IsZero(shape.GetIxy()));
         Assert::IsTrue(IsZero(shape.GetPerimeter()));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(0, 0));

         shape = GetTestShape();
         Assert::IsTrue(IsEqual(shape.GetArea(), 5.0));
         Assert::IsTrue(IsEqual(shape.GetIxx(), 1.0));
         Assert::IsTrue(IsEqual(shape.GetIyy(), 2.0));
         Assert::IsTrue(IsEqual(shape.GetIxy(), 0.0));
         Assert::IsTrue(IsEqual(shape.GetPerimeter(), 10.0));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(10, 20));

         auto hookPnt = shape.GetHookPoint();
         auto new_hookPnt = std::make_shared<Point2d>(-50, -60);
         shape.SetCentroid(new_hookPnt);
         Assert::IsTrue(*hookPnt == Point2d(10, 20)); // the hook point object was replaced so this old hook point doesn't change
         hookPnt = shape.GetHookPoint(); // get the new hook point
         Assert::IsTrue(*hookPnt == Point2d(-50, -60));
      }

      TEST_METHOD(BoundingBox)
      {
         auto shape = GetTestShape();
         auto box = shape.GetBoundingBox();
         Assert::IsTrue(IsEqual(box.Left(), 10.0));
         Assert::IsTrue(IsEqual(box.Right(), 10.0));
         Assert::IsTrue(IsEqual(box.Top(), 20.0));
         Assert::IsTrue(IsEqual(box.Bottom(), 20.0));
      }

      TEST_METHOD(ShapeProperties)
      {
         auto shape = GetTestShape();
         auto props = shape.GetProperties();
         Assert::IsTrue(IsEqual(shape.GetArea(), 5.0));
         Assert::IsTrue(IsEqual(shape.GetIxx(), 1.0));
         Assert::IsTrue(IsEqual(shape.GetIyy(), 2.0));
         Assert::IsTrue(IsEqual(shape.GetIxy(), 0.0));
         Assert::IsTrue(IsEqual(shape.GetPerimeter(), 10.0));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(10, 20));
         Assert::IsTrue(*shape.GetHookPoint() == Point2d(10, 20));
         Assert::IsTrue(props.GetCoordinateSystem() == ShapeProperties::CoordinateSystemType::Centroidal);
         Assert::IsTrue(IsEqual(props.GetXleft(), 0.0));
         Assert::IsTrue(IsEqual(props.GetXright(), 0.0));
         Assert::IsTrue(IsEqual(props.GetYtop(), 0.0));
         Assert::IsTrue(IsEqual(props.GetYbottom(), 0.0));
         Assert::IsTrue(IsEqual(shape.GetPerimeter(), 10.0));
      }

      TEST_METHOD(FurthestDistance)
      {
         auto shape = GetTestShape();

         // Shape on right
         Point2d p1(0, 50);
         Point2d p2(100, 50);
         Line2d line(p1, p2);
         Assert::IsTrue(IsEqual(shape.GetFurthestDistance(line, Line2d::Side::Right), 30.000));

         // shape on left
         p1.Move(0, -50);
         p2.Move(100, -50);
         line.ThroughPoints(p1, p2);
         Assert::IsTrue(IsEqual(shape.GetFurthestDistance(line, Line2d::Side::Right), -70.000));
      }

      TEST_METHOD(PolyPoints)
      {
         auto shape = GetTestShape();
         auto points = shape.GetPolyPoints();
         Assert::IsTrue(points.size() == 1);
         Assert::IsTrue(points[0] == Point2d(10, 20));
      }

      TEST_METHOD(PointInShape)
      {
         auto shape = GetTestShape();
         Point2d pnt(-10, -10);
         Assert::IsTrue(shape.PointInShape(pnt) == false);

         pnt.Move(10, 20);
         Assert::IsTrue(shape.PointInShape(pnt) == true);

         pnt.Move(15, 20);
         Assert::IsTrue(shape.PointInShape(pnt) == false);
      }

      TEST_METHOD(ClipWithLine)
      {
         auto shape = GetTestShape();

         // line to left of shape... clipping result is null
         Point2d p1(0, 0);
         Point2d p2(20, 20);
         Line2d clipLine(p1, p2);

         auto clip = shape.CreateClippedShape(clipLine, Line2d::Side::Left);
         Assert::IsNull(clip.get());

         // line to right of shape
         p1.Move(0, 20);
         p2.Move(20, 40);
         clipLine.ThroughPoints(p1, p2);
         clip = shape.CreateClippedShape(clipLine, Line2d::Side::Left);
         Assert::IsNotNull(clip.get());
         auto points = clip->GetPolyPoints();
         Assert::IsTrue(points.size() == 1);
         Assert::IsTrue(points[0] == Point2d(10, 20));
      }

      TEST_METHOD(ClipIn)
      {
         auto shape = GetTestShape();

         Rect2d clipRect(100, 15, 200, 25);
         auto clip = shape.CreateClippedShape(clipRect);
         Assert::IsNull(clip.get());

         // in rectangle
         clipRect.Set(-100, 15, 100, 25);
         clip = shape.CreateClippedShape(clipRect);
         Assert::IsNotNull(clip.get());
         auto points = clip->GetPolyPoints();
         Assert::IsTrue(points.size() == 1);
         Assert::IsTrue(points[0] == Point2d(10, 20));
      }

      TEST_METHOD(HookPoint)
      {
         auto shape = GetTestShape();
         Assert::IsTrue(TestHookPoint(shape));
      }

      TEST_METHOD(Move)
      {
         auto shape = GetTestShape();
         auto hookPnt = shape.GetHookPoint();
         hookPnt->Move(10, 20);
         Point2d from(0, 0);
         Point2d to(110, 110);
         shape.Move(from, to);
         Assert::IsTrue(*hookPnt == Point2d(120, 130));
      }

      TEST_METHOD(Offset)
      {
         auto shape = GetTestShape();
         auto hookPnt = shape.GetHookPoint();
         Size2d size(10, 20);
         shape.Offset(size);
         Assert::IsTrue(*hookPnt == Point2d(20, 40));
      }

      TEST_METHOD(LocatorPoint)
      {
         auto shape = GetTestShape();
         auto hookPnt = shape.GetHookPoint();
      
         // BottomLeft
         hookPnt->Move(0, 0);
         Point2d to(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::BottomCenter, to);
         auto from = shape.GetLocatorPoint(Shape::LocatorPoint::BottomCenter);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // BottomCenter
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::BottomCenter, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::BottomCenter);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // BottomRight
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::BottomRight, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::BottomRight);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // CenterLeft
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::CenterLeft, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::CenterLeft);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // CenterCenter
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::CenterCenter, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::CenterCenter);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // CenterRight
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::CenterRight, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::CenterRight);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // TopLeft
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::TopLeft, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::TopLeft);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // TopCenter
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::TopCenter, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::TopCenter);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // TopRight
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::TopRight, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::TopRight);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

         // HookPoint
         hookPnt->Move(0, 0);
         to.Move(100, 100);
         shape.SetLocatorPoint(Shape::LocatorPoint::HookPoint, to);
         from = shape.GetLocatorPoint(Shape::LocatorPoint::HookPoint);
         Assert::IsTrue(from == Point2d(100, 100));
         Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));
      }

      TEST_METHOD(Rotate)
      {
         auto shape = GetTestShape();
         auto hookPnt = shape.GetHookPoint();

         hookPnt->Move(10, 20);
         Point2d c(0, 0);

         shape.Rotate(c, PI_OVER_2);
         auto points = shape.GetPolyPoints();

         Assert::IsTrue(points.size() == 1);
         Assert::IsTrue(points[0] == Point2d(-20, 10));

         // Test section properties of the rectangle rotated 45 deg.
         hookPnt->Move(0, 0);
         c.Move(0, 0);
         shape.Rotate(c, M_PI / 4);

         auto props = shape.GetProperties();

         Assert::IsTrue(IsEqual(props.GetArea(), 5.));
         Assert::IsTrue(IsEqual(props.GetIxx(), 1.5));
         Assert::IsTrue(IsEqual(props.GetIyy(), 1.5));
         Assert::IsTrue(IsEqual(props.GetIxy(), -0.5));
      }

      static WBFL::Geometry::Polygon GetTriangle()
      {
         // asymmetric, so Ixy isn't zero
         WBFL::Geometry::Polygon triangle;
         triangle.AddPoint(0, 0);
         triangle.AddPoint(6, 0);
         triangle.AddPoint(0, 3);
         return triangle;
      }

      static GenericShape GetGenericTriangle()
      {
         auto props = GetTriangle().GetProperties();
         return GenericShape(props.GetArea(), props.GetCentroid(), props.GetIxx(), props.GetIyy(), props.GetIxy(), 2, 1, 4, 2, 6 + 3 + sqrt(45.0));
      }

      static void CheckSameProperties(const Shape& generic, const Shape& polygon)
      {
         auto g = generic.GetProperties();
         auto p = polygon.GetProperties();
         Assert::IsTrue(IsEqual(g.GetArea(), p.GetArea()));
         Assert::AreEqual(p.GetCentroid().X(), g.GetCentroid().X(), 1e-9, L"centroid X");
         Assert::AreEqual(p.GetCentroid().Y(), g.GetCentroid().Y(), 1e-9, L"centroid Y");
         Assert::IsTrue(IsEqual(g.GetIxx(), p.GetIxx()));
         Assert::IsTrue(IsEqual(g.GetIyy(), p.GetIyy()));
         Assert::IsTrue(IsEqual(g.GetIxy(), p.GetIxy()));
      }

      TEST_METHOD(Properties)
      {
         auto centroid = std::make_shared<Point2d>(1, 2);
         GenericShape shape(10, centroid, 1, 2, 3, 4, 5, 6, 7, 8);
         Assert::IsTrue(shape.GetCentroid() == centroid);

         Float64 area, ixx, iyy, ixy, xLeft, yBottom, xRight, yTop, perimeter;
         std::shared_ptr<Point2d> cg;
         shape.GetProperties(&area, &cg, &ixx, &iyy, &ixy, &xLeft, &yBottom, &xRight, &yTop, &perimeter);
         Assert::IsTrue(area == 10 && cg == centroid && ixx == 1 && iyy == 2 && ixy == 3 && xLeft == 4 && yBottom == 5 && xRight == 6 && yTop == 7 && perimeter == 8);

         shape.SetArea(11); shape.SetIxx(12); shape.SetIyy(13); shape.SetIxy(14);
         shape.SetXleft(15); shape.SetYbottom(16); shape.SetXright(17); shape.SetYtop(18); shape.SetPerimeter(19);
         Assert::IsTrue(shape.GetArea() == 11 && shape.GetIxx() == 12 && shape.GetIyy() == 13 && shape.GetIxy() == 14);
         Assert::IsTrue(shape.GetXleft() == 15 && shape.GetYbottom() == 16 && shape.GetXright() == 17 && shape.GetYtop() == 18 && shape.GetPerimeter() == 19);

         auto other = std::make_shared<Point2d>(-1, -2);
         shape.SetProperties(1, other, 2, 3, 4, 5, 6, 7, 8, 9);
         Assert::IsTrue(shape.GetCentroid() == other);
         Assert::IsTrue(shape.GetArea() == 1 && shape.GetYtop() == 8 && shape.GetPerimeter() == 9);

         // the hook point is the centroid
         shape.SetHookPoint(Point2d(3, 4));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(3, 4));
         auto hook = std::make_shared<Point2d>(5, 6);
         shape.SetHookPoint(hook);
         const GenericShape& constShape = shape;
         Assert::IsTrue(*constShape.GetHookPoint() == Point2d(5, 6));
         Assert::IsTrue(shape.GetCentroid() == hook);
      }

      TEST_METHOD(MoveAndPlace)
      {
         auto shape = GetTestShape(); // centroid (10,20)
         shape.Offset(1, 2);
         Assert::IsTrue(*shape.GetCentroid() == Point2d(11, 22));
         shape.Move(Point2d(11, 22), Point2d(0, 0));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(0, 0));
         shape.Rotate(1, 0, M_PI);
         Assert::IsTrue(*shape.GetCentroid() == Point2d(2, 0));

         // 2 left, 1 below, 4 right and 2 above the centroid
         auto triangle = GetGenericTriangle();
         triangle.SetLocatorPoint(Shape::LocatorPoint::BottomLeft, Point2d(0, 0));
         Assert::IsTrue(*triangle.GetCentroid() == Point2d(2, 1));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::TopLeft) == Point2d(0, 3));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::TopCenter) == Point2d(2, 3));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::TopRight) == Point2d(6, 3));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::CenterLeft) == Point2d(0, 1));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::CenterCenter) == Point2d(2, 1));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::CenterRight) == Point2d(6, 1));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::BottomCenter) == Point2d(2, 0));
         Assert::IsTrue(triangle.GetLocatorPoint(Shape::LocatorPoint::BottomRight) == Point2d(6, 0));
         triangle.Move(Shape::LocatorPoint::TopRight, Point2d(10, 10));
         Assert::IsTrue(*triangle.GetCentroid() == Point2d(6, 8));
         Assert::IsTrue(triangle.GetBoundingBox() == Rect2d(4, 7, 10, 10));
         Assert::IsFalse(triangle.PointInShape(Point2d(3, 8)));
         Assert::IsFalse(triangle.PointInShape(Point2d(6, 11)));
      }

      TEST_METHOD(RotateAndReflect)
      {
         // a GenericShape with a triangle's properties keeps them when both move the same way
         auto generic = GetGenericTriangle();
         auto triangle = GetTriangle();
         CheckSameProperties(generic, triangle);

         generic.Rotate(Point2d(2, -1), M_PI / 6);
         triangle.Rotate(Point2d(2, -1), M_PI / 6);
         CheckSameProperties(generic, triangle);

         // reflecting across a line at 20 degrees changes the sign of Ixy and reflects the rotation (it used to move only the centroid)
         Line2d line(Point2d(1, 5), Vector2d(1.0, ToRadians(20.0)));
         auto reflected = generic.CreateReflectedShape(line);
         triangle.Reflect(line);
         Assert::IsTrue(*triangle.GetHookPoint() == triangle.GetPolyPoints().front()); // the polygon's hook point stays its first point
         CheckSameProperties(*reflected, triangle); // (the polygon's properties used to stay those before the reflection)
         generic.Reflect(line);
         CheckSameProperties(generic, triangle);

         // a reflection across the X axis
         generic = GetGenericTriangle();
         triangle = GetTriangle();
         generic.Reflect(Line2d(Point2d(0, 0), Point2d(1, 0)));
         triangle.Reflect(Line2d(Point2d(0, 0), Point2d(1, 0)));
         CheckSameProperties(generic, triangle);
      }

      TEST_METHOD(ClipWithLineEitherSide)
      {
         auto shape = GetTestShape(); // centroid (10,20)
         Line2d below(Point2d(0, 0), Point2d(20, 20)); // the centroid is on its left
         Assert::IsNull(shape.CreateClippedShape(below, Line2d::Side::Left).get());
         Assert::IsNotNull(shape.CreateClippedShape(below, Line2d::Side::Right).get()); // the right side is clipped away (it used to be ignored)
         Line2d above(Point2d(0, 20), Point2d(20, 40)); // the centroid is on its right
         Assert::IsNotNull(shape.CreateClippedShape(above, Line2d::Side::Left).get());
         Assert::IsNull(shape.CreateClippedShape(above, Line2d::Side::Right).get());
      }

      TEST_METHOD(LocatorPointsAtTheCentroid)
      {
         GenericShape shape(5, Point2d(10, 20), 1, 2, 0, 3, 4, 5, 6, 10); // CG isn't at the middle of the box
         Assert::IsTrue(shape.GetLocatorPoint(Shape::LocatorPoint::HookPoint) == Point2d(10, 20));
         Assert::IsTrue(shape.GetLocatorPoint(Shape::LocatorPoint::CenterCenter) == Point2d(10, 20));
         shape.SetLocatorPoint(Shape::LocatorPoint::CenterCenter, Point2d(-1, -2));
         Assert::IsTrue(*shape.GetCentroid() == Point2d(-1, -2));
      }
	};
}
