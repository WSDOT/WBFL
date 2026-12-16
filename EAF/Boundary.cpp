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

// conformance-file: boundary

#include "stdafx.h"
#include <EAF\Boundary.h>
#include <EAF\EAFExceptions.h>
#include <System\XProgrammingError.h>
#include <System\CrashDump.h>
#include <atomic>
#include <format>

using namespace WBFL::EAF;
using WBFL::System::LogSeverity;

namespace
{
   std::atomic<Uint64> g_NextOperationId{ 1 };
   thread_local const OperationScope* g_CurrentOperation = nullptr;

   Uint64 NextOperationId() noexcept
   {
      return g_NextOperationId.fetch_add(1, std::memory_order_relaxed);
   }
}

OperationScope::OperationScope(std::_tstring name) :
   m_Id(NextOperationId()),
   m_Name(std::move(name)),
   m_LogScope(std::format(_T("{} #{}"), m_Name, m_Id)),
   m_Previous(g_CurrentOperation)
{
   g_CurrentOperation = this;
}

OperationScope::~OperationScope()
{
   g_CurrentOperation = m_Previous;
}

const OperationScope* OperationScope::GetCurrent() noexcept
{
   return g_CurrentOperation;
}

Failure Boundary::Classify(const std::exception_ptr& ex) noexcept
{
   Failure failure;
   failure.Exception = ex;
   if (!ex)
   {
      return failure; // Unknown, Critical
   }

   try
   {
      std::rethrow_exception(ex);
   }
   catch (const XShutDown& e)
   {
      failure.Kind = FailureKind::Fatal;
      failure.Severity = LogSeverity::Critical;
      failure.AttemptSave = e.AttemptSave();
      try
      {
         failure.UserMessage = e.GetUserMessage();
      }
      catch (...) // the message can't be built (out of memory): the host shows its generic message
      {
         failure.UserMessage.clear();
      }
   }
   catch (const XUnwind& e)
   {
      failure.Kind = FailureKind::RequestFailed;
      failure.Severity = e.GetLogSeverity();
      try
      {
         failure.UserMessage = e.GetUserMessage();
      }
      catch (...) // the message can't be built (out of memory): the host shows its generic message
      {
         failure.UserMessage.clear();
      }
   }
   catch (const WBFL::System::XProgrammingError&)
   {
      failure.Kind = FailureKind::ProgrammingError;
      failure.Severity = LogSeverity::Error;
   }
   catch (...)
   {
      failure.Kind = FailureKind::Unknown;
      failure.Severity = LogSeverity::Critical;
   }

   return failure;
}

Failure Boundary::Handle(std::_tstring_view category, const std::exception_ptr& ex) noexcept
{
   Failure failure = Classify(ex);

   if (const auto* operation = OperationScope::GetCurrent())
   {
      failure.OperationId = operation->GetId();
      try
      {
         failure.Operation = operation->GetName();
      }
      catch (...) // out of memory: the log still has the operation's scope
      {
         failure.Operation.clear();
      }
   }

   if (ex)
   {
      WBFL::System::Logger::Exception(category, ex, failure.Severity); // never throws
   }
   else
   {
      try
      {
         WBFL_LOG(category, Critical, _T("A boundary was asked to handle a failure with no exception"));
      }
      catch (...) // conformance: a boundary must not throw
      {
      }
   }

   if (failure.Severity == LogSeverity::Critical)
   {
      failure.DumpFile = WBFL::System::CrashDump::Write(); // never throws; empty when dumps are off
   }
   return failure;
}
