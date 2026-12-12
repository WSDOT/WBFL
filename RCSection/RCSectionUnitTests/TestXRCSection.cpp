#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;

namespace RCSectionUnitTests
{
	TEST_CLASS(TestXRCSection)
	{
	public:
		
		TEST_METHOD(Test)
		{
			try
			{
				THROW_RCSECTION(_T("Test exception"));
			}
			catch (XRCSection& e)
			{
				Assert::AreEqual(0, e.GetReason());
			}
		}

		TEST_METHOD(TestGetErrorMessage)
		{
			try
			{
				THROW_RCSECTION(_T("Something went wrong"));
				Assert::Fail(_T("THROW_RCSECTION did not throw"));
			}
			catch (XRCSection& e)
			{
				auto msg = e.GetErrorMessage();
				// the reason text supplied to THROW_RCSECTION must appear in the composed error message
				Assert::IsTrue(msg.find(_T("Something went wrong")) != std::_tstring::npos);
			}
		}
	};
}
