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
#include <EAF\EditScope.h>
#include <System\XProgrammingError.h>
#include <System\CrashDump.h>
#include <atomic>
#include <format>
#include <new>

using namespace WBFL::EAF;
using WBFL::System::LogSeverity;

namespace
{
   std::atomic<Uint64> g_NextOperationId{ 1 };
   thread_local const OperationScope* g_CurrentOperation = nullptr;

   // Enough to write a large project to a file. The pages are never touched, so they cost address space and page file, but no RAM.
   constexpr SIZE_T SetAsideSize = 64 * 1024 * 1024;
   std::atomic<void*> g_pSetAside{ nullptr };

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
   catch (const std::bad_alloc&)
   {
      ReleaseMemory();
      failure.Kind = FailureKind::Unknown;
      failure.Severity = LogSeverity::Critical;
   }
   catch (...)
   {
      failure.Kind = FailureKind::Unknown;
      failure.Severity = LogSeverity::Critical;
   }

   return failure;
}

bool Boundary::SetAsideMemory() noexcept
{
   if (g_pSetAside.load())
   {
      return true;
   }

   // From Windows, not from the heap: memory given back to the heap could stay reserved for blocks of its size
   void* pMemory = ::VirtualAlloc(nullptr, SetAsideSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
   if (!pMemory)
   {
      return false;
   }

   void* pExpected = nullptr;
   if (!g_pSetAside.compare_exchange_strong(pExpected, pMemory))
   {
      ::VirtualFree(pMemory, 0, MEM_RELEASE); // another thread was first
   }
   return true;
}

bool Boundary::ReleaseMemory() noexcept
{
   void* pMemory = g_pSetAside.exchange(nullptr);
   return pMemory && ::VirtualFree(pMemory, 0, MEM_RELEASE);
}

Failure Boundary::Handle(std::_tstring_view category, const std::exception_ptr& ex) noexcept
{
   Failure failure = Classify(ex); // releases the memory set aside, before anything here needs some
   failure.EditPutBack = EditScope::WasPutBack(ex);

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
