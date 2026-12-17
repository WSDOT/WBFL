#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;

namespace UnitsUnitTests
{
	TEST_CLASS(TestStationFormat)
	{
	public:

      TEST_METHOD(TestDefaultValues)
      {
         StationFormat sf;
         Assert::IsTrue(sf.GetUnitOfMeasure() == StationFormat::UnitOfMeasure::Meter);

         sf.SetUnitOfMeasure(StationFormat::UnitOfMeasure::Feet);
         Assert::IsTrue(sf.GetUnitOfMeasure() == StationFormat::UnitOfMeasure::Feet);

         StationFormat sf1;
         StationFormat sf2(StationFormat::UnitOfMeasure::Feet);
         Assert::IsFalse(sf1 == sf2);
         Assert::IsFalse(StationFormats::SI == StationFormats::US);
         Assert::IsTrue(sf1 == StationFormats::SI);
         Assert::IsTrue(sf2 == StationFormats::US);
      }
		
		TEST_METHOD(TestSIFormat)
		{
         auto siFormat = StationFormats::SI;

         std::_tstring siStation(L"3+034.54");
         Assert::IsTrue(IsEqual(siFormat.FromString(siStation).first, 3034.54));

         std::_tstring siStation2(L"-3+034.54");
         Assert::IsTrue(IsEqual(siFormat.FromString(siStation2).first, -3034.54));

         Assert::IsTrue(siFormat.AsString(WBFL::Units::ConvertToSysUnits(9999.99, WBFL::Units::Measure::Meter)) == std::_tstring(L"9+999.990"));
         Assert::IsTrue(siFormat.AsString(WBFL::Units::ConvertToSysUnits(0.45, WBFL::Units::Measure::Meter)) == std::_tstring(L"0+000.450"));

         // Bad SI Station (use the US station)
         try { siFormat.FromString(L"3+34.54"); }
         catch (XUnit& e) { Assert::IsTrue(e.GetReasonCode() == XUnit::Reason::BadStationFormat); }
		}

      TEST_METHOD(TestUSFormat)
      {
         // We want to work in feet
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Feet);

         auto usFormat = StationFormats::US;

         // Valid US station
         std::_tstring usStation(L"3+34.54");
         Assert::IsTrue(IsEqual(usFormat.FromString(usStation).first, 334.54));

         std::_tstring usStation2(L"-3+34.54");
         Assert::IsTrue(IsEqual(usFormat.FromString(usStation2).first, -334.54));

         Assert::IsTrue(usFormat.AsString(WBFL::Units::ConvertToSysUnits(3434.34, WBFL::Units::Measure::Feet)) == std::_tstring(L"34+34.34"));
         Assert::IsTrue(usFormat.AsString(WBFL::Units::ConvertToSysUnits(9999.99, WBFL::Units::Measure::Feet)) == std::_tstring(L"99+99.99"));
         Assert::IsTrue(usFormat.AsString(WBFL::Units::ConvertToSysUnits(-9999.99, WBFL::Units::Measure::Feet)) == std::_tstring(L"-99+99.99"));
         Assert::IsTrue(usFormat.AsString(WBFL::Units::ConvertToSysUnits(0.45, WBFL::Units::Measure::Feet)) == std::_tstring(L"0+00.45"));

         // Bad US Station (use the SI station)
         try { usFormat.FromString(L"3+034.54"); }
         catch (XUnit& e) { Assert::IsTrue(e.GetReasonCode() == XUnit::Reason::BadStationFormat); }
      }

      TEST_METHOD(TestEdgeCases)
      {
         // We want to work in feet
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetLengthUnit(WBFL::Units::Measure::Feet);

         auto usFormat = StationFormats::US;

         // Valid US station
         std::_tstring usStation(L"-0+00.00");
         Assert::IsTrue(IsEqual(usFormat.FromString(usStation).first, 0.0));
      }

      TEST_METHOD(NotEqual)
      {
         Assert::IsTrue(StationFormats::SI != StationFormats::US);
         Assert::IsFalse(StationFormats::SI != StationFormats::SI);
      }

      TEST_METHOD(AsString_JustUnderAHundred_RoundsUp)
      {
         AutoSystem au;
         System::SetLengthUnit(Measure::Feet);
         Assert::AreEqual(_T("695+00.00"), StationFormats::US.AsString(69499.9999999).c_str());
      }

      TEST_METHOD(AsString_ZoneIndex_IsWrittenFromOne)
      {
         AutoSystem au;
         System::SetLengthUnit(Measure::Feet);
         Assert::AreEqual(_T("34+34.34,1"), StationFormats::US.AsString(3434.34, 0).c_str());
         Assert::AreEqual(_T("-34+34.34,2"), StationFormats::US.AsString(-3434.34, 1).c_str());
         Assert::AreEqual(_T("34+34.34,10"), StationFormats::US.AsString(3434.34, 9).c_str());
         Assert::AreEqual(_T("34+34.34,100"), StationFormats::US.AsString(3434.34, 99).c_str());
      }

      TEST_METHOD(FromString_ZoneIndex_IsReadFromOne)
      {
         AutoSystem au;
         System::SetLengthUnit(Measure::Feet);
         auto [station, zoneIdx] = StationFormats::US.FromString(_T("34+34.34,10"));
         Assert::AreEqual(3434.34, station, 1.0e-9);
         Assert::AreEqual((ZoneIndexType)9, zoneIdx);
      }

      TEST_METHOD(FromString_PlainNumber_IsTheStation)
      {
         AutoSystem au;
         System::SetLengthUnit(Measure::Feet);
         auto [station, zoneIdx] = StationFormats::US.FromString(_T("123.5"));
         Assert::AreEqual(123.5, station, 1.0e-12);
         Assert::AreEqual((ZoneIndexType)INVALID_INDEX, zoneIdx);
         Assert::AreEqual(0.0, StationFormats::US.FromString(_T("0")).first);
      }

      TEST_METHOD(FromString_TrailingSpaces_AreIgnored)
      {
         AutoSystem au;
         System::SetLengthUnit(Measure::Feet);
         Assert::AreEqual(100.0, StationFormats::US.FromString(_T("1+00.00  ")).first, 1.0e-12);
      }

      TEST_METHOD(FromString_NotAStation_Throws)
      {
         for (auto text : { _T("abc"), _T("1+2"), _T("1+00.00x"), _T("x+00.00") })
         {
            auto e = WBFL::System::ExpectThrow<XUnit>([&] { StationFormats::US.FromString(text); });
            Assert::IsTrue(e.GetReasonCode() == XUnit::Reason::BadStationFormat, text);
         }
      }
	};
}
