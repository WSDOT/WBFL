#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

#include <type_traits>
#include <utility>

namespace
{
   // true if a / b compiles
   template <class A, class B, class = void> struct CanDivide : std::false_type {};
   template <class A, class B> struct CanDivide<A, B, std::void_t<decltype(std::declval<A>() / std::declval<B>())>> : std::true_type {};
}

namespace GeomModelUnitTests
{
	TEST_CLASS(TestPrimitives3d)
	{
	public:
		TEST_METHOD(TestSize3d)
		{
			Size3d s0_0_0(0, 0, 0), s1_1_1(1, 1, 1), s0_1_4(0, 1, 4), s1_2_3(1, 2, 3);
			Size3d default_size;
			Assert::IsTrue(default_size == s0_0_0);
			Assert::IsTrue(Size3d(1, 2, 5) == (s1_1_1 + s0_1_4));
			Assert::IsTrue(Size3d(1, 1, -1) == (s1_2_3 - s0_1_4));
			Assert::IsTrue(s1_1_1 != (s1_2_3 - s0_1_4));
			auto s = s1_1_1 / 3;
			Assert::IsTrue(s == Size3d(1 / 3., 1 / 3., 1 / 3.));

			Assert::AreEqual(s1_2_3.Magnitude(), sqrt(14));

			Size3d size_from_point(Point3d(1, 2, 3));
			Assert::IsTrue(std::make_tuple<Float64, Float64, Float64>(1, 2, 3) == size_from_point.GetDimensions());
      }

		TEST_METHOD(TestPoint3d)
		{
			Point3d p123(1, 2, 3);
			Assert::IsTrue(std::make_tuple<Float64, Float64, Float64>(1, 2, 3) == p123.GetLocation());

			Point3d p011(0, 1, 1);
			Point2d p11(1, 1);
			Point3d p111(p11, 1);
			Assert::IsTrue(p011 + p111 == Point3d(1, 2, 2));
			Assert::IsTrue(p011 - p111 == Size3d(-1, 0, 0));

			Assert::IsTrue(Point3d() == Point3d(0, 0, 0));

			Assert::IsFalse(p111 == p011);
			Assert::IsTrue(p111 != p011);

			Assert::AreEqual(p111.Magnitude(), sqrt(3));

			auto p555 = p111;
			p555.Scale(5);
			Assert::IsTrue(std::make_tuple<Float64, Float64, Float64>(5, 5, 5) == p555.GetLocation());

			// Move
			auto p(p111);
			p.Move(p123);
			Assert::IsTrue(p == Point3d(1, 2, 3));
			p = p111;
			p.Move(Point2d(1, 1), 10);
			Assert::IsTrue(p == Point3d(1, 1, 10));
			p = p111;
			p.Move(1, 1, 10);
			Assert::IsTrue(p == Point3d(1, 1, 10));

			// Distance
			Assert::AreEqual(p111.Distance(p123), sqrt(5));
			Assert::AreEqual(p123.Distance(p111), sqrt(5));
			Assert::AreEqual(p111.Distance(1,2,3), sqrt(5));

			// Offset
			p = p111;
			p.Offset(1, 1, 1);
			Assert::IsTrue(p == Point3d(2, 2, 2));
			p = p111;
			p.Offset(Size3d(1, 1, 1));
			Assert::IsTrue(p == Point3d(2, 2, 2));

			// OffsetBy
			p = p111;
			Assert::IsTrue(p.OffsetBy(1, 1, 1) == Point3d(2, 2, 2));
			Assert::IsTrue(p == Point3d(1, 1, 1)); // p does not change
			p = p111;
			Assert::IsTrue(p.OffsetBy(Size3d(1, 1, 1)) == Point3d(2, 2, 2));
			Assert::IsTrue(p == Point3d(1, 1, 1)); // p does not change

			p = p123;
			Assert::AreEqual(p.X(), 1.0);
			Assert::AreEqual(p.Y(), 2.0);
			Assert::AreEqual(p.Z(), 3.0);
			p.X() = 10;
			p.Y() = 20;
			p.Z() = 30;
			Assert::AreEqual(p.X(), 10.0);
			Assert::AreEqual(p.Y(), 20.0);
			Assert::AreEqual(p.Z(), 30.0);
		}

      TEST_METHOD(TestOperators)
      {
         // a scalar divided by a point or size has no meaning, and used to return p/K
         static_assert(!CanDivide<Float64, Point3d>::value, "Float64/Point3d must not compile");
         static_assert(!CanDivide<Float64, Size3d>::value, "Float64/Size3d must not compile");
         static_assert(CanDivide<Point3d, Float64>::value, "Point3d/Float64 must compile");
         static_assert(CanDivide<Size3d, Float64>::value, "Size3d/Float64 must compile");

         // Point + Point and Point += Point, on const objects and temporaries
         const Point3d p1(1, 2, 3), p2(3, 5, 7);
         Assert::IsTrue(p1 + p2 == Point3d(4, 7, 10));
         Assert::IsTrue(Point3d(1, 2, 3) + Point3d(3, 5, 7) == Point3d(4, 7, 10));
         Point3d p(p1);
         p += p2;
         Assert::IsTrue(p == Point3d(4, 7, 10));
         p += p;
         Assert::IsTrue(p == Point3d(8, 14, 20));
         p -= p2;
         Assert::IsTrue(p == Point3d(5, 9, 13));

         // Point - Point is a Size, Point +/- Size is a Point
         Assert::IsTrue(p2 - p1 == Size3d(2, 3, 4));
         Assert::IsTrue(p1 + Size3d(2, 3, 4) == p2);
         Assert::IsTrue(p2 - Size3d(2, 3, 4) == p1);

         // scaling, and the component-wise product
         Assert::IsTrue(2.0 * p1 == Point3d(2, 4, 6));
         Assert::IsTrue(p1 * 2.0 == Point3d(2, 4, 6));
         Assert::IsTrue(p2 / 2.0 == Point3d(1.5, 2.5, 3.5));
         Assert::IsTrue(p1 * p2 == Point3d(3, 10, 21));
         p = p1;
         p *= 4.0;
         Assert::IsTrue(p == Point3d(4, 8, 12));
         p /= 2.0;
         Assert::IsTrue(p == Point3d(2, 4, 6));

         // Size scaling works on const objects and temporaries
         const Size3d s(1, 2, 3);
         Assert::IsTrue(2.0 * s == Size3d(2, 4, 6));
         Assert::IsTrue(s * 2.0 == Size3d(2, 4, 6));
         Assert::IsTrue(s / 2.0 == Size3d(0.5, 1, 1.5));
         Assert::IsTrue(2.0 * (p2 - p1) == Size3d(4, 6, 8));
         Assert::IsTrue((p2 - p1) * 2.0 == Size3d(4, 6, 8));
         Assert::IsTrue((p2 - p1) / 2.0 == Size3d(1, 1.5, 2));
      }

      TEST_METHOD(Size3dOperations)
      {
         Size3d s(1, 2, 3);
         Assert::IsTrue(-s == Size3d(-1, -2, -3));
         Assert::IsTrue(s != Size3d(1, 2, 4));
         s += Size3d(1, 1, 1);
         Assert::IsTrue(s == Size3d(2, 3, 4));
         s -= Size3d(1, 1, 1);
         Assert::IsTrue(s == Size3d(1, 2, 3));
         s *= 2;
         Assert::IsTrue(s == Size3d(2, 4, 6));
         s /= 2;
         Assert::IsTrue(s == Size3d(1, 2, 3));
      }

      TEST_METHOD(Point3dOperations)
      {
         Point3d p(1, 2, 3);
         Assert::IsTrue(-p == Point3d(-1, -2, -3));
         p += Size3d(1, 1, 1);
         Assert::IsTrue(p == Point3d(2, 3, 4));
         p -= Size3d(2, 3, 4);
         Assert::IsTrue(p == Point3d(0, 0, 0));
      }

      TEST_METHOD(CopyAndAssignSize3d)
      {
         Size3d size(3, 4, 5);
         Size3d copy(size);
         Size3d assigned;
         assigned = size;
         size.Dx() = 10;
         Assert::IsTrue(copy == Size3d(3, 4, 5));
         Assert::IsTrue(assigned == Size3d(3, 4, 5));
      }
	};
}
