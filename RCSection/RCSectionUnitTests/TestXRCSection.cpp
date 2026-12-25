#include "pch.h"
#include "CppUnitTest.h"
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;

namespace RCSectionUnitTests
{
	TEST_CLASS(TestXRCSection)
	{
	public:
		
		TEST_METHOD(ReasonContextAndText)
		{
			try
			{
				THROW_RCSECTION(NotConverged, { {_T("iterations"), 50} });
			}
			catch (const XRCSection& e)
			{
				Assert::IsTrue(e.GetReasonCode() == XRCSection::Reason::NotConverged);
				Assert::AreEqual((Int32)XRCSection::Reason::NotConverged, e.GetReason());
				Assert::AreEqual((size_t)1, e.GetContext().size());
				const auto msg = e.GetErrorMessage();
				Assert::IsTrue(msg.find(_T("didn't converge")) != std::_tstring::npos);
				Assert::IsTrue(msg.find(_T("iterations")) != std::_tstring::npos);
				return;
			}
			Assert::Fail(_T("THROW_RCSECTION did not throw"));
		}

		TEST_METHOD(EveryReasonHasItsOwnText)
		{
			std::set<std::_tstring> texts;
			for (auto reason : { XRCSection::Reason::NoPrimaryShape, XRCSection::Reason::NoDepth, XRCSection::Reason::NoCompressionCapacity,
				XRCSection::Reason::AxialForceExceedsCapacity, XRCSection::Reason::NeutralAxisNotBounded, XRCSection::Reason::NotConverged,
				XRCSection::Reason::StrainLimitNotReached })
			{
				texts.insert(XRCSection(reason, _T("file"), 1).GetReasonText());
			}
			Assert::AreEqual((size_t)7, texts.size());

			// a value that isn't in the enumeration still has a text
			Assert::IsFalse(XRCSection((XRCSection::Reason)1000, _T("file"), 1).GetReasonText().empty());
		}
	};
}
