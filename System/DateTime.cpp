///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <System\SysLib.h>
#include <System\DateTime.h>
#include <System\Checks.h>
#include <format>

using namespace std::chrono;

namespace
{
   constexpr sys_days Jan_1_1901{ 1901y / January / 1 };
   constexpr sys_days JulianDayZero{ sys_days{ 1970y / January / 1 } - days{ 2440588 } };

   // Local time from Windows, not std::chrono::current_zone, which needs the time zone database, or localtime_s, which
   // doesn't accept times before 1970
   SYSTEMTIME ToLocalTime(system_clock::time_point time)
   {
      constexpr sys_days Jan_1_1601{ 1601y / January / 1 }; // FILETIME counts 100 nanosecond intervals from here
      using Intervals = duration<Int64, std::ratio<1, 10'000'000>>;
      ULARGE_INTEGER intervals{};
      intervals.QuadPart = floor<Intervals>(time - Jan_1_1601).count();
      FILETIME fileTime{ intervals.LowPart, intervals.HighPart };
      SYSTEMTIME utc{}, local{};
      ::FileTimeToSystemTime(&fileTime, &utc);
      ::SystemTimeToTzSpecificLocalTimeEx(nullptr, &utc, &local);
      return local;
   }
}

year_month_day WBFL::System::GetLocalDate(system_clock::time_point time)
{
   auto local = ToLocalTime(time);
   return year{ local.wYear } / month{ local.wMonth } / day{ local.wDay };
}

int WBFL::System::GetCurrentYear()
{
   return static_cast<int>(GetLocalDate().year());
}

std::_tstring WBFL::System::FormatDate(const year_month_day& date)
{
   PRECONDITIONX(date.ok(), _T("The date is not valid"));
   static constexpr const TCHAR* months[]{ _T("January"), _T("February"), _T("March"), _T("April"), _T("May"), _T("June"),
      _T("July"), _T("August"), _T("September"), _T("October"), _T("November"), _T("December") };
   return std::format(_T("{} {}, {}"), months[static_cast<unsigned>(date.month()) - 1], static_cast<unsigned>(date.day()), static_cast<int>(date.year()));
}

std::_tstring WBFL::System::FormatTime(system_clock::time_point time)
{
   auto local = ToLocalTime(time);
   int hour = local.wHour % 12;
   return std::format(_T("{}:{:02}:{:02} {}"), hour == 0 ? 12 : hour, local.wMinute, local.wSecond, local.wHour < 12 ? _T("am") : _T("pm"));
}

std::_tstring WBFL::System::FormatDateTime(system_clock::time_point time)
{
   return FormatDate(GetLocalDate(time)) + _T(" ") + FormatTime(time);
}

Int64 WBFL::System::ToSecondsSince1901(system_clock::time_point time)
{
   Int64 count = floor<seconds>(time - Jan_1_1901).count();
   PRECONDITION_RANGE(count, 0, MaxSecondsSince1901);
   return count;
}

system_clock::time_point WBFL::System::FromSecondsSince1901(Int64 count)
{
   PRECONDITION_RANGE(count, 0, MaxSecondsSince1901);
   return Jan_1_1901 + seconds{ count };
}

Uint32 WBFL::System::ToJulianDay(const year_month_day& date)
{
   PRECONDITIONX(date.ok(), _T("The date is not valid"));
   auto count = (sys_days{ date } - JulianDayZero).count();
   PRECONDITION(0 <= count);
   return static_cast<Uint32>(count);
}

year_month_day WBFL::System::FromJulianDay(Uint32 day)
{
   return JulianDayZero + days{ day };
}
