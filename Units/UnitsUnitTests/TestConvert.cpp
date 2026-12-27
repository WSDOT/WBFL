#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;

namespace UnitsUnitTests
{
	TEST_CLASS(TestConvert)
	{
	public:
		
		TEST_METHOD(TestUnitConvert)
		{
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::Inch, Measure::Millimeter), 25.4));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::Feet, Measure::Millimeter), 304.8));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::Inch2, Measure::Millimeter2), 645.16));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::Pound, Measure::Newton), 4.4482216));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::KSI, Measure::MPa), 6.8947573));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::KgPerMeter, Measure::LbfPerFeet), 0.6719689));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::LbfPerFeet, Measure::KgPerMeter), 1.4881639));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::LbfPerFeet3, Measure::KgPerMeter3), 16.018463));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::KipPerFeet3, Measure::KgPerMeter3), 16018.46337));
			Assert::IsTrue(IsEqual(Convert(0.0948, Measure::SqrtKSI, Measure::SqrtMPa), 0.2489246));

			Assert::IsTrue(IsEqual(Convert(100.0, Measure::Celsius, Measure::Fahrenheit), 212.0));
			Assert::IsTrue(IsEqual(Convert(212.0, Measure::Fahrenheit, Measure::Celsius), 100.0));
			Assert::IsTrue(IsEqual(Convert(0.0, Measure::Celsius, Measure::Fahrenheit), 32.0));
			Assert::IsTrue(IsEqual(Convert(32.0, Measure::Fahrenheit, Measure::Celsius), 0.0));

			// steel's coefficient of thermal expansion, commonly tabulated as ~11.7e-6/C or ~6.5e-6/F
			Assert::IsTrue(IsEqual(Convert(11.7e-6, Measure::PerCelsius, Measure::PerFahrenheit), 6.5e-6, 0.05e-6));
			Assert::IsTrue(IsEqual(Convert(6.5e-6, Measure::PerFahrenheit, Measure::PerCelsius), 11.7e-6, 0.05e-6));

			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::LbfFoot2), 2.419823));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::LbfInch2), 348.45452));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::KipInch2), 0.348455));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::KipFoot2), 2.419823e-03));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::KilonewtonMeter2), 1.0e-03));
			Assert::IsTrue(IsEqual(Convert(1.0, Measure::NewtonMeter2, Measure::NewtonMillimeter2), 1.0e06));

			// a unit per length is the unit divided by the length
			const Float64 foot = ConvertToSysUnits(1.0, Measure::Feet);
			Assert::AreEqual(ConvertToSysUnits(1.0, Measure::PoundMass) / foot, ConvertToSysUnits(1.0, Measure::LbmPerFeet), 1.0e-09);
			Assert::AreEqual(ConvertToSysUnits(1.0, Measure::Slug) / foot, ConvertToSysUnits(1.0, Measure::SlugPerFeet), 1.0e-06);
			Assert::AreEqual(ConvertToSysUnits(1.0, Measure::LbmPerFeet), ConvertToSysUnits(1.0, Measure::LbfPerFeet), 1.0e-09);
		}

		TEST_METHOD(TestSystemUnits)
		{
			// Default system units are SI units
			auto value = ConvertToSysUnits(20, Measure::KSI);
			Assert::AreEqual(137895145.86340001, value); // value in system units (Pa)
			value = ConvertFromSysUnits(value, Measure::KSI);
			Assert::AreEqual(20.0, value);

			// change unit system US
			AutoSystem as;
			System::SetMassUnit(WBFL::Units::Measure::KSlug);
			System::SetLengthUnit(WBFL::Units::Measure::Feet);
			System::SetTimeUnit(WBFL::Units::Measure::Second);

			value = ConvertToSysUnits(1000., Measure::MPa);
			Assert::AreEqual(20885.434233159238, value); // value in system units (KSF)
			value = ConvertFromSysUnits(value, Measure::MPa);
			Assert::AreEqual(1000., value, 0.000001);
		}

		TEST_METHOD(SystemUnits_MaxAndInfinity_AreUnchanged)
		{
			Assert::AreEqual(Float64_Max, ConvertFromSysUnits(Float64_Max, Measure::Feet));
			Assert::AreEqual(Float64_Inf, ConvertFromSysUnits(Float64_Inf, Measure::Feet));
			Assert::AreEqual(Float64_Max, ConvertToSysUnits(Float64_Max, Measure::Feet));
			Assert::AreEqual(Float64_Inf, ConvertToSysUnits(Float64_Inf, Measure::Feet));
		}

		TEST_METHOD(SystemUnits_Temperature)
		{
			Assert::AreEqual(100.0, ConvertToSysUnits(212.0, Measure::Fahrenheit), 1.0e-9);
			Assert::AreEqual(212.0, ConvertFromSysUnits(100.0, Measure::Fahrenheit), 1.0e-9);

			AutoSystem au;
			System::SetTemperatureUnit(Measure::Fahrenheit);
			Assert::AreEqual(212.0, ConvertToSysUnits(100.0, Measure::Celsius), 1.0e-9);
			Assert::AreEqual(100.0, ConvertFromSysUnits(212.0, Measure::Celsius), 1.0e-9);
		}

		TEST_METHOD(SystemUnits_TemperatureInACompoundUnit_IsADifference)
		{
			AutoSystem au;
			System::SetTemperatureUnit(Measure::Fahrenheit);

			// degree-days (time x temperature): 1 C-day = 86400 C-sec = 155520 F-sec, with no 32 F offset
			DynamicPhysical degreeDay(0.0, 0.0, 1.0, 1.0, 0.0, 86400.0, _T("C-day"));
			Assert::AreEqual(155520.0, ConvertToSysUnits(1.0, degreeDay), 1.0e-6);
			Assert::AreEqual(1.0, ConvertFromSysUnits(155520.0, degreeDay), 1.0e-12);

			// temperature per mass: 1 C/kg = 1.8 F/kg
			DynamicPhysical perMass(-1.0, 0.0, 0.0, 1.0, 0.0, 1.0, _T("C/kg"));
			Assert::AreEqual(1.8, ConvertToSysUnits(1.0, perMass), 1.0e-12);
			Assert::AreEqual(1.0, ConvertFromSysUnits(1.8, perMass), 1.0e-12);

			// absolute temperature keeps the offset
			Assert::AreEqual(212.0, ConvertToSysUnits(100.0, Measure::Celsius), 1.0e-9);
			Assert::IsTrue(IsAbsoluteTemperature(Measure::Celsius));
			Assert::IsFalse(IsAbsoluteTemperature(degreeDay));
			Assert::IsFalse(IsAbsoluteTemperature(Measure::PerFahrenheit));
		}
	};
}
