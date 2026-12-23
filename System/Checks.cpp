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

#define BUILD_CHECKS

#include <System\SysLib.h>
#include <System\Checks.h>
#include <System\XProgrammingError.h>
#include <System\Logger.h>
#include <atomic>

using namespace WBFL::Debug;

namespace
{
   std::atomic<bool> g_bPreconditionDialog{ false }; // only a UI host turns it on
   std::atomic<bool> g_bDebuggerBreak{ true }; // only tests that fail checks on purpose turn it off
}

void Checks::EnablePreconditionDialog(bool bEnable) noexcept
{
   g_bPreconditionDialog = bEnable;
}

bool Checks::IsPreconditionDialogEnabled() noexcept
{
   return g_bPreconditionDialog;
}

void Checks::EnableDebuggerBreak(bool bEnable) noexcept
{
   g_bDebuggerBreak = bEnable;
}

bool Checks::IsDebuggerBreakEnabled() noexcept
{
   return g_bDebuggerBreak;
}

void Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason kind,
   LPCTSTR condition, const std::_tstring& values, WBFL::System::ContextFields context,
   LPCTSTR function, LPCTSTR file, Uint32 line)
{
   WBFL::System::XProgrammingError error(kind, condition ? condition : _T(""), values, function ? function : _T(""), file ? file : _T(""), line, std::move(context));

#if defined _DEBUG
   if (g_bDebuggerBreak && ::IsDebuggerPresent())
   {
      // A precondition failed. The caller broke the contract of the function named in "error".
      // Look up the call stack for the caller, then continue: the exception is thrown.
      __debugbreak(); // coverage: stops the tests
   } // coverage: not reached: every path above returns or throws
   else if (IsPreconditionDialogEnabled())
   {
      auto message = error.GetReasonText();
#if defined _UNICODE
      if (_CrtDbgReportW(_CRT_ASSERT, file, line, nullptr, L"[Precondition] %s\n", message.c_str()) == 1)
#else
      if (_CrtDbgReport(_CRT_ASSERT, file, line, nullptr, "[Precondition] %s\n", message.c_str()) == 1)
#endif
      {
         __debugbreak(); // "Retry": attach a debugger with the stack intact // coverage: stops the tests
      }
   }
#endif

   throw error;
} // coverage: not reached: every path above returns or throws

void Checks::CheckFailed(LPCTSTR condition, LPCTSTR function, LPCTSTR file, Uint32 line) noexcept
{
   try
   {
      std::_tostringstream os;
      os << file << _T("(") << line << _T("): [Check] ") << (condition ? condition : _T(""))
         << _T(" failed in ") << (function ? function : _T(""));
      auto message = os.str();
      ::OutputDebugString((message + _T("\n")).c_str());
      WBFL::System::Logger::LogText(_T("WBFL.Checks"), WBFL::System::LogSeverity::Error, file, line, message);
   }
   catch (...) // conformance: reporting a failed check must not throw
   { // coverage: only if memory runs out
   }

   if (g_bDebuggerBreak && ::IsDebuggerPresent())
   {
      __debugbreak(); // an internal invariant failed // coverage: stops the tests
   }
}
