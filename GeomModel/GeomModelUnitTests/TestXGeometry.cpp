#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestXGeometry)
	{
	public:
		TEST_METHOD(Test)
		{
			Assert::ExpectException<XGeometry>([]() {THROW_GEOMETRY(InvalidShape);});

			try
			{
				THROW_GEOMETRY(NoSolutions);
			}
			catch (XGeometry& e)
			{
				Assert::IsTrue(e.GetReasonCode() == XGeometry::Reason::NoSolutions);
				Assert::AreEqual((Int32)XGeometry::Reason::NoSolutions, e.GetReason());
				// the message names the reason in words
				Assert::IsTrue(e.GetErrorMessage().find(_T("There is no solution")) != std::_tstring::npos);
			}
		}

		TEST_METHOD(GetReasonText_EveryReason)
		{
			auto text = [](XGeometry::Reason reason) { return XGeometry(reason, _T("f.cpp"), 1).GetReasonText(); };
			Assert::AreEqual(std::_tstring(_T("The points are at the same place")), text(XGeometry::Reason::CoincidentPoints));
			Assert::AreEqual(std::_tstring(_T("The lines are colinear")), text(XGeometry::Reason::ColinearLines));
			Assert::AreEqual(std::_tstring(_T("The radius is negative")), text(XGeometry::Reason::InvalidRadius));
			Assert::AreEqual(std::_tstring(_T("The mid-ordinate isn't between 0 and twice the radius")), text(XGeometry::Reason::InvalidMidOrdinate));
			Assert::AreEqual(std::_tstring(_T("The shape can't be used here")), text(XGeometry::Reason::InvalidShape));
			Assert::AreEqual(std::_tstring(_T("A dimension of the shape is out of range")), text(XGeometry::Reason::InvalidDimension));
			Assert::AreEqual(std::_tstring(_T("The vector has zero length")), text(XGeometry::Reason::ZeroMagnitude));
			Assert::AreEqual(std::_tstring(_T("There is no solution")), text(XGeometry::Reason::NoSolutions));
			Assert::AreEqual(std::_tstring(_T("The rectangle isn't normalized")), text(XGeometry::Reason::NotNormalized));

			// a value outside the enum gets the generic text
			Assert::IsFalse(text(static_cast<XGeometry::Reason>(99)).empty());
		}

		template <class F>
		static void ExpectReason(XGeometry::Reason reason, F&& f)
		{
			auto e = WBFL::System::ExpectThrow<XGeometry>(std::forward<F>(f));
			Assert::IsTrue(e.GetReasonCode() == reason);
		}

		TEST_METHOD(DegenerateInput)
		{
			// points and lines that don't define what is asked for
			Circle circle;
			ExpectReason(XGeometry::Reason::CoincidentPoints, [&] { circle.ThroughTwoPoints(Point2d(1, 1), Point2d(1, 1)); });
			ExpectReason(XGeometry::Reason::ColinearLines, [&] { circle.ThroughThreePoints(Point2d(0, 0), Point2d(1, 1), Point2d(2, 2)); });
			ExpectReason(XGeometry::Reason::CoincidentPoints, [] { GeometricOperations::PointOnLine(Point2d(1, 1), Point2d(1, 1), 5.0); });

			Line2d line;
			ExpectReason(XGeometry::Reason::ZeroMagnitude, [&] { line.SetImplicit(1.0, Vector2d(0, 0)); });
			ExpectReason(XGeometry::Reason::ZeroMagnitude, [&] { line.SetExplicit(Point2d(1, 1), Vector2d(0, 0)); });
			ExpectReason(XGeometry::Reason::ZeroMagnitude, [&] { Line2d(Point2d(1, 1), Vector2d(0, 0)); }); // (used to be a horizontal line)

			Plane3d plane;
			ExpectReason(XGeometry::Reason::ColinearLines, [&] { plane.ThroughPoints(Point3d(0, 0, 0), Point3d(1, 1, 1), Point3d(2, 2, 2)); });
			ExpectReason(XGeometry::Reason::ColinearLines, [&] { plane.ThroughPoints(Point3d(0, 0, 0), Point3d(0, 0, 0), Point3d(2, 2, 2)); });
		}

		TEST_METHOD(Plane3d_NoSolution)
		{
			Plane3d horizontal(0, 0, 1, -5); // z = 5
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { horizontal.GetX(1, 1); });
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { horizontal.GetY(1, 1); });
			Assert::AreEqual(5.0, horizontal.GetZ(1, 1));

			// a segment parallel to the plane, and one that ends before it
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { horizontal.LineSegmentIntersect(LineSegment3d(0, 0, 1, 1, 1, 1)); });
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { horizontal.LineSegmentIntersect(LineSegment3d(0, 0, 1, 0, 0, 2)); });
			Assert::IsTrue(horizontal.LineSegmentIntersect(LineSegment3d(0, 0, 0, 0, 0, 10)) == Point3d(0, 0, 5));

			// all coefficients zero: not a plane
			Plane3d none(0, 0, 0, 5);
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { none.GetX(1, 1); });
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { none.GetY(1, 1); });
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { none.ShortestDistance(Point3d(1, 1, 1)); });
			ExpectReason(XGeometry::Reason::NoSolutions, [&] { none.PointOnPlaneNearest(Point3d(1, 1, 1)); });
		}
	};
}
