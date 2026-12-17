#include "pch.h"
#include "CppUnitTest.h"
#include <Units\UnitsXML.h>
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;
using WBFL::System::ExpectThrow;

namespace UnitsUnitTests
{
	TEST_CLASS(TestUnitsXML)
	{
	public:
      // Converts 1 of the "from" unit to the "to" unit, both looked up in mgr
      static Float64 ConvertOne(const DynamicUnitTypeManager& mgr, LPCTSTR unitType, LPCTSTR from, LPCTSTR to)
      {
         return Convert(1.0, mgr.GetUnit(unitType, from), mgr.GetUnit(unitType, to));
      }

      // A declaration whose base length is feet, with one unit added to Length and Temperature and a new
      // Velocity unit type
      static UnitsDeclarationType MakeDeclaration()
      {
         ExtendedUnitsType extended;
         extended.UnitOfMeasure().push_back(UnitOfMeasureExType(201.168, UnitSystemEnum::unitsUS, _T("furlong"), _T("Length")));
         UnitOfMeasureExType kelvin(1.0, UnitSystemEnum::unitsSI, _T("K"), _T("Temperature"));
         kelvin.PreConvertTerm(-273.15);
         extended.UnitOfMeasure().push_back(kelvin);

         UnitTypeType velocity(_T("Velocity"), 0.0, 1.0, -1.0, 0.0, 0.0);
         velocity.UnitOfMeasure().push_back(UnitOfMeasureType(1.0, UnitSystemEnum::unitsSI, _T("m/s")));
         UnitOfMeasureType offset(1.0, UnitSystemEnum::unitsSI, _T("offset"));
         offset.PreConvertTerm(0.5);
         offset.PostConvertTerm(1.0);
         velocity.UnitOfMeasure().push_back(offset);
         ExtendedUnitTypeType unitTypes;
         unitTypes.UnitType().push_back(velocity);
         extended.UnitTypes(unitTypes);

         UnitsDeclarationType declaration;
         declaration.ExtendedUnits(extended);
         declaration.ConsistentUnits(ConsistentUnitsType(_T("kg"), _T("ft"), _T("sec"), _T("C"), _T("rad")));
         return declaration;
      }

      TEST_METHOD(CreateUnitTypeManager_NoDeclaration_BuiltInUnitsInSI)
      {
         auto mgr = UnitsXML::CreateUnitTypeManager();
         Assert::AreEqual((IndexType)16, mgr.GetUnitTypeCount());
         Assert::AreEqual(0.3048, ConvertOne(mgr, _T("Length"), _T("ft"), _T("m")), 1.0e-12);
         Assert::AreEqual(1.0, Convert(1.0, mgr.GetUnit(_T("Length"), _T("m")), mgr.GetBaseUnit(_T("Length"))), 1.0e-12);
         Assert::AreEqual(100.0, Convert(212.0, mgr.GetUnit(_T("Temperature"), _T("F")), mgr.GetUnit(_T("Temperature"), _T("C"))), 1.0e-9);
         Assert::IsTrue(mgr.HasUnit(_T("ThermalExpansion"), _T("1/F")));
      }

      TEST_METHOD(CreateUnitTypeManager_Declaration_AddsUnitsAndSetsBaseUnits)
      {
         auto declaration = MakeDeclaration();
         auto mgr = UnitsXML::CreateUnitTypeManager(&declaration);

         Assert::AreEqual((IndexType)17, mgr.GetUnitTypeCount());
         Assert::AreEqual(660.0, Convert(1.0, mgr.GetUnit(_T("Length"), _T("furlong")), mgr.GetBaseUnit(_T("Length"))), 1.0e-9);
         Assert::AreEqual(0.0, Convert(273.15, mgr.GetUnit(_T("Temperature"), _T("K")), mgr.GetUnit(_T("Temperature"), _T("C"))), 1.0e-9);
         Assert::AreEqual(2.5, ConvertOne(mgr, _T("Velocity"), _T("offset"), _T("m/s")), 1.0e-12); // (1 + 0.5)*1 + 1
      }

      TEST_METHOD(Initialize_EmptyDeclaration_ChangesNothing)
      {
         DynamicUnitTypeManager mgr;
         UnitsXML::InitDefaultUnits(mgr);
         UnitsDeclarationType declaration;
         UnitsXML::Initialize(&declaration, mgr);
         Assert::AreEqual((IndexType)16, mgr.GetUnitTypeCount());
         Assert::IsFalse(mgr.HasBaseUnits());

         // extended units without new unit types
         ExtendedUnitsType extended;
         extended.UnitOfMeasure().push_back(UnitOfMeasureExType(201.168, UnitSystemEnum::unitsUS, _T("furlong"), _T("Length")));
         declaration.ExtendedUnits(extended);
         UnitsXML::Initialize(&declaration, mgr);
         Assert::AreEqual((IndexType)16, mgr.GetUnitTypeCount());
         Assert::IsTrue(mgr.HasUnit(_T("Length"), _T("furlong")));
      }

      TEST_METHOD(Initialize_NullDeclaration_IsAProgrammingError)
      {
         DynamicUnitTypeManager mgr;
         ExpectThrow<WBFL::System::XProgrammingError>([&] { UnitsXML::Initialize(nullptr, mgr); });
      }

      TEST_METHOD(Initialize_UnitTypeOfUnknownName_Throws)
      {
         DynamicUnitTypeManager mgr;
         UnitsXML::InitDefaultUnits(mgr);
         ExtendedUnitsType extended;
         extended.UnitOfMeasure().push_back(UnitOfMeasureExType(1.0, UnitSystemEnum::unitsSI, _T("x"), _T("Speed")));
         UnitsDeclarationType declaration;
         declaration.ExtendedUnits(extended);
         auto e = ExpectThrow<XUnit>([&] { UnitsXML::Initialize(&declaration, mgr); });
         Assert::IsTrue(e.GetReasonCode() == XUnit::Reason::UnitTypeNotFound);
      }

      TEST_METHOD(CreateSystemUnitManager_BaseUnitsAreTheSystemUnits)
      {
         AutoSystem restore;
         System::SetLengthUnit(Measure::Feet);
         auto mgr = UnitsXML::CreateSystemUnitManager();
         Assert::AreEqual(1.0, Convert(1.0, mgr.GetUnit(_T("Length"), _T("ft")), mgr.GetBaseUnit(_T("Length"))), 1.0e-12);
      }

      TEST_METHOD(ConvertBetweenBaseUnits_ValueInBaseUnits)
      {
         auto si = UnitsXML::CreateUnitTypeManager();
         auto declaration = MakeDeclaration();
         auto us = UnitsXML::CreateUnitTypeManager(&declaration);

         LengthValueType length(3.048);
         UnitsXML::ConvertBetweenBaseUnits(length, si, us);
         Assert::AreEqual(10.0, (Float64)length, 1.0e-12);
         Assert::IsFalse(length.unit().present());
      }

      TEST_METHOD(ConvertBetweenBaseUnits_ValueWithItsOwnUnit_UnitIsCleared)
      {
         auto si = UnitsXML::CreateUnitTypeManager();
         auto declaration = MakeDeclaration();
         auto us = UnitsXML::CreateUnitTypeManager(&declaration);

         LengthValueType length(1.0);
         length.unit(LengthUnitType(_T("mile")));
         UnitsXML::ConvertBetweenBaseUnits(length, si, us);
         Assert::AreEqual(5280.0, (Float64)length, 1.0e-9);
         Assert::IsFalse(length.unit().present());

         length.unit(LengthUnitType(_T("furlong"))); // only in us
         auto e = ExpectThrow<XUnit>([&] { UnitsXML::ConvertBetweenBaseUnits(length, si, us); });
         Assert::IsTrue(e.GetReasonCode() == XUnit::Reason::UnitNotFound);
      }
	};
}
