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
   TEST_CLASS(TestReinforcingSteel)
   {
      static WBFL::Materials::PsStrand Strand()
      {
         using PsStrand = WBFL::Materials::PsStrand;
         return PsStrand(_T("My strand"), PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524, 270.0, 243.0, 28500.0, 0.6, 0.217);
      }

      static WBFL::Materials::Rebar Bar()
      {
         using MyRebar = WBFL::Materials::Rebar;
         return MyRebar(_T("#5"), MyRebar::Grade60, MyRebar::Type::A706, MyRebar::Size::bs5);
      }

   public:
      TEST_METHOD(StrandProperties)
      {
         PrestressingStrand strand(Strand(), 1);
         Assert::AreEqual(_T("My strand"), strand.GetName().c_str());
         Assert::AreEqual(0.6, strand.GetNominalDiameter());
         Assert::AreEqual(0.217, strand.GetNominalArea());
         Assert::AreEqual(270.0, strand.GetUltimateStrength());
         Assert::AreEqual(243.0, strand.GetYieldStrength());
         Assert::AreEqual(28500.0, strand.GetModulusOfElasticity());
         Assert::IsTrue(strand.GetStrand() == Strand());
      }

      TEST_METHOD(PermanentStrandStays)
      {
         PrestressingStrand strand(Strand(), 1);
         Assert::AreEqual(0.0, strand.GetE(0));
         Assert::AreEqual(0.0, strand.GetDensity(0));
         Assert::AreEqual(28500.0, strand.GetE(1));
         Assert::AreEqual(28500.0, strand.GetE(100));
         Assert::AreEqual(490.0, WBFL::Units::ConvertFromSysUnits(strand.GetDensity(100), WBFL::Units::Measure::LbfPerFeet3), 1.0e-9);
      }

      // The COM strand still has weight, but no stiffness, in the stage it is removed
      TEST_METHOD(TemporaryStrandIsGoneInItsRemovalStage)
      {
         PrestressingStrand strand(Strand(), 1, 4);
         Assert::IsTrue(StageIndexType(4) == strand.GetRemovalStage());
         Assert::IsFalse(strand.IsInstalled(0));
         Assert::IsTrue(strand.IsInstalled(3));
         Assert::IsFalse(strand.IsInstalled(4));
         Assert::AreEqual(28500.0, strand.GetE(3));
         Assert::AreEqual(0.0, strand.GetE(4));
         Assert::AreEqual(0.0, strand.GetDensity(4));
      }

      TEST_METHOD(SteelThatIsNeverInstalled)
      {
         PrestressingStrand strand(Strand(), INVALID_INDEX);
         Assert::IsFalse(strand.IsInstalled(0));
         Assert::AreEqual(0.0, strand.GetE(100));
      }

      TEST_METHOD(BadStages)
      {
         WBFL::System::ExpectThrow<XProgrammingError>([] { PrestressingStrand(Strand(), 4, 3); });
         WBFL::System::ExpectThrow<XProgrammingError>([] { PrestressingStrand(Strand(), 1).GetE(INVALID_INDEX); });
      }

      TEST_METHOD(RebarProperties)
      {
         using namespace WBFL::Units;
         Rebar rebar(Bar(), 2);
         Assert::IsFalse(rebar.IsLumpSum());
         Assert::AreEqual(_T("#5"), rebar.GetName().c_str());
         Assert::AreEqual(0.625, ConvertFromSysUnits(rebar.GetNominalDiameter(), Measure::Inch), 1.0e-9);
         Assert::AreEqual(0.31, ConvertFromSysUnits(rebar.GetNominalArea(), Measure::Inch2), 1.0e-9);
         Assert::AreEqual(80.0, ConvertFromSysUnits(rebar.GetUltimateStrength(), Measure::KSI), 1.0e-9);
         Assert::AreEqual(60.0, ConvertFromSysUnits(rebar.GetYieldStrength(), Measure::KSI), 1.0e-9);
         Assert::AreEqual(0.0, rebar.GetE(1));
         Assert::AreEqual(29000.0, ConvertFromSysUnits(rebar.GetE(2), Measure::KSI), 1.0e-9);
      }

      TEST_METHOD(LumpSumReinforcement)
      {
         auto rebar = Rebar::CreateLumpSum(Bar(), 1.25, 2);
         Assert::IsTrue(rebar.IsLumpSum());
         Assert::AreEqual(0.0, rebar.GetNominalDiameter());
         Assert::AreEqual(1.25, rebar.GetNominalArea());
         Assert::AreEqual(Rebar(Bar(), 2).GetYieldStrength(), rebar.GetYieldStrength());
         WBFL::System::ExpectThrow<XProgrammingError>([] { Rebar::CreateLumpSum(Bar(), -1.0, 2); });
      }
   };
}
