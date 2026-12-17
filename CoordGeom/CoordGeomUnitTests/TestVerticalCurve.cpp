#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;
using WBFL::System::ExpectThrow;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestVerticalCurve)
	{
	public:
      TEST_METHOD(Test1)
      {
         Test1(true);
         Test1(false);
      }

      void Test1(bool bStandAlone)
      {
         auto vc = VerticalCurve::Create();

         if (!bStandAlone)
         {
            auto alignment = Alignment::Create();
            auto profile = Profile::Create();
            alignment->AddProfile(0, profile);
            profile->AddProfileElement(vc);
         }

         ProfilePoint pbg;
         ProfilePoint pvi;
         ProfilePoint pfg;


         // Sag curve
         pbg.Move(100, 100);
         pvi.Move(200, 50);
         pfg.Move(400, 100);

         vc->Init(pbg, pvi, pfg, 100, 200);

         Assert::IsTrue(IsEqual(vc->GetEntryGrade(), -0.5));
         Assert::IsTrue(IsEqual(vc->GetExitGrade(), 0.25));
         Assert::IsTrue(IsEqual(vc->GetLength(), 300.0));

         Assert::IsTrue(IsEqual(vc->GetElevation(150), 81.25));
         Assert::IsTrue(IsEqual(vc->GetElevation(200), 75.0));
         Assert::IsTrue(IsEqual(vc->GetElevation(250), 76.5625));

         Assert::IsTrue(IsEqual(vc->GetGrade(150), -0.25));
         Assert::IsTrue(IsEqual(vc->GetGrade(200), 0.0));
         Assert::IsTrue(IsEqual(vc->GetGrade(250), 0.0625));
         Assert::IsTrue(IsEqual(vc->GetGrade(0), -0.5));
         Assert::IsTrue(IsEqual(vc->GetGrade(600), 0.25));

         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(100, 100)); // high point at start
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(200, 75.0)); // low point between ends

         // adjust the curve so the high point is at the end
         pfg.SetElevation(200);
         vc->SetPFG(pfg);
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(400, 200)); // high point at end

         // make a crest curve
         pbg.Move(100, 100);
         pvi.Move(200, 150);
         pfg.Move(300, 50);
         vc->SetPBG(pbg);
         vc->SetPVI(pvi);
         vc->SetPFG(pfg);
         vc->SetLength(100, 100);

         // high point between ends
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(166.66667, 116.66667));

         // low point at end
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(300, 50));

         // adjust the curve so the low point at start
         pbg.SetElevation(10);
         vc->SetPBG(pbg);
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(100, 10));

         // From "Fundamentals of Surveying" Schmidt and Wong, Third Edition
         // PWS Engineering Press, 1985, ISBN 0-534-04161-2, pg 453, Example 12.3
         pbg.Move(4850, 436.34);
         pvi.Move(5250, 432.34);
         pfg.Move(5650, 441.14);
         vc->SetPBG(pbg);
         vc->SetPVI(pvi);
         vc->SetPFG(pfg);
         vc->SetLength(400, 400);

         Assert::IsTrue(IsEqual(vc->GetElevation(4700), 437.84));
         Assert::IsTrue(IsEqual(vc->GetElevation(4850), 436.34));
         Assert::IsTrue(IsEqual(vc->GetElevation(4900), 435.89));
         Assert::IsTrue(IsEqual(vc->GetElevation(5000), 435.29));
         Assert::IsTrue(IsEqual(vc->GetElevation(5100), 435.09));
         Assert::IsTrue(IsEqual(vc->GetElevation(5200), 435.29));
         Assert::IsTrue(IsEqual(vc->GetElevation(5300), 435.89));
         Assert::IsTrue(IsEqual(vc->GetElevation(5400), 436.89));
         Assert::IsTrue(IsEqual(vc->GetElevation(5500), 438.29));
         Assert::IsTrue(IsEqual(vc->GetElevation(5600), 440.09));
         Assert::IsTrue(IsEqual(vc->GetElevation(5650), 441.14));
         Assert::IsTrue(IsEqual(vc->GetElevation(6000), 448.84));

         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(5650, 441.14));
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(5100, 435.09));

         Float64 L, L1, L2;
         std::tie(L, L1, L2) = vc->GetCurveLengths();

         Float64 g1 = vc->GetEntryGrade();
         Float64 g2 = vc->GetExitGrade();

         Float64 A = vc->GetA();
         Assert::IsTrue(IsEqual(A, g2 - g1));
         Assert::IsTrue(IsEqual(vc->GetK1(), A / L));
         Assert::IsTrue(IsEqual(vc->GetK2(), A / L));
         Assert::IsTrue(IsEqual(vc->GetH(), A * L1 * L2 / (2 * L)));
         Assert::IsTrue(IsEqual(vc->GetE(0), 0.0));
         Assert::IsTrue(IsEqual(vc->GetE(L), 0.0));
         Assert::IsTrue(IsEqual(vc->GetE(L1), vc->GetH()));
         Assert::IsTrue(IsEqual(vc->GetE(L1 / 2), 0.8));
         Assert::IsTrue(IsEqual(vc->GetE(L1 + L2 / 2), 0.8));

         // put the points out of order
         vc->SetPBG(pfg);
         vc->SetPVI(pvi);
         vc->SetPFG(pbg);
         try { vc->GetLength(); }
         catch (XCoordGeom& e) { Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::VerticalCurvePoints); }
      }

      TEST_METHOD(Test2)
      {
         auto vc = VerticalCurve::Create();

         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         alignment->AddProfile(0, profile);
         profile->AddProfileElement(vc);

         ProfilePoint pbg;
         ProfilePoint pvi;
         ProfilePoint pfg;

         // create station equation
         alignment->AddStationEquation(150, 250);
         alignment->AddStationEquation(400, 200);

         // Sag curve
         pbg.Move(100, 100);
         pvi.Move(Station(1, 300), 50); // Station 3+00 in Station Equation Zone 1
         pfg.Move(400, 100);

         vc->Init(pbg, pvi, pfg, 100, 200);

         Assert::IsTrue(IsEqual(vc->GetEntryGrade(), -0.5));
         Assert::IsTrue(IsEqual(vc->GetExitGrade(), 0.25));
         Assert::IsTrue(IsEqual(vc->GetLength(), 300.));

         auto station = alignment->ConvertFromNormalizedStation(150);
         Assert::IsTrue(IsEqual(vc->GetElevation(station), 81.25));
         Assert::IsTrue(IsEqual(vc->GetGrade(station), -0.25));

         station = alignment->ConvertFromNormalizedStation(200);
         Assert::IsTrue(IsEqual(vc->GetElevation(station), 75.0));
         Assert::IsTrue(IsEqual(vc->GetGrade(station), 0.0));

         station = alignment->ConvertFromNormalizedStation(250);
         Assert::IsTrue(IsEqual(vc->GetElevation(station), 76.5625));
         Assert::IsTrue(IsEqual(vc->GetGrade(station), 0.0625));

         station = alignment->ConvertFromNormalizedStation(0);
         Assert::IsTrue(IsEqual(vc->GetElevation(station), 150.));
         Assert::IsTrue(IsEqual(vc->GetGrade(station), -0.50));

         station = alignment->ConvertFromNormalizedStation(600);
         Assert::IsTrue(IsEqual(vc->GetElevation(station), 150.0));
         Assert::IsTrue(IsEqual(vc->GetGrade(station), 0.25));

         // high point at start
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(Station(0, 100), 100.0));

         // low point between ends
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(Station(1, 300), 75.0));

         // high point at end
         pfg.SetElevation(200);
         vc->SetPFG(pfg);
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(Station(2, 300), 200.0));
      }

      TEST_METHOD(Test3)
      {
         Test3(true);
         Test3(false);
      }

      void Test3(bool bStandAlone)
      {
         // This is same as Test1, except that instead of PBG and PFG being points off the curve, 
         // they are the BVC and EVC. We input grades instead of lengths (PVI gets computed)
         auto vc = VerticalCurve::Create();

         if (!bStandAlone)
         {
            auto alignment = Alignment::Create();
            auto profile = Profile::Create();
            alignment->AddProfile(0, profile);
            profile->AddProfileElement(vc);
         }


         ProfilePoint pbg;
         ProfilePoint pfg;


         // Sag curve
         pbg.Move(100, 100);
         pfg.Move(400, 100);
         vc->Init(pbg, pfg, -0.5, 0.25);

         Float64 l, l1, l2;
         std::tie(l, l1, l2) = vc->GetCurveLengths();
         Assert::IsTrue(IsEqual(l, 300.0));
         Assert::IsTrue(IsEqual(l1, 100.0));
         Assert::IsTrue(IsEqual(l2, 200.0));

         Assert::IsTrue(IsEqual(vc->GetElevation(150), 81.25));
         Assert::IsTrue(IsEqual(vc->GetElevation(200), 75.0));
         Assert::IsTrue(IsEqual(vc->GetElevation(250), 76.5625));

         Assert::IsTrue(IsEqual(vc->GetGrade(150), -0.25));
         Assert::IsTrue(IsEqual(vc->GetGrade(200), 0.0));
         Assert::IsTrue(IsEqual(vc->GetGrade(250), 0.0625));
         Assert::IsTrue(IsEqual(vc->GetGrade(0), -0.5));
         Assert::IsTrue(IsEqual(vc->GetGrade(600), 0.25));

         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(100, 100)); // high point at start
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(200, 75.0)); // low point between ends

         // adjust the curve so the high point is at the end
         pfg.SetElevation(200);
         vc->SetPFG(pfg);
         Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {vc->GetHighPoint(); }).GetReasonCode() == XCoordGeom::Reason::VerticalCurvePoints); // the grades meet before the BVC
         vc->SetExitGrade(0.75);
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(400, 200)); // high point at end
      }

      TEST_METHOD(SymmetricCurve)
      {
         // when L2 is zero, the curve is symmetric and L1 is its total length
         ProfilePoint pbg(0, 100), pvi(200, 104), pfg(400, 116); // grades 2% and 6%
         auto vc = VerticalCurve::Create(pbg, pvi, pfg, 200, 0);
         auto same = VerticalCurve::Create(pbg, pvi, pfg, 100, 100);
         Assert::IsTrue(vc->GetPBG() == pbg);
         Assert::IsTrue(vc->GetPFG() == pfg);
         Assert::AreEqual(100.0, vc->GetL1(), 1e-9);
         Assert::AreEqual(100.0, vc->GetL2(), 1e-9);
         Assert::AreEqual(200.0, vc->GetLength(), 1e-9);
         Assert::IsTrue(vc->GetBVC() == ProfilePoint(100, 102));
         Assert::IsTrue(vc->GetEVC() == ProfilePoint(300, 110));
         Assert::AreEqual(1.0, vc->GetH(), 1e-9); // L1*L2*A/(2L)
         Assert::AreEqual(0.0002, vc->GetK1(), 1e-9); // A/L
         Assert::AreEqual(0.0002, vc->GetK2(), 1e-9);
         Assert::AreEqual(102 + 0.02 * 50 + 0.0001 * 2500, vc->GetElevation(150), 1e-9);
         Assert::AreEqual(0.04, vc->GetGrade(200), 1e-9);
         for (auto station : { 50.0, 100.0, 150.0, 200.0, 250.0, 300.0, 350.0 })
         {
            Assert::AreEqual(same->GetElevation(station), vc->GetElevation(station), 1e-9);
            Assert::AreEqual(same->GetGrade(station), vc->GetGrade(station), 1e-9);
         }

         // the lengths can be changed one at a time
         vc->SetL2(200);
         vc->SetL1(100);
         Assert::AreEqual(100.0, vc->GetL1(), 1e-9);
         Assert::AreEqual(200.0, vc->GetL2(), 1e-9);
         Assert::AreEqual(vc->GetA() * 200 / 300 / 100, vc->GetK1(), 1e-9); // unsymmetrical, so K isn't the same on both sides
         Assert::AreEqual(vc->GetA() * 100 / 300 / 200, vc->GetK2(), 1e-9);
         vc->SetL2(0); // symmetric again
         Assert::AreEqual(50.0, vc->GetL1(), 1e-9);

         // a symmetric curve defined by its grades
         auto from_grades = VerticalCurve::Create(ProfilePoint(100, 102), ProfilePoint(300, 110), 0.02, 0.06);
         Assert::IsTrue(from_grades->GetPVI() == pvi);
         Assert::AreEqual(100.0, from_grades->GetL1(), 1e-9);
         Assert::AreEqual(same->GetElevation(150), from_grades->GetElevation(150), 1e-9);
         Assert::AreEqual(same->GetGrade(250), from_grades->GetGrade(250), 1e-9);
      }

      TEST_METHOD(CrestCurve)
      {
         // the high point is in the second half: transition grade = 0.06 - 0.08*100/200 = 0.02
         auto vc = VerticalCurve::Create(ProfilePoint(0, 100), ProfilePoint(100, 106), ProfilePoint(200, 104), 100, 100);
         auto high = vc->GetHighPoint();
         Assert::AreEqual(150.0, high.GetStation().GetValue(), 1e-6);
         Assert::AreEqual(104.5, high.GetElevation(), 1e-6);
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(0, 100));
      }

      TEST_METHOD(ZeroLengthCurve)
      {
         // a grade break
         auto vc = VerticalCurve::Create(ProfilePoint(0, 100), ProfilePoint(100, 102), ProfilePoint(200, 101), 0, 0);
         ProfilePoint pvi(100, 102);
         Assert::IsTrue(vc->GetHighPoint() == pvi);
         Assert::IsTrue(vc->GetLowPoint() == pvi);
         Assert::AreEqual(0.02, vc->GetGrade(50), 1e-9);
         Assert::AreEqual(0.02, vc->GetGrade(100), 1e-9);
         Assert::AreEqual(-0.01, vc->GetGrade(150), 1e-9);
         Assert::AreEqual(101.0, vc->GetElevation(50), 1e-9);
         Assert::AreEqual(102.0, vc->GetElevation(100), 1e-9);
         Assert::AreEqual(101.5, vc->GetElevation(150), 1e-9);
         Assert::AreEqual(0.0, vc->GetE(0), 1e-9);
         Assert::AreEqual(0.0, vc->GetH(), 1e-9);
         Assert::IsTrue(vc->GetK1() == Float64_Max);
         Assert::IsTrue(vc->GetK2() == Float64_Max);
      }

      TEST_METHOD(PviAtTheEndOfTheCurve)
      {
         // the grades meet at the EVC so there isn't a second half
         auto vc = VerticalCurve::Create(ProfilePoint(0, 100), ProfilePoint(100, 102), 0.02, 0.05);
         Assert::AreEqual(100.0, vc->GetL1(), 1e-9);
         Assert::AreEqual(0.0, vc->GetL2(), 1e-9);
         Assert::AreEqual(101.0, vc->GetElevation(50), 1e-9);
         Assert::AreEqual(102.0, vc->GetElevation(100), 1e-9);
         Assert::AreEqual(0.05, vc->GetGrade(100), 1e-9);

         // and at the BVC
         vc->Init(ProfilePoint(0, 100), ProfilePoint(100, 105), 0.02, 0.05);
         Assert::AreEqual(0.0, vc->GetL1(), 1e-9);
         Assert::AreEqual(102.5, vc->GetElevation(50), 1e-9);
         Assert::AreEqual(0.05, vc->GetGrade(50), 1e-9);
      }

      TEST_METHOD(EqualGrades)
      {
         auto vc = VerticalCurve::Create(ProfilePoint(0, 100), ProfilePoint(100, 102), 0.02, 0.02);
         Assert::IsTrue(vc->GetPVI() == ProfilePoint(50, 101));
         Assert::AreEqual(101.5, vc->GetElevation(75), 1e-9);
         Assert::AreEqual(0.02, vc->GetGrade(75), 1e-9);
         Assert::IsTrue(vc->GetHighPoint() == ProfilePoint(100, 102));
         Assert::IsTrue(vc->GetLowPoint() == ProfilePoint(0, 100));
      }

      TEST_METHOD(InvalidCurves)
      {
         auto check = [](std::shared_ptr<VerticalCurve> vc)
         {
            Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {vc->GetLength(); }).GetReasonCode() == XCoordGeom::Reason::VerticalCurvePoints);
         };
         ProfilePoint pbg(0, 100), pvi(100, 102), pfg(200, 101);
         check(VerticalCurve::Create(pbg, pvi, pfg, 0, 100)); // L1 can't be zero if L2 isn't
         check(VerticalCurve::Create(pbg, pvi, pfg, -100, 100));
         check(VerticalCurve::Create(pbg, pvi, pfg, 100, -100));
         check(VerticalCurve::Create(pbg, pfg, 0.02, 0.02)); // parallel grade lines
         check(VerticalCurve::Create(pbg, pfg, 0.02, 0.05)); // the grade lines meet beyond the EVC

         // without an alignment, there aren't any station equations
         ProfilePoint zone(Station(1, 200), 104);
         check(VerticalCurve::Create(pbg, pvi, zone, 100, 100));
         check(VerticalCurve::Create(pbg, zone, 0.02, 0.02));
      }

      TEST_METHOD(Clone)
      {
         auto vc = VerticalCurve::Create(ProfilePoint(0, 100), ProfilePoint(100, 102), ProfilePoint(200, 101), 100, 100);
         auto clone = std::dynamic_pointer_cast<VerticalCurve>(vc->Clone());
         vc->SetL1(50);
         Assert::AreEqual(200.0, clone->GetLength(), 1e-9);
         Assert::IsNull(clone->GetProfile().get());
      }
   };
}
