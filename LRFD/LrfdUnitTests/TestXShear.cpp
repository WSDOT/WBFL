#include "pch.h"
#include "CppUnitTest.h"
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestXShear)
	{
	public:
		
		TEST_METHOD(EveryReasonHasText)
		{
			std::set<std::_tstring> texts;
			for (auto reason : { XShear::Reason::vfcOutOfRange, XShear::Reason::MaxIterExceeded, XShear::Reason::StrainOutOfRange })
			{
				XShear e(reason, _T("file.cpp"), 10);
				Assert::IsTrue(e.GetReasonCode() == reason);
				Assert::IsFalse(e.GetReasonText().starts_with(_T("reason "))); // the default text
				texts.insert(e.GetReasonText());
			}
			Assert::AreEqual(size_t(3), texts.size());

			// a reason that isn't in the table gets the default text
			Assert::IsTrue(XShear(static_cast<XShear::Reason>(99), _T("file.cpp"), 10).GetReasonText().starts_with(_T("reason ")));
		}
	};
}
