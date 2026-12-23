#include "pch.h"
#include "CppUnitTest.h"
#include <System/DeferredDeleter.h>
#include <System/LeakReport.h>
#include <System/Logger.h>
#include <System/LogSinks.h>
#include <atomic>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   using WBFL::System::Logger; // the test framework also has a Logger

   namespace
   {
      // records which thread deleted it, and the order of deletions
      struct Tracked
      {
         Tracked(std::atomic<int>& count, std::thread::id& thread, std::vector<int>* order = nullptr, int id = 0) :
            Count(count), Thread(thread), Order(order), Id(id) {}
         ~Tracked()
         {
            Thread = std::this_thread::get_id();
            if (Order) Order->push_back(Id);
            Count++;
         }
         std::atomic<int>& Count;
         std::thread::id& Thread;
         std::vector<int>* Order;
         int Id;
      };

      struct ThrowsOnDelete
      {
         ~ThrowsOnDelete() noexcept(false) { throw std::runtime_error("destructor failed"); }
      };
   }

   TEST_CLASS(TestDeferredDeleter)
   {
   public:
      TEST_METHOD(DeletesOnAnotherThread)
      {
         std::atomic<int> count = 0;
         std::thread::id thread;
         DeferredDeleter deleter;
         deleter.Dispose(std::make_unique<Tracked>(count, thread));
         deleter.Drain();
         Assert::AreEqual(1, count.load());
         Assert::IsTrue(thread != std::this_thread::get_id());
         Assert::AreEqual((IndexType)0, deleter.GetPendingCount());
      }

      TEST_METHOD(DeletesInOrder)
      {
         std::atomic<int> count = 0;
         std::thread::id thread;
         std::vector<int> order;
         {
            DeferredDeleter deleter;
            for (int i = 0; i < 100; i++)
            {
               deleter.Dispose(std::make_unique<Tracked>(count, thread, &order, i));
            }
         } // the destructor drains
         Assert::AreEqual(100, count.load());
         for (int i = 0; i < 100; i++)
         {
            Assert::AreEqual(i, order[i]);
         }
      }

      TEST_METHOD(IgnoresAnEmptyPointer)
      {
         DeferredDeleter deleter;
         deleter.Dispose(std::unique_ptr<int>());
         Assert::AreEqual((IndexType)0, deleter.GetPendingCount());
      }

      TEST_METHOD(UsesACustomDeleter)
      {
         std::atomic<int> count = 0;
         auto release = [&count](int* p) { count++; delete p; };
         DeferredDeleter deleter;
         deleter.Dispose(std::unique_ptr<int, decltype(release)>(new int(7), release));
         deleter.Drain();
         Assert::AreEqual(1, count.load());
      }

      TEST_METHOD(ADestructorThatThrows_IsLoggedAndTheWorkerCarriesOn)
      {
         Logger::Reset();
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);

         std::atomic<int> count = 0;
         std::thread::id thread;
         DeferredDeleter deleter;
         {
            // MSVC doesn't free an object whose destructor throws, nor the holder whose destructor passes the exception on,
            // so they would be reported as leaks
            WBFL::Debug::UntrackedAllocations untracked;
            deleter.Dispose(std::make_unique<ThrowsOnDelete>());
         }
         deleter.Dispose(std::make_unique<Tracked>(count, thread));
         deleter.Drain();

         Assert::AreEqual(1, count.load()); // the next object was still deleted
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T("WBFL.System.Deferred"), _T("ThrowsOnDelete")));
         Logger::Reset();
      }

      TEST_METHOD(DrainAll_DrainsEveryDeleter)
      {
         std::atomic<int> count = 0;
         std::thread::id thread;
         DeferredDeleter a, b;
         for (int i = 0; i < 10; i++)
         {
            a.Dispose(std::make_unique<Tracked>(count, thread));
            b.Dispose(std::make_unique<Tracked>(count, thread));
         }
         DeferredDeleter::DrainAll();
         Assert::AreEqual(20, count.load());
      }

      TEST_METHOD(AnObjectMayDisposeAnotherWhenItIsDeleted)
      {
         struct Outer
         {
            Outer(DeferredDeleter& deleter, std::unique_ptr<int> inner) : Deleter(deleter), Inner(std::move(inner)) {}
            ~Outer() { Deleter.Dispose(std::move(Inner)); }
            DeferredDeleter& Deleter;
            std::unique_ptr<int> Inner;
         };

         DeferredDeleter deleter;
         deleter.Dispose(std::make_unique<Outer>(deleter, std::make_unique<int>(3)));
         deleter.Drain(); // the inner object was queued before the outer one finished, so this drains both
         Assert::AreEqual((IndexType)0, deleter.GetPendingCount());
      }

      TEST_METHOD(DestructorThrowsSomethingElse)
      {
         struct ThrowsInt { bool Throw = true; ~ThrowsInt() noexcept(false) { if (Throw) throw 5; } };
         Logger::Reset();
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         DeferredDeleter deleter;
         {
            WBFL::Debug::UntrackedAllocations untracked; // MSVC doesn't free them, as in the test above
            deleter.Dispose(std::make_unique<ThrowsInt>());
         }
         deleter.Drain();
         Assert::IsTrue(capture->Contains(LogSeverity::Error, _T(""), _T("threw an exception")));
         Logger::Reset();
      }
   };
}
