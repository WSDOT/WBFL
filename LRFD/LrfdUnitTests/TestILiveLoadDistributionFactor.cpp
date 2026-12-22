#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestILiveLoadDistributionFactor)
	{
	public:
		
		TEST_METHOD(Test)
		{
			ILiveLoadDistributionFactor::DFResult result;
			result.EqnData.m = 1.0;
			result.LeverRuleData.m = 2.0;
			result.RigidData.m = 3.0;
			result.LanesBeamsData.m = 4.0;

			result.ControllingMethod = DFMethod::SpecEqn;
			Assert::AreEqual(1.0, result.GetMultiplePresenceFactor());

			result.ControllingMethod = DFMethod::LeverRule;
			Assert::AreEqual(2.0, result.GetMultiplePresenceFactor());

			result.ControllingMethod = DFMethod::RigidMethod;
			Assert::AreEqual(3.0, result.GetMultiplePresenceFactor());

			result.ControllingMethod = DFMethod::LanesDivBeams;
			Assert::AreEqual(4.0, result.GetMultiplePresenceFactor());

		}
	};
}
