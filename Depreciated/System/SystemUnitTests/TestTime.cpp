#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestTime)
	{
	public:
		
		TEST_METHOD(Test)
		{
			Time t(Date(25, 6, 2023), 16, 23, 56);
			Assert::AreEqual((HourTy)16, t.Hour());
			Assert::AreEqual((MinuteTy)23, t.Minute());
			Assert::AreEqual((SecondTy)56, t.Second());

			Assert::AreEqual((HourTy)23, t.HourGMT());
			Assert::AreEqual((MinuteTy)23, t.MinuteGMT());

			Assert::AreEqual((ClockTy)3865188236, t.Seconds());
		}

		TEST_METHOD(Boolean_Operators)
		{
			// fixed times: hours computed from the clock (now plus or minus 2) leave 0-23 late at night
			const Date day(25, 6, 2023);
			Time now(day, 12, 34, 56);
			Time later(day, 14, 34, 56);

			Assert::IsTrue(now < later);
			Assert::IsTrue(now <= later);
			Assert::IsTrue(now <= now);
			Assert::IsTrue(now == now);
			Assert::IsTrue(now != later);

			Assert::IsTrue(later > now);
			Assert::IsTrue(later >= now);
			Assert::IsTrue(later == later);
			Assert::IsTrue(later != now);

			Time before(day, 10, 34, 56);
			Assert::IsTrue(now.Between(before, later));
			Assert::IsFalse(before.Between(now, later));

			Assert::AreEqual((Int16)0, later.CompareTo(later));
			Assert::AreEqual((Int16)1, later.CompareTo(before));
			Assert::AreEqual((Int16)-1, before.CompareTo(later));
		}

		TEST_METHOD(Increment_Operators)
		{
			Time t(16, 23, 56);
			++t;
			Assert::AreEqual((SecondTy)57, t.Second());

			--t;
			Assert::AreEqual((SecondTy)56, t.Second());

			t += 90;
			Assert::AreEqual((MinuteTy)25, t.Minute());
			Assert::AreEqual((SecondTy)26, t.Second());

			t -= 90;
			Assert::AreEqual((MinuteTy)23, t.Minute());
			Assert::AreEqual((SecondTy)56, t.Second());
		}

		TEST_METHOD(Hash)
		{
			Time t(Date(25,6,2023),16, 23, 56);
			Assert::AreEqual((Uint16)6028, t.Hash());
		}

		TEST_METHOD(DST)
		{
			Time dst(Date(1, 1, 2000));
			Time st(Date(1, 6, 2000));

			Assert::IsFalse(dst.IsDST());
			Assert::IsTrue(st.IsDST());
		}

		TEST_METHOD(IsValid)
		{
			Time now;
			Assert::IsTrue(now.IsValid());
		}

		TEST_METHOD(MinMax)
		{
			// fixed times: hours computed from the clock (now plus or minus 2) leave 0-23 late at night
			const Date day(25, 6, 2023);
			Time now(day, 12, 34, 56);
			Time later(day, 14, 34, 56);
			Assert::IsTrue(now == now.Min(later));
			Assert::IsTrue(later == now.Max(later));
		}

		TEST_METHOD(AsString)
		{
			Assert::IsTrue(Time::PrintDate());
			Time t(Date(28, 2, 2023), 5, 15, 34);
			Assert::IsTrue(t.AsString() == std::_tstring(_T("February 28, 2023 5:15:34 am"))); // std::_tstring comparison detects embedded nulls

			Assert::IsTrue(Time::PrintDate(false));
			Assert::IsFalse(Time::PrintDate());
			Assert::AreEqual(_T("5:15:34 am"), t.AsString().c_str());
		}

		TEST_METHOD(DST_Rules)
		{
			// first and last day of daylight saving time in the USA, under each rule
			struct { Uint16 Year; Date Begin, End; } years[]{
				{ 1974, Date(6, 1, 1974), Date(27, 10, 1974) }, { 1975, Date(23, 2, 1975), Date(26, 10, 1975) },
				{ 1980, Date(27, 4, 1980), Date(26, 10, 1980) }, { 2000, Date(2, 4, 2000), Date(29, 10, 2000) },
				{ 2006, Date(2, 4, 2006), Date(29, 10, 2006) }, { 2007, Date(11, 3, 2007), Date(4, 11, 2007) },
				{ 2015, Date(8, 3, 2015), Date(1, 11, 2015) }, { 2026, Date(8, 3, 2026), Date(1, 11, 2026) } };
			for (const auto& y : years)
			{
				Assert::IsFalse(Time(y.Begin, 1, 30).IsDST());
				Assert::IsTrue(Time(y.Begin, 3, 30).IsDST());
				Assert::IsTrue(Time(y.End, 0, 30).IsDST());
				Assert::IsFalse(Time(y.End, 3, 30).IsDST());
			}
			Assert::IsTrue(Time(Date(20, 3, 2026), 12).IsDST()); // was standard time
		}

		TEST_METHOD(AsString_NoonMidnightInvalid)
		{
			bool bPrintDate = Time::PrintDate(false);
			const Date day(25, 6, 2023);
			Assert::AreEqual(_T("12:05:00 am"), Time(day, 0, 5).AsString().c_str()); // was 0:05:00 am
			Assert::AreEqual(_T("12:05:00 pm"), Time(day, 12, 5).AsString().c_str());
			Assert::AreEqual(_T("1:05:00 pm"), Time(day, 13, 5).AsString().c_str());
			Assert::AreEqual(_T("(invalid time)"), Time((ClockTy)0).AsString().c_str());
			Time::PrintDate(bPrintDate);
		}

		TEST_METHOD(Arithmetic)
		{
			const Date day(25, 6, 2023);
			Time t(day, 12);
			Assert::IsTrue(t + 60 == Time(day, 12, 1) && 60 + t == Time(day, 12, 1) && t - 60 == Time(day, 11, 59));
			Assert::AreEqual(t.Hash(), HashValue(t));
			Assert::IsTrue(t.Max(t - 5) == t && t.Min(t + 5) == t);
			Assert::IsTrue(t.Max(t + 5) == t + 5 && t.Min(t - 5) == t - 5);
			Assert::IsFalse(Time(Date(31, 2, 2023)).IsValid());
			Assert::IsFalse(Time(Date(8, 3, 2026), 2, 30).IsValid()); // skipped when daylight saving time starts
		}
	};
}
