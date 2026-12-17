#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestArc)
	{
	public:

		std::pair<WBFL::Geometry::Arc, WBFL::Geometry::Arc> GetTestArcs()
		{
			return std::make_pair(
				WBFL::Geometry::Arc(Point2d(10, 0), Point2d(0, 0), Point2d(0, 10)),
			   WBFL::Geometry::Arc(Point2d(-5, -5), Point2d(0, 0), Point2d(-5, 5)));
		}
		
		TEST_METHOD(IsPointOnArc)
		{
			auto [a1, a2] = GetTestArcs();

			Assert::IsFalse(a1.IsPointOnArc(Point2d(-10, 0)));
			Assert::IsFalse(a1.IsPointOnArc(Point2d(0, -10)));
			Assert::IsTrue(a1.IsPointOnArc(Point2d(10, 0)));
			Assert::IsTrue(a1.IsPointOnArc(Point2d(0, 10)));

			Assert::IsTrue(a2.IsPointOnArc(Point2d(7.07106781187, 0)));
			Assert::IsFalse(a2.IsPointOnArc(Point2d(-7.07106781187, 0)));
		}

		TEST_METHOD(GetCentralAngle)
		{
			auto [a1, a2] = GetTestArcs();

			Assert::IsTrue(IsEqual(a1.GetCentralAngle(), PI_OVER_2));
			a1.Reverse();
			Assert::IsTrue(IsEqual(a1.GetCentralAngle(), 3 * PI_OVER_2));

			Assert::IsTrue(IsEqual(a2.GetCentralAngle(), 3 * PI_OVER_2));
			a2.Reverse();
			Assert::IsTrue(IsEqual(a2.GetCentralAngle(), PI_OVER_2));
		}

		TEST_METHOD(DivideArc)
		{
			WBFL::Geometry::Arc a3(Point2d(10, 0), Point2d(0, 0), Point2d(-10, 0));
			Assert::ExpectException<WBFL::System::XProgrammingError>([&a3]() {a3.Divide(0); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&a3]() {a3.Divide(INVALID_INDEX); });

			auto points = a3.Divide(1);
			Assert::AreEqual(points.size(), (size_t)2);

			points = a3.Divide(4);
			Assert::AreEqual(points.size(), (size_t)5);
			Assert::IsTrue(points[0] == Point2d(10, 0));
			Assert::IsTrue(points[1] == Point2d(7.0710678, 7.0710678));
			Assert::IsTrue(points[2] == Point2d(0, 10));
			Assert::IsTrue(points[3] == Point2d(-7.0710678, 7.0710678));
			Assert::IsTrue(points[4] == Point2d(-10, 0));
		}

      TEST_METHOD(ConstructAndModify)
      {
         WBFL::Geometry::Arc a;
         Assert::IsTrue(a.GetStart() == Point2d(0, 0) && a.GetCenter() == Point2d(0, 0) && a.GetEnd() == Point2d(0, 0));

         a.SetStart(Point2d(10, 0));
         a.SetCenter(Point2d(0, 0));
         a.SetEnd(Point2d(0, 10));
         const WBFL::Geometry::Arc& ca = a;
         Assert::IsTrue(ca.GetStart() == Point2d(10, 0) && ca.GetCenter() == Point2d(0, 0) && ca.GetEnd() == Point2d(0, 10));

         // the non-const accessors give the points themselves
         a.GetStart().Move(0, -10);
         a.GetCenter().Offset(0, 0);
         a.GetEnd().Move(-10, 0);
         Assert::IsTrue(IsEqual(a.GetCentralAngle(), 3 * PI_OVER_2)); // counter-clockwise from (0,-10) to (-10,0)
      }

      TEST_METHOD(LengthAndDistance)
      {
         auto [a1, a2] = GetTestArcs();
         Assert::IsTrue(IsEqual(a1.GetRadius(), 10.0));
         Assert::IsFalse(a1.IsPointOnArc(Point2d(1, 1))); // not on the circle
         Assert::IsTrue(IsEqual(a1.GetLength(), 5 * M_PI));
         Assert::IsTrue(IsEqual(a1.Distance(Point2d(7, 7)), 2.5 * M_PI));

         // longer than half a circle (used to be measured the short way round: 5*PI)
         a1.Reverse();
         Assert::IsTrue(IsEqual(a1.GetLength(), 15 * M_PI));
         Assert::IsTrue(IsEqual(a1.Distance(Point2d(0, -20)), 10 * M_PI)); // projected onto the arc: half way round from (0,10)

         Assert::IsTrue(IsEqual(a2.GetLength(), a2.GetCentralAngle() * a2.GetRadius()));
      }

      TEST_METHOD(Equality)
      {
         auto [a1, a2] = GetTestArcs();
         auto copy = a1;
         Assert::IsTrue(a1 == copy);
         Assert::IsFalse(a1 != copy);
         Assert::IsTrue(a1 != a2);

         // same center and radius, different ends (were equal)
         copy.Reverse();
         Assert::IsTrue(a1 != copy);
      }

      TEST_METHOD(Assignment)
      {
         WBFL::Geometry::Arc arc(Point2d(10, 0), Point2d(0, 0), Point2d(0, 10));
         WBFL::Geometry::Arc assigned;
         assigned = arc;
         Assert::IsTrue(assigned == arc);
         Assert::IsTrue(IsEqual(assigned.GetLength(), 10 * PI_OVER_2));
      }
	};
}
