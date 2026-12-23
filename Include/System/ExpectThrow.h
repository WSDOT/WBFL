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

// Test-only helpers for the Microsoft Native Unit Test Framework.

#include <CppUnitTest.h>
#include <stdexcept>

namespace WBFL
{
   namespace System
   {
      /// @brief Runs f, which must throw an exception of type X, and returns the exception so the test can check it.
      /// Fails the test if f returns normally. An exception of another type propagates and fails the test.
      ///
      /// ~~~
      /// auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { manager.GetGraphBuilder(1); });
      /// Assert::IsTrue(e.GetReason() == WBFL::System::XProgrammingError::Reason::IndexOutOfRange);
      /// ~~~
      template <class X, class F>
      X ExpectThrow(F&& f)
      {
         try
         {
            f();
         }
         catch (const X& e)
         {
            return e;
         } // coverage: not reached: every path above returns or throws
         Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail(L"The expected exception wasn't thrown"); // coverage: only when a test fails
         throw std::logic_error("unreachable"); // Assert::Fail throws; conformance: test helper, never runs // coverage: only when a test fails
      }
   };
};
