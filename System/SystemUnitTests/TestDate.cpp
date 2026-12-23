#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestDate)
	{
	public:
		
		TEST_METHOD(Test)
		{
         // Check date integrity
         Date d1(01, 01, 2000);
         Assert::IsTrue(std::_tstring(d1.NameOfDay()) == _T("Saturday"), _T("Test day name"));

         Date d2(02, 01, 2000);
         Assert::IsTrue(std::_tstring(d2.NameOfDay()) == _T("Sunday"));

         Date d3(29, 02, 2000);
         Assert::IsTrue(std::_tstring(d3.NameOfDay()) == _T("Tuesday"));

         Date d4(01, 03, 2000);
         Assert::IsTrue(std::_tstring(d4.NameOfDay()) == _T("Wednesday"));

         // Check date roll over
         Date d5(31, 12, 1998);
         ++d5;
         Assert::IsTrue(d5.DayOfMonth() == 1 && d5.Month() == 1 && d5.Year() == 1999);

         Date d6(31, 12, 1999);
         ++d6;
         Assert::IsTrue(d6.DayOfMonth() == 1 && d6.Month() == 1 && d6.Year() == 2000);

         Date d7(28, 02, 2000);
         ++d7;
         Assert::IsTrue(d7.DayOfMonth() == 29 && d7.Month() == 2 && d7.Year() == 2000);

         ++d7;
         Assert::IsTrue(d7.DayOfMonth() == 1 && d7.Month() == 3 && d7.Year() == 2000);

         // Test Leap Years
         Date d8(31, 12, 2000);
         Assert::IsTrue(d8.IsLeapYear());

         Date d9(31, 12, 1900);
         Assert::IsTrue(!d9.IsLeapYear());

         // Test Day of Year
         Assert::IsTrue(d8.Day() == 366);
         Assert::IsTrue(d9.Day() == 365);
      }

      TEST_METHOD(AsString)
      {
         // compare std::_tstring objects (not C strings) so embedded characters, such as a null, are detected
         Date d(28, 2, 2023);
         auto format = Date::GetPrintFormat();

         Date::SetPrintFormat(Date::PrintFormat::Normal);
         Assert::IsTrue(d.AsString() == std::_tstring(_T("February 28, 2023")));

         Date::SetPrintFormat(Date::PrintFormat::Terse);
         Assert::IsTrue(d.AsString() == std::_tstring(_T("28-Feb-23")));

         Date::SetPrintFormat(Date::PrintFormat::Numbers);
         Assert::IsTrue(d.AsString() == std::_tstring(_T("2/28/23")));

         Date::SetPrintFormat(Date::PrintFormat::EuropeanNumbers);
         Assert::IsTrue(d.AsString() == std::_tstring(_T("28/2/23")));

         Date::SetPrintFormat(Date::PrintFormat::European);
         Assert::IsTrue(d.AsString() == std::_tstring(_T("28 February 2023")));

         Date::SetPrintFormat(format);
      }

      TEST_METHOD(InvalidDates)
      {
         Date invalid(31, 2, 2023);
         Assert::IsFalse(invalid.IsValid() != 0);
         Assert::AreEqual(_T("(invalid date)"), invalid.AsString().c_str()); // was a meaningless date
         ExpectThrow<XProgrammingError>([&] { invalid.Year(); });

         Assert::IsFalse(Date(13, 9, 1752).IsValid() != 0); // the Gregorian calendar starts the next day
         Date first(14, 9, 1752);
         Assert::IsTrue(first.IsValid() && first.Year() == 1752 && first.Month() == 9 && first.DayOfMonth() == 14);
      }

      TEST_METHOD(ReadFromStream)
      {
         for (LPCTSTR text : { _T("10-MAR-1986"), _T("3/10/1986"), _T("March 10, 1986"), _T("3/10/86") })
         {
            std::_tistringstream is(text); // the date is the last thing in the stream
            Assert::IsTrue(Date(is) == Date(10, 3, 1986), text);
         }
         std::_tistringstream bad(_T("3/40/1986"));
         Assert::IsFalse(Date(bad).IsValid() != 0);
      }

      TEST_METHOD(Operators)
      {
         const Date a(28, 2, 2024), b(1, 3, 2024);
         Assert::IsTrue(a < b && a <= b && b > a && b >= a && a != b);
         Assert::AreEqual((Int16)-1, a.CompareTo(b));
         Assert::AreEqual((Int16)1, b.CompareTo(a));
         Assert::AreEqual((Int16)0, a.CompareTo(a));
         Assert::AreEqual((JulTy)2, b - a);
         Assert::IsTrue(a + 2 == b && 2 + a == b && b - 2 == a);
         Assert::IsTrue(a.Max(b) == b && b.Max(a) == b && a.Min(b) == a && b.Min(a) == a);
         Date c(a);
         c += 3; c -= 1;
         Assert::IsTrue(c == b);
         --c;
         Assert::IsTrue(c == Date(29, 2, 2024) && c.Between(a, b) && !a.Between(c, b));
         Assert::IsTrue(HashValue(c) == c.Hash());
         std::_tistringstream is(_T("3/1/2024"));
         is >> c;
         Assert::IsTrue(c == b);
      }

      TEST_METHOD(NamesAndDaysOfTheYear)
      {
         Assert::IsTrue(Date(60, 2024) == Date(29, _T("February"), 2024));
         Assert::IsTrue(Date(0, 0) == Date(31, 12, 1900) + 1);
         Assert::AreEqual((DayTy)3, Date::DayOfWeek(_T("wednesday")));
         Assert::AreEqual((DayTy)0, Date::DayOfWeek(_T("xyz")));
         Assert::AreEqual((DayTy)366, Date::DaysInYear(2024));
         Assert::AreEqual((DayTy)365, Date::DaysInYear(2023));
         Assert::AreEqual((Int16)0, Date::DayWithinMonth(13, 1, 2024));
         Date d(15, 3, 2024);
         Assert::AreEqual((DayTy)61, d.FirstDayOfMonth());
         Assert::AreEqual((DayTy)1, d.FirstDayOfMonth(1));
         Assert::AreEqual((DayTy)0, d.FirstDayOfMonth(13));
         Assert::IsTrue(d.Previous(_T("Monday")) == Date(11, 3, 2024)); // Mar. 15, 2024 is a Friday
         Assert::IsTrue(d.Previous(_T("Sunday")) == Date(10, 3, 2024));
      }
	};
}
