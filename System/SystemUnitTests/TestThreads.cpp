#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   class AutoMinItems
   {
   public:
      ~AutoMinItems() { Threads::SetMinItemsPerThread(m_Value); }
   private:
      IndexType m_Value = Threads::GetMinItemsPerThread();
   };

   TEST_CLASS(TestThreads)
   {
   public:
      TEST_METHOD(GetThreadParameters)
      {
         AutoMinItems restore;
         Threads::SetMinItemsPerThread(10);
         Assert::AreEqual((IndexType)10, Threads::GetMinItemsPerThread());

         IndexType nWorkers = 99, nItems = 99;
         Threads::GetThreadParameters(0, nWorkers, nItems); // divided by zero
         Assert::AreEqual((IndexType)0, nWorkers);
         Assert::AreEqual((IndexType)0, nItems);

         Threads::GetThreadParameters(10, nWorkers, nItems); // not enough for a second thread
         Assert::AreEqual((IndexType)0, nWorkers);
         Assert::AreEqual((IndexType)10, nItems);

         Threads::GetThreadParameters(100000, nWorkers, nItems); // as many threads as the computer runs at once
         Assert::AreEqual((IndexType)std::thread::hardware_concurrency(), nWorkers + 1);
         Assert::AreEqual((IndexType)100000 / (nWorkers + 1), nItems);
      }

      TEST_METHOD(SetMinItemsPerThread_Zero)
      {
         ExpectThrow<XProgrammingError>([] { Threads::SetMinItemsPerThread(0); });
      }
   };
}
