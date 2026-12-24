#include "pch.h"
#include "CppUnitTest.h"
#include <System/DateTime.h>
#include <ctime>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;
using namespace std::chrono;

namespace SystemUnitTests
{
   TEST_CLASS(TestDateTime)
   {
      // a moment given in local time, whatever the computer's time zone is
      static system_clock::time_point Local(int y, int m, int d, int hour, int minute, int second)
      {
         std::tm tm{};
         tm.tm_year = y - 1900; tm.tm_mon = m - 1; tm.tm_mday = d;
         tm.tm_hour = hour; tm.tm_min = minute; tm.tm_sec = second;
         tm.tm_isdst = -1;
         return system_clock::from_time_t(std::mktime(&tm));
      }

   public:
      TEST_METHOD(LocalDate)
      {
         // the last second of a day and the first of the next, in winter and in summer
         Assert::IsTrue(2023y / January / 31 == GetLocalDate(Local(2023, 1, 31, 23, 59, 59)));
         Assert::IsTrue(2023y / February / 1 == GetLocalDate(Local(2023, 2, 1, 0, 0, 0)));
         Assert::IsTrue(2023y / July / 31 == GetLocalDate(Local(2023, 7, 31, 23, 59, 59)));
         Assert::IsTrue(2023y / August / 1 == GetLocalDate(Local(2023, 8, 1, 0, 0, 0)));
         Assert::IsTrue(2024y / February / 29 == GetLocalDate(Local(2024, 2, 29, 12, 0, 0)));
      }

      TEST_METHOD(CurrentYear)
      {
         int before = static_cast<int>(GetLocalDate().year());
         int now = GetCurrentYear();
         int after = static_cast<int>(GetLocalDate().year());
         Assert::IsTrue(before <= now && now <= after);
      }

      TEST_METHOD(FormatDate_EveryMonth)
      {
         const TCHAR* expected[]{ _T("January 5, 2023"), _T("February 5, 2023"), _T("March 5, 2023"), _T("April 5, 2023"), _T("May 5, 2023"), _T("June 5, 2023"),
            _T("July 5, 2023"), _T("August 5, 2023"), _T("September 5, 2023"), _T("October 5, 2023"), _T("November 5, 2023"), _T("December 5, 2023") };
         for (unsigned m = 1; m <= 12; m++) Assert::AreEqual(expected[m - 1], FormatDate(2023y / month{ m } / 5).c_str());
         Assert::ExpectException<XProgrammingError>([] { FormatDate(2023y / February / 29); });
      }

      TEST_METHOD(FormatTime_TwelveHourClock)
      {
         Assert::AreEqual(_T("12:00:09 am"), FormatTime(Local(2023, 6, 5, 0, 0, 9)).c_str());
         Assert::AreEqual(_T("4:05:09 am"), FormatTime(Local(2023, 6, 5, 4, 5, 9)).c_str());
         Assert::AreEqual(_T("12:30:00 pm"), FormatTime(Local(2023, 6, 5, 12, 30, 0)).c_str());
         Assert::AreEqual(_T("11:59:59 pm"), FormatTime(Local(2023, 12, 5, 23, 59, 59)).c_str());
         Assert::AreEqual(_T("June 5, 2023 4:05:09 pm"), FormatDateTime(Local(2023, 6, 5, 16, 5, 9)).c_str());
      }

      TEST_METHOD(SecondsSince1901_StoredFormat)
      {
         // the number that the Time class, which this replaces, stored for June 25, 2023 23:23:56 UTC
         sys_seconds time = sys_days{ 2023y / June / 25 } + 23h + 23min + 56s;
         Assert::AreEqual(Int64(3865188236), ToSecondsSince1901(time));
         Assert::IsTrue(time == FromSecondsSince1901(3865188236));
         Assert::AreEqual(Int64(3865188236), ToSecondsSince1901(time + 999ms)); // part of a second is dropped

         // the first and last times that can be stored
         Assert::IsTrue(sys_days{ 1901y / January / 1 } == FromSecondsSince1901(0));
         Assert::AreEqual(Int64(0), ToSecondsSince1901(FromSecondsSince1901(0)));
         Assert::IsTrue(sys_seconds{ sys_days{ 9999y / December / 31 } } + 23h + 59min + 59s == FromSecondsSince1901(MaxSecondsSince1901));
         Assert::AreEqual(MaxSecondsSince1901, ToSecondsSince1901(FromSecondsSince1901(MaxSecondsSince1901)));
         Assert::ExpectException<XProgrammingError>([] { FromSecondsSince1901(-1); });
         Assert::ExpectException<XProgrammingError>([] { FromSecondsSince1901(MaxSecondsSince1901 + 1); });
         Assert::ExpectException<XProgrammingError>([] { ToSecondsSince1901(FromSecondsSince1901(0) - 1s); });
         Assert::ExpectException<XProgrammingError>([] { ToSecondsSince1901(FromSecondsSince1901(MaxSecondsSince1901) + 1s); });

         // any number that is accepted can be shown
         Assert::IsFalse(FormatDateTime(FromSecondsSince1901(0)).empty());
         Assert::IsFalse(FormatDateTime(FromSecondsSince1901(MaxSecondsSince1901)).empty());
      }

      TEST_METHOD(SecondsSince1901_AcrossTheEndOf32Bits)
      {
         const Int64 last = 0xFFFFFFFF; // the last second that 32 bits hold
         Assert::IsTrue(sys_seconds{ sys_days{ 2037y / February / 6 } } + 6h + 28min + 15s == FromSecondsSince1901(last));
         for (Int64 count : { last - 86400, last - 1, last, last + 1, last + 2, last + 86400 })
         {
            auto time = FromSecondsSince1901(count);
            Assert::AreEqual(count, ToSecondsSince1901(time));
            Assert::IsTrue(time < FromSecondsSince1901(count + 1));
         }
         Assert::AreEqual(Int64(6311433600), ToSecondsSince1901(sys_days{ 2101y / January / 1 })); // well past it

         // the date and its text go on, and so does the end of 32 bit time_t in January 2038
         Assert::AreEqual(_T("February 4, 2037 11:59:59 pm"), FormatDateTime(Local(2037, 2, 4, 23, 59, 59)).c_str());
         Assert::AreEqual(_T("February 8, 2037 12:00:00 am"), FormatDateTime(Local(2037, 2, 8, 0, 0, 0)).c_str());
         Assert::AreEqual(_T("January 20, 2038 1:02:03 pm"), FormatDateTime(Local(2038, 1, 20, 13, 2, 3)).c_str());
         Assert::AreEqual(_T("July 4, 2126 9:00:00 am"), FormatDateTime(Local(2126, 7, 4, 9, 0, 0)).c_str());

         // day numbers don't notice it
         Assert::AreEqual(ToJulianDay(2037y / February / 5) + 3, ToJulianDay(2037y / February / 8));
         Assert::IsTrue(2126y / July / 4 == FromJulianDay(ToJulianDay(2126y / July / 4)));
      }

      TEST_METHOD(JulianDay_StoredFormat)
      {
         // the number that the Date class, which this replaces, stored for these dates
         Assert::AreEqual(Uint32(2415386), ToJulianDay(1901y / January / 1));
         Assert::AreEqual(Uint32(2460121), ToJulianDay(2023y / June / 25));
         Assert::IsTrue(2023y / June / 25 == FromJulianDay(2460121));
         Assert::IsTrue(FromJulianDay(0) < 1901y / January / 1); // nothing stored yet
         Assert::ExpectException<XProgrammingError>([] { ToJulianDay(2023y / February / 29); });
         Assert::ExpectException<XProgrammingError>([] { ToJulianDay(year{ -5000 } / January / 1); });
      }
   };
}
