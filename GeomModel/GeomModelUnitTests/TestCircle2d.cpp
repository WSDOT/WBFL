#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestCircle2d)
	{
	public:
		
		TEST_METHOD(ThreePointConstruction)
		{
			// valid 3 point circle
			Circle2d c3p(Point2d(0, 0), Point2d(10, 0), Point2d(5, 5));
			Assert::IsTrue(c3p.GetCenter() == Point2d(5, 0));
			Assert::AreEqual(c3p.GetRadius(),5.0);

			// invalid 3 point circle
			Assert::ExpectException<WBFL::Geometry::XGeometry>([]() {Circle2d c3pi(Point2d(0, 0), Point2d(0, 0), Point2d(0, 0)); });
		}

		TEST_METHOD(TwoPointConstruction)
		{
			Circle2d c2p(Point2d(0, 0), Point2d(10, 0));
			Assert::IsTrue(c2p.GetCenter() == Point2d(5, 0));
			Assert::IsTrue(IsEqual(c2p.GetRadius(), 5.0));
			Assert::IsTrue(c2p.IsPointOnPerimeter(Point2d(5, -5)));
		}

      TEST_METHOD(Operations)
      {
         // collinear points: a zero radius circle at the middle point (as documented)
         Circle2d line(Point2d(0, 0), Point2d(1, 1), Point2d(2, 2));
         Assert::IsTrue(line.GetCenter() == Point2d(1, 1) && line.GetRadius() == 0);

         WBFL::Geometry::Arc arc(Point2d(10, 0), Point2d(0, 0), Point2d(0, 10));
         Circle2d c(arc);
         Assert::IsTrue(c == Circle2d(Point2d(0, 0), 10));
         Assert::IsTrue(c != Circle2d(Point2d(0, 0), 11));
         c.SetRadius(5);
         c.SetCenter(Point2d(1, 2));
         Assert::IsTrue(c.GetRadius() == 5 && c.GetCenter() == Point2d(1, 2));
         c.GetCenter().Move(3, 4);
         Assert::IsTrue(c.GetCenter() == Point2d(3, 4));
         Assert::IsTrue(IsEqual(c.GetPerimeter(), 10 * M_PI));
         Assert::ExpectException<WBFL::System::XProgrammingError>([&c]() { c.SetRadius(-1); });
      }

      TEST_METHOD(DefaultCopyAndAssign)
      {
         Circle2d circle;
         Assert::IsTrue(circle.GetCenter() == Point2d(0, 0));
         Assert::IsTrue(IsZero(circle.GetRadius()));

         circle.SetCenter(Point2d(1, 2));
         circle.SetRadius(3);
         Circle2d copy(circle);
         Circle2d assigned;
         assigned = circle;
         circle.SetRadius(10);
         Assert::IsTrue(copy == Circle2d(Point2d(1, 2), 3));
         Assert::IsTrue(assigned == copy);
      }
	};
}
