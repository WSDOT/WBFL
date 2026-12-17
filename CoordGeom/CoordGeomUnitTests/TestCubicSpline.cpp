#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestCubicSpline)
	{
	public:
		
		TEST_METHOD(Test)
		{
         ////////////////////////////////////////////
         ////////////////////////////////////////////
         // Tests Needed
         // PointOnCurve with a point before and after the start/end of spline
         // DistanceFromStart with a point that projects onto the back/ahead tangents
         // Spline with no points (should be an angle point!)
         ////////////////////////////////////////////
         ////////////////////////////////////////////

         auto spline = CubicSpline::Create();

         // test spline by evaluating it against a known solution
         // see http://math.fullerton.edu/mathews/n2003/splines/CubicSplinesMod/Links/CubicSplinesMod_lnk_4.html
         spline->AddPoint(0, 1);
         spline->AddPoint(1, 0);
         spline->AddPoint(2, 0);
         spline->AddPoint(3, 1);
         spline->AddPoint(4, 2);
         spline->AddPoint(5, 2);
         spline->AddPoint(6, 1);
         spline->SetStartDirection(atan2(-0.2, 1));
         spline->SetEndDirection(atan2(-2.5, 1));

         // before the start of the spline->.. the input is the distance along the spline-> before the spline we assume
         // a straight line tangent to the spline-> the distance is measured along the line which is the hypotenuse
         // of a triangle, not the x-direction. this is why the correct answer is a little short of (-1.0,1.2)
         auto p = spline->PointOnCurve(-1);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(-0.98058067569092022, 1.1961161351381839));
         p = spline->PointOnCurve(0);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(0, 1.0));

         // test spline slope (derivative = bearing)
         auto d = spline->GetBearing(-1);
         Assert::IsTrue(IsEqual(tan(d), -0.2));

         d = spline->GetBearing(0);
         Assert::IsTrue(IsEqual(tan(d), -0.2));

         d = spline->GetBearing(50);
         Assert::IsTrue(IsEqual(tan(d), -2.5));

         // spline length
         Assert::IsTrue(IsEqual(spline->GetLength(), 7.8778168718814285));

         // check the normal
         Assert::IsTrue(IsEqual(1 / 0.2, tan(spline->GetNormal(0))));
         Assert::IsTrue(IsEqual(1 / 0.2, tan(spline->GetNormal(-10))));

         // bearing and normal check at end
         Assert::IsTrue(IsEqual(-2.5, tan(spline->GetBearing(spline->GetLength()))));
         Assert::IsTrue(IsEqual(-2.5, tan(spline->GetBearing(spline->GetLength() + 10))));

         Assert::IsTrue(IsEqual(1 / 2.5, tan(spline->GetNormal(spline->GetLength()))));
         Assert::IsTrue(IsEqual(1 / 2.5, tan(spline->GetNormal(spline->GetLength() + 10))));

         // project a point onto the spline
         p.Move(4, 0);

         WBFL::Geometry::Point2d pntOnSpline;
         Float64 distFromStart;
         bool bOnProjection;
         std::tie(pntOnSpline, distFromStart, bOnProjection) = spline->ProjectPoint(p);
         Assert::IsTrue(pntOnSpline == WBFL::Geometry::Point2d(2.9212265014648437, 0.90555618284927675));
         Assert::IsTrue(IsEqual(distFromStart, 3.8186530950157791));
         Assert::IsTrue(bOnProjection == false);

         // project a point before start of spline
         p.Move(-10, 0);
         std::tie(pntOnSpline, distFromStart, bOnProjection) = spline->ProjectPoint(p);
         Assert::IsTrue(pntOnSpline == WBFL::Geometry::Point2d(-9.4230769230769234, 2.8846153846153855));
         Assert::IsTrue(IsEqual(distFromStart, -9.6096906217710174));
         Assert::IsTrue(bOnProjection == true);

         // project a point after start of spline
         p.Move(10, 0);
         std::tie(pntOnSpline, distFromStart, bOnProjection) = spline->ProjectPoint(p);
         Assert::IsTrue(pntOnSpline == WBFL::Geometry::Point2d(6.8965517241379324, -1.2413793103448272));
         Assert::IsTrue(IsEqual(distFromStart, 10.291856268183103));
         Assert::IsTrue(bOnProjection == true);

         // create a line and test intersections
         WBFL::Geometry::Point2d pntStart(-10, 1), pntEnd(10, 1);
         WBFL::Geometry::Line2d line(pntStart, pntEnd);

         auto vPoints = spline->Intersect(line, true, true);
         Assert::IsTrue(vPoints.size() == 3);
         Assert::IsTrue(vPoints[0] == WBFL::Geometry::Point2d(0, 1));
         Assert::IsTrue(vPoints[1] == WBFL::Geometry::Point2d(3, 1));
         Assert::IsTrue(vPoints[2] == WBFL::Geometry::Point2d(6, 1));

         // move the line and test intersections again
         pntStart.Move(-10, 0.5);
         pntEnd.Move(10, 0.5);
         line.ThroughPoints(pntStart, pntEnd);

         vPoints = spline->Intersect(line, true, true);
         Assert::IsTrue(vPoints.size() == 3);
         Assert::IsTrue(vPoints[0] == WBFL::Geometry::Point2d(0.56655, 0.5));
         Assert::IsTrue(vPoints[1] == WBFL::Geometry::Point2d(2.56441, 0.5));
         Assert::IsTrue(vPoints[2] == WBFL::Geometry::Point2d(6.19999, 0.5));

         // move the line and test intersections again
         pntStart.Move(0, 1);
         pntEnd.Move(4, 2);
         line.ThroughPoints(pntStart, pntEnd);

         vPoints = spline->Intersect(line, true, true);
         Assert::IsTrue(vPoints.size() == 3);
         Assert::IsTrue(vPoints[0] == WBFL::Geometry::Point2d(0, 1));
         Assert::IsTrue(vPoints[1] == WBFL::Geometry::Point2d(4, 2));
         Assert::IsTrue(vPoints[2] == WBFL::Geometry::Point2d(4.39108, 2.09777));

         //////////////////////////////////////
         // slope should remain unchanged if the spline is offset/moved
         spline->Clear();
         Float64 offset = 10;
         spline->AddPoint(0 + offset, 1 + offset);
         spline->AddPoint(1 + offset, 0 + offset);
         spline->AddPoint(2 + offset, 0 + offset);
         spline->AddPoint(3 + offset, 1 + offset);
         spline->AddPoint(4 + offset, 2 + offset);
         spline->AddPoint(5 + offset, 2 + offset);
         spline->AddPoint(6 + offset, 1 + offset);
         spline->SetStartDirection(atan2(-0.2, 1));
         spline->SetEndDirection(atan2(-2.5, 1));

         // spline length
         Assert::IsTrue(IsEqual(spline->GetLength(), 7.8778168718814285));

         // check the normal
         Assert::IsTrue(IsEqual(1 / 0.2, tan(spline->GetNormal(0))));
         Assert::IsTrue(IsEqual(1 / 0.2, tan(spline->GetNormal(-10))));

         // bearing and normal check at end
         Assert::IsTrue(IsEqual(-2.5, tan(spline->GetBearing(spline->GetLength()))));
         Assert::IsTrue(IsEqual(-2.5, tan(spline->GetBearing(spline->GetLength() + 10))));

         Assert::IsTrue(IsEqual(1 / 2.5, tan(spline->GetNormal(spline->GetLength()))));
         Assert::IsTrue(IsEqual(1 / 2.5, tan(spline->GetNormal(spline->GetLength() + 10))));

         // now test the spline as a cogo object

         // quarter circle
         Float64 angle;
         spline->Clear();
         Float64 R = 10;
         Float64 cx = 0;
         Float64 cy = 0;
         IndexType nPoints = 5;
         for (IndexType i = 0; i < nPoints; i++)
         {
            angle = (M_PI / 2) * i / (nPoints - 1);
            spline->AddPoint(cx + R * cos(angle), cy + R * sin(angle));
         }
         spline->SetStartDirection(PI_OVER_2);
         spline->SetEndDirection(M_PI);
         Assert::IsTrue(IsEqual(spline->GetLength(), (2 * M_PI * R) / 4, 0.01));

         // straight line
         spline->Clear();

         spline->AddPoint(0, 0);
         spline->AddPoint(10, 0);
         spline->SetStartDirection(0);
         spline->SetEndDirection(0);

         p = spline->PointOnCurve(2.);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(2, 0));


         // curve line
         spline->Clear();

         spline->AddPoint(0, 0);
         spline->AddPoint(10, 10);
         spline->SetStartDirection(0);
         spline->SetEndDirection(M_PI / 4);

         p = spline->PointOnCurve(0.);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(0, 0));

         p = spline->PointOnCurve(2.);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(1.98136, 0.23124));

         p = spline->PointOnCurve(spline->GetLength());
         Assert::IsTrue(p == WBFL::Geometry::Point2d(10, 10));

         // another curve line - this data comes from a real model that didn't work correctly
         // until we fixed the spline object
         spline->Clear();
         spline->AddPoint(25.950838, 47.9880235);
         spline->AddPoint(148.83656, 196.75139);
         spline->SetStartDirection(0.97387);
         spline->SetEndDirection(0.750248);

         p = spline->PointOnCurve(0);
         Assert::IsTrue(p == WBFL::Geometry::Point2d(25.950838, 47.9880235));

         p = spline->PointOnCurve(spline->GetLength());
         Assert::IsTrue(p == WBFL::Geometry::Point2d(148.83656, 196.75139));
      }

      TEST_METHOD(MoveCopyAndMeasure)
      {
         using namespace WBFL::Geometry;
         auto spline = CubicSpline::Create();
         spline->AddPoints({ Point2d(0,0), Point2d(100,20), Point2d(200,0), Point2d(300,20) });
         spline->SetStartDirection(Direction(0.4));
         spline->SetEndDirection(Direction(0.4));
         auto copy = CubicSpline::Create(*spline);
         Assert::AreEqual((size_t)4, copy->GetPoints().size());
         Assert::AreEqual((size_t)4, copy->GetKeyPoints().size());

         Assert::AreEqual(0.0, spline->DistanceFromStartAtPoint(0), 1e-9);
         Assert::AreEqual(spline->GetLength(), spline->DistanceFromStartAtPoint(3), 1e-9);
         for (IndexType i = 0; i < 4; i++)
         {
            Assert::IsTrue(Direction(spline->GetBearingAtPoint(i).GetValue() - M_PI / 2) == spline->GetNormalAtPoint(i));
            Assert::IsTrue(spline->PointOnCurve(spline->DistanceFromStartAtPoint(i)) == spline->GetPoint(i));
         }

         spline->Offset(10, 20);
         Assert::IsTrue(spline->GetStartPoint() == Point2d(10, 20));
         spline->Move(10, Direction(M_PI));
         Assert::IsTrue(spline->GetStartPoint() == Point2d(0, 20));
         Assert::IsTrue(copy->GetStartPoint() == Point2d(0, 0));

         auto L = copy->GetLength();
         auto normal = copy->GetNormal(L / 2);
         Assert::AreEqual(5.0, copy->LocatePoint(L / 2, OffsetType::AlongDirection, 5.0, normal).Distance(copy->PointOnCurve(L / 2)), 1e-9);
      }

      TEST_METHOD(ProjectOntoLaterSegment)
      {
         // the point projects onto more than one segment. The distance is to the nearest one.
         using namespace WBFL::Geometry;
         auto spline = CubicSpline::Create();
         spline->AddPoints({ Point2d(0,0), Point2d(100,60), Point2d(200,0), Point2d(300,60), Point2d(400,0) });
         spline->SetStartDirection(Direction(1.0));
         spline->SetEndDirection(Direction(2 * M_PI - 1.0));
         auto L = spline->GetLength();
         for (int i = 1; i < 40; i++)
         {
            auto expected = spline->PointOnCurve(i * L / 40);
            auto [point, distance, bOnProjection] = spline->ProjectPoint(expected);
            Assert::AreEqual(0.0, point.Distance(expected), 1e-3);
            Assert::AreEqual(i * L / 40, distance, 1e-3);
         }
      }

      TEST_METHOD(IntersectAtOriginAndVerticalLine)
      {
         using namespace WBFL::Geometry;
         auto spline = CubicSpline::Create();
         spline->AddPoints({ Point2d(-100,0), Point2d(0,0), Point2d(100,0) }); // passes through the origin
         spline->SetStartDirection(Direction(0.0));
         spline->SetEndDirection(Direction(0.0));
         auto points = spline->Intersect(Line2d(Point2d(0, -10), Point2d(0, 10)), false, false);
         Assert::AreEqual((size_t)1, points.size()); // once, even though the point is on two segments
         Assert::IsTrue(points.front() == Point2d(0, 0));
         points = spline->Intersect(Line2d(Point2d(50, -10), Point2d(50, 10)), false, false);
         Assert::AreEqual((size_t)1, points.size());
         Assert::IsTrue(points.front() == Point2d(50, 0));
      }

      TEST_METHOD(Subpaths)
      {
         using namespace WBFL::Geometry;
         auto spline = CubicSpline::Create();
         spline->AddPoints({ Point2d(0,0), Point2d(100,20), Point2d(200,0) });
         spline->SetStartDirection(Direction(0.4));
         spline->SetEndDirection(Direction(2 * M_PI - 0.4));
         auto L = spline->GetLength();
         Assert::IsTrue(spline->CreateSubpath(-10, 0).empty());
         Assert::IsTrue(spline->CreateSubpath(L, L + 1).empty());
         Assert::AreEqual(L, spline->CreateSubpath(0, L).front()->GetLength(), 1e-9);
         auto part = spline->CreateSubpath(-10, 0.75 * L).front();
         Assert::IsTrue(part->GetStartPoint() == Point2d(0, 0));
         Assert::AreEqual(0.75 * L, part->GetLength(), 0.05);
      }

      TEST_METHOD(InvalidSplines)
      {
         using namespace WBFL::Geometry;
         auto reason = [](std::shared_ptr<CubicSpline> spline) {return ExpectThrow<XCoordGeom>([&] {spline->GetLength(); }).GetReasonCode(); };
         auto spline = CubicSpline::Create();
         spline->AddPoint(0, 0);
         Assert::IsTrue(reason(spline) == XCoordGeom::Reason::CubicSplinePoints); // not enough points
         spline->AddPoint(100, 0);
         spline->AddPoint(50, 10);
         spline->AddPoint(200, 0);
         Assert::IsTrue(reason(spline) == XCoordGeom::Reason::CubicSplinePoints); // the points go backwards
      }

      TEST_METHOD(TangentPerpendicularToChord)
      {
         // the slope of the tangent is infinite in a coordinate system with its X-axis along the chord
         using namespace WBFL::Geometry;
         std::vector<Point2d> points{ Point2d(0,0), Point2d(50,40), Point2d(100,0) };
         auto spline = CubicSpline::Create();
         spline->AddPoints(points);
         spline->SetStartDirection(Direction(M_PI / 2));
         spline->SetEndDirection(Direction(2 * M_PI - 0.5));
         Assert::AreEqual(M_PI / 2, spline->GetBearingAtPoint(0).GetValue(), 1e-6);
         Assert::AreEqual(2 * M_PI - 0.5, spline->GetBearingAtPoint(2).GetValue(), 1e-6);
         for (const auto& point : points) Assert::IsTrue(std::get<0>(spline->ProjectPoint(point)) == point);
      }
	};
}
