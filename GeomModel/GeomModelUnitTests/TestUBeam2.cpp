#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestUBeam2)
	{
	public:
		
		UBeam2 GetTestBeam()
		{
			// Use some real dimensions (TXDOT U40 girder)
			UBeam2 beam;
			beam.SetW1(55);
			beam.SetW2(89);
			beam.SetW3(3);
			beam.SetW4(0.375);
			beam.SetW5(8.25);
			beam.SetW6(15.75);
			beam.SetW7(1.75);
			beam.SetD1(40);
			beam.SetD2(8.25);
			beam.SetD3(3);
			beam.SetD4(0.875);
			beam.SetD5(5.875);
			beam.SetD6(21.625);
			beam.SetC1(0.0);
			return beam;
		}

		TEST_METHOD(VerticalWebs)
		{
			// W2 = W1 + 2 W5 with W4 = 0: the webs are vertical, so the slope is DBL_MAX and the horizontal width of a web
			// is its thickness. The outline is 48 in wide and deep with a 2 in x 2 in ledge at each top outer corner (W5, D5);
			// the top flange (W6) reaches 1 in past the 7 in web, then slopes to it over 6 in (W7, D6)
			UBeam2 beam;
			beam.SetW1(48.0);
			beam.SetW2(52.0);
			beam.SetW3(12.0);
			beam.SetW4(0.0);
			beam.SetW5(2.0);
			beam.SetW6(8.0);
			beam.SetW7(1.0);
			beam.SetD1(48.0);
			beam.SetD2(6.0);
			beam.SetD3(6.0);
			beam.SetD4(0.0);
			beam.SetD5(2.0);
			beam.SetD6(6.0);
			beam.SetC1(0.0);

			auto points = beam.GetPolyPoints();
			for (const auto& p : points)
			{
				Assert::IsTrue(std::isfinite(p.X()) && std::isfinite(p.Y()));
			}
			Assert::IsTrue(beam.GetBoundingBox() == Rect2d(-26.0, 0.0, 26.0, 48.0));

			// 48 in square less the void between the webs (34 in wide above the bottom fillets, 12 in up, narrowing to 10 in
			// at the top of the bottom flange, 6 in up), plus the two ledges, less the 1 in x 6 in triangles where the top
			// flanges slope to the webs
			auto props = beam.GetProperties();
			Assert::IsTrue(IsEqual(props.GetArea(), 950.0, 0.001));
			Assert::IsTrue(IsEqual(props.GetCentroid().X(), 0.0));
			Assert::IsTrue(IsEqual(props.GetCentroid().Y(), (17692.0 - 6.0 * 46.0) / 950.0, 0.001));

			// the webs are 7 in thick, so their centerlines are 3.5 in inside the outer faces
			Assert::IsTrue(IsEqual(beam.GetT(), 7.0));
			Assert::IsTrue(IsEqual(beam.GetWebLocation(0), -20.5));
			Assert::IsTrue(IsEqual(beam.GetWebLocation(1), 20.5));
			Assert::IsTrue(IsEqual(beam.GetWebSpacing(), 41.0));
		}

		TEST_METHOD(BoundingBox)
		{
			auto beam = GetTestBeam();
			auto box = beam.GetBoundingBox();

			Assert::IsTrue(IsEqual(box.Left(), -44.5));
			Assert::IsTrue(IsEqual(box.Right(), 44.5));
			Assert::IsTrue(IsEqual(box.Top(), 40.00));
			Assert::IsTrue(IsEqual(box.Bottom(), 0.00));
		}

		TEST_METHOD(ShapeProperties)
		{
			auto beam = GetTestBeam();
			auto props = beam.GetProperties();
			Assert::IsTrue(IsEqual(props.GetArea(), 978.1015625));
			Assert::IsTrue(IsEqual(props.GetIxx(), 183371.372367286));
			Assert::IsTrue(IsEqual(props.GetIyy(), 672244.006479706));
			Assert::IsTrue(IsEqual(props.GetIxy(), 0.0));
			Assert::IsTrue(IsEqual(props.GetCentroid().X(), 0.0));
			Assert::IsTrue(IsEqual(props.GetCentroid().Y(), 16.3516905452245));
			Assert::IsTrue(props.GetCoordinateSystem() == ShapeProperties::CoordinateSystemType::Centroidal);
			Assert::IsTrue(IsEqual(props.GetXleft(), 44.5));
			Assert::IsTrue(IsEqual(props.GetXright(), 44.5));
			Assert::IsTrue(IsEqual(props.GetYtop(), 23.6483094547755));
			Assert::IsTrue(IsEqual(props.GetYbottom(), 16.3516905452245));

			Assert::IsTrue(IsEqual(beam.GetPerimeter(), 294.425976857583));

			Assert::IsTrue(IsEqual(beam.GetHeight(), 40.0));

			Assert::IsTrue(IsEqual(beam.GetSlope(0), -3.970149));
			Assert::IsTrue(IsEqual(beam.GetSlope(1), 3.970149));

			Assert::IsTrue(IsEqual(beam.GetTopWidth(), 89.0));

			Assert::IsTrue(beam.GetTopFlangeCount() == 2);
			Assert::IsTrue(IsEqual(beam.GetTopFlangeWidth(0), 15.75));
			Assert::IsTrue(IsEqual(beam.GetTopFlangeWidth(1), 15.75));

			Assert::IsTrue(IsEqual(beam.GetWebSpacing(), 70.022086466165405));

			Assert::IsTrue(beam.GetWebCount() == 2);
			Assert::IsTrue(IsEqual(beam.GetWebLocation(0), -35.011043233082702));
			Assert::IsTrue(IsEqual(beam.GetWebLocation(1), 35.011043233082702));
		}

		TEST_METHOD(FurthestDistance)
		{
			auto beam = GetTestBeam();
			// Shape on right
			Point2d p1(0, 20);
			Point2d p2(100, 20);
			Line2d line(p1, p2);

			Assert::IsTrue(IsEqual(beam.GetFurthestDistance(line, Line2d::Side::Right), 20.000));

			// shape on left
			p1.Move(0, -20);
			p2.Move(100, -20);
			line.ThroughPoints(p1, p2);
			Assert::IsTrue(IsEqual(beam.GetFurthestDistance(line, Line2d::Side::Right), -20.000));
		}

		TEST_METHOD(PolyPoints)
		{
			auto beam = GetTestBeam();
			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points.size() == 19);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(-27.500000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(-35.875000, 33.250000));
			Assert::IsTrue(points[i++] == Point2d(-44.125000, 34.125000));
			Assert::IsTrue(points[i++] == Point2d(-44.500000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(-28.750000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(-27.000000, 18.375000));
			Assert::IsTrue(points[i++] == Point2d(-25.205357, 11.250000));
			Assert::IsTrue(points[i++] == Point2d(-22.205357, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(22.205357, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(25.205357, 11.250000));
			Assert::IsTrue(points[i++] == Point2d(27.000000, 18.375000));
			Assert::IsTrue(points[i++] == Point2d(28.750000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(44.500000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(44.125000, 34.125000));
			Assert::IsTrue(points[i++] == Point2d(35.875000, 33.250000));
			Assert::IsTrue(points[i++] == Point2d(27.500000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(Clone)
		{
			auto beam = GetTestBeam();
			auto beamClone(beam);
			Assert::AreEqual(beam.GetW1(), 55.0);
			Assert::AreEqual(beam.GetW2(), 89.0);
			Assert::AreEqual(beam.GetW3(), 3.0);
			Assert::AreEqual(beam.GetW4(), 0.375);
			Assert::AreEqual(beam.GetW5(), 8.25);
			Assert::AreEqual(beam.GetW6(), 15.75);
			Assert::AreEqual(beam.GetW7(), 1.75);
			Assert::AreEqual(beam.GetD1(), 40.0);
			Assert::AreEqual(beam.GetD2(), 8.25);
			Assert::AreEqual(beam.GetD3(), 3.0);
			Assert::AreEqual(beam.GetD4(), 0.875);
			Assert::AreEqual(beam.GetD5(), 5.875);
			Assert::AreEqual(beam.GetD6(), 21.625);
			Assert::AreEqual(beam.GetC1(), 0.0);
		}

		TEST_METHOD(PointInShape)
		{
			auto beam = GetTestBeam();
			Point2d pnt(0, 0.5);
			Assert::IsTrue(beam.PointInShape(pnt));

			pnt.Move(500, 500);
			Assert::IsFalse(beam.PointInShape(pnt));

			pnt.Move(0, 0); // Point on perimeter
			Assert::IsFalse(beam.PointInShape(pnt));
		}

		TEST_METHOD(ClipWithLine)
		{
			auto beam = GetTestBeam();

			// setup clipping line
			Point2d p1(-50, 0.50);
			Point2d p2(50, 0.50);
			Line2d clipLine(p1, p2);

			auto clip = beam.CreateClippedShape(clipLine, Line2d::Side::Left);
			Assert::IsTrue(clip != nullptr);

			auto points = clip->GetPolyPoints();
			points = clip->GetPolyPoints();
			Assert::IsTrue(points.size() == 6);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(-27.500000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(-27.625940, 0.500000));
			Assert::IsTrue(points[i++] == Point2d(27.625940, 0.500000));
			Assert::IsTrue(points[i++] == Point2d(27.500000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(i == points.size());

			// clip in other direction
			clipLine.ThroughPoints(p2, p1);

			clip = beam.CreateClippedShape(clipLine, Line2d::Side::Left);
			Assert::IsTrue(clip != nullptr);

			points = clip->GetPolyPoints();
			Assert::IsTrue(points.size() == 17);

			i = 0;
			Assert::IsTrue(points[i++] == Point2d(-27.625940, 0.500000));
			Assert::IsTrue(points[i++] == Point2d(-35.875000, 33.250000));
			Assert::IsTrue(points[i++] == Point2d(-44.125000, 34.125000));
			Assert::IsTrue(points[i++] == Point2d(-44.500000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(-28.750000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(-27.000000, 18.375000));
			Assert::IsTrue(points[i++] == Point2d(-25.205357, 11.250000));
			Assert::IsTrue(points[i++] == Point2d(-22.205357, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(22.205357, 8.250000));
			Assert::IsTrue(points[i++] == Point2d(25.205357, 11.250000));
			Assert::IsTrue(points[i++] == Point2d(27.000000, 18.375000));
			Assert::IsTrue(points[i++] == Point2d(28.750000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(44.500000, 40.000000));
			Assert::IsTrue(points[i++] == Point2d(44.125000, 34.125000));
			Assert::IsTrue(points[i++] == Point2d(35.875000, 33.250000));
			Assert::IsTrue(points[i++] == Point2d(27.625940, 0.500000));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(ClipIn)
		{
			auto beam = GetTestBeam();
			Rect2d clipRect(-100, 0.5, 100, 0.6);
			auto clip = beam.CreateClippedShape(clipRect);
			Assert::IsNotNull(clip.get());

			auto points = clip->GetPolyPoints();
			Assert::IsTrue(points.size() == 4);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(-27.625940, 0.500000));
			Assert::IsTrue(points[i++] == Point2d(-27.651128, 0.600000));
			Assert::IsTrue(points[i++] == Point2d(27.651128, 0.600000));
			Assert::IsTrue(points[i++] == Point2d(27.625940, 0.500000));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(HookPoint)
		{
			// Test hook point behavior
			auto beam = GetTestBeam();
			Assert::IsTrue(TestHookPoint(beam));
		}

		TEST_METHOD(Move)
		{
			auto beam = GetTestBeam();
			auto props = beam.GetProperties();

			// Get moment of inertia about CG before move
			// These properties should be invariant
			Float64 area = props.GetArea();
			Float64 Ixx = props.GetIxx();
			Float64 Iyy = props.GetIyy();
			Float64 Ixy = props.GetIxy();

			Point2d from(0, 0);
			Point2d to(100, 100);

			beam.Move(from, to);
			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points.size() == 19);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(100.000000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(72.500000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(64.125000, 133.250000));
			Assert::IsTrue(points[i++] == Point2d(55.875000, 134.125000));
			Assert::IsTrue(points[i++] == Point2d(55.500000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(71.250000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(73.000000, 118.375000));
			Assert::IsTrue(points[i++] == Point2d(74.794643, 111.250000));
			Assert::IsTrue(points[i++] == Point2d(77.794643, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(100.000000, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(122.205357, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(125.205357, 111.250000));
			Assert::IsTrue(points[i++] == Point2d(127.000000, 118.375000));
			Assert::IsTrue(points[i++] == Point2d(128.750000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(144.500000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(144.125000, 134.125000));
			Assert::IsTrue(points[i++] == Point2d(135.875000, 133.250000));
			Assert::IsTrue(points[i++] == Point2d(127.500000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(100.000000, 100.000000));
			Assert::IsTrue(i == points.size());

			props = beam.GetProperties();
			Assert::IsTrue(IsEqual(props.GetArea(), area, 0.01));
			Assert::IsTrue(IsEqual(props.GetIxx(), Ixx, 0.01));
			Assert::IsTrue(IsEqual(props.GetIyy(), Iyy, 0.01));
			Assert::IsTrue(IsEqual(props.GetIxy(), Ixy, 0.01));
		}

		TEST_METHOD(Offset)
		{
			auto beam = GetTestBeam();
			auto props = beam.GetProperties();

			// Get moment of inertia about CG before move
			// These properties should be invariant
			Float64 area = props.GetArea();
			Float64 Ixx = props.GetIxx();
			Float64 Iyy = props.GetIyy();
			Float64 Ixy = props.GetIxy();

			Size2d size(100, 100);
			beam.Offset(size);
			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points.size() == 19);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(100.000000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(72.500000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(64.125000, 133.250000));
			Assert::IsTrue(points[i++] == Point2d(55.875000, 134.125000));
			Assert::IsTrue(points[i++] == Point2d(55.500000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(71.250000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(73.000000, 118.375000));
			Assert::IsTrue(points[i++] == Point2d(74.794643, 111.250000));
			Assert::IsTrue(points[i++] == Point2d(77.794643, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(100.000000, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(122.205357, 108.250000));
			Assert::IsTrue(points[i++] == Point2d(125.205357, 111.250000));
			Assert::IsTrue(points[i++] == Point2d(127.000000, 118.375000));
			Assert::IsTrue(points[i++] == Point2d(128.750000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(144.500000, 140.000000));
			Assert::IsTrue(points[i++] == Point2d(144.125000, 134.125000));
			Assert::IsTrue(points[i++] == Point2d(135.875000, 133.250000));
			Assert::IsTrue(points[i++] == Point2d(127.500000, 100.000000));
			Assert::IsTrue(points[i++] == Point2d(100.000000, 100.000000));
			Assert::IsTrue(i == points.size());

			props = beam.GetProperties();
			Assert::IsTrue(IsEqual(props.GetArea(), area, 0.01));
			Assert::IsTrue(IsEqual(props.GetIxx(), Ixx, 0.01));
			Assert::IsTrue(IsEqual(props.GetIyy(), Iyy, 0.01));
			Assert::IsTrue(IsEqual(props.GetIxy(), Ixy, 0.01));
		}

		TEST_METHOD(LocatorPoint)
		{
			auto beam = GetTestBeam();

			auto hookPnt = beam.GetHookPoint();

			// BottomLeft
			hookPnt->Move(0, 0);
			Point2d to(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::BottomLeft, to);
			auto from = beam.GetLocatorPoint(Shape::LocatorPoint::BottomLeft);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(144.5, 100.0));

			// BottomCenter
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::BottomCenter, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::BottomCenter);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));

			// BottomRight
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::BottomRight, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::BottomRight);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(55.5, 100.0));

			// CenterLeft
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterLeft, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterLeft);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(144.5, 80.0));

			// CenterCenter
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterCenter, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterCenter);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 80.0));

			// CenterRight
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterRight, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterRight);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(55.5, 80.0));

			// TopLeft
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopLeft, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopLeft);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(144.5, 60.0));

			// TopCenter
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopCenter, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopCenter);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 60.0));

			// TopRight
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopRight, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopRight);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(55.5, 60.0));

			// HookPoint
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::HookPoint, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::HookPoint);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 100.0));
		}

		TEST_METHOD(Rotate)
		{
			auto beam = GetTestBeam();
			auto hookPnt = beam.GetHookPoint();
			hookPnt->Move(0, 0);

			Point2d c(0, 0);

			beam.Rotate(c, M_PI);

			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points.size() == 19);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(27.500000, -0.000000));
			Assert::IsTrue(points[i++] == Point2d(35.875000, -33.250000));
			Assert::IsTrue(points[i++] == Point2d(44.125000, -34.125000));
			Assert::IsTrue(points[i++] == Point2d(44.500000, -40.000000));
			Assert::IsTrue(points[i++] == Point2d(28.750000, -40.000000));
			Assert::IsTrue(points[i++] == Point2d(27.000000, -18.375000));
			Assert::IsTrue(points[i++] == Point2d(25.205357, -11.250000));
			Assert::IsTrue(points[i++] == Point2d(22.205357, -8.250000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, -8.250000));
			Assert::IsTrue(points[i++] == Point2d(-22.205357, -8.250000));
			Assert::IsTrue(points[i++] == Point2d(-25.205357, -11.250000));
			Assert::IsTrue(points[i++] == Point2d(-27.000000, -18.375000));
			Assert::IsTrue(points[i++] == Point2d(-28.750000, -40.000000));
			Assert::IsTrue(points[i++] == Point2d(-44.500000, -40.000000));
			Assert::IsTrue(points[i++] == Point2d(-44.125000, -34.125000));
			Assert::IsTrue(points[i++] == Point2d(-35.875000, -33.250000));
			Assert::IsTrue(points[i++] == Point2d(-27.500000, 0.000000));
			Assert::IsTrue(points[i++] == Point2d(0.000000, 0.000000));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(Constructor)
		{
			auto hook = std::make_shared<Point2d>(10, 20);
			UBeam2 beam(55, 89, 3, 0.375, 8.25, 15.75, 1.75, 40, 8.25, 3, 0.875, 5.875, 21.625, 0.0, hook);
			Assert::IsTrue(*beam.GetHookPoint() == Point2d(10, 20));
			Assert::IsTrue(IsEqual(beam.GetProperties().GetArea(), GetTestBeam().GetProperties().GetArea()));
		}

		TEST_METHOD(BeamProperties)
		{
			auto beam = GetTestBeam();
			Float64 T = beam.GetT();
			Assert::AreEqual((MatingSurfaceIndexType)2, beam.GetMatingSurfaceCount());
			for (MatingSurfaceIndexType i = 0; i < 2; i++)
			{
				Float64 sign = (i == 0 ? -1.0 : 1.0);
				// one mating surface per web: its top flange, centred W2/2 - W6/2 from the CL
				Assert::IsTrue(IsEqual(beam.GetMatingSurfaceWidth(i), 15.75));
				Assert::IsTrue(IsEqual(beam.GetMatingSurfaceLocation(i), sign * (44.5 - 7.875)));
			}
			Assert::AreEqual((IndexType)2, beam.GetWebCount());
			Assert::IsTrue(IsEqual(beam.GetShearWidth(), 2 * T));
			Assert::IsTrue(IsEqual(beam.GetAvgWebWidth(), T));
			Assert::IsTrue(IsEqual(beam.GetMinWebWidth(), T));
			Assert::IsTrue(IsEqual(beam.GetMinBottomFlangeThickness(), 8.25));
			Assert::IsTrue(IsEqual(beam.GetMinTopFlangeThickness(), 5.875));

			auto clone = beam.CreateClone();
			Assert::IsTrue(IsEqual(clone->GetProperties().GetArea(), beam.GetProperties().GetArea()));
		}

		TEST_METHOD(WebPlanes)
		{
			auto beam = GetTestBeam();
			Float64 m = beam.GetSlope(1);
			Float64 t = beam.GetT() * sqrt(1 + 1 / (m * m)) / 2;
			for (WebIndexType i = 0; i < 2; i++)
			{
				Float64 sign = (i == 0 ? -1.0 : 1.0);
				auto plane = beam.GetWebPlane(i);
				Assert::IsTrue(IsEqual(plane.GetZ(0, 0), sign * (27.5 - t)));
				Assert::IsTrue(IsEqual(plane.GetZ(0, 40), beam.GetWebLocation(i)));
				Assert::IsTrue(IsEqual(plane.GetZ(100, 40), beam.GetWebLocation(i)));
			}
		}

		TEST_METHOD(OutlineOnly)
		{
			auto beam = GetTestBeam();
			Assert::IsFalse(beam.UseOutlineOnly());
			beam.UseOutlineOnly(true);
			Assert::IsTrue(beam.UseOutlineOnly());

			// the outline: (0,0), (-27.5,0), (-35.875,33.25), (-44.125,34.125), (-44.5,40), (0,40) and its mirror
			Assert::IsTrue(IsEqual(beam.GetProperties().GetArea(), 2697.890625));

			// each top flange (mating surface) is half the top; the two make the whole top
			for (IndexType i = 0; i < 2; i++)
			{
				Float64 sign = (i == 0 ? -1.0 : 1.0);
				Assert::IsTrue(IsEqual(beam.GetTopFlangeWidth(i), 44.5));
				Assert::IsTrue(IsEqual(beam.GetTopFlangeLocation(i), sign * 22.25)); // the centre of the half
				Assert::IsTrue(IsEqual(beam.GetMatingSurfaceWidth(i), 44.5));
			}

			// 0.5 chamfers at the bottom corners and at the outside of the top flange: each removes
			// a triangle of two 0.5 sides and the corner's angle between them
			beam.SetC1(0.5);
			Assert::IsTrue(IsEqual(beam.GetProperties().GetArea(), 2697.401775825939));
			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points[1] == Point2d(-27.0, 0));
			Assert::IsTrue(IsEqual(points[2].Distance(Point2d(-27.5, 0)), 0.5));
		}

      TEST_METHOD(Assignment)
      {
         auto beam = GetTestBeam();
         auto box = beam.GetBoundingBox();
         auto area = beam.GetProperties().GetArea();
         Assert::IsTrue(0.0 < area);

         WBFL::Geometry::UBeam2 assigned;
         assigned = beam;
         beam.Offset(Size2d(100, 50)); // the copy has its own hook point, so it stays
         Assert::IsTrue(assigned.GetBoundingBox() == box);
         Assert::IsTrue(IsEqual(assigned.GetProperties().GetArea(), area));
         Assert::IsTrue(IsEqual(beam.GetBoundingBox().Left(), box.Left() + 100));
      }
	};
}
