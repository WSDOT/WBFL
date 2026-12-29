#include "pch.h"
#include <System/InvalidateOnException.h>
#include <System/ExpectThrow.h>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::InvalidateOnException;

namespace SystemUnitTests
{
   TEST_CLASS(TestInvalidateOnException)
   {
   public:
      TEST_METHOD(CalculationThatThrows_LeavesNothingInTheCache)
      {
         std::vector<double> cache;
         WBFL::System::ExpectThrow<std::runtime_error>([&cache] {
            InvalidateOnException guard([&cache]() noexcept { cache.clear(); });
            cache.push_back(1.0); // half of the results
            throw std::runtime_error("stops here"); // conformance: a test needs an exception that isn't WBFL's
         });
         Assert::IsTrue(cache.empty());
      }

      TEST_METHOD(CompleteCalculation_IsKept)
      {
         std::vector<double> cache;
         {
            InvalidateOnException guard([&cache]() noexcept { cache.clear(); });
            cache.push_back(1.0);
            guard.Release();
         }
         Assert::AreEqual(size_t(1), cache.size());
      }

      TEST_METHOD(ReturnBeforeTheEnd_LeavesNothingInTheCache)
      {
         std::vector<double> cache;
         [&cache] {
            InvalidateOnException guard([&cache]() noexcept { cache.clear(); });
            cache.push_back(1.0);
            return; // forgot Release
         }();
         Assert::IsTrue(cache.empty());
      }
   };
}
