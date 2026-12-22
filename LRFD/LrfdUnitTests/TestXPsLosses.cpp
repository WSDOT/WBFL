#include "pch.h"
#include "CppUnitTest.h"
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestXPsLosses)
	{
	public:
		
		TEST_METHOD(EveryReasonHasText)
		{
			std::set<std::_tstring> texts;
			for (auto reason : { XPsLosses::Reason::fpjOutOfRange, XPsLosses::Reason::fcOutOfRange, XPsLosses::Reason::Specification, XPsLosses::Reason::StrandType })
			{
				XPsLosses e(reason, _T("file.cpp"), 10);
				Assert::IsTrue(e.GetReasonCode() == reason);
				Assert::IsFalse(e.GetReasonText().starts_with(_T("reason "))); // the default text
				texts.insert(e.GetReasonText());
			}
			Assert::AreEqual(size_t(4), texts.size());

			// a reason that isn't in the table gets the default text
			Assert::IsTrue(XPsLosses(static_cast<XPsLosses::Reason>(99), _T("file.cpp"), 10).GetReasonText().starts_with(_T("reason ")));
		}
	};
}
