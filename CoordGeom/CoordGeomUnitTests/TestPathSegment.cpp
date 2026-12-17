#include "pch.h"
#include "CppUnitTest.h"


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestPathSegment)
	{
	public:
		
		TEST_METHOD(Test)
		{
         auto segment = PathSegment::Create(0.0, 0.0, 10.0, 10.0);

         Assert::IsTrue(IsEqual(segment->GetLength(), sqrt(200)));

         // LocatePoint
         auto point = segment->LocatePoint(5.0, OffsetType::AlongDirection, 5.0, 0.0);
         Assert::IsTrue(point == WBFL::Geometry::Point2d(5 * sin(M_PI / 4) + 5, 5 * cos(M_PI / 4)));

         point = segment->LocatePoint(5.0, OffsetType::AlongDirection, 5.0, M_PI / 4);
         Assert::IsTrue(point == WBFL::Geometry::Point2d(10 * sin(M_PI / 4), 10 * cos(M_PI / 4)));

         auto offset_path = segment->CreateOffsetPath(10);
         Assert::IsTrue(offset_path.front()->GetStartPoint() == WBFL::Geometry::Point2d(7.071067812, -7.071067812));
         Assert::IsTrue(offset_path.front()->GetEndPoint() == WBFL::Geometry::Point2d(17.071067812, 10 - 7.071067812));
         Assert::IsTrue(offset_path.front()->GetStartTangent() == WBFL::Geometry::Line2d(offset_path.front()->GetStartPoint(), WBFL::Geometry::Vector2d(1.0, M_PI / 4)));
         Assert::IsTrue(offset_path.front()->GetEndTangent() == WBFL::Geometry::Line2d(offset_path.front()->GetEndPoint(), WBFL::Geometry::Vector2d(1.0, M_PI / 4)));
         Assert::IsTrue(offset_path.front()->GetStartTangent() == offset_path.front()->GetEndTangent());

         offset_path = segment->CreateOffsetPath(-10);
         Assert::IsTrue(offset_path.front()->GetStartPoint() == WBFL::Geometry::Point2d(-7.071067812, 7.071067812));
         Assert::IsTrue(offset_path.front()->GetEndPoint() == WBFL::Geometry::Point2d(10 - 7.071067812, 17.071067812));
      }

      TEST_METHOD(MoveCopyAndIntersect)
      {
         using namespace WBFL::Geometry;
         auto segment = PathSegment::Create(10, 0, 110, 0);
         auto copy = PathSegment::Create(*segment);
         Assert::IsTrue(segment->PointOnCurve(25) == Point2d(35, 0)); // measured from the start
         Assert::IsTrue(segment->PointOnCurve(-10) == Point2d(0, 0));

         segment->Move(5, Direction(M_PI / 2));
         Assert::IsTrue(segment->GetStartPoint() == Point2d(10, 5));
         segment->Offset(1, 2);
         Assert::IsTrue(segment->GetEndPoint() == Point2d(111, 7));
         segment->Offset(7.0); // to the right
         Assert::IsTrue(segment->GetEndPoint() == Point2d(111, 0));
         PathElement& element = *segment;
         element.Offset(Size2d(-1, 3));
         Assert::IsTrue(segment->GetEndPoint() == Point2d(110, 3));
         Assert::IsTrue(copy->GetStartPoint() == Point2d(10, 0));
         Assert::IsNull(std::const_pointer_cast<const PathSegment>(segment)->GetPath().get());

         auto points = copy->Intersect(Line2d(Point2d(50, -10), Point2d(50, 10)), false, false);
         Assert::AreEqual((size_t)1, points.size());
         Assert::IsTrue(points.front() == Point2d(50, 0));
         Assert::IsTrue(copy->Intersect(Line2d(Point2d(0, -10), Point2d(0, 10)), false, false).empty());

         // an offset normal to the path is adjusted to be along the direction
         Assert::IsTrue(copy->LocatePoint(0, OffsetType::Normal, 10, Direction(-M_PI / 2)) == Point2d(10, -10));
      }
	};
}
