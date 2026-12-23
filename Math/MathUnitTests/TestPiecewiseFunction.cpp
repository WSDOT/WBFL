#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

namespace MathUnitTests
{
	TEST_CLASS(TestPiecewiseFunction)
	{
	public:
		
		TEST_METHOD(Test1)
		{
         PiecewiseFunction fun1;
         Assert::IsTrue(fun1.AddPoint(WBFL::Geometry::Point2d(-4, -2)) == 1);
         Assert::IsTrue(fun1.AddPoint(WBFL::Geometry::Point2d(-3, -1)) == 2);
         Assert::IsTrue(fun1.AddPoint(WBFL::Geometry::Point2d(1, 2)) == 3);
         Assert::IsTrue(fun1.AddPoint(WBFL::Geometry::Point2d(3, -1)) == 4);
         Assert::IsTrue(fun1.GetRange() == Range(-4, Range::BoundType::Bound, 3, Range::BoundType::Bound));
         Assert::IsTrue(fun1.GetPointCount() == 4);
         Assert::IsTrue(fun1.Evaluate(-4) == -2);
         Assert::IsTrue(fun1.Evaluate(-3) == -1);
         Assert::IsTrue(fun1.Evaluate(1) == 2);
         Assert::IsTrue(fun1.Evaluate(3) == -1);
         Assert::IsTrue(IsZero(fun1.Evaluate(-5. / 3.)));
         Assert::IsTrue(IsZero(fun1.Evaluate(7. / 3.)));
         Assert::IsTrue(fun1.Evaluate(0.0) == 1.25);
         Assert::IsTrue(fun1.GetPoint(1) == WBFL::Geometry::Point2d(-3, -1));

         // create another function
         std::vector<WBFL::Geometry::Point2d> pvec;
         pvec.emplace_back(-5, 1);
         pvec.emplace_back(-4.1, 1);
         pvec.emplace_back(-3.4, 1);
         pvec.emplace_back(0.0, 1);
         pvec.emplace_back(2.2, 1);
         pvec.emplace_back(5, 1);
         PiecewiseFunction fun2(pvec);
         Assert::IsTrue(fun2.GetPoints() == pvec);
         Assert::IsTrue(fun2.Evaluate(0.0) == 1);
         Assert::IsTrue(fun2.Evaluate(3.0) == 1);
         try
         {
            fun2.Evaluate(-7); // out of bounds
         }
         catch (XFunction& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XFunction::Reason::Undefined);
         }
         // intersection
         WBFL::Geometry::Point2d ip1, ip2;
         Range r(-3.5, Range::BoundType::Bound, .9, Range::BoundType::Bound);
         Assert::IsTrue(fun1.Intersect(fun2, r, &ip1) == 1);
         Assert::IsTrue(ip1 == WBFL::Geometry::Point2d(-1. / 3., 1));
         Assert::IsTrue(fun2.Intersect(fun1, r, &ip2) == 1);
         Assert::IsTrue(ip1 == ip2);

         r.SetLeftBoundLocation(1);
         r.SetRightBoundLocation(250);
         Assert::IsTrue(fun1.Intersect(fun2, r, &ip1) == 1);
         Assert::IsTrue(fun2.Intersect(fun1, r, &ip2) == 1);
         Assert::IsTrue(ip1 == WBFL::Geometry::Point2d(5. / 3., 1));
         Assert::IsTrue(ip1 == ip2);

         // set where an intersection does not occur
         r.SetLeftBoundLocation(0.9);
         r.SetRightBoundLocation(1.1);
         Assert::IsTrue(fun1.Intersect(fun2, r, &ip1) == 0);
         Assert::IsTrue(fun2.Intersect(fun1, r, &ip2) == 0);

         r.SetLeftBoundLocation(-100);
         r.SetRightBoundLocation(-50);
         Assert::IsTrue(fun1.Intersect(fun2, r, &ip1) == 0);
         Assert::IsTrue(fun2.Intersect(fun1, r, &ip1) == 0);

         r.SetLeftBoundLocation(100);
         r.SetRightBoundLocation(250);
         Assert::IsTrue(fun1.Intersect(fun2, r, &ip1) == 0);
         Assert::IsTrue(fun2.Intersect(fun1, r, &ip1) == 0);

         // GetMaximumsInRange
         Float64 fmin, fmax;
         r.SetLeftBoundLocation(-3.5);
         r.SetRightBoundLocation(1.0);
         fun1.GetMaximumsInRange(r, &fmin, &fmax);
         Assert::IsTrue(fmin == -1.5);
         Assert::IsTrue(fmax == 2.0);

         r.SetLeftBoundLocation(-4.0);
         r.SetRightBoundLocation(3.0);
         fun1.GetMaximumsInRange(r, &fmin, &fmax);
         Assert::IsTrue(fmin == -2.0);
         Assert::IsTrue(fmax == 2.0);

         r.SetLeftBoundLocation(2.0);
         r.SetRightBoundLocation(2.5);
         fun1.GetMaximumsInRange(r, &fmin, &fmax);
         Assert::IsTrue(fmin == -0.25);
         Assert::IsTrue(fmax == 0.5);

         try
         {
            r.SetLeftBoundLocation(2.0);
            r.SetRightBoundLocation(5.0);
            fun1.GetMaximumsInRange(r, &fmin, &fmax);
         }
         catch (XFunction& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XFunction::Reason::Undefined);
         }
      }

      TEST_METHOD(Test2)
      {
         PiecewiseFunction fn;
         try
         {
            auto result = fn.Evaluate(10.0);
            Assert::Fail(); // should not get here
         }
         catch (XFunction& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XFunction::Reason::Undefined);
         }

         fn.AddPoint(0, 20);
         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::ThrowException);
         try
         {
            auto result = fn.Evaluate(10.0);
            Assert::Fail(); // should not get here
         }
         catch (XFunction& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XFunction::Reason::Undefined);
         }

         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::ExtendOuterValue);
         try
         {
            auto result = fn.Evaluate(10.0);
            Assert::AreEqual(20.0, result);
         }
         catch ([[maybe_unused]] XFunction& e)
         {
            Assert::Fail(); // should not get here
         }

         fn.AddPoint(20, 40);
         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::Extrapolate);
         try
         {
            auto result = fn.Evaluate(40.0);
            Assert::AreEqual(60.0, result);
         }
         catch ([[maybe_unused]] XFunction& e)
         {
            Assert::Fail(); // should not get here
         }

      }

      TEST_METHOD(GetPoint_IndexOutOfRange_Precondition)
      {
         PiecewiseFunction fn;
         fn.AddPoint(0, 0);
         fn.AddPoint(1, 1);
         auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { fn.GetPoint(2); });
         Assert::IsTrue(WBFL::System::XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
      }

      TEST_METHOD(Evaluate_OutOfRangeThrow_UndefinedAtX)
      {
         PiecewiseFunction fn;
         fn.AddPoint(0, 0);
         fn.AddPoint(1, 1);
         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::ThrowException);
         auto e = WBFL::System::ExpectThrow<XFunction>([&] { fn.Evaluate(2.0); });
         Assert::AreEqual(std::_tstring(_T("2")), *e.FindContextValue(_T("x")));

         e = WBFL::System::ExpectThrow<XFunction>([&] { fn.Evaluate(-1.0); }); // left of the range
         Assert::AreEqual(std::_tstring(_T("-1")), *e.FindContextValue(_T("x")));
      }

      TEST_METHOD(Evaluate_NoPoints_Undefined)
      {
         PiecewiseFunction fn;
         Assert::ExpectException<XFunction>([&] { fn.Evaluate(0.0); });
      }

      TEST_METHOD(ResetOuterRange_RangeInsideFunction_UndefinedWithRange)
      {
         PiecewiseFunction fn;
         fn.AddPoint(0, 0);
         fn.AddPoint(1, 1);
         fn.AddPoint(2, 2);
         auto e = WBFL::System::ExpectThrow<XFunction>([&] { fn.ResetOuterRange(Range(1.5, Range::BoundType::Bound, 3.0, Range::BoundType::Bound)); });
         Assert::IsNotNull(e.FindContextValue(_T("left")));
         Assert::IsNotNull(e.FindContextValue(_T("right")));
      }

      TEST_METHOD(GetMaximumsInRange_BeyondLastPoint_UndefinedWithRange)
      {
         PiecewiseFunction fn;
         fn.AddPoint(0, 0);
         fn.AddPoint(1, 1);
         Float64 ymin, ymax;
         auto e = WBFL::System::ExpectThrow<XFunction>([&] { fn.GetMaximumsInRange(Range(0.5, Range::BoundType::Bound, 1.5, Range::BoundType::Bound), &ymin, &ymax); });
         Assert::IsNotNull(e.FindContextValue(_T("left")));
      }

      TEST_METHOD(AddPoint_UnsortedPointsWithStep_SortedByXAndStepKeepsOrder)
      {
         PiecewiseFunction fn;
         fn.AddPoint(2, 20);
         fn.AddPoint(1, 10); // left side of the step
         fn.AddPoint(0, 0);
         fn.AddPoint(1, 5); // right side of the step
         Assert::AreEqual((IndexType)4, fn.GetPointCount());
         Assert::IsTrue(fn.GetPoint(0) == WBFL::Geometry::Point2d(0, 0));
         Assert::IsTrue(fn.GetPoint(1) == WBFL::Geometry::Point2d(1, 10));
         Assert::IsTrue(fn.GetPoint(2) == WBFL::Geometry::Point2d(1, 5));
         Assert::IsTrue(fn.GetPoint(3) == WBFL::Geometry::Point2d(2, 20));
      }

      TEST_METHOD(Constructor_UnsortedPoints_SortedByX)
      {
         PiecewiseFunction fn({ {2, 20}, {0, 0}, {1, 10} });
         Assert::AreEqual((IndexType)3, fn.GetPointCount());
         Assert::AreEqual(0.0, fn.GetPoint(0).X());
         Assert::AreEqual(2.0, fn.GetPoint(2).X());
         Assert::AreEqual(5.0, fn.Evaluate(0.5));
      }

      TEST_METHOD(Evaluate_Step_ValueOfLeftSegment)
      {
         // a step at x = 1: the points of the step keep the order they were added in
         PiecewiseFunction fn;
         fn.AddPoint(1, 1);
         fn.AddPoint(0, 0);
         fn.AddPoints({ {2, 5}, {1, 5} });
         Assert::AreEqual(1.0, fn.GetPoint(1).Y());
         Assert::AreEqual(5.0, fn.GetPoint(2).Y());
         Assert::AreEqual(1.0, fn.Evaluate(1.0));
         Assert::AreEqual(0.5, fn.Evaluate(0.5));
         Assert::AreEqual(5.0, fn.Evaluate(1.5));
      }

      TEST_METHOD(Evaluate_AtTheEnds_EndValues)
      {
         PiecewiseFunction fn({ {0, 3}, {1, 4}, {2, 7} });
         Assert::AreEqual(3.0, fn.Evaluate(0.0));
         Assert::AreEqual(7.0, fn.Evaluate(2.0));
         Assert::AreEqual(3.0, fn.Evaluate(1.0e-9)); // within MathEx's tolerance
         Assert::AreEqual(4.0, fn.Evaluate(1.0));
         Assert::AreEqual(5.5, fn.Evaluate(1.5));
      }

      TEST_METHOD(Evaluate_OutOfRange_EachBehaviorEachSide)
      {
         PiecewiseFunction fn({ {0, 0}, {1, 2}, {2, 3} });
         Assert::IsTrue(PiecewiseFunction::OutOfRangeBehavior::ExtendOuterValue == fn.GetOutOfRangeBehavior()); // the default
         Assert::AreEqual(0.0, fn.Evaluate(-1.0));
         Assert::AreEqual(3.0, fn.Evaluate(5.0));

         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::Extrapolate);
         Assert::IsTrue(PiecewiseFunction::OutOfRangeBehavior::Extrapolate == fn.GetOutOfRangeBehavior());
         Assert::AreEqual(-2.0, fn.Evaluate(-1.0));
         Assert::AreEqual(4.0, fn.Evaluate(3.0));
      }

      TEST_METHOD(Evaluate_OnePointExtrapolate_ExtendsItsValue)
      {
         PiecewiseFunction fn;
         fn.AddPoint(1, 7);
         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::Extrapolate);
         Assert::AreEqual(7.0, fn.Evaluate(0.0));
         Assert::AreEqual(7.0, fn.Evaluate(1.0));
         Assert::AreEqual(7.0, fn.Evaluate(2.0));
      }

      TEST_METHOD(SetPointsAndClear)
      {
         PiecewiseFunction fn;
         Assert::IsTrue(fn.GetRange().IsNull());
         std::vector<WBFL::Geometry::Point2d> points{ {3, 1}, {1, 2} };
         fn.SetPoints(points);
         Assert::AreEqual(1.0, fn.GetPoints().front().X());
         Assert::IsTrue(fn.GetRange() == Range(1, Range::BoundType::Bound, 3, Range::BoundType::Bound));
         Assert::AreEqual((IndexType)3, fn.AddPoint(WBFL::Geometry::Point2d(2, 0)));
         fn.Clear();
         Assert::AreEqual((IndexType)0, fn.GetPointCount());
         Assert::IsTrue(fn.GetRange().IsNull());
      }

      TEST_METHOD(Clone_SamePointsAndBehavior)
      {
         PiecewiseFunction fn({ {0, 0}, {1, 1} });
         fn.SetOutOfRangeBehavior(PiecewiseFunction::OutOfRangeBehavior::ThrowException);
         auto clone = fn.Clone();
         Assert::AreEqual(0.5, clone->Evaluate(0.5));
         Assert::ExpectException<XFunction>([&] { clone->Evaluate(2.0); });
      }

      TEST_METHOD(GetMaximumsInRange_EndsInsideOrAtPoints)
      {
         PiecewiseFunction fn({ {0, 0}, {1, 4}, {2, -2}, {3, 1} });
         Float64 ymin, ymax;
         fn.GetMaximumsInRange(Range(0.5, Range::BoundType::Bound, 1.5, Range::BoundType::Bound), &ymin, &ymax); // ends inside segments
         Assert::AreEqual(1.0, ymin);
         Assert::AreEqual(4.0, ymax);
         fn.GetMaximumsInRange(Range(1.0, Range::BoundType::Bound, 2.0, Range::BoundType::Bound), &ymin, &ymax); // ends at points
         Assert::AreEqual(-2.0, ymin);
         Assert::AreEqual(4.0, ymax);
         fn.GetMaximumsInRange(Range(0.0, Range::BoundType::Bound, 3.0 + 1.0e-7, Range::BoundType::Bound), &ymin, &ymax); // within FLT_TOLER of the last point
         Assert::AreEqual(-2.0, ymin);
         Assert::AreEqual(4.0, ymax);
         fn.GetMaximumsInRange(Range(-1.0, Range::BoundType::Bound, 0.5, Range::BoundType::Bound), &ymin, &ymax); // starts left of the function
         Assert::AreEqual(0.0, ymin);
         Assert::AreEqual(2.0, ymax);
      }

      TEST_METHOD(Intersect_FewerThanTwoPoints_NoIntersection)
      {
         PiecewiseFunction line({ {0, 0}, {2, 2} });
         PiecewiseFunction one;
         one.AddPoint(1, 1);
         WBFL::Geometry::Point2d p(-1, -1);
         Range r(0.0, Range::BoundType::Bound, 2.0, Range::BoundType::Bound);
         Assert::AreEqual((Int16)0, line.Intersect(one, r, &p));
         Assert::AreEqual((Int16)0, one.Intersect(line, r, &p));
         Assert::IsTrue(p == WBFL::Geometry::Point2d(-1, -1)); // unchanged
      }

      TEST_METHOD(Intersect_SegmentsEndingTogether)
      {
         // both functions have a point at x = 1 and x = 2; they cross at x = 2.5
         PiecewiseFunction f1({ {0, 0}, {1, 0}, {2, 0}, {3, 0} });
         PiecewiseFunction f2({ {0, 5}, {1, 4}, {2, 1}, {3, -1} });
         WBFL::Geometry::Point2d p;
         Assert::AreEqual((Int16)1, f1.Intersect(f2, Range(0.0, Range::BoundType::Bound, 3.0, Range::BoundType::Bound), &p));
         Assert::IsTrue(p == WBFL::Geometry::Point2d(2.5, 0));
      }

      TEST_METHOD(GetMaximumsInRange_AfterEvaluatingElsewhere_FindsThePeak)
      {
         // PGSuper's shear designer evaluates the Av/s demand along the girder, then asks for each stirrup
         // zone's maximum, the first zone starting at the girder end. The old cached search started from the
         // last evaluation and missed the peak inside the zone (0.30 instead of 0.35).
         PiecewiseFunction f;
         f.AddPoint(0.0, 0.30); f.AddPoint(0.5, 0.20); f.AddPoint(1.0, 0.35); f.AddPoint(1.5, 0.10); f.AddPoint(3.0, 0.05);
         f.Evaluate(2.0);
         Float64 min, max;
         f.GetMaximumsInRange(Range(0.0, Range::BoundType::Bound, 1.2, Range::BoundType::Bound), &min, &max);
         Assert::AreEqual(0.20, min, 1.0e-12);
         Assert::AreEqual(0.35, max, 1.0e-12);
      }

      TEST_METHOD(GetMaximumsInRange_NoPoints_Undefined)
      {
         PiecewiseFunction fn;
         Float64 ymin, ymax;
         Assert::ExpectException<XFunction>([&] { fn.GetMaximumsInRange(Range(0.0, Range::BoundType::Bound, 1.0, Range::BoundType::Bound), &ymin, &ymax); });
      }

      TEST_METHOD(MirrorAboutY_ReversedAndMirrored)
      {
         PiecewiseFunction fn({ {0, 1}, {1, 2}, {3, 5} });
         fn.MirrorAboutY(5.0);
         Assert::IsTrue(fn.GetPoint(0) == WBFL::Geometry::Point2d(7, 5));
         Assert::IsTrue(fn.GetPoint(2) == WBFL::Geometry::Point2d(10, 1));
         Assert::AreEqual(1.5, fn.Evaluate(9.5));
      }

      TEST_METHOD(ResetOuterRange_MovesTheEnds)
      {
         PiecewiseFunction fn({ {0, 0}, {1, 1}, {2, 2} });
         fn.ResetOuterRange(Range(-1.0, Range::BoundType::Bound, 3.0, Range::BoundType::Bound));
         Assert::AreEqual(-1.0, fn.GetPoint(0).X());
         Assert::AreEqual(3.0, fn.GetPoint(2).X());

         // the new left end must be left of the second point, and the new right end right of the second to last point
         Assert::ExpectException<XFunction>([&] { fn.ResetOuterRange(Range(-1.0, Range::BoundType::Bound, 0.5, Range::BoundType::Bound)); });

         PiecewiseFunction one;
         one.AddPoint(0, 0);
         Assert::ExpectException<XFunction>([&] { one.ResetOuterRange(Range(-1.0, Range::BoundType::Bound, 1.0, Range::BoundType::Bound)); });
      }
	};
}
