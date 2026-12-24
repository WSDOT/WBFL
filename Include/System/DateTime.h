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

#pragma once

#include <System\SysExp.h>
#include <chrono>
#include <string>

namespace WBFL
{
   namespace System
   {
      // Dates and times are std::chrono types: std::chrono::year_month_day for a date and std::chrono::system_clock::time_point for
      // a moment in time. These functions add what std::chrono doesn't have: local time without the time zone database, the text
      // that reports and drawings show, and the numbers that files and the registry store.

      /// Returns the local date at a moment in time
      SYSFUNC std::chrono::year_month_day GetLocalDate(std::chrono::system_clock::time_point time = std::chrono::system_clock::now());

      /// Returns the current year, local time
      SYSFUNC int GetCurrentYear();

      /// Returns the date as text, like "June 5, 2023"
      SYSFUNC std::_tstring FormatDate(const std::chrono::year_month_day& date);

      /// Returns the local time as text, like "4:05:09 pm"
      SYSFUNC std::_tstring FormatTime(std::chrono::system_clock::time_point time);

      /// Returns the local date and time as text, like "June 5, 2023 4:05:09 pm"
      SYSFUNC std::_tstring FormatDateTime(std::chrono::system_clock::time_point time);

      /// The last time that can be stored as seconds since 1901, the end of the year 9999
      constexpr Int64 MaxSecondsSince1901 = std::chrono::seconds(std::chrono::sys_days(std::chrono::year(10000) / 1 / 1) - std::chrono::sys_days(std::chrono::year(1901) / 1 / 1)).count() - 1;

      /// Returns the time as seconds since January 1, 1901 UTC. Library files store times this way.
      /// The number must be saved and loaded with 64 bits: it is more than 32 bits hold from February 6, 2037.
      SYSFUNC Int64 ToSecondsSince1901(std::chrono::system_clock::time_point time);

      /// Returns the time from seconds since January 1, 1901 UTC, 0 to MaxSecondsSince1901. Check a number read from a file first.
      SYSFUNC std::chrono::system_clock::time_point FromSecondsSince1901(Int64 seconds);

      /// Returns the Julian day number of a date. The registry stores dates this way.
      SYSFUNC Uint32 ToJulianDay(const std::chrono::year_month_day& date);

      /// Returns the date from a Julian day number
      SYSFUNC std::chrono::year_month_day FromJulianDay(Uint32 day);
   };
};
