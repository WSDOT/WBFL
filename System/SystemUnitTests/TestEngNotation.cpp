#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <System/EngNotation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   TEST_CLASS(TestEngNotation)
   {
   public:
      TEST_METHOD(EngineeringNotation)
      {
         auto text = [](Float64 value, int nDigits, int sigDigits) { std::_tostringstream os; os << eng_notation(value, nDigits, sigDigits); return os.str(); };
         Assert::AreEqual(_T("0.00e+00"), text(0.0, 2, 0).c_str());
         Assert::AreEqual(_T("-12.35e+03"), text(-12345.6, 2, 0).c_str()); // was cut off: -12.34
         Assert::AreEqual(_T("123.45e-06"), text(0.00012345, 2, 0).c_str());
         Assert::AreEqual(_T("1.00e+03"), text(999.999, 2, 0).c_str()); // rounding adds a digit
         Assert::AreEqual(_T("1.00e+00"), text(0.999999, 2, 0).c_str());
         Assert::AreEqual(_T("12.e-06"), text(1.2e-5, 0, 0).c_str());
      }
   };
}
