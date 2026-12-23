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
#include <System\DeferredDeleter.h>
#include <System\Logger.h>
#include <System\LeakReport.h>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <set>
#include <thread>

using namespace WBFL::System;

namespace
{
   constexpr LPCTSTR Category = _T("WBFL.System.Deferred");

   std::_tstring TypeName(const std::type_info& type)
   {
      std::string name(type.name());
      return std::_tstring(name.begin(), name.end()); // type names are ASCII
   }

   void DeleteAndLog(DeferredDeleter::Disposable* holder) noexcept
   {
      std::_tstring type;
      try
      {
         type = TypeName(holder->GetType());
         delete holder;
         WBFL_LOG(Category, Debug, _T("Deleted a {}"), type);
      }
      catch (const std::exception& e)
      {
         Logger::Exception(Category, e);
         WBFL_LOG(Category, Error, _T("The destructor of a {} threw an exception"), type);
      }
      catch (...)
      {
         WBFL_LOG(Category, Error, _T("The destructor of a {} threw an exception"), type);
      }
   }

   // every live deleter, for DrainAll
   std::mutex& RegistryMutex()
   {
      // never deleted (deleters may be drained during static destruction), so not tracked as a leak
      static auto* mutex = [] { WBFL::Debug::UntrackedAllocations untracked; return new std::mutex; }();
      return *mutex;
   }

   std::set<DeferredDeleter*>& Registry()
   {
      // never deleted, like the mutex; its nodes are freed as deleters are destroyed
      static auto* registry = [] { WBFL::Debug::UntrackedAllocations untracked; return new std::set<DeferredDeleter*>; }();
      return *registry;
   }
}

class DeferredDeleter::Impl
{
public:
   mutable std::mutex Mutex;
   std::condition_variable WorkAvailable;
   std::condition_variable Idle;
   std::deque<Disposable*> Queue;
   bool bBusy = false;  // the worker is deleting an object it took off the queue
   bool bStop = false;
   std::thread Worker;

   void Run() noexcept
   {
      std::unique_lock<std::mutex> lock(Mutex);
      while (true)
      {
         WorkAvailable.wait(lock, [this] { return bStop || !Queue.empty(); });
         if (Queue.empty())
         {
            return; // stopping, and nothing left to delete
         }
         auto holder = Queue.front();
         Queue.pop_front();
         bBusy = true;
         lock.unlock();
         DeleteAndLog(holder);
         lock.lock();
         bBusy = false;
         if (Queue.empty()) Idle.notify_all();
      }
   } // coverage: not reached: every path above returns or throws
};

DeferredDeleter::DeferredDeleter() :
   m_pImpl(new Impl)
{
   std::lock_guard<std::mutex> lock(RegistryMutex());
   Registry().insert(this);
}

DeferredDeleter::~DeferredDeleter()
{
   {
      std::lock_guard<std::mutex> lock(RegistryMutex());
      Registry().erase(this);
   }

   Drain();
   {
      std::lock_guard<std::mutex> lock(m_pImpl->Mutex);
      m_pImpl->bStop = true;
   }
   m_pImpl->WorkAvailable.notify_all();
   if (m_pImpl->Worker.joinable()) m_pImpl->Worker.join();
   delete m_pImpl;
}

void DeferredDeleter::Queue(Disposable* holder) noexcept
{
   try
   {
      std::unique_lock<std::mutex> lock(m_pImpl->Mutex);
      if (!m_pImpl->Worker.joinable())
      {
         m_pImpl->Worker = std::thread([impl = m_pImpl] { impl->Run(); }); // started on first use
      }
      m_pImpl->Queue.push_back(holder);
      lock.unlock();
      m_pImpl->WorkAvailable.notify_one();
      return;
   }
   catch (...)
   { // coverage: only if a thread can't be started or memory runs out
      // the thread couldn't be started or the queue couldn't grow: delete it here
   } // coverage: only if a thread can't be started or memory runs out
   DeleteAndLog(holder); // coverage: only if a thread can't be started or memory runs out
}

void DeferredDeleter::Drain() noexcept
{
   std::unique_lock<std::mutex> lock(m_pImpl->Mutex);
   m_pImpl->Idle.wait(lock, [this] { return m_pImpl->Queue.empty() && !m_pImpl->bBusy; });
}

IndexType DeferredDeleter::GetPendingCount() const noexcept
{
   std::lock_guard<std::mutex> lock(m_pImpl->Mutex);
   return m_pImpl->Queue.size() + (m_pImpl->bBusy ? 1 : 0);
}

void DeferredDeleter::DrainAll() noexcept
{
   // drained under the registry lock, so no deleter is destroyed while it's drained
   std::lock_guard<std::mutex> lock(RegistryMutex());
   for (auto* deleter : Registry())
   {
      deleter->Drain();
   }
}
