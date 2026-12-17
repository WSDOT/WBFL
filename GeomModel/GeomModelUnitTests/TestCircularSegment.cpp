#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestCircularSegment)
	{
	public:

		TEST_METHOD(ShapeProperties)
		{
         Float64 radius = 50;
         Float64 mo = radius;
         CircularSegment circseg(Point2d(0, 0), radius, mo, 0);
         auto props = circseg.GetProperties();

         Assert::IsTrue(IsEqual(props.GetArea(), M_PI * radius * radius / 2));
         Assert::IsTrue(IsEqual(props.GetIxx(), M_PI * radius * radius * radius * radius / 8));
         Assert::IsTrue(IsEqual(props.GetIyy(), pow(radius, 4) * (9 * M_PI * M_PI - 64) / (72 * M_PI)));
         Assert::IsTrue(IsEqual(props.GetIxy(), 0.0));
         Assert::IsTrue(IsEqual(props.GetCentroid().X(), 4 * radius / (3 * M_PI)));
         Assert::IsTrue(IsEqual(props.GetCentroid().Y(), 0.0));
         Assert::IsTrue(props.GetCoordinateSystem() == ShapeProperties::CoordinateSystemType::Centroidal);

         // rotate 90 deg and check results
         circseg.SetRotation(PI_OVER_2);
         props = circseg.GetProperties();
         Assert::IsTrue(IsEqual(props.GetArea(), M_PI * radius * radius / 2));
         Assert::IsTrue(IsEqual(props.GetIxx(), pow(radius, 4) * (9 * M_PI * M_PI - 64) / (72 * M_PI)));
         Assert::IsTrue(IsEqual(props.GetIyy(), M_PI * radius * radius * radius * radius / 8));
         Assert::IsTrue(IsEqual(props.GetIxy(), 0.0));
         Assert::IsTrue(IsEqual(props.GetCentroid().X(), 0.0));
         Assert::IsTrue(IsEqual(props.GetCentroid().Y(), 4 * radius / (3 * M_PI)));
         Assert::IsTrue(props.GetCoordinateSystem() == ShapeProperties::CoordinateSystemType::Centroidal);

         circseg.SetRotation(0.0);
         circseg.SetCenter(Point2d(10, 10));
         circseg.SetRadius(10);
         circseg.SetMidOrdinate(5);
         Assert::IsFalse(circseg.PointInShape(Point2d(1, 1)) );
         Assert::IsFalse(circseg.PointInShape(Point2d(10, 10)) );
         Assert::IsTrue(circseg.PointInShape(Point2d(17, 10)));
      }

      TEST_METHOD(Polygon)
      {
         // PolyPoints are tested by CircularSegment.xls. This
         // spreadsheet plots the polypoints so I can visually verify
         // the shape
         // The following are points reported from the spreadsheet and
         // verified visually. They are coded here for regression testing purposes
         // If the implementation changes, these points should not change
         Float64 px[] = {
            51.7356,
            53.7115,
            55.4346,
            56.8948,
            58.0837,
            58.9944,
            59.6217,
            59.9619,
            60.013,
            59.7748,
            59.2487,
            58.4376,
            57.3463,
            55.981,
            54.3498,
            52.462,
            50.3285,
            47.9617,
            45.3753,
            42.5842,
            39.6046,
            36.4537,
            33.1498,
            29.712,
            26.1601,
            22.5147,
            18.7969,
            15.0283,
            11.2305,
            7.42564,
            3.63566,
            -0.117501,
            -3.81213,
            -7.42685,
            -10.9408,
            -14.3335,
            -17.5855
         };

         Float64 py[] = {
            -17.5855,
            -14.3335,
            -10.9408,
            -7.42685,
            -3.81213,
            -0.117501,
            3.63566,
            7.42564,
            11.2305,
            15.0283,
            18.7969,
            22.5147,
            26.1601,
            29.712,
            33.1498,
            36.4537,
            39.6046,
            42.5842,
            45.3753,
            47.9617,
            50.3285,
            52.462,
            54.3498,
            55.981,
            57.3463,
            58.4376,
            59.2487,
            59.7748,
            60.013,
            59.9619,
            59.6217,
            58.9944,
            58.0837,
            56.8948,
            55.4346,
            53.7115,
            51.7356
         };

         CircularSegment circseg;
         circseg.SetRotation(M_PI / 4);
         circseg.SetRadius(50);
         circseg.SetMidOrdinate(40);
         circseg.SetCenter(Point2d(10, 10));

         const std::vector<Point2d>& vPoints = circseg.GetPolyPoints();
         int i = 0;
         for (const auto& point : vPoints)
         {
            Assert::IsTrue(IsEqual(point.X(), px[i], 0.0001));
            Assert::IsTrue(IsEqual(point.Y(), py[i], 0.0001));
            i++;
         }
      }

      TEST_METHOD(ClipWithLine)
      {
         CircularSegment circseg;
         Float64 radius = 50;
         Float64 mo = radius;
         circseg.SetRadius(radius);
         circseg.SetMidOrdinate(mo);
         circseg.SetCenter(Point2d(10, 10));

         // clipping line well below shape (shape on right of line)
         Line2d line(Point2d(100, -70), Point2d(-100, -70));
         std::unique_ptr<Shape> clipShape(circseg.CreateClippedShape(line, Line2d::Side::Left));
         auto props = clipShape->GetProperties();
         Assert::IsTrue(IsEqual(props.GetArea(), M_PI * radius * radius / 2));

         // reverse clipping line (shape on left of line)
         // entire shape clipped away
         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Right));
         Assert::IsNull(clipShape.get());

         // clip shape in such a way that we are left with a quarter circle
         circseg.SetCenter(Point2d(100, 100));
         circseg.SetRotation(PI_OVER_2);
         radius = 50;
         mo = radius;
         circseg.SetRadius(radius);
         circseg.SetMidOrdinate(mo);

         line.ThroughPoints(Point2d(100, -500), Point2d(100, 500));

         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Left));
         props = clipShape->GetProperties();
         Float64 val1 = props.GetArea();
         Float64 val2 = M_PI * radius * radius / 4;
         Assert::IsTrue(IsEqual(val1, val2, 0.01));

         // Test relative correctness of centroid.
         // Should be left and above center of circle
         // and x and y should be equal.
         Assert::IsTrue(props.GetCentroid().X() > 100);
         Assert::IsTrue(props.GetCentroid().Y() > 100);
         Assert::IsTrue(IsEqual(props.GetCentroid().X(), props.GetCentroid().Y(), 0.0001));

         // clip in such a way the the result is still a circular segment
         circseg.SetCenter(Point2d(0, 0));
         radius = 50;
         mo = 60;
         circseg.SetRadius(radius);
         circseg.SetMidOrdinate(mo);
         circseg.SetRotation(0);
         line.ThroughPoints(Point2d(40, -100), Point2d(40, 100));
         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Left));
         CircularSegment* clip = dynamic_cast<CircularSegment*>(clipShape.get());
         Assert::IsNotNull(clip);
         // center and radius should be the same
         Assert::IsTrue(IsEqual(circseg.GetRadius(), clip->GetRadius()));
         Assert::IsTrue(IsEqual(circseg.GetCenter().X(), clip->GetCenter().X()));
         Assert::IsTrue(IsEqual(circseg.GetCenter().Y(), clip->GetCenter().Y()));
         // mid-ordinate should be the radius less the original mid-ordinate
         Assert::IsTrue(IsEqual(clip->GetMidOrdinate(), mo - radius));

         // reverse the direction of the clipping line
         // result should be a polygon.
         // area clip = area shape - area clip from above
         //
         // get area of source shape and the clip shape from above
         Float64 area1, area2, area3;
         props = circseg.GetProperties();
         area1 = props.GetArea();

         props = clip->GetProperties();
         area2 = props.GetArea();

         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Right));

         props = clipShape->GetProperties();
         area3 = props.GetArea();
         val1 = area1 - area2;
         Assert::IsTrue(IsEqual(area3, val1, 0.35));

         // run a clipping line through the straight edge of the shape
         // Clip with line going both direction. Sum of clipped shape areas
         // must be equal to the area of the original shape
         circseg.SetCenter(Point2d(0, 0));
         circseg.SetRadius(100);
         circseg.SetMidOrdinate(70);
         circseg.SetRotation(0);
         props = circseg.GetProperties();
         area1 = props.GetArea();

         line.ThroughPoints(Point2d(90, 90), Point2d(20, -60));
         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Left));
         props = clipShape->GetProperties();
         area2 = props.GetArea();

         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Right));
         props = clipShape->GetProperties();
         area3 = props.GetArea();

         val1 = area2 + area3;
         Assert::IsTrue(IsEqual(area1, val1));

         // same as above, but this time shape is a full circle (interior angle = 360)
         circseg.SetCenter(Point2d(0, 0));
         circseg.SetRadius(50);
         circseg.SetMidOrdinate(100);
         circseg.SetRotation(0);
         props = circseg.GetProperties();
         area1 = props.GetArea();
         Assert::IsTrue(IsEqual(50.0, props.GetXleft()));
         Assert::IsTrue(IsEqual(50.0, props.GetYbottom()));
         Assert::IsTrue(IsEqual(50.0, props.GetXright()));
         Assert::IsTrue(IsEqual(50.0, props.GetYtop()));

         line.ThroughPoints(Point2d(-50, -50), Point2d(50, 50));

         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Left));
         props = clipShape->GetProperties();
         area2 = props.GetArea();
         Assert::IsTrue(IsEqual(area2 * 2, area1, 0.001)); // clip shape half circle

         Float64 cgx1, cgy1;
         cgx1 = props.GetCentroid().X();
         cgy1 = props.GetCentroid().Y();

         clipShape = std::unique_ptr<Shape>(circseg.CreateClippedShape(line, Line2d::Side::Right));
         props = clipShape->GetProperties();
         area3 = props.GetArea();
         Assert::IsTrue(IsEqual(area3 * 2, area1, 0.5)); // clip shape half circle

         Float64 cgx2, cgy2;
         cgx2 = props.GetCentroid().X();
         cgy2 = props.GetCentroid().Y();

         val1 = area2 + area3;
         Assert::IsTrue(IsEqual(area1, val1, 0.2));

         Assert::IsTrue(IsEqual(cgx1, -cgx2, 0.001));
         Assert::IsTrue(IsEqual(cgy1, -cgy2, 0.001));
      }

		TEST_METHOD(CopyAndAssign)
		{
			CircularSegment seg(Point2d(10, 20), 50, 30, PI_OVER_2);
			CircularSegment copy(seg);
			CircularSegment assigned;
			assigned = seg;
			for (const auto* s : { &copy, &assigned })
			{
				Assert::IsTrue(IsEqual(s->GetRadius(), 50.0));
				Assert::IsTrue(IsEqual(s->GetMidOrdinate(), 30.0));
				Assert::IsTrue(IsEqual(s->GetRotation(), PI_OVER_2));
				Assert::IsTrue(s->GetCenter() == Point2d(10, 20));
				Assert::IsTrue(IsEqual(s->GetProperties().GetArea(), seg.GetProperties().GetArea()));
			}
			auto clone = seg.CreateClone();
			Assert::IsTrue(IsEqual(clone->GetProperties().GetArea(), seg.GetProperties().GetArea()));
		}

		TEST_METHOD(InteriorAngle)
		{
			CircularSegment seg(Point2d(0, 0), 50, 0, 0);
			Assert::IsTrue(IsZero(seg.GetInteriorAngle())); // no mid-ordinate, no angle (it was PI)
			seg.SetMidOrdinate(50);
			Assert::IsTrue(IsEqual(seg.GetInteriorAngle(), M_PI));
			seg.SetMidOrdinate(100);
			Assert::IsTrue(IsEqual(seg.GetInteriorAngle(), TWO_PI));

			seg.SetInteriorAngle(PI_OVER_2);
			Assert::IsTrue(IsEqual(seg.GetMidOrdinate(), 50 * (1 - cos(M_PI / 4))));
			Assert::IsTrue(IsEqual(seg.GetInteriorAngle(), PI_OVER_2));
			Assert::IsTrue(seg.GetCenter() == Point2d(0, 0)); // the center stays put

			// a flat segment of a large circle still has a chord: 2 sqrt(2 R mo - mo^2)
			CircularSegment flat(Point2d(0, 0), 10000, 0.001, 0);
			Assert::IsTrue(0 < flat.GetInteriorAngle());
			Assert::IsTrue(IsEqual(flat.GetChord().Length(), 2 * sqrt(2 * 10000 * 0.001 - 0.001 * 0.001)));
		}

		TEST_METHOD(NoArea)
		{
			// a default segment (no radius) and one with no mid-ordinate are the hook point
			for (const auto& seg : { CircularSegment(), CircularSegment(Point2d(0, 0), 50, 0, 0) })
			{
				Point2d hook = *seg.GetHookPoint();
				Assert::IsTrue(IsZero(seg.GetProperties().GetArea()));
				auto box = seg.GetBoundingBox();
				Assert::IsTrue(box.Left() == hook.X() && box.Right() == hook.X() && box.Top() == hook.Y() && box.Bottom() == hook.Y());
				Assert::IsFalse(seg.PointInShape(hook));
				Assert::IsTrue(seg.GetPolyPoints().empty());
				Assert::IsTrue(IsZero(seg.GetPerimeter()));
				Assert::IsNull(seg.CreateClippedShape(Line2d(Point2d(-100, 0), Point2d(100, 0)), Line2d::Side::Left).get());
			}
			Assert::IsTrue(*CircularSegment(Point2d(0, 0), 50, 0, 0).GetHookPoint() == Point2d(50, 0));
		}

		TEST_METHOD(OffsetAndRotate)
		{
			CircularSegment seg(Point2d(10, 10), 10, 5, 0);
			seg.Rotate(Point2d(0, 0), PI_OVER_2);
			Assert::IsTrue(seg.GetCenter() == Point2d(-10, 10));
			Assert::IsTrue(IsEqual(seg.GetRotation(), PI_OVER_2));
			seg.Rotate(Point2d(-10, 10), TWO_PI); // the rotation stays in 0 to 2PI
			Assert::IsTrue(IsEqual(seg.GetRotation(), PI_OVER_2));
			seg.Offset(Size2d(1, 2));
			Assert::IsTrue(seg.GetCenter() == Point2d(-9, 12));
			Assert::IsTrue(*seg.GetHookPoint() == Point2d(-9, 17));
		}

		TEST_METHOD(FurthestPoint)
		{
			// a half circle, radius 50 centred at (10,10), bulging toward 45 degrees: its chord ends are
			// (10 +/- 25 sqrt2, 10 -/+ 25 sqrt2) and the top of the circle, (10,60), is on its arc
			CircularSegment seg(Point2d(10, 10), 50, 50, M_PI / 4);
			Float64 lowEnd = 10 - 25 * M_SQRT2;
			Line2d below(Point2d(-100, -70), Point2d(100, -70));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(below, Line2d::Side::Right), -(lowEnd + 70)));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(below, Line2d::Side::Left), 130.0));
			auto [p, d] = seg.GetFurthestPoint(below, Line2d::Side::Left);
			Assert::IsTrue(p == Point2d(10, 60));
			Line2d belowReversed(Point2d(100, -70), Point2d(-100, -70));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(belowReversed, Line2d::Side::Right), 130.0));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(belowReversed, Line2d::Side::Left), -(lowEnd + 70)));
			Line2d above(Point2d(-100, 90), Point2d(100, 90));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(above, Line2d::Side::Right), 90 - lowEnd));
			Assert::IsTrue(IsEqual(seg.GetFurthestDistance(above, Line2d::Side::Left), -30.0));

			// a thin cap, radius 50, mid-ordinate 5, bulging toward +X: x from 45 to 50, its chord ends at y = +/-50 sin(acos(0.9))
			// The circle's lowest point, (0,-50), isn't on the cap (it used to be returned, 50 instead of 21.79)
			CircularSegment cap(Point2d(0, 0), 50, 5, 0);
			Float64 y = 50 * sqrt(1 - 0.81);
			Line2d xAxis(Point2d(-100, 0), Point2d(100, 0));
			std::tie(p, d) = cap.GetFurthestPoint(xAxis, Line2d::Side::Right);
			Assert::IsTrue(IsEqual(d, y));
			Assert::IsTrue(p == Point2d(45, -y));
			std::tie(p, d) = cap.GetFurthestPoint(xAxis, Line2d::Side::Left);
			Assert::IsTrue(IsEqual(d, y));
			Assert::IsTrue(p == Point2d(45, y));
			Line2d x100(Point2d(100, -100), Point2d(100, 100)); // its right side is +X
			std::tie(p, d) = cap.GetFurthestPoint(x100, Line2d::Side::Right);
			Assert::IsTrue(IsEqual(d, -50.0));
			Assert::IsTrue(p == Point2d(50, 0));
			Assert::IsTrue(IsEqual(cap.GetFurthestDistance(x100, Line2d::Side::Left), 55.0));
		}

		TEST_METHOD(ClipWithRect)
		{
			// a half circle, radius 10 centred at (0,0), bulging toward +X: x from 0 to 10, y from -10 to 10
			CircularSegment seg(Point2d(0, 0), 10, 10, 0);
			Assert::IsTrue(IsEqual(seg.CreateClippedShape(Rect2d(-1, -11, 11, 11))->GetProperties().GetArea(), M_PI * 50));
			// clipped away by each edge of the rectangle in turn: top, right, bottom and left
			Assert::IsNull(seg.CreateClippedShape(Rect2d(-5, -30, 5, -20)).get());
			Assert::IsNull(seg.CreateClippedShape(Rect2d(-30, -5, -20, 5)).get());
			Assert::IsNull(seg.CreateClippedShape(Rect2d(-5, 20, 5, 30)).get());
			Assert::IsNull(seg.CreateClippedShape(Rect2d(20, -5, 30, 5)).get());
		}

      TEST_METHOD(Reflect)
      {
         // a half disc above the x axis, its chord on the x axis
         CircularSegment seg(Point2d(0, 0), 10, 10, PI_OVER_2);
         Float64 yc = seg.GetProperties().GetCentroid().Y();
         Assert::IsTrue(0 < yc);

         seg.Reflect(Line2d(Point2d(0, 0), Point2d(1, 0))); // across the x axis: below it
         Assert::IsTrue(IsEqual(seg.GetProperties().GetCentroid().Y(), -yc));
         Assert::IsTrue(IsEqual(seg.GetRotation(), -PI_OVER_2) || IsEqual(seg.GetRotation(), 3 * PI_OVER_2));
         seg.SetRadius(10); // a rebuild keeps the reflection
         Assert::IsTrue(IsEqual(seg.GetProperties().GetCentroid().Y(), -yc));

         seg.Reflect(Line2d(Point2d(5, 0), Point2d(5, 1))); // across x = 5
         Assert::IsTrue(*seg.GetHookPoint() == Point2d(10, 0));
         Assert::IsTrue(IsEqual(seg.GetProperties().GetCentroid().Y(), -yc));
         Assert::IsTrue(IsEqual(seg.GetProperties().GetCentroid().X(), 10.0));
      }

      TEST_METHOD(BoundingBox)
      {
         // the box around closely spaced points on the exact arc, for shallow, half and deep segments in every direction
         const Float64 R = 50;
         const Point2d center(10, 20);
         for (Float64 mo : { 5.0, 30.0, 50.0, 80.0, 95.0 })
         {
            for (int i = 0; i < 24; i++)
            {
               Float64 rotation = i * TWO_PI / 24;
               CircularSegment seg(center, R, mo, rotation);
               Float64 halfAngle = acos((R - mo) / R);
               Float64 left = DBL_MAX, bottom = DBL_MAX, right = -DBL_MAX, top = -DBL_MAX;
               const int n = 5000;
               for (int j = 0; j <= n; j++)
               {
                  Float64 a = rotation - halfAngle + 2 * halfAngle * j / n;
                  left = min(left, 10 + R * cos(a));
                  right = max(right, 10 + R * cos(a));
                  bottom = min(bottom, 20 + R * sin(a));
                  top = max(top, 20 + R * sin(a));
               }
               auto box = seg.GetBoundingBox();
               Assert::IsTrue(IsEqual(box.Left(), left, 0.001));
               Assert::IsTrue(IsEqual(box.Right(), right, 0.001));
               Assert::IsTrue(IsEqual(box.Bottom(), bottom, 0.001));
               Assert::IsTrue(IsEqual(box.Top(), top, 0.001));
            }
         }
      }

      TEST_METHOD(ClipRotatedSegment)
      {
         // bulging up, y from -10 to 50; what is above y = 40 is a segment, 10 deep, bulging up
         CircularSegment seg(Point2d(0, 0), 50, 60, PI_OVER_2);
         Line2d line(Point2d(100, 40), Point2d(-100, 40)); // its left is down
         auto shape = seg.CreateClippedShape(line, Line2d::Side::Left);
         auto* clip = dynamic_cast<CircularSegment*>(shape.get());
         Assert::IsNotNull(clip);
         Assert::IsTrue(clip->GetCenter() == Point2d(0, 0));
         Assert::IsTrue(IsEqual(clip->GetRadius(), 50.0));
         Assert::IsTrue(IsEqual(clip->GetMidOrdinate(), 10.0));
         Assert::IsTrue(*clip->GetHookPoint() == Point2d(0, 40));
         auto box = clip->GetBoundingBox();
         Assert::IsTrue(box == Rect2d(-30, 40, 30, 50));
      }

      TEST_METHOD(ClipLineBetweenCenterAndSegment)
      {
         // a cap, x from 45 to 50; the line x = 20 cuts the circle, not the cap, and has the center on its other side
         CircularSegment cap(Point2d(0, 0), 50, 5, 0);
         Line2d line(Point2d(20, -100), Point2d(20, 100)); // its left is -X
         auto kept = cap.CreateClippedShape(line, Line2d::Side::Left);
         Assert::IsNotNull(kept.get());
         Assert::IsTrue(IsEqual(kept->GetProperties().GetArea(), cap.GetProperties().GetArea()));
         Assert::IsNull(cap.CreateClippedShape(line, Line2d::Side::Right).get());
      }
	};
}
