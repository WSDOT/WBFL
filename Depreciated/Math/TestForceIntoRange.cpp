///////////////////////////////////////////////////////////////////////
// WBFL - Washington Bridge Foundation Libraries
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// Moved from Math/MathUnitTests/TestMathEx.cpp

      ///////////////////////////////////////////////////////////////////
      // ForceIntoRange(l, v, h)

      TEST_METHOD(ForceIntoRange_Inside_Unchanged)
      {
         Assert::AreEqual(1.5, ForceIntoRange(1.0, 1.5, 2.0));
      }

      TEST_METHOD(ForceIntoRange_Outside_Limit)
      {
         Assert::AreEqual(1.0, ForceIntoRange(1.0, 0.5, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, 2.5, 2.0));
         Assert::AreEqual(1.0, ForceIntoRange(1.0, -Inf, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, Inf, 2.0));
      }

      TEST_METHOD(ForceIntoRange_AtLimits_Unchanged)
      {
         Assert::AreEqual(1.0, ForceIntoRange(1.0, 1.0, 2.0));
         Assert::AreEqual(2.0, ForceIntoRange(1.0, 2.0, 2.0));
      }

      TEST_METHOD(ForceIntoRange_Integer)
      {
         Assert::AreEqual(3, ForceIntoRange(3, -1, 7));
         Assert::AreEqual(7, ForceIntoRange(3, 9, 7));
         Assert::AreEqual(5, ForceIntoRange(3, 5, 7));
      }

      TEST_METHOD(ForceIntoRange_NaN_NaN)
      {
         Assert::IsTrue(std::isnan(ForceIntoRange(1.0, NaN, 2.0)));
      }
