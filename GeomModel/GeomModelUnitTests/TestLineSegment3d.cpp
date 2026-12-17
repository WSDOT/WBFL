#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestLineSegment3d)
	{
	public:

      TEST_METHOD(Test)
      {
         //
         // Test Length property
         //
         LineSegment3d seg(10, 10, 10, 20, 20, 20);
         Float64 length = seg.Length();
         Assert::IsTrue(IsEqual(length, 17.320508));

         //
         // Test Offset method
         //
         seg.Offset(-10, -10, 0);
         Assert::IsTrue(IsEqual(seg.GetStartPoint().X(), 0.0));
         Assert::IsTrue(IsEqual(seg.GetStartPoint().Y(), 0.0));
         Assert::IsTrue(IsEqual(seg.GetStartPoint().Z(), 10.0));
         Assert::IsTrue(IsEqual(seg.GetEndPoint().X(), 10.0));
         Assert::IsTrue(IsEqual(seg.GetEndPoint().Y(), 10.0));
         Assert::IsTrue(IsEqual(seg.GetEndPoint().Z(), 20.0));

         seg.ThroughPoints(Point3d(10, 10, 10), Point3d(20, 20, 20));

         auto midpoint = seg.GetMidPoint();
         Assert::IsTrue(IsEqual(midpoint.X(), 15.0));
         Assert::IsTrue(IsEqual(midpoint.Y(), 15.0));
         Assert::IsTrue(IsEqual(midpoint.Z(), 15.0));
      }

      TEST_METHOD(ConstructAndModify)
      {
         LineSegment3d ls(Point3d(1, 1, 1), Size3d(2, 4, 6));
         Assert::IsTrue(ls.GetStartPoint() == Point3d(1, 1, 1) && ls.GetEndPoint() == Point3d(3, 5, 7));
         Assert::IsTrue(ls == LineSegment3d(1, 1, 1, 3, 5, 7));
         Assert::IsTrue(ls != LineSegment3d(1, 1, 1, 3, 5, 8));

         ls.SetStartPoint(Point3d(0, 0, 0));
         ls.SetEndPoint(Point3d(10, 0, 0));
         Assert::IsTrue(ls.GetMidPoint() == Point3d(5, 0, 0));

         Assert::IsTrue(ls.OffsetBy(1, 2, 3) == LineSegment3d(1, 2, 3, 11, 2, 3));
         Assert::IsTrue(ls.OffsetBy(Size3d(1, 2, 3)) == LineSegment3d(1, 2, 3, 11, 2, 3));
         ls.Offset(Size3d(0, 0, 1));
         Assert::IsTrue(ls == LineSegment3d(0, 0, 1, 10, 0, 1));
      }

      TEST_METHOD(Divide)
      {
         LineSegment3d ls(0, 0, 0, 10, 20, 30);
         auto points = ls.Divide(2);
         Assert::AreEqual((size_t)3, points.size());
         Assert::IsTrue(points[0] == Point3d(0, 0, 0));
         Assert::IsTrue(points[1] == Point3d(5, 10, 15));
         Assert::IsTrue(points[2] == Point3d(10, 20, 30));
         Assert::ExpectException<WBFL::System::XProgrammingError>([&ls]() { ls.Divide(0); });
      }

      TEST_METHOD(DefaultAndAssign)
      {
         LineSegment3d assigned;
         Assert::IsTrue(assigned.GetStartPoint() == Point3d(0, 0, 0));
         Assert::IsTrue(assigned.GetEndPoint() == Point3d(0, 0, 0));

         LineSegment3d segment(1, 2, 3, 4, 5, 6);
         assigned = segment;
         segment.SetEndPoint(Point3d(0, 0, 0));
         Assert::IsTrue(assigned == LineSegment3d(1, 2, 3, 4, 5, 6)); // the copy has its own points
      }
	};
}
