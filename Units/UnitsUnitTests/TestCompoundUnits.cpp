#include "pch.h"
#include "CppUnitTest.h"
#include <Units\UnitsXML.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;

// Compound units of measure: products of mass, length, time, temperature and angle raised to whole, negative
// and fractional powers. The expected values are worked out by hand from SI definitions (1 lbf = 4.4482216152605 N,
// 1 ft = 0.3048 m, 1 slug = 14.5939029372 kg, 1 hr = 3600 s, 1 deg = pi/180 rad, 1 F = 5/9 C), not with the
// library's own formulas, in a slug-ft-hr-F-deg system where no base unit has a factor of 1, so every exponent
// counts.
namespace
{
   struct Case
   {
      LPCTSTR UnitType;   // the unit type in a DynamicUnitTypeManager
      bool bBuiltInType;  // UnitsXML::InitDefaultUnits defines the unit type
      LPCTSTR Tag;
      Float64 Mass, Length, Time, Temperature, Angle;
      Float64 ConvFactor; // to SI
      Float64 InSystem;   // 1 of this unit in slug-ft-hr-F-deg
   };

   const Case g_Cases[] =
   {
      // kg/(m s^2): 6894757.29317 Pa / 14.5939029372 * 0.3048 * 3600^2
      { _T("Pressure"),         true,  _T("ksi"),       1.0, -1.0, -2.0,  0.0,  0.0, 6894757.29317,        1.86624e12 },
      // kg/s^2: 14593.9029372 N/m / 14.5939029372 * 3600^2
      { _T("ForcePerLength"),   true,  _T("kip/ft"),    1.0,  0.0, -2.0,  0.0,  0.0, 14593.902937206362,   1.296e10 },
      // 1/m: 1000 * 0.3048
      { _T("PerLength"),        false, _T("1/mm"),      0.0, -1.0,  0.0,  0.0,  0.0, 1000.0,               304.8 },
      // kg^0.5 m^-0.5 s^-1: 1000 * sqrt(0.3048 / 14.5939029372) * 3600
      { _T("SqrtPressure"),     false, _T("sqrt(MPa)"), 0.5, -0.5, -1.0,  0.0,  0.0, 1000.0,               520264.574674872 },
      // kg m^2 s^-2 rad^-1: 1000 / 14.5939029372 / 0.3048^2 * 3600^2 * pi/180
      { _T("MomentPerAngle"),   false, _T("kN-m/rad"),  1.0,  2.0, -2.0,  0.0, -1.0, 1000.0,               166832627.740946 },
      // m/s: 1000 m/hr in ft/hr
      { _T("Velocity"),         false, _T("km/h"),      0.0,  1.0, -1.0,  0.0,  0.0, 1000.0 / 3600.0,      3280.83989501312 },
      // 1/C in 1/F
      { _T("ThermalExpansion"), true,  _T("1/C"),       0.0,  0.0,  0.0, -1.0,  0.0, 1.0,                  5.0 / 9.0 },
   };

   void UseSlugFootHourSystem()
   {
      System::SetSystemUnits(Measure::Slug, Measure::Feet, Measure::Hour, Measure::Fahrenheit, Measure::Degree);
   }

   // Measure's slug and degree have 12 significant digits
   void AreClose(Float64 expected, Float64 actual, LPCTSTR tag)
   {
      Assert::AreEqual(expected, actual, fabs(expected) * 1.0e-9, tag);
   }

   DynamicPhysical MakeUnit(const Case& c)
   {
      return DynamicPhysical(c.Mass, c.Length, c.Time, c.Temperature, c.Angle, c.ConvFactor, c.Tag);
   }
}

namespace UnitsUnitTests
{
   TEST_CLASS(TestCompoundUnits)
   {
   public:
      TEST_METHOD(BuiltInUnits_SystemUnits)
      {
         AutoSystem restore;
         UseSlugFootHourSystem();

         AreClose(g_Cases[0].InSystem, ConvertToSysUnits(1.0, Measure::KSI), _T("ksi"));
         AreClose(g_Cases[1].InSystem, ConvertToSysUnits(1.0, Measure::KipPerFoot), _T("kip/ft"));
         AreClose(g_Cases[2].InSystem, ConvertToSysUnits(1.0, Measure::PerMillimeter), _T("1/mm"));
         AreClose(g_Cases[3].InSystem, ConvertToSysUnits(1.0, Measure::SqrtMPa), _T("sqrt(MPa)"));
         AreClose(g_Cases[4].InSystem, ConvertToSysUnits(1.0, Measure::KiloNewtonMeterPerRadian), _T("kN-m/rad"));
         AreClose(g_Cases[5].InSystem, ConvertToSysUnits(1.0, Measure::KilometerPerHour), _T("km/h"));
         AreClose(g_Cases[6].InSystem, ConvertToSysUnits(1.0, Measure::PerCelsius), _T("1/C"));

         AreClose(1.0, ConvertFromSysUnits(g_Cases[3].InSystem, Measure::SqrtMPa), _T("sqrt(MPa)"));
         AreClose(1.0, ConvertFromSysUnits(g_Cases[4].InSystem, Measure::KiloNewtonMeterPerRadian), _T("kN-m/rad"));
      }

      TEST_METHOD(RunTimeUnits_SystemUnits)
      {
         AutoSystem restore;
         UseSlugFootHourSystem();

         for (const auto& c : g_Cases)
         {
            auto unit = MakeUnit(c);
            for (Float64 value : { 1.0, -12.5, 0.37, 1234.5 })
            {
               Float64 inSystem = ConvertToSysUnits(value, unit);
               AreClose(value * c.InSystem, inSystem, c.Tag);
               AreClose(value, ConvertFromSysUnits(inSystem, unit), c.Tag);
            }
         }
      }

      TEST_METHOD(RunTimeUnits_BaseUnits)
      {
         // the same values through a manager whose base units are slug-ft-hr-F-deg
         auto mgr = UnitsXML::CreateUnitTypeManager();
         for (const auto& c : g_Cases)
         {
            if (!c.bBuiltInType)
            {
               mgr.AddUnitType(c.UnitType, c.Mass, c.Length, c.Time, c.Temperature, c.Angle);
               mgr.AddUnit(c.UnitType, c.Tag, c.ConvFactor);
            }
         }
         mgr.SetBaseUnits(_T("slug"), _T("ft"), _T("hr"), _T("F"), _T("deg"));

         for (const auto& c : g_Cases)
         {
            const DynamicPhysical& unit = mgr.GetUnit(c.UnitType, c.Tag);
            DynamicPhysical base = mgr.GetBaseUnit(c.UnitType);
            AreClose(c.InSystem, Convert(1.0, unit, base), c.Tag);
            AreClose(1.0, Convert(c.InSystem, base, unit), c.Tag);
         }
      }

      TEST_METHOD(BetweenCompoundUnits)
      {
         // both factors differ from 1: 1 kN-m/rad = 1000 / (4448.2216152605 * 0.3048) * pi/180 kip-ft/deg
         DynamicPhysical kNmPerRad(1.0, 2.0, -2.0, 0.0, -1.0, 1000.0, _T("kN-m/rad"));
         DynamicPhysical kipFtPerDeg(1.0, 2.0, -2.0, 0.0, -1.0, 1355.8179483314004 / Measure::Degree.GetConvFactor(), _T("kip-ft/deg"));
         AreClose(0.012872887942974197, Convert(1.0, kNmPerRad, kipFtPerDeg), _T("direct"));

         // the same through system units
         AutoSystem restore;
         UseSlugFootHourSystem();
         AreClose(0.012872887942974197, ConvertFromSysUnits(ConvertToSysUnits(1.0, kNmPerRad), kipFtPerDeg), _T("system units"));

         // a run-time unit to a built-in one
         DynamicPhysical ksi(1.0, -1.0, -2.0, 0.0, 0.0, 6894757.29317, _T("ksi"));
         AreClose(6.89475729317, Convert(1.0, ksi, Measure::MPa), _T("ksi to MPa"));
      }

      TEST_METHOD(AbsoluteTemperatureWithAnOffset)
      {
         // kelvin in a Fahrenheit system: 273.15 K = 0 C = 32 F, 373.15 K = 212 F
         DynamicPhysical kelvin(0.0, 0.0, 0.0, 1.0, 0.0, -273.15, 1.0, 0.0, _T("K"));
         AutoSystem restore;
         UseSlugFootHourSystem();
         AreClose(32.0, ConvertToSysUnits(273.15, kelvin), _T("273.15 K"));
         AreClose(212.0, ConvertToSysUnits(373.15, kelvin), _T("373.15 K"));
         AreClose(373.15, ConvertFromSysUnits(212.0, kelvin), _T("212 F"));
      }

      TEST_METHOD(CompoundUnitWithItsOwnOffset)
      {
         // gauge pressure: psig = psi absolute minus one atmosphere (14.6959487755 psi), so 0 psig is 101325 Pa
         DynamicPhysical psig(1.0, -1.0, -2.0, 0.0, 0.0, 14.6959487755, 6894.75729317, 0.0, _T("psig"));
         AreClose(101325.0, Convert(0.0, psig, Measure::Pa), _T("0 psig"));
         AreClose(1.0, Convert(101325.0, Measure::Pa, psig) + 1.0, _T("101325 Pa")); // + 1: a tolerance relative to 1

         AutoSystem restore;
         UseSlugFootHourSystem();
         for (Float64 value : { 0.0, 50.0, -3.5 })
         {
            AreClose(value + 1.0, ConvertFromSysUnits(ConvertToSysUnits(value, psig), psig) + 1.0, _T("round trip"));
         }
      }
   };
}
