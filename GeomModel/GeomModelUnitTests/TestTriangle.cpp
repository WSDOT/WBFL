#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestTriangle)
	{
	public:
		TEST_METHOD(Test)
		{
         Triangle rt(Point2d(1, 2), 4, 2, 1);
         Assert::IsTrue(IsEqual(2., rt.GetWidth()));
         Assert::IsTrue(IsEqual(4., rt.GetHeight()));
         Assert::IsTrue(IsEqual(1., rt.GetOffset()));
         Assert::IsTrue(Point2d(1, 2) == *rt.GetHookPoint());
         ShapeProperties aprops = rt.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 4.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 3.55, .1));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 0.67, .1));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), 0.00, .001));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(1, 2, 3, 6));

         rt.SetHookPoint(Point2d(0, 0));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(0, 0, 2, 4));
         rt.Move(Shape::LocatorPoint::CenterCenter, Point2d(0, 0));
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(-1, -2, 1, 2));

         Float64 ang = atan(.25);
         Float64 cosa = cos(ang);
         rt.SetHookPoint(Point2d(0, 0));
         rt.Rotate(Point2d(0, 0), ang);
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(0, 0, 2 * cosa, 4 / cosa));
         rt.SetRotationAngle(0);
         Assert::IsTrue(rt.GetBoundingBox() == Rect2d(0, 0, 2, 4));

         Assert::IsTrue(TestHookPoint(rt));
      }

      TEST_METHOD(ConstructCopyAssign)
      {
         auto hook = std::make_shared<Point2d>(1, 1);
         WBFL::Geometry::Triangle tri(hook, 4, 6, 2, 0);
         Assert::IsTrue(tri.GetHookPoint() == hook);
         Assert::IsTrue(tri.GetHeight() == 4 && tri.GetWidth() == 6 && tri.GetOffset() == 2 && tri.GetRotationAngle() == 0);
         Assert::IsTrue(IsEqual(tri.GetProperties().GetArea(), 12.0));
         Assert::IsTrue(tri.GetBoundingBox() == Rect2d(1, 1, 7, 5));
         Assert::ExpectException<WBFL::System::XProgrammingError>([&hook]() { WBFL::Geometry::Triangle(hook, -1, 1, 0, 0); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&hook]() { WBFL::Geometry::Triangle(hook, 1, -1, 0, 0); });

         WBFL::Geometry::Triangle copy(tri);
         Assert::IsTrue(copy.GetHeight() == 4 && copy.GetWidth() == 6 && copy.GetOffset() == 2);
         WBFL::Geometry::Triangle other;
         other = tri;
         Assert::IsTrue(other.GetBoundingBox() == Rect2d(1, 1, 7, 5));
         other = other;
         Assert::IsTrue(other.GetBoundingBox() == Rect2d(1, 1, 7, 5));
         auto clone = tri.CreateClone();
         Assert::IsTrue(IsEqual(clone->GetProperties().GetArea(), 12.0));
      }

      TEST_METHOD(Setters)
      {
         WBFL::Geometry::Triangle tri;
         tri.SetWidth(10);
         tri.SetHeight(3);
         tri.SetOffset(10); // a right triangle
         Assert::IsTrue(IsEqual(tri.GetProperties().GetArea(), 15.0));
         Assert::IsTrue(tri.GetProperties().GetCentroid() == Point2d(20.0 / 3, 1));

         tri.SetRotationAngle(PI_OVER_2);
         Assert::IsTrue(IsEqual(tri.GetRotationAngle(), PI_OVER_2));
         Assert::IsTrue(tri.GetBoundingBox() == Rect2d(-3, 0, 0, 10));
      }
	};
}
