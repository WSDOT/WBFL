#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestAngle)
	{
	public:
		
		TEST_METHOD(BasicProperties)
		{
			Angle angle;
			Assert::IsTrue(IsZero(angle.GetValue()));

         angle.SetValue(3.23);
			Assert::IsTrue(IsEqual(angle.GetValue(), 3.23));

         angle.SetValue(-3.23);
			Assert::IsTrue(IsEqual(angle.GetValue(), -3.23));
		}

		TEST_METHOD(DMS)
		{
         Angle angle;

         try { angle.SetDMS(-14, 60, 13.5); } // Invalid minutes
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAngle); }

         try { angle.SetDMS(-14, 65, 13.5); } // Invalid minutes
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAngle); }

         //try { angle.SetDMS(-14, -10, 13.5); } // Invalid minutes (generates compiler warning C4244)
         //catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAngle); }

         try { angle.SetDMS(-14, 25, 60.0); } // Invalid seconds
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAngle); }

         try { angle.SetDMS(-14, 25, -10.0); } // Invalid seconds
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::InvalidAngle); }

         try { angle.SetDMS(-14, 25, 13.5); } // Valid angle
         catch (XCoordGeom&) { Assert::IsTrue(false); } // should not get here

         auto [d, m, s] = angle.GetDMS();
         Assert::IsTrue(d == -14);
         Assert::IsTrue(m == 25);
         Assert::IsTrue(IsEqual(s, 13.5));
      }

      TEST_METHOD(Normalize)
      {
         Angle angle(-2 * TWO_PI);
         angle.Normalize();
         Assert::IsTrue(IsZero(angle.GetValue()));

         angle.SetValue(2 * TWO_PI);
         angle.Normalize();
         Assert::IsTrue(IsZero(angle.GetValue()));

         angle.SetValue(TWO_PI);
         angle.Normalize();
         Assert::IsTrue(IsZero(angle.GetValue()));

         angle.SetValue(1.25 * TWO_PI);
         angle.Normalize();
         Assert::IsTrue(IsEqual(angle.GetValue(), PI_OVER_2));

         angle.SetValue(-1.25 * TWO_PI);
         angle.Normalize();
         Assert::IsTrue(IsEqual(angle.GetValue(), 3 * PI_OVER_2));
      }

      TEST_METHOD(Increment)
      {
         Angle angle;
         angle.Increment(PI_OVER_2);
         Assert::IsTrue(IsEqual(angle.GetValue(), PI_OVER_2));

         auto incremented_angle = angle.IncrementBy(PI_OVER_2);
         Assert::IsTrue(IsEqual(incremented_angle.GetValue(), M_PI));
         Assert::IsTrue(IsEqual(angle.GetValue(), PI_OVER_2));
      }

      TEST_METHOD(FromString)
      {
         Angle angle;

         try { angle.FromString(_T("")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("                 ")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("A")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("+12.5 L")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("-12.5 L")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("+12.5 R")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("-12.5 R")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("x12.5 L")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12.5 LR")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12.5 x")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("DD 13 14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 MM 14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 SS.ss")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 -10 14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 60 14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 65 14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 -14.15")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 60.00")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 65.00")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 14.15 LR")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("12 13 14.15 x")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("-12 13 14.15 L")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("+12 13 14.15 L")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("-12 13 14.15 R")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         try { angle.FromString(_T("+12 13 14.15 R")); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::BadAngleString); }

         // these should work
         try { angle.FromString(_T("12 13 R")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         auto [d, m, s] = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12 13 L")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("-12.5")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5 L")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5 R")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5 l")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5 r")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("               12.5 L")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12.5 L                 ")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("         12.5 L           ")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 30);
         Assert::IsTrue(IsZero(s));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60.))));

         try { angle.FromString(_T("12 13 14.15 L")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));

         try { angle.FromString(_T("12 13 14.15 R")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));

         try { angle.FromString(_T("12 13 14.15")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));

         try { angle.FromString(_T("+12 13 14.15")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));

         try { angle.FromString(_T("-12 13 14.15")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == -12);
         Assert::IsTrue(m == 13);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));

         try { angle.FromString(_T("00 00 14.15")); }
         catch (XCoordGeom&) { Assert::IsTrue(false); }
         std::tie(d, m, s) = angle.GetDMS();
         Assert::IsTrue(d == 0);
         Assert::IsTrue(m == 0);
         Assert::IsTrue(IsEqual(s, 14.15));
         Assert::IsTrue(IsEqual(angle.GetValue(), ToRadians(BinarySign(d) * (fabs(d) + m / 60. + s / 3600.))));
      }

      TEST_METHOD(AsString_LessThanZero)
      {
         Angle angle(-7, 0, 30);
         Assert::IsTrue(angle.AsString(_T(",,")) == _T("7 00 30.00 R"));
         Assert::IsTrue(angle.AsString(_T(",,"), true) == _T("-7 00 30.00"));
         Assert::IsTrue(Angle(angle.AsString(_T(",,"))) == angle);

         // less than one degree
         angle.SetValue(ToRadians(-0.5));
         Assert::IsTrue(angle.AsString(_T(",,")) == _T("0 30 00.00 R"));
         Assert::IsTrue(angle.AsString(_T(",,"), true) == _T("-0 30 00.00"));

         // more than a full circle
         angle.SetValue(ToRadians(-370.));
         Assert::IsTrue(angle.AsString(_T(",,")) == _T("10 00 00.00 R"));
         angle.SetValue(ToRadians(370.));
         Assert::IsTrue(angle.AsString(_T(",,")) == _T("10 00 00.00 L"));
         angle.SetValue(ToRadians(350.));
         Assert::IsTrue(angle.AsString(_T(",,")) == _T("350 00 00.00 L"));
      }

      TEST_METHOD(AsString)
      {
         // compare std::_tstring objects (not C strings) so embedded characters, such as a null, are detected
         Angle angle(14, 25, 13.5);
         auto str = angle.AsString(_T("d,m,s"));
         Assert::IsTrue(str.find(_T('\0')) == std::_tstring::npos);
         Assert::IsTrue(str == std::_tstring(_T("14d 25m 13.50s L")));
      }

      TEST_METHOD(OnePartString)
      {
         Angle angle;
         angle.FromString(_T("10R"));
         Assert::AreEqual(ToRadians(-10.0), angle.GetValue(), 1e-12);
         angle.FromString(_T("12.5l"));
         Assert::AreEqual(ToRadians(12.5), angle.GetValue(), 1e-12);
         for (auto text : { _T("-10R"),_T("+10L"),_T("L"),_T("10X") })
         {
            Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {angle.FromString(text); }).GetReasonCode() == XCoordGeom::Reason::BadAngleString);
         }

         Angle copy(angle);
         Assert::IsFalse(copy != angle);
         angle.SetValue(1.0);
         Assert::IsTrue(copy != angle);
         copy = angle;
         Assert::IsTrue(copy == angle);
      }
	};
}
