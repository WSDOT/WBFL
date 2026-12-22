#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestXRangeOfApplicability)
	{
	public:
		
		TEST_METHOD(ReasonText)
		{
			// PGSuper shows the reason text to the user
			XRangeOfApplicability e(XRangeOfApplicability::Reason::Spacing, _T("file.cpp"), 10, _T("Beam spacing is out of range"));
			Assert::IsTrue(e.GetReasonCode() == XRangeOfApplicability::Reason::Spacing);
			Assert::AreEqual(_T("Beam spacing is out of range"), e.GetReasonText().c_str());
			Assert::IsTrue(e.GetErrorMessage().find(_T("Beam spacing is out of range")) != std::_tstring::npos);
		}
	};
}
