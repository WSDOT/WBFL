#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;
using WBFL::System::ExpectThrow;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestModel)
	{
	public:
      TEST_METHOD(Measure)
      {
         // Distance
         Model model;
         model.StorePoint(1, 10.0, 10.0);
         model.StorePoint(2, 40.0, 20.0);
         model.StorePoint(3, 40.0, 0.0);

         try { model.MeasureDistance(1, 20); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::NotFound); }

         try { model.MeasureDistance(10, 2); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::NotFound); }

         Assert::IsTrue(IsEqual(model.MeasureDistance(1, 2), 31.62277660));
         Assert::IsTrue(IsEqual(model.MeasureDistance(1, 1), 0.0));

         // Angle
         model.ClearPoints();
         model.StorePoint(1, 10, 0);
         model.StorePoint(2, 0, 0);
         model.StorePoint(3, 0, 10);

         Assert::IsTrue(model.MeasureAngle(1, 2, 3) == Angle(PI_OVER_2));
         Assert::IsTrue(model.MeasureAngle(3, 2, 1) == Angle(3 * PI_OVER_2));

         // Direction
         model.ClearPoints();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 20, 20);
         Assert::IsTrue(model.MeasureDirection(1, 2) == Direction(Direction::NSDirection::North, 45, 0, 0, Direction::EWDirection::East));
         Assert::IsTrue(model.MeasureDirection(1, 1) == Direction(Direction::NSDirection::North, 90, 0, 0, Direction::EWDirection::East));

         // Area
         model.ClearPoints();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         model.StorePoint(3, 10, 10);
         model.StorePoint(4, 0, 10);
         std::vector<IDType> vID{ 1, 2, 3, 4 };
         Assert::IsTrue(IsEqual(model.MeasureArea(vID), 100.0));
         vID.pop_back(); // remove two points so there isn't enough to compute an area
         vID.pop_back();
         Assert::IsTrue(IsEqual(model.MeasureArea(vID), 0.0));
      }

      TEST_METHOD(Locate)
      {
         // Distance and Direction
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);

         Assert::IsTrue(model.LocateByDistanceAndDirection(3, 2, 10.0, PI_OVER_2, 0.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(10, 10));

         Assert::IsTrue(model.LocateByDistanceAndDirection(3, 2, 10.0, PI_OVER_2, 5.0) == false);
         Assert::IsTrue(model.LocateByDistanceAndDirection(4, 2, 10.0, PI_OVER_2, 5.0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(15, 10));

         Assert::IsTrue(model.LocateByDistanceAndDirection(5, 2, 10.0, PI_OVER_2, -5.0));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(5, 10));

         Direction direction(Direction::NSDirection::North, 45, 0, 0, Direction::EWDirection::West);
         Assert::IsTrue(model.LocateByDistanceAndDirection(6, 2, 10, direction, 0.0));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(2.92893218813, 7.07106781187));

         Assert::IsTrue(model.LocateByDistanceAndDirection(7, 2, 10, direction, 5.0));
         Assert::IsTrue(model.GetPoint(7) == WBFL::Geometry::Point2d(6.46446609407, 10.6066017178));

         Assert::IsTrue(model.LocateByDistanceAndDirection(8, 2, 10, direction, -5.0));
         Assert::IsTrue(model.GetPoint(8) == WBFL::Geometry::Point2d(-0.60660171781, 3.53553390593));

         Assert::IsTrue(model.LocateByDistanceAndDirection(9, 2, -10, direction, 0.0));
         Assert::IsTrue(model.GetPoint(9) == WBFL::Geometry::Point2d(17.07106781187, -7.07106781187));

         // Distance and Angle
         model.ClearPoints();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 0, 0);

         Assert::IsTrue(model.LocateByDistanceAndAngle(3, 1, 2, 10.0, M_PI, 0.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(-7.07106781187, -7.07106781187));

         Assert::IsTrue(model.LocateByDistanceAndAngle(4, 1, 2, 10.0, M_PI / 4, 0.0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(0, 10));

         Angle angle(225, 0, 0);
         Assert::IsTrue(model.LocateByDistanceAndAngle(5, 1, 2, 10.0, angle, -5.0));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(3.53553390594, -13.53553390594));

         Assert::IsTrue(model.LocateByDistanceAndAngle(6, 1, 2, -10.0, angle, -5.0));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(3.53553390594, 6.46446609406));

         // Distance and Deflection Angle
         model.ClearPoints();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 0, 0);

         Assert::IsTrue(model.LocateByDistanceAndDeflectionAngle(3, 1, 2, 10, M_PI, 0.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(7.07106781187, 7.07106781187));

         Assert::IsTrue(model.LocateByDistanceAndDeflectionAngle(4, 1, 2, 10, M_PI / 4, 0.0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(0, -10));

         Angle defAngle(45, 0, 0);
         Assert::IsTrue(model.LocateByDistanceAndDeflectionAngle(5, 1, 2, 10, defAngle, -5.0));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(3.53553390594, -13.53553390594));

         Assert::IsTrue(model.LocateByDistanceAndDeflectionAngle(6, 1, 2, -10, defAngle, -5.0));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(3.53553390594, 6.46446609406));

         // Point On Line
         model.ClearPoints();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 20, 20);

         Assert::IsTrue(model.LocatePointOnLine(3, 1, 2, 20, 0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(24.1421356237, 24.1421356237));

         Assert::IsTrue(model.LocatePointOnLine(4, 1, 2, -20, 0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(-4.1421356237, -4.1421356237));

         Assert::IsTrue(model.LocatePointOnLine(5, 1, 2, 10, 5));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(20.6066017178, 13.5355339059));

         Assert::IsTrue(model.LocatePointOnLine(6, 1, 2, 10, -5));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(13.5355339059, 20.6066017178));

         // ParallelLineSegment and ParallelLineByPoints
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 20, 20);
         model.StorePathSegment(1, 1, 2);

         Assert::IsTrue(model.LocateParallelLineSegment(2, 3, 4, 1, 5.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(3.53553390594, -3.53553390594));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(23.5355339059, 16.4644660941));
         Assert::IsTrue(model.CreatePathSegment(2)->GetStartPoint() == WBFL::Geometry::Point2d(3.53553390594, -3.53553390594));
         Assert::IsTrue(model.CreatePathSegment(2)->GetEndPoint() == WBFL::Geometry::Point2d(23.5355339059, 16.4644660941));

         Assert::IsTrue(model.LocateParallelLineSegment(3, 5, 6, 1, -5.0));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(-3.53553390594, 3.53553390594));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(16.4644660941, 23.5355339059));
         Assert::IsTrue(model.CreatePathSegment(3)->GetStartPoint() == WBFL::Geometry::Point2d(-3.53553390594, 3.53553390594));
         Assert::IsTrue(model.CreatePathSegment(3)->GetEndPoint() == WBFL::Geometry::Point2d(16.4644660941, 23.5355339059));


         Assert::IsTrue(model.LocateParallelLineByPoints(13, 14, 1, 2, 5.0));
         Assert::IsTrue(model.GetPoint(13) == WBFL::Geometry::Point2d(3.53553390594, -3.53553390594));
         Assert::IsTrue(model.GetPoint(14) == WBFL::Geometry::Point2d(23.5355339059, 16.4644660940));
      }

      TEST_METHOD(Intersect)
      {
         Model model;

         // IntersectBearings
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         Assert::IsTrue(model.IntersectBearings(3, 1, M_PI / 4, 0.0, 2, 3 * M_PI / 4, 0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(5, 5));

         Assert::IsTrue(model.IntersectBearings(4, 1, M_PI / 4, 5.0, 2, 3 * M_PI / 4, 5));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(12.0710678119, 5));

         Assert::IsTrue(model.IntersectBearings(5, 1, M_PI / 4, 0.0, 2, M_PI / 4, 0) == false);

         // IntersectBearingAndCircle
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 10);
         model.StorePoint(3, 15, 15);

         Assert::IsTrue(model.IntersectBearingAndCircle(4, 1, M_PI / 4, 0.0, 2, 5.0, 3));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(13.5355339059, 13.5355339059));

         Assert::IsTrue(model.IntersectBearingAndCircle(5, 1, M_PI / 4, 0.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(6.46446609406, 6.46446609406));

         Assert::IsTrue(model.IntersectBearingAndCircle(6, 1, PI_OVER_2, 5.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(5, 10));

         Assert::IsTrue(model.IntersectBearingAndCircle(7, 1, PI_OVER_2, 0.0, 2, 5.0, 1) == false);

         // IntersectCircles
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 10);
         model.StorePoint(3, 20, 20);
         model.StorePoint(4, 20, 0);
         model.StorePoint(5, 0, 20);

         Assert::IsTrue(model.IntersectCircles(6, 2, 10.0, 3, 10.0, 4));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(20, 10));

         Assert::IsTrue(model.IntersectCircles(7, 2, 20.0, 6, 10.0, 4));
         Assert::IsTrue(model.GetPoint(7) == WBFL::Geometry::Point2d(30, 10));

         Assert::IsTrue(model.IntersectCircles(8, 2, 20.0, 6, 20.0, 5));
         Assert::IsTrue(model.GetPoint(8) == WBFL::Geometry::Point2d(15, 29.3649167));

         Assert::IsTrue(model.IntersectCircles(9, 2, 2.0, 3, 2.0, 4) == false);

         // IntersectLineByPointsAndCircle
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 10);
         model.StorePoint(3, 15, 15);
         model.StorePoint(10, 0, 20);

         Assert::IsTrue(model.IntersectLineByPointsAndCircle(4, 1, 3, 0.0, 2, 5.0, 3));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(13.5355339059, 13.5355339059));

         Assert::IsTrue(model.IntersectLineByPointsAndCircle(5, 1, 3, 0.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(6.46446609406, 6.46446609406));

         Assert::IsTrue(model.IntersectLineByPointsAndCircle(6, 1, 10, 5.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(5, 10));

         Assert::IsTrue(model.IntersectLineByPointsAndCircle(7, 1, 10, 0.0, 2, 5.0, 1) == false);

         // IntersectLinesByPoints
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         model.StorePoint(30, 10, 10);
         model.StorePoint(40, 0, 10);

         Assert::IsTrue(model.IntersectLinesByPoints(3, 1, 30, 0.0, 2, 40, 0.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(5, 5));

         Assert::IsTrue(model.IntersectLinesByPoints(4, 1, 30, 5.0, 2, 40, 5.0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(12.0710678119, 5));

         Assert::IsTrue(model.IntersectLinesByPoints(5, 1, 2, 0.0, 30, 40, 0.0) == false);

         // IntersectPathSegments
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         model.StorePoint(30, 10, 10);
         model.StorePoint(40, 0, 10);
         model.StorePathSegment(1, 1, 30);
         model.StorePathSegment(2, 2, 40);

         Assert::IsTrue(model.IntersectPathSegments(3, 1, 0.0, 2, 0.0));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(5, 5));

         Assert::IsTrue(model.IntersectPathSegments(4, 1, 5.0, 2, 5.0));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(12.0710678119, 5));

         // make lines parallel
         auto p30 = model.GetPoint(30);// ->Move(0, 10);
         auto p40 = model.GetPoint(40);// ->Move(10, 10);
         p30.Move(0, 10);
         p40.Move(10, 10);
         model.ReplacePoint(30, p30);
         model.ReplacePoint(40, p40);
         Assert::IsTrue(model.IntersectPathSegments(5, 1, 0.0, 2, 0.0) == false);

         // IntersectLineSegmentAndCircle
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 10);
         model.StorePoint(3, 15, 15);
         model.StorePoint(10, 0, 20);
         model.StorePathSegment(1, 1, 3);
         model.StorePathSegment(2, 1, 10);

         Assert::IsTrue(model.IntersectPathSegmentAndCircle(4, 1, 0.0, 2, 5.0, 3));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(13.5355339059, 13.5355339059));

         Assert::IsTrue(model.IntersectPathSegmentAndCircle(5, 1, 0.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(6.46446609406, 6.46446609406));

         Assert::IsTrue(model.IntersectPathSegmentAndCircle(6, 2, 5.0, 2, 5.0, 1));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(5, 10));

         Assert::IsTrue(model.IntersectPathSegmentAndCircle(7, 2, 0.0, 2, 5.0, 1) == false);
      }

      TEST_METHOD(Project)
      {
         Model model;

         model.StorePoint(1, 0, 1000);
         model.StorePoint(2, 700, 1000);
         model.StorePoint(3, 1000, 700);

         // ProjectPointOnCompoundCurve
         model.StoreCompoundCurve(1, 1, 2, 3, 500, 100, TransitionCurveType::Clothoid, 200, TransitionCurveType::Clothoid);
         Assert::IsTrue(model.ProjectPointOnCompoundCurve(5, 2, 1));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(683.12870529355951, 959.95042556846295));

         // ProjectPointOnLineByPoints
         model.Clear();
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 5, 5);
         model.StorePoint(3, 6, 12);
         model.StorePoint(4, 12, 6);

         Assert::IsTrue(model.ProjectPointOnLineByPoints(5, 3, 1, 2, 0.0));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(9, 9));

         Assert::IsTrue(model.ProjectPointOnLineByPoints(6, 4, 1, 2, 0.0));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(9, 9));

         Assert::IsTrue(model.ProjectPointOnLineByPoints(7, 3, 1, 2, 4.24264068712));
         Assert::IsTrue(model.GetPoint(7) == WBFL::Geometry::Point2d(12, 6));

         Assert::IsTrue(model.ProjectPointOnLineByPoints(8, 4, 1, 2, -4.24264068712));
         Assert::IsTrue(model.GetPoint(8) == WBFL::Geometry::Point2d(6, 12));

         // ProjectPointOnPathSegment
         model.StorePathSegment(1, 1, 2);
         Assert::IsTrue(model.ProjectPointOnPathSegment(9, 3, 1, 0.0));
         Assert::IsTrue(model.GetPoint(9) == WBFL::Geometry::Point2d(9, 9));
      }

      TEST_METHOD(Divide)
      {
         Model model;

         // Test DivideArc
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         model.StorePoint(3, -10, 0);
         Assert::IsTrue(model.DivideArc(4, 1, 2, 1, 3, -1) == false);
         Assert::IsTrue(model.DivideArc(4, 1, 2, 1, 3, 0) == false);
         Assert::IsTrue(model.DivideArc(4, 1, 2, 1, 3, 1) == false);
         Assert::ExpectException<XCoordGeom>([&model]() {model.DivideArc(4, 1, -2, 1, 3, 4); });
         Assert::ExpectException<XCoordGeom>([&model]() {model.DivideArc(4, 1, 2, -1, 3, 4); });
         Assert::ExpectException<XCoordGeom>([&model]() {model.DivideArc(4, 1, 2, 1, -3, 4); });
         Assert::IsTrue(model.DivideArc(1, 1, 2, 1, 3, 4) == false);
         Assert::IsTrue(model.DivideArc(4, 0, 2, 1, 3, 4) == false);
         Assert::IsTrue(model.DivideArc(4, 1, 1, 1, 3, 4) == false);
         Assert::IsTrue(model.DivideArc(4, 1, 2, 1, 1, 4) == false);
         Assert::IsTrue(model.DivideArc(4, 1, 2, 1, 3, 4) == true);
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(7.07106781187, 7.07106781187));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(0, 10));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(-7.07106781187, 7.07106781187));

         // Test DivideBetweenPoints
         model.Clear();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 110, 110);
         Assert::IsTrue(model.DivideBetweenPoints(3, 1, 1, 2, 10));
         for (IDType i = 3; i <= 11; i++)
         {
            Assert::IsTrue(model.GetPoint(i) == WBFL::Geometry::Point2d((Float64)(i - 1) * 10, (Float64)(i - 1) * 10));
            i++;
         }

         // Test DivideLineSegment
         model.Clear();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 110, 110);
         model.StorePathSegment(1, 1, 2);

         Assert::IsTrue(model.DivideLineSegment(3, 1, 1, -1) == false);
         Assert::IsTrue(model.DivideLineSegment(3, 1, 1, 0) == false);
         Assert::IsTrue(model.DivideLineSegment(3, 1, 1, 1) == false);
         Assert::IsTrue(model.DivideLineSegment(3, 0, 1, 10) == false);
         Assert::ExpectException<XCoordGeom>([&model]() {model.DivideLineSegment(3, 1, -1, 10); });
         Assert::IsTrue(model.DivideLineSegment(1, 1, 1, 10) == false);

         Assert::IsTrue(model.DivideLineSegment(3, 1, 1, 10) == true);
         for (IDType i = 3; i <= 11; i++)
         {
            Assert::IsTrue(model.GetPoint(i) == WBFL::Geometry::Point2d((Float64)(i - 1) * 10, (Float64)(i - 1) * 10));
            i++;
         }

         // Test CompoundCurve
         model.StorePoint(101, 0, 1000);
         model.StorePoint(102, 700, 1000);
         model.StorePoint(103, 1000, 700);

         model.StoreCompoundCurve(1, 101, 102, 103, 500, 100, TransitionCurveType::Clothoid, 200, TransitionCurveType::Clothoid);

         Assert::IsTrue(model.DivideCompoundCurve(150, 1, 1, -1) == false);
         Assert::IsTrue(model.DivideCompoundCurve(150, 0, 1, 5) == false);
         Assert::ExpectException<XCoordGeom>([&model]() {model.DivideCompoundCurve(150, 1, -1, 5); });
         Assert::IsTrue(model.DivideCompoundCurve(99, 1, 1, 5) == false);
         Assert::IsTrue(model.DivideCompoundCurve(150, 1, 1, 10) == true);

         Assert::IsTrue(model.GetPoint(150) == WBFL::Geometry::Point2d(493.30080, 999.46724));
         Assert::IsTrue(model.GetPoint(151) == WBFL::Geometry::Point2d(547.42511, 995.74397));
         Assert::IsTrue(model.GetPoint(152) == WBFL::Geometry::Point2d(600.87402, 986.49482));
         Assert::IsTrue(model.GetPoint(153) == WBFL::Geometry::Point2d(653.00647, 971.51016));
         Assert::IsTrue(model.GetPoint(154) == WBFL::Geometry::Point2d(703.20889, 950.96633));
         Assert::IsTrue(model.GetPoint(155) == WBFL::Geometry::Point2d(750.89045, 925.10512));
         Assert::IsTrue(model.GetPoint(156) == WBFL::Geometry::Point2d(795.54108, 894.29971));
         Assert::IsTrue(model.GetPoint(157) == WBFL::Geometry::Point2d(837.31329, 859.67354));
         Assert::IsTrue(model.GetPoint(158) == WBFL::Geometry::Point2d(876.98033, 822.64293));

         // Divide Path
         auto curve = model.CreateCompoundCurve(1);
         model.StorePoint(200, curve->GetTS());
         model.StorePoint(201, curve->GetST());

         std::vector<std::pair<Model::PathElementType, IDType>> vPathElements;
         vPathElements.emplace_back(Model::PathElementType::Point, 101);
         vPathElements.emplace_back(Model::PathElementType::Point, 200);
         vPathElements.emplace_back(Model::PathElementType::CompoundCurve, 1);
         vPathElements.emplace_back(Model::PathElementType::Point, 201);
         vPathElements.emplace_back(Model::PathElementType::Point, 103);
         model.StorePath(1, vPathElements);
         model.DividePath(350, 1, 1, 10, 0.0, -1.0);
         Assert::IsTrue(model.GetPoint(350) == WBFL::Geometry::Point2d(110.11756, 1000.00000));
         Assert::IsTrue(model.GetPoint(351) == WBFL::Geometry::Point2d(220.23513, 1000.00000));
         Assert::IsTrue(model.GetPoint(352) == WBFL::Geometry::Point2d(330.35269, 1000.00000));
         Assert::IsTrue(model.GetPoint(353) == WBFL::Geometry::Point2d(440.47026, 999.99999));
         Assert::IsTrue(model.GetPoint(354) == WBFL::Geometry::Point2d(550.41581, 995.38307));
         Assert::IsTrue(model.GetPoint(355) == WBFL::Geometry::Point2d(657.33575, 969.98482));
         Assert::IsTrue(model.GetPoint(356) == WBFL::Geometry::Point2d(756.12468, 921.84240));
         Assert::IsTrue(model.GetPoint(357) == WBFL::Geometry::Point2d(843.08205, 854.50477));
         Assert::IsTrue(model.GetPoint(358) == WBFL::Geometry::Point2d(922.13512, 777.86488));
      }

      TEST_METHOD(Tangent)
      {
         Model model;

         // Test ExternalTangent
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 40, 10);

         // Test some error cases
         Assert::IsTrue(model.ExternalTangents(3, 1, -20.0, 4, 2, 5.0, TangentSign::CW) == false); // COGO_E_RADIUS
         Assert::IsTrue(model.ExternalTangents(3, 1, 20.0, 4, 2, -5.0, TangentSign::CW) == false); // COGO_E_RADIUS
         Assert::ExpectException<XCoordGeom>([&model]() {model.ExternalTangents(3, 10, 20.0, 4, 2, 5.0, TangentSign::CW); }); // COGO_E_POINTNOTFOUND
         Assert::ExpectException<XCoordGeom>([&model]() {model.ExternalTangents(3, 1, 20.0, 4, 20, 5.0, TangentSign::CW); }); // COGO_E_POINTNOTFOUND
         Assert::IsTrue(model.ExternalTangents(1, 1, 20.0, 4, 2, 5.0, TangentSign::CW) == false); // COGO_E_POINTALREADYDEFINED
         Assert::IsTrue(model.ExternalTangents(3, 1, 20.0, 2, 2, 5.0, TangentSign::CW) == false); // COGO_E_POINTALREADYDEFINED
         Assert::IsTrue(model.ExternalTangents(3, 1, 20.0, 4, 1, 5.0, TangentSign::CW) == false); // COGO_E_COINCIDENTPOINTS

         // define the big circle first
         Assert::IsTrue(model.ExternalTangents(3, 1, 20.0, 4, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(20, 27.3205));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(42.5, 14.33013));

         Assert::IsTrue(model.ExternalTangents(5, 1, 20.0, 6, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(20.0, -7.3205));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(42.5, 5.66987));

         // define the small circle first
         Assert::IsTrue(model.ExternalTangents(7, 2, 5.0, 8, 1, 20.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(7) == WBFL::Geometry::Point2d(42.5, 14.33013));
         Assert::IsTrue(model.GetPoint(8) == WBFL::Geometry::Point2d(20, 27.3205));

         Assert::IsTrue(model.ExternalTangents(9, 2, 5.0, 10, 1, 20.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(9) == WBFL::Geometry::Point2d(42.5, 5.66987));
         Assert::IsTrue(model.GetPoint(10) == WBFL::Geometry::Point2d(20.0, -7.3205));

         // rotate both circles 180deg around (0,0)
         // (make x = -x)
         auto p1 = model.GetPoint(1);
         auto p2 = model.GetPoint(2);
         p1.Move(-10, 10);
         p2.Move(-40, 10);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);


         // big circle first
         Assert::IsTrue(model.ExternalTangents(11, 1, 20.0, 12, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(11) == WBFL::Geometry::Point2d(-20.0, -7.3205));
         Assert::IsTrue(model.GetPoint(12) == WBFL::Geometry::Point2d(-42.5, 5.66987));

         Assert::IsTrue(model.ExternalTangents(13, 1, 20.0, 14, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(13) == WBFL::Geometry::Point2d(-20.0, 27.3205));
         Assert::IsTrue(model.GetPoint(14) == WBFL::Geometry::Point2d(-42.5, 14.33013));

         // small circle first
         Assert::IsTrue(model.ExternalTangents(15, 2, 5.0, 16, 1, 20.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(15) == WBFL::Geometry::Point2d(-42.5, 5.66987));
         Assert::IsTrue(model.GetPoint(16) == WBFL::Geometry::Point2d(-20.0, -7.3205));

         Assert::IsTrue(model.ExternalTangents(17, 2, 5.0, 18, 1, 20.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(17) == WBFL::Geometry::Point2d(-42.5, 14.33013));
         Assert::IsTrue(model.GetPoint(18) == WBFL::Geometry::Point2d(-20.0, 27.3205));

         // rotate both (original) circles 90deg around (0,0)
         // (make Y = x, X = -Y)
         p1 = model.GetPoint(1);
         p2 = model.GetPoint(2);
         p1.Move(-10, 10);
         p2.Move(-10, 40);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);

         // big circle first
         Assert::IsTrue(model.ExternalTangents(19, 1, 20.0, 20, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(19) == WBFL::Geometry::Point2d(-27.3205, 20.0));
         Assert::IsTrue(model.GetPoint(20) == WBFL::Geometry::Point2d(-14.33013, 42.5));

         Assert::IsTrue(model.ExternalTangents(21, 1, 20.0, 22, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(21) == WBFL::Geometry::Point2d(7.3205, 20.0));
         Assert::IsTrue(model.GetPoint(22) == WBFL::Geometry::Point2d(-5.66987, 42.5));

         // small circle first
         Assert::IsTrue(model.ExternalTangents(23, 2, 5.0, 24, 1, 20.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(23) == WBFL::Geometry::Point2d(-14.33013, 42.5));
         Assert::IsTrue(model.GetPoint(24) == WBFL::Geometry::Point2d(-27.3205, 20.0));

         Assert::IsTrue(model.ExternalTangents(25, 2, 5.0, 26, 1, 20.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(25) == WBFL::Geometry::Point2d(-5.66987, 42.5));
         Assert::IsTrue(model.GetPoint(26) == WBFL::Geometry::Point2d(7.3205, 20.0));

         /////////////////////////////////////////////////////////////////////////////////////////

         // Quadrants   ^
         //             |
         //       2     |     1
         //             |
         //   ----------+----------->
         //             |
         //       3     |     4
         //             |

         // 2 Equal radius circles, one centered at the origin, one at 45deg in quadrant 1
         p1 = model.GetPoint(1);
         p2 = model.GetPoint(2);
         p1.Move(0, 0);
         p2.Move(10, 10);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);
         Assert::IsTrue(model.ExternalTangents(27, 1, 5.0, 28, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(27) == WBFL::Geometry::Point2d(-3.53553, 3.53553));
         Assert::IsTrue(model.GetPoint(28) == WBFL::Geometry::Point2d(6.46447, 13.53553));

         Assert::IsTrue(model.ExternalTangents(29, 1, 5.0, 30, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(29) == WBFL::Geometry::Point2d(3.53553, -3.53553));
         Assert::IsTrue(model.GetPoint(30) == WBFL::Geometry::Point2d(13.53553, 6.46447));

         // 2 Equal radius circles, one centered at the origin, one at 45deg in quadrant 2
         p1 = model.GetPoint(1);
         p2 = model.GetPoint(2);
         p1.Move(0, 0);
         p2.Move(-10, 10);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);

         Assert::IsTrue(model.ExternalTangents(31, 1, 5.0, 32, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(31) == WBFL::Geometry::Point2d(-3.53553, -3.53553));
         Assert::IsTrue(model.GetPoint(32) == WBFL::Geometry::Point2d(-13.53553, 6.46447));

         Assert::IsTrue(model.ExternalTangents(33, 1, 5.0, 34, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(33) == WBFL::Geometry::Point2d(3.53553, 3.53553));
         Assert::IsTrue(model.GetPoint(34) == WBFL::Geometry::Point2d(-6.46447, 13.53553));

         // 2 Equal radius circles, one centered at the origin, one at 45deg in quadrant 3
         p1 = model.GetPoint(1);
         p2 = model.GetPoint(2);
         p1.Move(0, 0);
         p2.Move(-10, -10);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);

         Assert::IsTrue(model.ExternalTangents(35, 1, 5.0, 36, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(35) == WBFL::Geometry::Point2d(3.53553, -3.53553));
         Assert::IsTrue(model.GetPoint(36) == WBFL::Geometry::Point2d(-6.46447, -13.53553));

         Assert::IsTrue(model.ExternalTangents(37, 1, 5.0, 38, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(37) == WBFL::Geometry::Point2d(-3.53553, 3.53553));
         Assert::IsTrue(model.GetPoint(38) == WBFL::Geometry::Point2d(-13.53553, -6.46447));

         // 2 Equal radius circles, one centered at the origin, one at 45deg in quadrant 4
         p1 = model.GetPoint(1);
         p2 = model.GetPoint(2);
         p1.Move(0, 0);
         p2.Move(10, -10);
         model.ReplacePoint(1, p1);
         model.ReplacePoint(2, p2);

         Assert::IsTrue(model.ExternalTangents(39, 1, 5.0, 40, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(39) == WBFL::Geometry::Point2d(3.53553, 3.53553));
         Assert::IsTrue(model.GetPoint(40) == WBFL::Geometry::Point2d(13.53553, -6.46447));

         Assert::IsTrue(model.ExternalTangents(41, 1, 5.0, 42, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(41) == WBFL::Geometry::Point2d(-3.53553, -3.53553));
         Assert::IsTrue(model.GetPoint(42) == WBFL::Geometry::Point2d(6.46447, -13.53553));

         // Test CrossingTangent
         model.Clear();

         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 40, 10);

         Assert::IsTrue(model.CrossingTangents(3, 1, -20.0, 4, 2, 5.0, TangentSign::CW) == false);
         Assert::IsTrue(model.CrossingTangents(3, 1, 20.0, 4, 2, -5.0, TangentSign::CW) == false);
         Assert::ExpectException<XCoordGeom>([&model]() {model.CrossingTangents(3, 10, 20.0, 4, 2, 5.0, TangentSign::CW); });
         Assert::ExpectException<XCoordGeom>([&model]() {model.CrossingTangents(3, 1, 20.0, 4, 20, 5.0, TangentSign::CW); });
         Assert::IsTrue(model.CrossingTangents(1, 1, 20.0, 4, 2, 5.0, TangentSign::CW) == false);
         Assert::IsTrue(model.CrossingTangents(3, 1, 20.0, 2, 2, 5.0, TangentSign::CW) == false);
         Assert::IsTrue(model.CrossingTangents(3, 1, 20.0, 4, 1, 5.0, TangentSign::CW) == false);

         // define the big circle first
         Assert::IsTrue(model.CrossingTangents(3, 1, 20.0, 4, 2, 5.0, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(3) == WBFL::Geometry::Point2d(26.66666, -1.05541));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(35.83333, 12.76385));

         Assert::IsTrue(model.CrossingTangents(5, 1, 20.0, 6, 2, 5.0, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(26.66666, 21.055415));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(35.83333, 7.23615));

         // Test Point
         Float64 radius = 20;

         model.Clear();
         model.StorePoint(1, 10, 10);
         model.StorePoint(2, 10 + radius * sqrt(2.), 10);
         model.StorePoint(3, 10 + radius, 10 + radius);
         model.StorePoint(999, 5, 5);

         Assert::IsTrue(model.TangentPoint(4, 1, -20.0, 2, TangentSign::CW) == false);
         Assert::ExpectException<XCoordGeom>([&model]() {model.TangentPoint(4, 10, 20.0, 2, TangentSign::CW); });
         Assert::ExpectException<XCoordGeom>([&model]() {model.TangentPoint(4, 1, 20.0, 4, TangentSign::CW); });
         Assert::IsTrue(model.TangentPoint(1, 1, 20.0, 2, TangentSign::CW) == false);
         Assert::IsTrue(model.TangentPoint(4, 1, 20.0, 1, TangentSign::CW) == false);
         Assert::IsTrue(model.TangentPoint(4, 1, 20.0, 999, TangentSign::CW) == false);

         Assert::IsTrue(model.TangentPoint(4, 1, radius, 2, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(4) == WBFL::Geometry::Point2d(24.14214, -4.14214));

         Assert::IsTrue(model.TangentPoint(5, 1, radius, 2, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(5) == WBFL::Geometry::Point2d(24.14214, 24.14214));

         Assert::IsTrue(model.TangentPoint(6, 1, radius, 3, TangentSign::CCW));
         Assert::IsTrue(model.GetPoint(6) == WBFL::Geometry::Point2d(30, 10));

         Assert::IsTrue(model.TangentPoint(7, 1, radius, 3, TangentSign::CW));
         Assert::IsTrue(model.GetPoint(7) == WBFL::Geometry::Point2d(10, 30));
      }

      TEST_METHOD(UnknownIDs)
      {
         // an unknown ID is a mistake in the user's data, so it's an XCoordGeom that names the ID
         const Model model;
         auto not_found = [](auto fn)
         {
            auto e = ExpectThrow<XCoordGeom>(fn);
            Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::NotFound);
            Assert::IsNotNull(e.FindContextValue(_T("id")));
            Assert::AreEqual(std::_tstring(_T("99")), *e.FindContextValue(_T("id")));
         };
         not_found([&] {model.GetPoint(99); });
         not_found([&] {model.GetPathSegment(99); });
         not_found([&] {model.CreatePathSegment(99); });
         not_found([&] {model.GetCompoundCurve(99); });
         not_found([&] {model.CreateCompoundCurve(99); });
         not_found([&] {model.GetCircularCurve(99); });
         not_found([&] {model.CreateCircularCurve(99); });
         not_found([&] {model.GetTransitionCurve(99); });
         not_found([&] {model.CreateTransitionCurve(99); });
         not_found([&] {model.GetCubicSpline(99); });
         not_found([&] {model.CreateCubicSpline(99); });
         not_found([&] {model.GetAlignment(99); });
         not_found([&] {model.CreateAlignment(99); });
         not_found([&] {model.GetAlignmentReferenceStation(99); });
         not_found([&] {model.GetStationEquations(99); });
         not_found([&] {model.GetPath(99); });
         not_found([&] {model.CreatePath(99); });
         not_found([&] {model.GetProfilePoint(99); });
         not_found([&] {model.GetProfileSegment(99); });
         not_found([&] {model.CreateProfileSegment(99); });
         not_found([&] {model.GetVerticalCurve(99); });
         not_found([&] {model.CreateVerticalCurve(99); });
         not_found([&] {model.GetProfile(99); });
         not_found([&] {model.CreateProfile(99); });
         not_found([&] {model.GetSurface(99); });
         not_found([&] {model.CreateSurface(99); });
         not_found([&] {model.GetSurfaceTemplate(99, 0); });
         not_found([&] {model.GetSurfaceTemplateLocation(99, 0); });
         not_found([&] {model.GetSuperelevations(99); });
         not_found([&] {model.GetWidenings(99); });

         Model editable;
         not_found([&] {editable.ClearStationEquations(99); });
         not_found([&] {editable.AddSurfaceTemplate(99, 100.0); });
         not_found([&] {editable.UpdateSurfaceTemplateSegment(99, 0, 0, 1.0, 0.0, SurfaceTemplateSegment::SlopeType::Horizontal); });
         Assert::IsFalse(editable.ReplacePoint(99, 0, 0));
         Assert::IsFalse(editable.ReplaceProfilePoint(99, 0.0, 0));
         Assert::IsFalse(editable.RemovePoint(99));
         Assert::IsFalse(editable.RemovePathSegment(99));
         Assert::IsFalse(editable.RemoveCompoundCurve(99));
         Assert::IsFalse(editable.RemoveCircularCurve(99));
         Assert::IsFalse(editable.RemoveTransitionCurve(99));
         Assert::IsFalse(editable.RemoveCubicSpline(99));
         Assert::IsFalse(editable.RemoveAlignment(99));
         Assert::IsFalse(editable.RemoveAlignmentReferenceStation(99));
         Assert::IsFalse(editable.RemovePath(99));
         Assert::IsFalse(editable.RemoveProfilePoint(99));
         Assert::IsFalse(editable.RemoveProfileSegment(99));
         Assert::IsFalse(editable.RemoveVerticalCurve(99));
         Assert::IsFalse(editable.RemoveProfile(99));
         Assert::IsFalse(editable.RemoveSurface(99));
         Assert::IsFalse(editable.ClearSuperelevations(99));
         Assert::IsFalse(editable.ClearWidenings(99));
         Assert::IsFalse(editable.AppendElementToAlignment(99, Model::PathElementType::Point, 1));
         Assert::IsFalse(editable.AppendElementToPath(99, Model::PathElementType::Point, 1));
         Assert::IsFalse(editable.AppendElementToProfile(99, Model::ProfileElementType::Point, 1));
         Assert::IsFalse(editable.CopySurfaceTemplate(99, 0, 100.0));
         Assert::IsFalse(editable.MoveSurfaceTemplate(99, 0, 100.0));
         Assert::AreEqual((IndexType)0, editable.GetSurfaceTemplateCount(99));
      }

      TEST_METHOD(StoreReplaceRemovePoints)
      {
         Model model;
         std::vector<WBFL::Geometry::Point2d> points{ {1,1},{2,2},{3,3} };
         Assert::IsTrue(model.StorePoints(10, 5, points));
         Assert::AreEqual((size_t)3, model.GetPoints().size());
         Assert::IsTrue(model.GetPoint(20) == WBFL::Geometry::Point2d(3, 3));

         // all or nothing: 20 is in use, so 18 and 19 aren't kept
         Assert::IsFalse(model.StorePoints(18, 1, points));
         Assert::AreEqual((size_t)3, model.GetPoints().size());
         Assert::ExpectException<XCoordGeom>([&] {model.GetPoint(18); });

         Assert::IsFalse(model.StorePoint(10, 5, 5)); // in use
         Assert::IsTrue(model.ReplacePoint(10, 5, 5));
         Assert::IsTrue(model.GetPoint(10) == WBFL::Geometry::Point2d(5, 5));
         Assert::IsTrue(model.RemovePoint(10));
         Assert::AreEqual((size_t)2, model.GetPoints().size());
      }

      TEST_METHOD(PathElementDefinitions)
      {
         Model model;
         model.StorePoint(1, 0, 1000);
         model.StorePoint(2, 700, 1000);
         model.StorePoint(3, 1000, 700);

         Assert::IsTrue(model.StorePathSegment(1, 1, 2));
         Assert::IsFalse(model.StorePathSegment(1, 2, 3));
         Assert::IsTrue(model.GetPathSegment(1).endID == 2);
         Assert::AreEqual((size_t)1, model.GetPathSegments().size());

         const Model::CompoundCurveDefinition compound{ 1,2,3,500,100,TransitionCurveType::Clothoid,200,TransitionCurveType::Clothoid };
         Assert::IsTrue(model.StoreCompoundCurve(1, compound));
         Assert::IsFalse(model.StoreCompoundCurve(1, compound));
         Assert::AreEqual(200.0, model.GetCompoundCurve(1).exit_spiral_length);
         Assert::AreEqual((size_t)1, model.GetCompoundCurves().size());

         Assert::IsTrue(model.StoreCircularCurve(1, 1, 2, 3, 500));
         Assert::AreEqual(500.0, model.GetCircularCurve(1).radius);
         Assert::AreEqual((size_t)1, model.GetCircularCurves().size());
         Assert::AreEqual(500.0, model.CreateCircularCurve(1)->GetRadius());

         Assert::IsTrue(model.StoreTransitionCurve(1, 1, 0.0, 0.0, 500.0, 100.0));
         Assert::AreEqual(100.0, model.GetTransitionCurve(1).length);
         Assert::AreEqual((size_t)1, model.GetTransitionCurves().size());
         Assert::IsTrue(IsEqual(100.0, model.CreateTransitionCurve(1)->GetLength()));

         Assert::IsTrue(model.StoreCubicSpline(1, { 1,2,3 }));
         Assert::AreEqual((size_t)3, model.GetCubicSpline(1).size());
         Assert::AreEqual((size_t)1, model.GetCubicSplines().size());
         Assert::AreEqual((IndexType)3, model.CreateCubicSpline(1)->GetPointCount());

         Assert::IsTrue(model.RemovePathSegment(1));
         Assert::IsTrue(model.RemoveCompoundCurve(1));
         Assert::IsTrue(model.RemoveCircularCurve(1));
         Assert::IsTrue(model.RemoveTransitionCurve(1));
         Assert::IsTrue(model.RemoveCubicSpline(1));
      }

      TEST_METHOD(PathThroughPoints)
      {
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 0, 50);
         model.StorePoint(3, 50, 50);

         // one point: a line due east
         model.StorePath(1);
         model.AppendElementToPath(1, Model::PathElementType::Point, 1);
         Assert::IsTrue(IsEqual(100.0, model.CreatePath(1)->GetLength()));
         Assert::IsTrue(model.CreatePath(1)->GetBearing(0) == Direction(0.0));

         // two points: one segment, and the path goes on past its end in the same direction
         model.AppendElementToPath(1, Model::PathElementType::Point, 2);
         auto path = model.CreatePath(1);
         Assert::AreEqual((IndexType)1, path->GetPathElementCount());
         Assert::IsTrue(IsEqual(50.0, path->GetLength()));
         Assert::IsTrue(path->GetBearing(60) == Direction(PI_OVER_2));
         Assert::IsTrue(path->PointOnCurve(60) == WBFL::Geometry::Point2d(0, 60));

         // three points: a point outside the angle point projects onto the angle point
         model.AppendElementToPath(1, Model::PathElementType::Point, 3);
         path = model.CreatePath(1);
         Assert::IsTrue(IsEqual(100.0, path->GetLength()));
         auto [point, distance, bOnProjection] = path->ProjectPoint(WBFL::Geometry::Point2d(-10, 60));
         Assert::IsTrue(point == WBFL::Geometry::Point2d(0, 50));
         Assert::IsTrue(IsEqual(50.0, distance));
         Assert::IsFalse(bOnProjection);

         // the path is the start of another path
         Assert::IsTrue(model.StorePoint(4, -100, 0));
         model.StorePath(2, { {Model::PathElementType::Point,4},{Model::PathElementType::Path,1} });
         Assert::IsTrue(IsEqual(200.0, model.CreatePath(2)->GetLength()));
         Assert::AreEqual((size_t)2, model.GetPaths().size());
         Assert::AreEqual((size_t)2, model.GetPath(2).size());
         Assert::IsTrue(model.RemovePath(2));
      }

      TEST_METHOD(PathStartsWithPoint)
      {
         // a point before each type of element is joined to the start of that element
         Model model;
         model.StorePoint(1, 0, 1000);
         model.StorePoint(2, 700, 1000);
         model.StorePoint(3, 1000, 700);
         model.StorePoint(9, -100, 1000);
         model.StorePathSegment(1, 1, 2);
         model.StoreCompoundCurve(1, 1, 2, 3, 500, 100, TransitionCurveType::Clothoid, 200, TransitionCurveType::Clothoid);
         model.StoreCircularCurve(1, 1, 2, 3, 500);
         model.StoreTransitionCurve(1, 1, 0.0, 0.0, 500.0, 100.0);
         model.StoreCubicSpline(1, { 1,2,3 });

         IDType id = 0;
         auto start = [&](Model::PathElementType type)
         {
            model.StorePath(++id, { {Model::PathElementType::Point,9},{type,1} });
            auto path = model.CreatePath(id);
            Assert::AreEqual((IndexType)2, path->GetPathElementCount());
            Assert::IsTrue(path->GetPathElement(0)->GetEndPoint() == path->GetPathElement(1)->GetStartPoint());
            return path->GetPathElement(1)->GetStartPoint();
         };
         Assert::IsTrue(start(Model::PathElementType::Segment) == model.GetPoint(1));
         Assert::IsTrue(start(Model::PathElementType::CompoundCurve) == model.CreateCompoundCurve(1)->GetTS());
         Assert::IsTrue(start(Model::PathElementType::CircularCurve) == model.CreateCircularCurve(1)->GetPC());
         Assert::IsTrue(start(Model::PathElementType::TransitionCurve) == model.GetPoint(1));
         Assert::IsTrue(start(Model::PathElementType::CubicSpline) == model.GetPoint(1));
      }

      TEST_METHOD(Alignments)
      {
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 1000, 0);
         Assert::IsTrue(model.StoreAlignment(1));
         Assert::IsFalse(model.StoreAlignment(1));
         Assert::IsTrue(model.AppendElementToAlignment(1, Model::PathElementType::Point, 1));
         Assert::IsTrue(model.AppendElementToAlignment(1, Model::PathElementType::Point, 2));
         Assert::AreEqual((size_t)2, model.GetAlignment(1).size());
         Assert::AreEqual((size_t)1, model.GetAlignments().size());

         Assert::IsTrue(model.SetAlignmentReferenceStation(1, 100.0));
         Assert::AreEqual(100.0, model.GetAlignmentReferenceStation(1).GetValue());
         Assert::IsTrue(model.AddStationEquation(1, 200.0, 300.0));
         Assert::IsTrue(model.AddStationEquation(1, 400.0, 500.0));
         Assert::AreEqual((size_t)2, model.GetStationEquations(1).size());

         auto alignment = model.CreateAlignment(1);
         Assert::AreEqual(100.0, alignment->GetReferenceStation().GetValue());
         Assert::AreEqual((size_t)2, alignment->GetStationEquations().size());

         model.ClearStationEquations(1);
         Assert::IsTrue(model.GetStationEquations(1).empty());

         // points on part of the alignment; the stations must be on it and in order
         Assert::IsTrue(model.DivideAlignment(10, 1, 1, 4, 100.0, 500.0));
         Assert::IsTrue(model.GetPoint(11) == WBFL::Geometry::Point2d(200, 0));
         Assert::IsFalse(model.DivideAlignment(20, 1, 1, 1, 100.0, 500.0));
         Assert::IsFalse(model.DivideAlignment(20, 1, 1, 4, 50.0, 500.0));
         Assert::IsFalse(model.DivideAlignment(20, 1, 1, 4, 500.0, 200.0));
         Assert::IsFalse(model.DivideAlignment(20, 1, 1, 4, Station(3, 100.0), 500.0)); // no such station zone

         model.StorePoint(30, 500, 25);
         Assert::IsTrue(model.ProjectPointOnAlignment(31, 30, 1));
         Assert::IsTrue(model.GetPoint(31) == WBFL::Geometry::Point2d(500, 0));

         Assert::IsTrue(model.RemoveAlignmentReferenceStation(1));
         Assert::IsTrue(model.RemoveAlignment(1));
      }

      TEST_METHOD(Profiles)
      {
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 1000, 0);
         model.StoreAlignment(1, { {Model::PathElementType::Point,1},{Model::PathElementType::Point,2} });

         Assert::IsTrue(model.StoreProfilePoint(1, 0.0, 100.0));
         Assert::IsTrue(model.StoreProfilePoint(2, 100.0, 110.0));
         Assert::IsTrue(model.StoreProfilePoint(3, 200.0, 100.0));
         Assert::IsTrue(model.StoreProfilePoint(4, 300.0, 100.0));
         Assert::IsFalse(model.StoreProfilePoint(4, 300.0, 100.0));
         Assert::IsTrue(model.ReplaceProfilePoint(4, 300.0, 90.0));
         Assert::AreEqual(90.0, model.GetProfilePoint(4).GetElevation());
         Assert::AreEqual((size_t)4, model.GetProfilePoints().size());

         Assert::IsTrue(model.StoreProfileSegment(1, 3, 4));
         Assert::IsTrue(model.GetProfileSegment(1).startID == 3);
         Assert::AreEqual((size_t)1, model.GetProfileSegments().size());

         Assert::IsTrue(model.StoreVerticalCurve(1, 1, 2, 3, 40.0, 40.0)); // lengths
         Assert::IsTrue(model.StoreVerticalCurve(2, 1, INVALID_ID, 3, 0.1, -0.1)); // grades
         Assert::IsTrue(model.GetVerticalCurve(2).pviID == INVALID_ID);
         Assert::AreEqual((size_t)2, model.GetVerticalCurves().size());
         Assert::IsTrue(IsEqual(80.0, model.CreateVerticalCurve(1)->GetLength()));
         Assert::IsTrue(IsEqual(200.0, model.CreateVerticalCurve(2)->GetLength()));

         // one point: level
         Assert::IsTrue(model.StoreProfile(1));
         Assert::IsTrue(model.AppendElementToProfile(1, Model::ProfileElementType::Point, 1));
         Assert::IsTrue(IsEqual(100.0, model.CreateProfile(1)->Elevation(500.0)));
         model.AttachProfileToAlignment(1, 1);
         Assert::IsTrue(IsEqual(100.0, model.CreateAlignment(1)->FindProfile(1)->Elevation(500.0)));

         // two points: one segment, and the grade goes on past its end
         Assert::IsTrue(model.AppendElementToProfile(1, Model::ProfileElementType::Point, 2));
         auto profile = model.CreateProfile(1);
         Assert::AreEqual((IndexType)1, profile->GetProfileElementCount());
         Assert::IsTrue(IsEqual(120.0, profile->Elevation(200.0)));

         // a point before a curve, before a segment, and after a segment
         Assert::IsTrue(model.StoreProfilePoint(10, -100.0, 90.0));
         Assert::IsTrue(model.StoreProfilePoint(11, 400.0, 90.0));
         Assert::IsTrue(model.StoreProfile(2, { {Model::ProfileElementType::Point,10},{Model::ProfileElementType::VerticalCurve,1},{Model::ProfileElementType::Segment,1},{Model::ProfileElementType::Point,11} }));
         profile = model.CreateProfile(2);
         Assert::AreEqual((IndexType)4, profile->GetProfileElementCount());
         Assert::IsTrue(IsEqual(95.0, profile->Elevation(-50.0)));
         Assert::IsTrue(IsEqual(90.0, profile->Elevation(350.0)));
         Assert::IsTrue(model.StoreProfile(3, { {Model::ProfileElementType::Point,1},{Model::ProfileElementType::Segment,1} }));
         Assert::IsTrue(IsEqual(100.0, model.CreateProfile(3)->Elevation(100.0)));
         Assert::AreEqual((size_t)3, model.GetProfiles().size());
         Assert::AreEqual((size_t)4, model.GetProfile(2).size());

         // without an alignment there are no station zones
         Assert::IsTrue(model.StoreProfilePoint(12, Station(1, 100.0), 90.0));
         Assert::IsTrue(model.StoreProfile(4, { {Model::ProfileElementType::Point,12} }));
         auto e = ExpectThrow<XCoordGeom>([&] {model.CreateProfile(4); });
         Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadStation);

         Assert::IsTrue(model.RemoveProfile(1)); // and its place on the alignment
         Assert::AreEqual((IndexType)0, model.CreateAlignment(1)->GetProfileCount());
         Assert::IsTrue(model.RemoveProfile(3));
         Assert::IsTrue(model.RemoveVerticalCurve(1));
         Assert::IsTrue(model.RemoveProfileSegment(1));
         Assert::IsTrue(model.RemoveProfilePoint(1));
      }

      TEST_METHOD(Surfaces)
      {
         using SlopeType = SurfaceTemplateSegment::SlopeType;
         Model model;
         Assert::IsTrue(model.StoreSurface(1, 2, 1, 1));
         Assert::IsFalse(model.StoreSurface(1, 2, 1, 1));
         Assert::AreEqual((size_t)1, model.GetSurfaces().size());
         Assert::AreEqual((IndexType)2, std::get<0>(model.GetSurface(1)));

         Assert::IsTrue(model.AddSurfaceTemplate(1, 100.0));
         Assert::IsTrue(model.UpdateSurfaceTemplateSegment(1, 0, 0, 20.0, 0.02, SlopeType::Horizontal));
         Assert::IsTrue(model.UpdateSurfaceTemplateSegment(1, 0, 1, 20.0, -0.02, SlopeType::Horizontal));
         Assert::IsTrue(model.CopySurfaceTemplate(1, 0, 500.0));
         Assert::AreEqual((IndexType)2, model.GetSurfaceTemplateCount(1));
         Assert::AreEqual(500.0, model.GetSurfaceTemplateLocation(1, 1).GetValue());
         Assert::IsTrue(model.GetSurfaceTemplate(1, 1).second == model.GetSurfaceTemplate(1, 0).second);

         // there is no template 2 to copy or move, and nothing is added
         Assert::IsFalse(model.CopySurfaceTemplate(1, 2, 600.0));
         Assert::IsFalse(model.MoveSurfaceTemplate(1, 2, 600.0));
         Assert::AreEqual((IndexType)2, model.GetSurfaceTemplateCount(1));
         Assert::IsTrue(model.MoveSurfaceTemplate(1, 1, 600.0));
         Assert::AreEqual(600.0, model.GetSurfaceTemplateLocation(1, 1).GetValue());

         Assert::ExpectException<WBFL::System::XProgrammingError>([&] {model.GetSurfaceTemplate(1, 2); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&] {model.GetSurfaceTemplateLocation(1, 2); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&] {model.UpdateSurfaceTemplateSegment(1, 2, 0, 1.0, 0.0, SlopeType::Horizontal); });
         Assert::ExpectException<WBFL::System::XProgrammingError>([&] {model.UpdateSurfaceTemplateSegment(1, 0, 2, 1.0, 0.0, SlopeType::Horizontal); });

         Assert::IsTrue(model.StoreSuperelevation(1, 200.0, 250.0, 300.0, 350.0, 0.06, 1, Superelevation::TransitionType::Linear, 0, 0, Superelevation::TransitionType::Linear, 0, 0));
         Assert::IsTrue(model.StoreWidening(1, 200.0, 250.0, 300.0, 350.0, 5.0, 0, 1));
         Assert::AreEqual((size_t)1, model.GetSuperelevations().size());
         Assert::AreEqual((size_t)1, model.GetSuperelevations(1).size());
         Assert::AreEqual((size_t)1, model.GetWidenings().size());
         Assert::AreEqual((size_t)1, model.GetWidenings(1).size());

         auto surface = model.CreateSurface(1);
         Assert::AreEqual((size_t)2, surface->GetSurfaceTemplates().size());

         // the surface comes with its profile
         model.StoreProfilePoint(1, 0.0, 100.0);
         model.StoreProfile(1, { {Model::ProfileElementType::Point,1} });
         model.AttachSurfaceToProfile(1, 1);
         Assert::IsNotNull(model.CreateProfile(1)->FindSurface(1).get());

         Assert::IsTrue(model.ClearSuperelevations(1));
         Assert::IsTrue(model.GetSuperelevations(1).empty());
         Assert::IsTrue(model.ClearWidenings(1));
         Assert::IsTrue(model.GetWidenings(1).empty());
         model.ClearSuperelevations();
         Assert::IsTrue(model.GetSuperelevations().empty());
         model.ClearWidenings();
         Assert::IsTrue(model.GetWidenings().empty());

         Assert::IsTrue(model.StoreSuperelevation(1, 200.0, 250.0, 300.0, 350.0, 0.06, 1, Superelevation::TransitionType::Linear, 0, 0, Superelevation::TransitionType::Linear, 0, 0));
         Assert::IsTrue(model.StoreWidening(1, 200.0, 250.0, 300.0, 350.0, 5.0, 0, 1));
         Assert::IsTrue(model.RemoveSurface(1));
         Assert::IsTrue(model.GetSuperelevations().empty());
         Assert::IsTrue(model.GetWidenings().empty());
         Assert::AreEqual((IndexType)0, model.GetSurfaceTemplateCount(1));
         Assert::IsNull(model.CreateProfile(1)->FindSurface(1).get());
      }

      TEST_METHOD(Clear)
      {
         // nothing is left behind
         Model model;
         model.StorePoint(1, 0, 0);
         model.StoreProfilePoint(1, 0.0, 100.0);
         model.StoreVerticalCurve(1, 1, 2, 3, 40.0, 40.0);
         model.StoreCircularCurve(1, 1, 2, 3, 500);
         model.StoreAlignment(1);
         model.SetAlignmentReferenceStation(1, 100.0);
         model.Clear();
         Assert::IsTrue(model.GetPoints().empty());
         Assert::IsTrue(model.GetProfilePoints().empty());
         Assert::IsTrue(model.GetVerticalCurves().empty());
         Assert::IsTrue(model.GetCircularCurves().empty());
         Assert::IsTrue(model.GetAlignments().empty());
         Assert::IsFalse(model.RemoveAlignmentReferenceStation(1));
      }

      TEST_METHOD(NoSolution)
      {
         // geometry without a solution returns false and stores nothing
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 10, 0);
         model.StorePoint(3, 0, 5);
         model.StorePoint(4, 10, 5);
         model.StorePoint(5, 100, 100);
         model.StorePathSegment(1, 1, 2);
         model.StorePathSegment(2, 3, 4);
         model.StorePathSegment(3, 1, 1); // no length
         const auto nPoints = model.GetPoints().size();

         Assert::IsFalse(model.IntersectBearings(50, 1, 0.0, 0.0, 3, 0.0, 0.0)); // parallel
         Assert::IsFalse(model.IntersectLinesByPoints(50, 1, 2, 0.0, 3, 4, 0.0));
         Assert::IsFalse(model.IntersectLinesByPoints(50, 1, 1, 0.0, 3, 4, 0.0)); // not a line
         Assert::IsFalse(model.IntersectPathSegments(50, 1, 0.0, 2, 0.0));
         Assert::IsFalse(model.IntersectBearingAndCircle(50, 1, 0.0, 0.0, 5, 10.0, 1)); // out of reach
         Assert::IsFalse(model.IntersectCircles(50, 1, 1.0, 5, 1.0, 1));
         Assert::IsFalse(model.IntersectLineByPointsAndCircle(50, 1, 2, 0.0, 5, 10.0, 1));
         Assert::IsFalse(model.IntersectPathSegmentAndCircle(50, 1, 0.0, 5, 10.0, 1));
         Assert::IsFalse(model.ProjectPointOnLineByPoints(50, 5, 1, 1, 0.0)); // not a line
         Assert::IsFalse(model.ProjectPointOnPathSegment(50, 5, 3, 0.0));
         Assert::IsFalse(model.CrossingTangents(50, 1, 5.0, 51, 1, 5.0, TangentSign::CW)); // same circle
         Assert::IsFalse(model.ExternalTangents(50, 1, 5.0, 51, 1, 5.0, TangentSign::CW));
         Assert::IsFalse(model.TangentPoint(50, 1, 50.0, 2, TangentSign::CW)); // inside

         // a circle must have a radius
         for (auto r : { 0.0,-1.0 })
         {
            Assert::IsFalse(model.IntersectBearingAndCircle(50, 1, 0.0, 0.0, 5, r, 1));
            Assert::IsFalse(model.IntersectCircles(50, 1, r, 5, 1.0, 1));
            Assert::IsFalse(model.IntersectCircles(50, 1, 1.0, 5, r, 1));
            Assert::IsFalse(model.IntersectLineByPointsAndCircle(50, 1, 2, 0.0, 5, r, 1));
            Assert::IsFalse(model.IntersectPathSegmentAndCircle(50, 1, 0.0, 5, r, 1));
            Assert::IsFalse(model.CrossingTangents(50, 1, r, 51, 5, 5.0, TangentSign::CW));
            Assert::IsFalse(model.ExternalTangents(50, 1, 5.0, 51, 5, r, TangentSign::CW));
            Assert::IsFalse(model.TangentPoint(50, 1, r, 2, TangentSign::CW));
         }
         Assert::AreEqual(nPoints, model.GetPoints().size());

         // the new ID is in use: nothing is stored
         Assert::IsFalse(model.LocateParallelLineByPoints(50, 1, 1, 2, 5.0));
         Assert::IsFalse(model.LocateParallelLineSegment(1, 50, 51, 1, 5.0));
         Assert::IsFalse(model.LocateParallelLineSegment(50, 50, 1, 1, 5.0));
         Assert::AreEqual(nPoints, model.GetPoints().size());
         Assert::AreEqual((size_t)3, model.GetPathSegments().size());
      }

      TEST_METHOD(DivideCurves)
      {
         Model model;
         model.StorePoint(1, 0, 1000);
         model.StorePoint(2, 700, 1000);
         model.StorePoint(3, 1000, 700);
         model.StoreCircularCurve(1, 1, 2, 3, 500);
         model.StoreTransitionCurve(1, 1, 0.0, 0.0, 500.0, 100.0);
         Assert::IsTrue(model.DivideCircularCurve(10, 1, 1, 4));
         auto curve = model.CreateCircularCurve(1);
         Assert::IsTrue(IsEqual(500.0, curve->GetCenter().Distance(model.GetPoint(11))));
         Assert::IsTrue(model.DivideTransitionCurve(20, 1, 1, 4));
         Assert::IsTrue(model.GetPoint(21) == model.CreateTransitionCurve(1)->PointOnCurve(50.0));
         Assert::IsFalse(model.DivideCircularCurve(30, 1, 1, 1));
         Assert::IsFalse(model.DivideTransitionCurve(30, 1, 1, 0));

         model.StorePath(1, { {Model::PathElementType::CircularCurve,1} });
         Assert::IsFalse(model.DividePath(30, 1, 1, INVALID_INDEX, 0, -1));
         Assert::IsFalse(model.DividePath(30, 1, 1, 4, -10.0, 50.0));
         Assert::IsFalse(model.DividePath(30, 1, 1, 4, 50.0, 10.0));
      }

      TEST_METHOD(ProjectOntoCurves)
      {
         using namespace WBFL::Geometry;
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 200, 0);
         model.StorePoint(3, 200, 200);
         model.StoreCircularCurve(1, 1, 2, 3, 100); // PC (100,0), PT (200,100)
         model.StoreTransitionCurve(1, 1, 0.0, 0.0, 50.0, 100.0);
         model.StorePath(1, { {Model::PathElementType::CircularCurve,1} });
         auto curve = model.CreateTransitionCurve(1);

         auto [distance, direction] = model.ComputeInverse(1, 3);
         Assert::AreEqual(200 * sqrt(2.0), distance, 1e-9);
         Assert::AreEqual(M_PI / 4, direction.GetValue(), 1e-9);

         model.StorePoint(10, 200, 0);
         Point2d expected(100 + 100 * cos(M_PI / 4), 100 - 100 * sin(M_PI / 4));
         Assert::IsTrue(model.ProjectPointOnCircularCurve(20, 10, 1));
         Assert::IsTrue(model.GetPoint(20) == expected);
         Assert::IsTrue(model.ProjectPointOnPath(21, 10, 1));
         Assert::IsTrue(model.GetPoint(21) == expected);
         model.StorePoint(11, curve->LocatePoint(40, OffsetType::Normal, 3, curve->GetNormal(40)));
         Assert::IsTrue(model.ProjectPointOnTransitionCurve(22, 11, 1));
         Assert::IsTrue(model.GetPoint(22) == curve->PointOnCurve(40));
         Assert::IsFalse(model.ProjectPointOnPath(20, 10, 1)); // the ID is in use

         Model copy(model);
         model.Clear();
         Assert::IsTrue(copy.GetPoint(20) == expected);
         model = copy;
         Assert::IsTrue(model.GetPoint(21) == expected);
      }

      TEST_METHOD(PathThatContainsItself)
      {
         using Type = Model::PathElementType;
         auto reason = [](std::function<void()> fn) {return ExpectThrow<XCoordGeom>(fn).GetReasonCode(); };
         Model model;
         model.StorePoint(1, 0, 0);
         model.StorePoint(2, 100, 0);
         model.StorePoint(3, 200, 0);
         model.StorePathSegment(1, 1, 2);
         model.StorePathSegment(2, 2, 3);

         model.StorePath(1, { {Type::Segment,1}, {Type::Path,1} }); // directly
         Assert::IsTrue(reason([&] {model.CreatePath(1); }) == XCoordGeom::Reason::RecursivePath);

         model.StorePath(2, { {Type::Point,1}, {Type::Path,3} }); // through another path, following a point
         model.StorePath(3, { {Type::Segment,2} });
         Assert::AreEqual(200.0, model.CreatePath(2)->GetLength(), 1e-9);
         model.AppendElementToPath(3, Type::Path, 2);
         Assert::IsTrue(reason([&] {model.CreatePath(2); }) == XCoordGeom::Reason::RecursivePath);
         Assert::IsTrue(reason([&] {model.CreatePath(3); }) == XCoordGeom::Reason::RecursivePath);

         // an alignment that uses the path
         model.StoreAlignment(1);
         model.AppendElementToAlignment(1, Type::Point, 1);
         model.AppendElementToAlignment(1, Type::Path, 2);
         Assert::IsTrue(reason([&] {model.CreateAlignment(1); }) == XCoordGeom::Reason::RecursivePath);

         // a path can be used more than once
         model.StorePath(4, { {Type::Segment,1} });
         model.StorePath(5, { {Type::Path,4}, {Type::Path,4} });
         Assert::AreEqual((IndexType)2, model.CreatePath(5)->GetPathElementCount());
      }
	};
}
