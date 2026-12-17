#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestCircle)
	{
	public:

		TEST_METHOD(Basic)
		{
         Circle rt(Point2d(2, 2), 2);
         Assert::IsTrue(IsEqual(2., rt.GetRadius()));
         Assert::IsTrue(Point2d(2, 2) == *rt.GetHookPoint());

         ShapeProperties aprops = rt.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 12.566, .01));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 12.56, .1));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 12.56, .1));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), 0.00, .001));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(0, 0, 4, 4));

         rt.SetHookPoint(Point2d(0, 0));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(-2, -2, 2, 2));
         rt.Move(Shape::LocatorPoint::CenterCenter, Point2d(2, 2));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(0, 0, 4, 4));

         Float64 ang = atan(1.);
         Float64 dis = 2 / cos(ang);
         rt.Rotate(Point2d(0, 0), ang);
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(-2, dis - 2, 2, dis + 2));

         // Resize circle and clip it into a hemi
         rt.SetRadius(40);
         rt.SetHookPoint(Point2d(0, 40));
         Line2d at45(Point2d(0, 40), Vector2d(Size2d(1, 1)));
         std::unique_ptr<Shape> phemi(rt.CreateClippedShape(at45, Line2d::Side::Right));
         aprops = phemi->GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 2513.2, .1));

         // clip should return entire circle
         rt.SetHookPoint(Point2d(60, 0));
         std::unique_ptr<Shape> prt(rt.CreateClippedShape(at45, Line2d::Side::Left));
         aprops = prt->GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 5026.55, .1));
      }

      TEST_METHOD(ConstructCopyAssign)
      {
         auto hook = std::make_shared<Point2d>(1, 1);
         Circle c(hook, 2);
         Assert::IsTrue(c.GetHookPoint() == hook); // shares the hook point
         hook->Move(5, 5);
         Assert::IsTrue(IsEqual(c.GetProperties().GetCentroid().X(), 5.0));

         Circle copy(c);
         Assert::IsTrue(*copy.GetHookPoint() == Point2d(5, 5) && IsEqual(copy.GetRadius(), 2.0));
         Circle other;
         other = c;
         Assert::IsTrue(*other.GetHookPoint() == Point2d(5, 5) && IsEqual(other.GetRadius(), 2.0));
         other = other; // self-assignment changes nothing
         Assert::IsTrue(IsEqual(other.GetRadius(), 2.0));

         Assert::ExpectException<WBFL::System::XProgrammingError>([]() { Circle(Point2d(0, 0), -1); });
         auto h = std::make_shared<Point2d>(0, 0);
         Assert::ExpectException<WBFL::System::XProgrammingError>([&h]() { Circle(h, -1); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&c]() { c.SetRadius(-1); });
      }

      TEST_METHOD(Parameters)
      {
         Circle c;
         c.SetParameters(Point2d(1, 2), 3);
         auto [center, radius] = c.GetParameters();
         Assert::IsTrue(*center == Point2d(1, 2) && IsEqual(radius, 3.0));
         Assert::IsTrue(IsEqual(c.GetPerimeter(), 6 * M_PI));

         auto hook = std::make_shared<Point2d>(4, 5);
         c.SetParameters(hook, 1);
         Assert::IsTrue(c.GetHookPoint() == hook && IsEqual(c.GetRadius(), 1.0));
         Assert::IsTrue(IsEqual(c.GetProperties().GetArea(), M_PI, 0.01));

         Assert::ExpectException<WBFL::System::XProgrammingError>([&c]() { c.SetParameters(Point2d(0, 0), -1); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&c, &hook]() { c.SetParameters(hook, -1); });
      }

      TEST_METHOD(ThroughPoints)
      {
         Circle c(Point2d(0, 0), 1);
         Assert::IsTrue(IsEqual(c.GetProperties().GetArea(), M_PI, 0.01));

         c.ThroughTwoPoints(Point2d(-2, 0), Point2d(2, 0));
         Assert::IsTrue(*c.GetHookPoint() == Point2d(0, 0) && IsEqual(c.GetRadius(), 2.0));
         Assert::IsTrue(IsEqual(c.GetProperties().GetArea(), 4 * M_PI, 0.02));
         Assert::ExpectException<XGeometry>([&c]() { c.ThroughTwoPoints(Point2d(1, 1), Point2d(1, 1)); });

         // the center doesn't move; the shape must still take the new radius (it used to keep the old one)
         c.ThroughThreePoints(Point2d(3, 0), Point2d(0, 3), Point2d(-3, 0));
         Assert::IsTrue(*c.GetHookPoint() == Point2d(0, 0) && IsEqual(c.GetRadius(), 3.0));
         Assert::IsTrue(IsEqual(c.GetProperties().GetArea(), 9 * M_PI, 0.05));
         Assert::ExpectException<XGeometry>([&c]() { c.ThroughThreePoints(Point2d(0, 0), Point2d(1, 1), Point2d(2, 2)); });

         Assert::IsTrue(c.PointOnCircle(Point2d(0, -3)));
         Assert::IsFalse(c.PointOnCircle(Point2d(0, -2)));
      }

      TEST_METHOD(Clipping)
      {
         Circle c(Point2d(0, 0), 2);
         Float64 area = c.GetProperties().GetArea();

         // a line that misses the circle keeps all of it or none of it
         Line2d above(Point2d(-10, 5), Point2d(10, 5)); // the circle is on its right
         auto clip = c.CreateClippedShape(above, Line2d::Side::Left);
         Assert::IsNotNull(dynamic_cast<Circle*>(clip.get()));
         Assert::IsTrue(IsEqual(clip->GetProperties().GetArea(), area));
         Assert::IsNull(c.CreateClippedShape(above, Line2d::Side::Right).get());

         // a line through the center keeps half
         clip = c.CreateClippedShape(Line2d(Point2d(-10, 0), Point2d(10, 0)), Line2d::Side::Left);
         Assert::IsTrue(IsEqual(clip->GetProperties().GetArea(), area / 2));

         // rectangles
         Assert::IsTrue(IsEqual(c.CreateClippedShape(Rect2d(-5, -5, 5, 5))->GetProperties().GetArea(), area));
         Assert::IsTrue(IsEqual(c.CreateClippedShape(Rect2d(0, 0, 5, 5))->GetProperties().GetArea(), area / 4));
         Assert::IsNull(c.CreateClippedShape(Rect2d(-5, 3, 5, 5)).get()); // above
         Assert::IsNull(c.CreateClippedShape(Rect2d(3, -5, 5, 5)).get()); // right
         Assert::IsNull(c.CreateClippedShape(Rect2d(-5, -5, 5, -3)).get()); // below
         Assert::IsNull(c.CreateClippedShape(Rect2d(-5, -5, -3, 5)).get()); // left
      }

      TEST_METHOD(Reflect)
      {
         Circle c(Point2d(5, 1), 2);
         c.Reflect(Line2d(Point2d(0, 0), Point2d(0, 1))); // the y axis
         Assert::IsTrue(*c.GetHookPoint() == Point2d(-5, 1));
         Assert::IsTrue(c.GetProperties().GetCentroid() == Point2d(-5, 1));
         c.SetRadius(3); // a rebuild keeps the reflection (it used to lose it)
         Assert::IsTrue(c.GetProperties().GetCentroid() == Point2d(-5, 1));

         auto r = Circle(Point2d(0, 4), 1).CreateReflectedShape(Line2d(Point2d(0, 0), Point2d(1, 0)));
         Assert::IsTrue(r->GetProperties().GetCentroid() == Point2d(0, -4));
      }

      TEST_METHOD(PolygonRebuiltWhenNeeded)
      {
         struct TestShape : public Circle { using ShapeOnAlternativePolygonImpl::IsDirty; };
         auto width = [](const Circle& c)
         {
            auto points = c.GetPolyPoints();
            auto [first, last] = std::minmax_element(points.begin(), points.end(), [](const auto& a, const auto& b) {return a.X() < b.X(); });
            return std::make_pair(first->X(), last->X());
         };

         TestShape circle;
         circle.SetRadius(10);
         Assert::IsTrue(circle.IsDirty());
         auto [left, right] = width(circle);
         Assert::IsFalse(circle.IsDirty());
         Assert::IsTrue(IsEqual(left, -10.0, 0.1) && IsEqual(right, 10.0, 0.1));

         // the base class reflects the polygon it holds (Circle's own Reflect moves the circle)
         circle.ShapeOnAlternativePolygonImpl::Reflect(Line2d(Point2d(20, 0), Point2d(20, 1)));
         std::tie(left, right) = width(circle);
         Assert::IsTrue(IsEqual(left, 30.0, 0.1) && IsEqual(right, 50.0, 0.1));

         circle.SetRadius(20);
         Assert::IsTrue(circle.IsDirty());
         std::tie(left, right) = width(circle);
         Assert::IsTrue(IsEqual(left, -20.0, 0.2) && IsEqual(right, 20.0, 0.2));
      }
	};
}
