#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestXCoordGeom)
	{
	public:
		TEST_METHOD(Throw_CarriesTheReason)
		{
			try
			{
				THROW_COGO(NoIntersection);
			}
			catch (XCoordGeom& e)
			{
				Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::NoIntersection);
				Assert::AreEqual((Int32)XCoordGeom::Reason::NoIntersection, e.GetReason());
				// the message names the reason in words
				Assert::IsTrue(e.GetErrorMessage().find(_T("There is no intersection")) != std::_tstring::npos);
				return;
			}
			Assert::Fail();
		}

		TEST_METHOD(GetReasonText_EveryReason)
		{
			auto text = [](XCoordGeom::Reason reason) { return XCoordGeom(reason, _T("f.cpp"), 1).GetReasonText(); };
			Assert::AreEqual(std::_tstring(_T("The text isn't a direction")), text(XCoordGeom::Reason::BadDirectionString));
			Assert::AreEqual(std::_tstring(_T("The direction is out of range")), text(XCoordGeom::Reason::InvalidDirection));
			Assert::AreEqual(std::_tstring(_T("The azimuth is out of range")), text(XCoordGeom::Reason::InvalidAzimuth));
			Assert::AreEqual(std::_tstring(_T("The angle's minutes or seconds are out of range")), text(XCoordGeom::Reason::InvalidAngle));
			Assert::AreEqual(std::_tstring(_T("The text isn't an angle")), text(XCoordGeom::Reason::BadAngleString));
			Assert::AreEqual(std::_tstring(_T("The station isn't valid")), text(XCoordGeom::Reason::BadStation));
			Assert::AreEqual(std::_tstring(_T("The index is out of range")), text(XCoordGeom::Reason::InvalidIndex));
			Assert::AreEqual(std::_tstring(_T("An argument is out of range")), text(XCoordGeom::Reason::InvalidArgument));
			Assert::AreEqual(std::_tstring(_T("The cubic spline's points aren't in order")), text(XCoordGeom::Reason::CubicSplinePoints));
			Assert::AreEqual(std::_tstring(_T("The curve's spirals overlap")), text(XCoordGeom::Reason::SpiralsOverlap));
			Assert::AreEqual(std::_tstring(_T("The superelevation transitions overlap")), text(XCoordGeom::Reason::SuperelevationTransition));
			Assert::AreEqual(std::_tstring(_T("The back station isn't after the previous station equation")), text(XCoordGeom::Reason::StationEquationBack));
			Assert::AreEqual(std::_tstring(_T("The station is outside its station equation zone")), text(XCoordGeom::Reason::StationRange));
			Assert::AreEqual(std::_tstring(_T("The vertical curve isn't valid")), text(XCoordGeom::Reason::VerticalCurvePoints));
			Assert::AreEqual(std::_tstring(_T("The surface slopes can't be interpolated")), text(XCoordGeom::Reason::SurfaceSlopeMismatch));
			Assert::AreEqual(std::_tstring(_T("There is no intersection")), text(XCoordGeom::Reason::NoIntersection));
			Assert::AreEqual(std::_tstring(_T("The points are at the same place")), text(XCoordGeom::Reason::CoincidentPoints));
			Assert::AreEqual(std::_tstring(_T("The point is inside the circle")), text(XCoordGeom::Reason::PointInCircle));
			Assert::AreEqual(std::_tstring(_T("The circles overlap, or one is inside the other, so they don't have these tangents")), text(XCoordGeom::Reason::NoTangent));
			Assert::AreEqual(std::_tstring(_T("There is no item with that ID")), text(XCoordGeom::Reason::NotFound));
			Assert::AreEqual(std::_tstring(_T("The path contains itself")), text(XCoordGeom::Reason::RecursivePath));
		}
	};
}
