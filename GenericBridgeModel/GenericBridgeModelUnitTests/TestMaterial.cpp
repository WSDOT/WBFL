///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include "pch.h"

using namespace WBFL::GenericBridge;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestMaterial)
   {
   public:
      TEST_METHOD(ValuesOfEachStage)
      {
         StagedMaterial material;
         material.SetE(0, 0.0); // no stiffness yet
         material.SetE(3, 5000.0);
         material.SetDensity(3, 0.15);
         Assert::AreEqual(0.0, material.GetE(0));
         Assert::AreEqual(5000.0, material.GetE(3));
         Assert::AreEqual(0.15, material.GetDensity(3));
      }

      // The COM material keeps the first value
      TEST_METHOD(SettingAValueAgainReplacesIt)
      {
         StagedMaterial material;
         material.SetE(1, 4000.0);
         material.SetE(1, 5000.0);
         material.SetDensity(1, 0.15);
         material.SetDensity(1, 0.16);
         Assert::AreEqual(5000.0, material.GetE(1));
         Assert::AreEqual(0.16, material.GetDensity(1));
      }

      // The COM material gives the value of the first stage, or crashes when there is none
      TEST_METHOD(StageWithoutAValue)
      {
         StagedMaterial material;
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.GetE(0); });
         material.SetE(0, 4000.0);
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.GetE(1); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.GetDensity(0); });
      }

      TEST_METHOD(BadValues)
      {
         StagedMaterial material;
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.SetE(0, -1.0); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.SetE(INVALID_INDEX, 1.0); });
         WBFL::System::ExpectThrow<XProgrammingError>([&] { material.SetDensity(0, -1.0); });
      }
   };
}
