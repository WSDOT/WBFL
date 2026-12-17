#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;
using WBFL::System::ExpectThrow;

namespace UnitsUnitTests
{
	TEST_CLASS(TestXUnit)
	{
	public:
      static void CheckContext(const XUnit& e, XUnit::Reason reason, const std::_tstring& name, const std::_tstring& value)
      {
         Assert::IsTrue(e.GetReasonCode() == reason);
         Assert::IsNotNull(e.FindContextValue(name));
         Assert::AreEqual(value, *e.FindContextValue(name));
      }

      TEST_METHOD(GetReasonText_EveryReason)
      {
         auto text = [](XUnit::Reason reason) { return XUnit(reason, _T("f.cpp"), 1).GetReasonText(); };
         Assert::AreEqual(std::_tstring(_T("The text isn't a station")), text(XUnit::Reason::BadStationFormat));
         Assert::AreEqual(std::_tstring(_T("The units of measure have different dimensions")), text(XUnit::Reason::DimensionMismatch));
         Assert::AreEqual(std::_tstring(_T("A unit type with this name is already defined")), text(XUnit::Reason::UnitTypeAlreadyDefined));
         Assert::AreEqual(std::_tstring(_T("There is no unit type with this name")), text(XUnit::Reason::UnitTypeNotFound));
         Assert::AreEqual(std::_tstring(_T("A unit of measure with this tag is already defined in the unit type")), text(XUnit::Reason::UnitAlreadyDefined));
         Assert::AreEqual(std::_tstring(_T("There is no unit of measure with this tag in the unit type")), text(XUnit::Reason::UnitNotFound));
      }

      TEST_METHOD(GetReasonText_UnknownReason_ReasonNumber)
      {
         Assert::AreEqual(std::_tstring(_T("reason 99")), XUnit(static_cast<XUnit::Reason>(99), _T("f.cpp"), 1).GetReasonText());
      }

      TEST_METHOD(BadStationFormat_HasTheText)
      {
         StationFormat format(StationFormat::UnitOfMeasure::Feet);
         auto e = ExpectThrow<XUnit>([&] { format.FromString(_T("12+3x")); });
         CheckContext(e, XUnit::Reason::BadStationFormat, _T("station"), _T("12+3x"));
      }

      TEST_METHOD(DimensionMismatch_HasBothUnits)
      {
         DynamicPhysical length(0, 1, 0, 0, 0, 0.0, 1.0, 0.0, _T("m"));
         DynamicPhysical force(1, 1, -2, 0, 0, 0.0, 1.0, 0.0, _T("N"));
         auto e = ExpectThrow<XUnit>([&] { Convert(1.0, length, force); });
         CheckContext(e, XUnit::Reason::DimensionMismatch, _T("from"), _T("m"));
         CheckContext(e, XUnit::Reason::DimensionMismatch, _T("to"), _T("N"));

         e = ExpectThrow<XUnit>([&] { Convert(1.0, Measure::Feet, force); });
         CheckContext(e, XUnit::Reason::DimensionMismatch, _T("from"), Measure::Feet.UnitTag());
         e = ExpectThrow<XUnit>([&] { Convert(1.0, force, Measure::Feet); });
         CheckContext(e, XUnit::Reason::DimensionMismatch, _T("to"), Measure::Feet.UnitTag());
      }

      TEST_METHOD(UnitTypeManager_UnitTypeErrors_HaveTheName)
      {
         DynamicUnitTypeManager mgr;
         mgr.AddUnitType(_T("Velocity"), 0.0, 1.0, -1.0, 0.0, 0.0);

         auto e = ExpectThrow<XUnit>([&] { mgr.AddUnitType(_T("Velocity"), 0.0, 1.0, -1.0, 0.0, 0.0); });
         CheckContext(e, XUnit::Reason::UnitTypeAlreadyDefined, _T("unit type"), _T("Velocity"));

         e = ExpectThrow<XUnit>([&] { mgr.RemoveUnitType(_T("Speed")); });
         CheckContext(e, XUnit::Reason::UnitTypeNotFound, _T("unit type"), _T("Speed"));

         const DynamicUnitTypeManager& constMgr = mgr;
         e = ExpectThrow<XUnit>([&] { constMgr.GetUnitTypeDimension(_T("Speed")); });
         CheckContext(e, XUnit::Reason::UnitTypeNotFound, _T("unit type"), _T("Speed"));

         e = ExpectThrow<XUnit>([&] { mgr.AddUnit(_T("Speed"), _T("mps"), 1.0); });
         CheckContext(e, XUnit::Reason::UnitTypeNotFound, _T("unit type"), _T("Speed"));
      }

      TEST_METHOD(UnitTypeManager_UnitErrors_HaveTheUnitTypeAndTag)
      {
         DynamicUnitTypeManager mgr;
         mgr.AddUnitType(_T("Velocity"), 0.0, 1.0, -1.0, 0.0, 0.0);
         mgr.AddUnit(_T("Velocity"), _T("mps"), 1.0);

         auto e = ExpectThrow<XUnit>([&] { mgr.AddUnit(_T("Velocity"), _T("mps"), 1.0); });
         CheckContext(e, XUnit::Reason::UnitAlreadyDefined, _T("unit type"), _T("Velocity"));
         CheckContext(e, XUnit::Reason::UnitAlreadyDefined, _T("unit"), _T("mps"));

         e = ExpectThrow<XUnit>([&] { mgr.RemoveUnit(_T("Velocity"), _T("fps")); });
         CheckContext(e, XUnit::Reason::UnitNotFound, _T("unit"), _T("fps"));

         e = ExpectThrow<XUnit>([&] { mgr.GetUnit(_T("Velocity"), _T("fps")); });
         CheckContext(e, XUnit::Reason::UnitNotFound, _T("unit type"), _T("Velocity"));
         CheckContext(e, XUnit::Reason::UnitNotFound, _T("unit"), _T("fps"));
      }

      TEST_METHOD(UnitTypeManager_IndexOutOfRange_IsAProgrammingError)
      {
         DynamicUnitTypeManager mgr;
         mgr.AddUnitType(_T("Velocity"), 0.0, 1.0, -1.0, 0.0, 0.0);
         mgr.AddUnit(_T("Velocity"), _T("mps"), 1.0);

         Assert::AreEqual(std::_tstring(_T("Velocity")), mgr.GetUnitTypeName(0));
         Assert::AreEqual(std::_tstring(_T("mps")), mgr.GetUnitTag(_T("Velocity"), 0));
         ExpectThrow<WBFL::System::XProgrammingError>([&] { mgr.GetUnitTypeName(1); });
         ExpectThrow<WBFL::System::XProgrammingError>([&] { mgr.GetUnitTag(_T("Velocity"), 1); });
      }
	};
}
