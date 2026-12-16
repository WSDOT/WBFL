#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestRange)
	{
	public:
		
		TEST_METHOD(Test)
		{
         Range r1;
         Assert::IsTrue(r1.IsNull());
         r1.Set(10, Range::BoundType::Bound, 150, Range::BoundType::Bound);
         Range r2(-220, Range::BoundType::Bound, 100, Range::BoundType::Limit);
         Range r3 = r1.Intersection(r2);
         Range r4 = r2.Intersection(r1);
         Assert::IsTrue(r3 == r4);
         Range r5;
         r5.SetLeftBoundLocation(10);
         r5.SetRightBoundLocation(100);
         r5.SetLeftBoundType(Range::BoundType::Bound);
         r5.SetRightBoundType(Range::BoundType::Limit);
         Assert::IsTrue(r5 == r4);
         r5.SetLeftBoundLocation(-220);
         r5.SetRightBoundLocation(150);
         r5.SetLeftBoundType(Range::BoundType::Bound);
         r5.SetRightBoundType(Range::BoundType::Bound);
         Assert::IsTrue(r5.GetLeftBoundLocation() == -220);
         Assert::IsTrue(r5.GetRightBoundLocation() == 150);
         Assert::IsTrue(r5.GetLeftBoundType() == Range::BoundType::Bound);
         Assert::IsTrue(r5.GetRightBoundType() == Range::BoundType::Bound);
         r5.SetNull();
         Assert::IsTrue(r5.IsNull());
      }

      TEST_METHOD(IsInRange_AtTheEnds)
      {
         Range bound(0.0, Range::BoundType::Bound, 1.0, Range::BoundType::Bound);
         Assert::IsTrue(bound.IsInRange(0.0));
         Assert::IsTrue(bound.IsInRange(1.0));
         Range limit(0.0, Range::BoundType::Limit, 1.0, Range::BoundType::Limit);
         Assert::IsFalse(limit.IsInRange(0.0));
         Assert::IsFalse(limit.IsInRange(1.0));
         Assert::IsFalse(limit.IsInRange(2.0));

         Range copy(bound);
         Assert::IsTrue(copy == bound);
      }

      TEST_METHOD(Intersection_MatchingEnds_LimitWins)
      {
         Range bound(0.0, Range::BoundType::Bound, 10.0, Range::BoundType::Bound);
         Range limit(0.0, Range::BoundType::Limit, 10.0, Range::BoundType::Limit);
         Assert::IsTrue(bound.Intersection(limit) == limit);
         Assert::IsTrue(bound.Intersection(bound) == bound);
      }
	};
}
