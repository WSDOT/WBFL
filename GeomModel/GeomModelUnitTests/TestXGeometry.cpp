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
			Assert::ExpectException<XGeometry>([]() {THROW_GEOMETRY(InvalidArgument);});

			try
			{
				THROW_GEOMETRY(InvalidIndex);
			}
			catch (XGeometry& e)
			{
				Assert::IsTrue(e.GetReasonCode() == XGeometry::Reason::InvalidIndex);
				Assert::AreEqual((Int32)XGeometry::Reason::InvalidIndex, e.GetReason());
				// the message names the reason in words
				Assert::IsTrue(e.GetErrorMessage().find(_T("The index is out of range")) != std::_tstring::npos);
			}
		}

		TEST_METHOD(GetReasonText_EveryReason)
		{
			auto text = [](XGeometry::Reason reason) { return XGeometry(reason, _T("f.cpp"), 1).GetReasonText(); };
			Assert::AreEqual(std::_tstring(_T("An argument is out of range")), text(XGeometry::Reason::InvalidArgument));
			Assert::AreEqual(std::_tstring(_T("The index is out of range")), text(XGeometry::Reason::InvalidIndex));
			Assert::AreEqual(std::_tstring(_T("The points are at the same place")), text(XGeometry::Reason::CoincidentPoints));
			Assert::AreEqual(std::_tstring(_T("The lines are colinear")), text(XGeometry::Reason::ColinearLines));
			Assert::AreEqual(std::_tstring(_T("The radius is negative")), text(XGeometry::Reason::InvalidRadius));
			Assert::AreEqual(std::_tstring(_T("The mid-ordinate isn't between 0 and twice the radius")), text(XGeometry::Reason::InvalidMidOrdinate));
			Assert::AreEqual(std::_tstring(_T("The shape can't be used here")), text(XGeometry::Reason::InvalidShape));
			Assert::AreEqual(std::_tstring(_T("A dimension of the shape is out of range")), text(XGeometry::Reason::InvalidDimension));
			Assert::AreEqual(std::_tstring(_T("The vector has zero length")), text(XGeometry::Reason::ZeroMagnitude));
			Assert::AreEqual(std::_tstring(_T("There is no solution")), text(XGeometry::Reason::NoSolutions));
			Assert::AreEqual(std::_tstring(_T("The rectangle isn't normalized")), text(XGeometry::Reason::NotNormalized));
		}
	};
}
