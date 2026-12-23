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
#include <memory>
#include <typeinfo>
#include <type_traits>

namespace WBFL
{
   namespace System
   {
      /// Deletes objects on a worker thread, so that code invalidating a large cache doesn't wait for the deletion.
      ///
      /// ~~~
      /// void CBridgeAgentImp::InvalidateSectionProperties(pgsTypes::SectionPropertyType type) noexcept
      /// {
      ///    m_Deleter.Dispose(std::exchange(m_pSectProps[type], std::make_unique<SectPropContainer>()));
      /// }
      /// ~~~
      ///
      /// - Dispose() takes a std::unique_ptr of any type and is noexcept. The object is queued at once and
      ///   one worker thread per deleter deletes the queued objects in order. If the object can't be queued
      ///   or the worker can't be started, it is deleted on the calling thread.
      /// - A destructor that throws on the worker is caught and logged at Error (category WBFL.System.Deferred);
      ///   the worker carries on. Each deletion is logged at Debug.
      /// - Drain() waits until every queued object is deleted. The destructor drains, and DrainAll() drains
      ///   every deleter in the process (the application calls it as the last thing before it exits).
      /// - **A disposed object must not refer back to its owner** (an agent or the broker): it may be gone
      ///   by the time the object is deleted.
      /// - **A deleter must not be a static or global object.** Its destructor waits for its worker thread,
      ///   and a static destroyed while a DLL is unloaded would wait under the loader lock and hang.
      ///   Each document's broker owns one.
      /// - The worker doesn't initialize COM.
      ///
      /// \ref WBFL_Error_Handling, "Deleting stale caches in the background".
      class SYSCLASS DeferredDeleter
      {
      public:
         DeferredDeleter();
         DeferredDeleter(const DeferredDeleter&) = delete;
         DeferredDeleter& operator=(const DeferredDeleter&) = delete;

         /// Drains, then stops the worker.
         ~DeferredDeleter();

         /// Queues an object for deletion on the worker thread. Does nothing for an empty pointer.
         template <class T, class D>
         void Dispose(std::unique_ptr<T, D> object) noexcept
         {
            if (!object) return;
            Disposable* holder = nullptr;
            try
            {
               holder = new Holder<T, D>(std::move(object));
            }
            catch (...)
            { // coverage: only if memory runs out
               // couldn't make the holder; object still owns its pointer and deletes it here, on the calling thread
               return; // coverage: only if memory runs out
            }
            Queue(holder);
         }

         /// Waits until every object queued so far is deleted.
         void Drain() noexcept;

         /// The number of objects queued and not yet deleted.
         IndexType GetPendingCount() const noexcept;

         /// Drains every deleter in the process.
         static void DrainAll() noexcept;

         /// The type-erased object the worker deletes.
         class SYSCLASS Disposable
         {
         public:
            virtual ~Disposable() noexcept(false) = default;
            virtual const std::type_info& GetType() const noexcept = 0;
         };

      private:
         template <class T, class D>
         class Holder : public Disposable
         {
         public:
            explicit Holder(std::unique_ptr<T, D>&& object) noexcept : m_Object(std::move(object)) {}
            ~Holder() noexcept(false) override
            {
               // delete here, not in unique_ptr's noexcept destructor, so that a destructor that throws can be caught and logged
               if constexpr (std::is_same_v<D, std::default_delete<T>>)
                  delete m_Object.release();
               else
                  m_Object.get_deleter()(m_Object.release());
            }
            const std::type_info& GetType() const noexcept override { return typeid(T); }
         private:
            std::unique_ptr<T, D> m_Object;
         };

         /// Takes ownership of the holder: queues it, or deletes it on the calling thread if it can't.
         void Queue(Disposable* holder) noexcept;

         class Impl;
         Impl* m_pImpl; // a raw pointer: the class is exported and Impl holds a std::thread
      };
   };
};
