#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestVoidedSlab)
	{
	public:
		
		VoidedSlab GetTestBeam()
		{
			VoidedSlab beam;

			// Use some real dimensions (WSDOT 1'-6" Voided Slab)
			beam.SetHeight(18);
			beam.SetWidth(48);
			beam.SetVoidSpacing(12.5);
			beam.SetVoidDiameter(0.833);
			beam.SetVoidCount(3);
			return beam;
		}

		TEST_METHOD(BoundingBox)
		{
			auto beam = GetTestBeam();
			auto box = beam.GetBoundingBox();

			Assert::IsTrue(IsEqual(box.Left(), -24.0));
			Assert::IsTrue(IsEqual(box.Right(), 24.0));
			Assert::IsTrue(IsEqual(box.Top(), 18.0));
			Assert::IsTrue(IsEqual(box.Bottom(), 0.0));
		}

		TEST_METHOD(ShapeProperties)
		{
			auto beam = GetTestBeam();
			auto props = beam.GetProperties();
			Assert::IsTrue(IsEqual(props.GetArea(), 862.365062561));
			Assert::IsTrue(IsEqual(props.GetIxx(), 23327.929095931002));
			Assert::IsTrue(IsEqual(props.GetIyy(), 165717.62311274296));
			Assert::IsTrue(IsEqual(props.GetIxy(), 0.0));
			Assert::IsTrue(IsEqual(props.GetCentroid().X(), 0.0));
			Assert::IsTrue(IsEqual(props.GetCentroid().Y(), 9.0));
			Assert::IsTrue(props.GetCoordinateSystem() == ShapeProperties::CoordinateSystemType::Centroidal);
			Assert::IsTrue(IsEqual(props.GetXleft(), 24.0));
			Assert::IsTrue(IsEqual(props.GetXright(), 24.0));
			Assert::IsTrue(IsEqual(props.GetYtop(), 9.0));
			Assert::IsTrue(IsEqual(props.GetYbottom(), 9.0));

			Assert::IsTrue(IsEqual(beam.GetPerimeter(), 132.));
		}

		TEST_METHOD(FurthestDistance)
		{
			auto beam = GetTestBeam();
			Point2d p1(0, 20);
			Point2d p2(100, 20);
			Line2d line(p1, p2);

			// Shape on right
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
			Assert::IsTrue(points.size() == 4);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(24, 0));
			Assert::IsTrue(points[i++] == Point2d(-24, 0));
			Assert::IsTrue(points[i++] == Point2d(-24, 18));
			Assert::IsTrue(points[i++] == Point2d(24, 18));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(Clone)
		{
			auto beam = GetTestBeam();
			auto beamClone(beam);
			Assert::AreEqual(beamClone.GetHeight(), 18.0);
			Assert::AreEqual(beamClone.GetWidth(), 48.0);
			Assert::AreEqual(beamClone.GetVoidSpacing(), 12.5);
			Assert::AreEqual(beamClone.GetVoidDiameter(), 0.833);
			Assert::AreEqual(beamClone.GetVoidCount(), (IndexType)3);
		}

		TEST_METHOD(PointInShape)
		{
			auto beam = GetTestBeam();
			Point2d pnt(0, 1.0);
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
			Assert::IsTrue(points.size() == 5);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(24, 0));
			Assert::IsTrue(points[i++] == Point2d(-24, 0));
			Assert::IsTrue(points[i++] == Point2d(-24, 0.5));
			Assert::IsTrue(points[i++] == Point2d(24, 0.5));
			Assert::IsTrue(points[i++] == Point2d(24, 0));
			Assert::IsTrue(i == points.size());

			// clip in other direction
			clipLine.ThroughPoints(p2, p1);

			clip = beam.CreateClippedShape(clipLine, Line2d::Side::Left);
			Assert::IsTrue(clip != nullptr);

			points = clip->GetPolyPoints();
			Assert::IsTrue(points.size() == 4);

			i = 0;
			Assert::IsTrue(points[i++] == Point2d(-24, 0.5));
			Assert::IsTrue(points[i++] == Point2d(-24, 18));
			Assert::IsTrue(points[i++] == Point2d(24, 18));
			Assert::IsTrue(points[i++] == Point2d(24, 0.5));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(ClipIn)
		{
			auto beam = GetTestBeam();
			Rect2d clipRect(-100, 1.5, 100, 16.5);
			auto clip = beam.CreateClippedShape(clipRect);
			Assert::IsNotNull(clip.get());

			auto points = clip->GetPolyPoints();
			Assert::IsTrue(points.size() == 4);

			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(-24, 1.5));
			Assert::IsTrue(points[i++] == Point2d(-24, 16.5));
			Assert::IsTrue(points[i++] == Point2d(24, 16.5));
			Assert::IsTrue(points[i++] == Point2d(24, 1.5));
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
			Assert::IsTrue(points.size() == 4);
			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(124, 100));
			Assert::IsTrue(points[i++] == Point2d(76, 100));
			Assert::IsTrue(points[i++] == Point2d(76, 118));
			Assert::IsTrue(points[i++] == Point2d(124, 118));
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
			Assert::IsTrue(points.size() == 4);
			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(124, 100));
			Assert::IsTrue(points[i++] == Point2d(76, 100));
			Assert::IsTrue(points[i++] == Point2d(76, 118));
			Assert::IsTrue(points[i++] == Point2d(124, 118));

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
			Assert::IsTrue(*hookPnt == Point2d(124.0, 100.0));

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
			Assert::IsTrue(*hookPnt == Point2d(76.0, 100.0));

			// CenterLeft
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterLeft, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterLeft);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(124.0, 91.0));

			// CenterCenter
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterCenter, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterCenter);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 91.0));

			// CenterRight
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::CenterRight, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::CenterRight);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(76.0, 91.0));

			// TopLeft
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopLeft, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopLeft);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(124.0, 82.0));

			// TopCenter
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopCenter, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopCenter);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(100.0, 82.0));

			// TopRight
			hookPnt->Move(0, 0);
			to.Move(100, 100);
			beam.SetLocatorPoint(Shape::LocatorPoint::TopRight, to);
			from = beam.GetLocatorPoint(Shape::LocatorPoint::TopRight);
			Assert::IsTrue(from == Point2d(100, 100));
			Assert::IsTrue(*hookPnt == Point2d(76.0, 82.0));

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

			Point2d c(-24, 0);

			beam.Rotate(c, PI_OVER_2);

			auto points = beam.GetPolyPoints();
			Assert::IsTrue(points.size() == 4);
			int i = 0;
			Assert::IsTrue(points[i++] == Point2d(-24, 48));
			Assert::IsTrue(points[i++] == Point2d(-24, 0));
			Assert::IsTrue(points[i++] == Point2d(-42, 0));
			Assert::IsTrue(points[i++] == Point2d(-42, 48));
			Assert::IsTrue(i == points.size());
		}

		TEST_METHOD(Rotate2)
		{
			// there was a bug on shapes implementing ShapeOnCompositeImpl
			// where the hook point did not get moved when the shape was rotated
			// this test confirms the hook points moves
			auto beam = GetTestBeam();
			auto hookPnt_before = *beam.GetHookPoint();
			beam.Rotate(Point2d(5, 5), M_PI / 2);
			auto hookPnt_after = *beam.GetHookPoint();
			Assert::IsFalse(hookPnt_before == hookPnt_after);
		}

      TEST_METHOD(CompositeQueries)
      {
         auto beam = GetTestBeam();
         Line2d top(Point2d(-100, 18), Point2d(100, 18)); // the beam is on its right
         Assert::IsTrue(IsEqual(beam.GetFurthestDistance(top, Line2d::Side::Right), 18.0));
         auto [p, d] = beam.GetFurthestPoint(top, Line2d::Side::Right);
         Assert::IsTrue(IsZero(p.Y()) && IsEqual(d, 18.0));
         Assert::IsTrue(0 < beam.GetPerimeter());

         // Offset(dx, dy) can be called on the beam itself (the beam's own Offset used to hide it)
         beam.Offset(10, 20);
         Assert::IsTrue(*beam.GetHookPoint() == Point2d(10, 20));
         beam.Rotate(10, 20, M_PI);
         Assert::IsTrue(*beam.GetHookPoint() == Point2d(10, 20));
         Assert::IsTrue(IsEqual(beam.GetBoundingBox().Top(), 20.0));
      }

      TEST_METHOD(Assignment)
      {
         auto beam = GetTestBeam();
         auto box = beam.GetBoundingBox();
         auto area = beam.GetProperties().GetArea();
         Assert::IsTrue(0.0 < area);

         WBFL::Geometry::VoidedSlab assigned;
         assigned = beam;
         beam.Offset(Size2d(100, 50)); // the copy has its own hook point, so it stays
         Assert::IsTrue(assigned.GetBoundingBox() == box);
         Assert::IsTrue(IsEqual(assigned.GetProperties().GetArea(), area));
         Assert::IsTrue(IsEqual(beam.GetBoundingBox().Left(), box.Left() + 100));
      }

      TEST_METHOD(SharedHookPoint)
      {
         auto hook = std::make_shared<Point2d>(5, 7);
         VoidedSlab beam(18, 48, 6, 12, 3, hook);
         Assert::IsTrue(IsEqual(beam.GetHeight(), 18.0));
         Assert::IsTrue(IsEqual(beam.GetWidth(), 48.0));
         Assert::IsTrue(IsEqual(beam.GetVoidDiameter(), 6.0));
         Assert::IsTrue(IsEqual(beam.GetVoidSpacing(), 12.0));
         Assert::AreEqual((IndexType)3, beam.GetVoidCount());
         Assert::IsTrue(beam.GetBoundingBox() == Rect2d(-19, 7, 29, 25));
         hook->Move(105, 107); // the beam follows the shared point
         Assert::IsTrue(beam.GetBoundingBox() == Rect2d(81, 107, 129, 125));
      }

      TEST_METHOD(PiecesAndClone)
      {
         auto hook = std::make_shared<Point2d>(5, 7);
         VoidedSlab beam(18, 48, 6, 12, 3, hook);
         Assert::IsTrue(IsEqual(beam.GetSlabShape()->GetProperties().GetArea(), 864.0));
         for (IndexType voidIdx = 0; voidIdx < 3; voidIdx++)
         {
            auto props = beam.GetVoidShape(voidIdx)->GetProperties();
            Assert::IsTrue(IsEqual(props.GetArea(), M_PI * 9));
            Assert::IsTrue(props.GetCentroid() == Point2d(5 - 12 + 12.0 * voidIdx, 16)); // at mid-height
         }

         auto clone = beam.CreateClone();
         Assert::IsNotNull(dynamic_cast<VoidedSlab*>(clone.get()));
         auto box = beam.GetBoundingBox();
         beam.Offset(Size2d(100, 50));
         Assert::IsTrue(clone->GetBoundingBox() == box);
         Assert::IsTrue(IsEqual(clone->GetProperties().GetArea(), 864 - 3 * M_PI * 9));
      }

      TEST_METHOD(Reflect)
      {
         auto beam = GetTestBeam();
         auto area = beam.GetProperties().GetArea();
         beam.Reflect(Line2d(Point2d(100, 0), Point2d(100, 1)));
         Assert::IsTrue(beam.GetBoundingBox() == Rect2d(176, 0, 224, 18));
         Assert::IsTrue(IsEqual(beam.GetProperties().GetArea(), area));
      }

      TEST_METHOD(RebuiltWhenNeeded)
      {
         struct Slab : public VoidedSlab { using ShapeOnCompositeImpl::IsDirty; };
         Slab slab;
         slab.SetHeight(10);
         slab.SetWidth(20);
         Assert::IsTrue(slab.IsDirty());
         Assert::IsTrue(IsEqual(slab.GetProperties().GetArea(), 200.0));
         Assert::IsFalse(slab.IsDirty());
         slab.SetWidth(30);
         Assert::IsTrue(slab.IsDirty());
         Assert::IsTrue(IsEqual(slab.GetProperties().GetArea(), 300.0));
      }
	};
}
