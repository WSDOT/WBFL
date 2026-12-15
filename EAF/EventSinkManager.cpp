///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

#include "stdafx.h"
#include <EAF\EventSinkManager.h>
#include <EAF\EAFExceptions.h>

using namespace WBFL::EAF;

namespace
{
   // a type name from typeid (narrow, ASCII) as text
   std::_tstring TypeName(const char* name)
   {
      std::_tstring text;
      if (name)
      {
         while (*name)
         {
            text.push_back(static_cast<TCHAR>(static_cast<unsigned char>(*name++)));
         }
      }
      return text;
   }
}

void Detail::LogEventSinkFailure(std::_tstring_view category, std::_tstring_view eventName, const char* sinkType, const std::exception_ptr& ex, bool bInvalidated) noexcept
{
   try
   {
      // one record: the exception, inside a scope that names the event and the sink
      WBFL::System::LogScope scope(std::format(_T("Event {}, sink {} ({})"), eventName, TypeName(sinkType),
         bInvalidated ? _T("its results were discarded") : _T("it can't discard its results")));
      WBFL::System::Logger::Exception(category, ex, WBFL::System::LogSeverity::Error);
   }
   catch (...) // conformance: logging must not throw out of the event loop
   {
   }
}

void Detail::LogEventFired(std::_tstring_view category, std::_tstring_view eventName, IndexType sinkCount) noexcept
{
   try
   {
      WBFL_LOG(category, Debug, _T("Event {} fired to {} sinks"), std::_tstring(eventName), sinkCount);
   }
   catch (...) // conformance: logging must not throw out of the event loop
   {
   }
}

void Detail::ThrowEventSinkNotRecovered(std::_tstring_view eventName, const char* sinkType, const std::exception_ptr& ex)
{
   XShutDown shutdown(XShutDown::Reason::CorruptState, _T(__FILE__), __LINE__,
      { {_T("event"), std::_tstring(eventName)}, {_T("sink"), TypeName(sinkType)} }, ex);
   throw shutdown;
}
