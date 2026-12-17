#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestDirection)
	{
	public:
		
		TEST_METHOD(BasicProperties)
		{
			Direction dir;
			Assert::IsTrue(IsZero(dir.GetValue()));

			dir.SetValue(3.23);
			Assert::IsTrue(IsEqual(dir.GetValue(), 3.23));

			dir.SetValue(-3.23);
			Assert::IsTrue(IsEqual(dir.GetValue(), TWO_PI - 3.23));
		}

		TEST_METHOD(DMS)
		{
         Direction dir;

         // N 45 15 22.5 E =  44.74375deg = 0.780925757rad
         dir.SetDMS(Direction::NSDirection::North, 45, 15, 22.5, Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), 0.780925757));
         dir.SetValue(0);
         dir.SetValue(0.780925757);
         Direction::NSDirection ns;
         Direction::EWDirection ew;
         unsigned short d, m;
         Float64 s;
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5, 0.1));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         // N 45 15 22.5 W = 135.25625deg = 2.360666897rad
         dir.SetDMS(Direction::NSDirection::North, 45, 15, 22.5, Direction::EWDirection::West);
         Assert::IsTrue(IsEqual(dir.GetValue(), 2.360666897));
         dir.SetValue(0);
         dir.SetValue(2.360666897);
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5, 0.1));
         Assert::IsTrue(ew == Direction::EWDirection::West);

         // S 45 15 22.5 W = 224.74375deg = 3.922518411rad
         dir.SetDMS(Direction::NSDirection::South, 45, 15, 22.5, Direction::EWDirection::West);
         Assert::IsTrue(IsEqual(dir.GetValue(), 3.922518411));
         dir.SetValue(0);
         dir.SetValue(3.922518411);
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::South);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5, 0.1));
         Assert::IsTrue(ew == Direction::EWDirection::West);

         // S 45 15 22.5 E = 315.25625deg = 5.502259551rad
         dir.SetDMS(Direction::NSDirection::South, 45, 15, 22.5, Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), 5.502259551));
         dir.SetValue(0);
         dir.SetValue(5.502259551);
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::South);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5, 0.1));
         Assert::IsTrue(ew == Direction::EWDirection::East);


         try { dir.SetDMS(Direction::NSDirection::North, 100, 15, 22.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }

         try { dir.SetDMS(Direction::NSDirection::North, -10, 15, 22.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }

         try { dir.SetDMS(Direction::NSDirection::North, 45, 90, 22.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }

         try { dir.SetDMS(Direction::NSDirection::North, 45, -1, 22.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }

         try { dir.SetDMS(Direction::NSDirection::North, 45, 15, 122.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }

         try { dir.SetDMS(Direction::NSDirection::North, 45, 15, -22.5, Direction::EWDirection::East); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection); }


         try { dir.SetDMS(Direction::NSDirection::North, 45, 15, 22.5, Direction::EWDirection::East); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::East);
      }

      TEST_METHOD(Increment)
      {
         Direction dir(M_PI / 4);
         dir.Increment(M_PI / 4);
         Assert::IsTrue(IsEqual(dir.GetValue(), PI_OVER_2));

         dir.SetValue(3 * PI_OVER_2); // S 0 0 0 E
         dir.Increment(M_PI);
         Assert::IsTrue(IsEqual(dir.GetValue(), PI_OVER_2));

         dir.SetValue(3 * PI_OVER_2); // S 0 0 0 E
         dir.Increment(-M_PI);
         Assert::IsTrue(IsEqual(dir.GetValue(), PI_OVER_2));

         dir.SetValue(0);
         auto incremented_direction = dir.IncrementBy(1.0);
         Assert::IsTrue(IsEqual(dir.GetValue(), 0.0));
         Assert::IsTrue(IsEqual(incremented_direction.GetValue(), 1.0));
      }

      TEST_METHOD(FromString)
      {
         Direction dir;
         try { dir.FromString(_T("")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("                ")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("ABC123")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N S")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 100 45 12.3 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 90 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15 90.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("0.76")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("E 45 15 22.5 W")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15 22.5 N")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("NS 45 15 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15 22.5 EW")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 0A 15 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N A0 15 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 0A 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 A0 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15 A0.0 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N     45 15 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45     15 22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15     22.5 E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         try { dir.FromString(_T("N 45 15 22.5     E")); Assert::Fail(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadDirectionString); }

         // these ones are good
         try { dir.FromString(_T("      N 45 15 22.5 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }

         try { dir.FromString(_T("N 45 15 22.5 E        ")); }
         catch (XCoordGeom&) { Assert::Fail(); }

         try { dir.FromString(_T("        N 45 15 22.5 E        ")); }
         catch (XCoordGeom&) { Assert::Fail(); }

         try { dir.FromString(_T("N 45 15 22.5 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }

         Direction::NSDirection ns;
         Direction::EWDirection ew;
         unsigned short d, m;
         Float64 s;
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.FromString(_T("N 00 15 22.5 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)0);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.FromString(_T("N 45 00 22.5 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.FromString(_T("N 45 15 0.00 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.FromString(_T("N 45 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.FromString(_T("N 0 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)0);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), PI_OVER_2));

         try { dir.FromString(_T("N 0 W")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)0);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), PI_OVER_2));

         try { dir.FromString(_T("N 90 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)90);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), 0.0));

         try { dir.FromString(_T("N 90 W")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d,(unsigned short)90);
         Assert::AreEqual(m,(unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::West);
         Assert::IsTrue(IsEqual(dir.GetValue(), M_PI));

         try { dir.FromString(_T("S 0 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::South);
         Assert::AreEqual(d, (unsigned short)0);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), 3 * PI_OVER_2));

         try { dir.FromString(_T("S 0 W")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::South);
         Assert::AreEqual(d, (unsigned short)0);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East); // East is favored when ambiguous
         Assert::IsTrue(IsEqual(dir.GetValue(), 3 * PI_OVER_2));

         try { dir.FromString(_T("S 90 E")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);  // North is favored when ambiguous
         Assert::AreEqual(d, (unsigned short)90);
         Assert::AreEqual(m, (unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::East);
         Assert::IsTrue(IsEqual(dir.GetValue(), 0.0));

         try { dir.FromString(_T("S 90 W")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);  // North is favored when ambiguous
         Assert::AreEqual(d,(unsigned short)90);
         Assert::AreEqual(m,(unsigned short)0);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::West);
         Assert::IsTrue(IsEqual(dir.GetValue(), M_PI));

         try { dir.FromString(_T("N 34 54 W")); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)34);
         Assert::AreEqual(m, (unsigned short)54);
         Assert::IsTrue(IsEqual(s, 0.0));
         Assert::IsTrue(ew == Direction::EWDirection::West);
      }

      TEST_METHOD(Azimuth)
      {
         Direction dir;
         try { dir.SetAzimuth(370, 15, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(360, 15, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(-360, 15, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(-370, 15, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, 60, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, 90, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, -15, 22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, 15, 60.0); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, 15, 90.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }

         try { dir.SetAzimuth(45, 15, -22.5); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth); }


         try { dir.SetAzimuth(45, 15, 22.5); }
         catch (XCoordGeom&) { Assert::Fail(); }
         Direction::NSDirection ns;
         Direction::EWDirection ew;
         unsigned short d, m;
         Float64 s;
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::East);

         try { dir.SetAzimuth(-45, 15, 22.5); }
         catch (XCoordGeom&) { Assert::Fail(); }
         std::tie(ns, d, m, s, ew) = dir.GetDMS();
         Assert::IsTrue(ns == Direction::NSDirection::North);
         Assert::AreEqual(d, (unsigned short)45);
         Assert::AreEqual(m, (unsigned short)15);
         Assert::IsTrue(IsEqual(s, 22.5));
         Assert::IsTrue(ew == Direction::EWDirection::West);
      }

      TEST_METHOD(AngleBetween)
      {
         Direction d1(Direction::NSDirection::North, 45, 0, 0, Direction::EWDirection::East);
         Direction d2(Direction::NSDirection::North, 45, 0, 0, Direction::EWDirection::West);
         auto angle = d2.AngleBetween(d1);
         Assert::IsTrue(IsEqual(angle.GetValue(), PI_OVER_2));

         angle = d1.AngleBetween(d2);
         Assert::IsTrue(IsEqual(angle.GetValue(), 3 * PI_OVER_2));

         angle = d1.AngleBetween(d1);
         Assert::IsTrue(IsEqual(angle.GetValue(), 0.0));
      }

      TEST_METHOD(AsString)
      {
         // compare std::_tstring objects (not C strings) so embedded characters, such as a null, are detected
         Direction dir(Direction::NSDirection::North, 45, 15, 22.5, Direction::EWDirection::East);

         auto str = dir.AsString(_T("d,m,s"), true); // bearing
         Assert::IsTrue(str.find(_T('\0')) == std::_tstring::npos);
         Assert::IsTrue(str == std::_tstring(_T("N 45d 15m 22.50s E")));

         str = dir.AsString(_T("d,m,s"), false); // azimuth
         Assert::IsTrue(str.find(_T('\0')) == std::_tstring::npos);
         Assert::IsTrue(str == std::_tstring(_T("45d 15m 22.50s")));
      }

      TEST_METHOD(AzimuthAndOperators)
      {
         Direction direction;
         direction.SetAzimuth(ToRadians(90.0));
         Assert::AreEqual(0.0, direction.GetValue(), 1e-9);
         direction.SetAzimuth(ToRadians(30.0));
         Assert::AreEqual(ToRadians(60.0), direction.GetValue(), 1e-9);
         Assert::AreEqual(ToRadians(30.0), direction.GetAzimuth(), 1e-9);
         for (auto azimuth : { 2 * M_PI, -2 * M_PI })
         {
            Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {direction.SetAzimuth(azimuth); }).GetReasonCode() == XCoordGeom::Reason::InvalidAzimuth);
         }
         auto e = ExpectThrow<XCoordGeom>([&] {direction.SetDMS(Direction::NSDirection::North, 90, 0, 1.0, Direction::EWDirection::East); }); // past 90 degrees
         Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidDirection);

         direction += Angle(ToRadians(10.0));
         Assert::AreEqual(ToRadians(70.0), direction.GetValue(), 1e-9);
         direction -= Angle(ToRadians(80.0));
         Assert::AreEqual(ToRadians(350.0), direction.GetValue(), 1e-9);

         Direction copy(direction);
         direction.SetValue(1.0);
         Assert::IsTrue(copy != direction);
         copy = direction;
         Assert::IsTrue(copy == direction);
      }
	};
}
