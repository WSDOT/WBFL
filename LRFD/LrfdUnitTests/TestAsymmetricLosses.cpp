#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/Polygon.h>
#include <algorithm>
#include <cmath>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;
using WBFL::Geometry::Point2d;

// Losses for asymmetric girder sections (Ixy != 0) with strands offset horizontally from the
// centroid (eccentricity X != 0). Strand eccentricities are measured from the centroid of the
// girder, X positive to the right and Y positive downward.
//
// The expected values come from ReferenceStress(), which finds the stress caused by an axial force
// by rotating to the principal axes of the section, where each axis bends independently. That is a
// different calculation from the Ixx*Iyy - Ixy^2 form used by the loss classes, so these tests
// don't repeat the code they check. Both treat Ixy as the integral of xy dA with Y up; the
// ReferenceCalculation test checks that the geometry library gives Ixy that way.

namespace
{
   struct TestSection
   {
      Float64 A;
      Float64 Yb; // centroid measured from bottom
      Float64 Ixx;
      Float64 Iyy;
      Float64 Ixy;
      Point2d centroid;

      // Eccentricity of a point given in shape coordinates (origin at bottom left, Y up)
      Point2d Ecc(Float64 x, Float64 y) const { return Point2d(x - centroid.X(), centroid.Y() - y); }
   };

   // Unequal leg angle: a 1.0 m wide by 0.2 m deep bottom flange with a 0.25 m wide leg
   // rising to 1.5 m at the left edge. Ixy is large compared with Ixx and Iyy.
   TestSection AngleSection()
   {
      WBFL::Geometry::Polygon shape;
      shape.AddPoint(0.0, 0.0);
      shape.AddPoint(1.0, 0.0);
      shape.AddPoint(1.0, 0.2);
      shape.AddPoint(0.25, 0.2);
      shape.AddPoint(0.25, 1.5);
      shape.AddPoint(0.0, 1.5);

      auto props = shape.GetProperties();
      TestSection s;
      s.A = props.GetArea();
      s.centroid = props.GetCentroid();
      s.Yb = s.centroid.Y();
      s.Ixx = props.GetIxx();
      s.Iyy = props.GetIyy();
      s.Ixy = props.GetIxy();
      return s;
   }

   // Strand locations used by the tests, in the bottom flange to the right of the leg and at the top of the leg
   Point2d PermanentStrandEcc(const TestSection& s) { return s.Ecc(0.75, 0.10); }
   Point2d TemporaryStrandEcc(const TestSection& s) { return s.Ecc(0.125, 1.40); }

   // The same strands moved to X = 0. For these the old and corrected code give the same answer.
   Point2d AtXZero(const Point2d& e) { return Point2d(0.0, e.Y()); }

   // Stress at strand location "at" caused by an axial force F acting at strand location "from".
   // The stress has the same sign as the force.
   Float64 ReferenceStress(const TestSection& s, Float64 F, const Point2d& from, const Point2d& at)
   {
      // The principal axes u, v are the x, y axes rotated by angle t, where tan(2t) = -2Ixy/(Ixx - Iyy)
      Float64 t = 0.5 * atan2(-2 * s.Ixy, s.Ixx - s.Iyy);
      Float64 c = cos(t);
      Float64 sn = sin(t);
      Float64 Iu = c * c * s.Iyy + sn * sn * s.Ixx + 2 * sn * c * s.Ixy; // integral of u^2 dA
      Float64 Iv = sn * sn * s.Iyy + c * c * s.Ixx - 2 * sn * c * s.Ixy; // integral of v^2 dA

      auto toUV = [c, sn](const Point2d& e)
      {
         Float64 x = e.X();
         Float64 y = -e.Y(); // eccentricity Y is positive downward
         return std::make_pair(x * c + y * sn, -x * sn + y * c);
      };

      auto [uf, vf] = toUV(from);
      auto [ua, va] = toUV(at);
      return F * (1 / s.A + uf * ua / Iu + vf * va / Iv);
   }

   // Stress at strand location "at" caused by a moment M about the x axis, positive when it puts the
   // bottom of the girder in tension. The stress is positive for tension.
   // The moment is replaced by an equal couple: a tension force of M/2 one unit below the centroid
   // and a compression force of M/2 one unit above it.
   Float64 ReferenceMomentStress(const TestSection& s, Float64 M, const Point2d& at)
   {
      return ReferenceStress(s, M / 2, Point2d(0, 1), at) + ReferenceStress(s, -M / 2, Point2d(0, -1), at);
   }

   void AssertClose(Float64 expected, Float64 actual, Float64 relTol = 1.0e-9)
   {
      Assert::AreEqual(expected, actual, relTol * (std::max)(1.0, fabs(expected)));
   }

   // Values shared with the other loss tests
   const Float64 FpjPerm = 1396186227.0505831;
   const Float64 FpjTemp = 1396188385.8038988;
   const Float64 ApsPerm = 0.0051799896399999995;
   const Float64 ApsTemp = 0.00055999887999999998;
   const Float64 aps = 0.00013999972000000000; // area of one strand
   const Float64 Madlg = 2144430.8154568151;  // additional dead load moment on the girder
   const Float64 AutogenousShrinkage = 0.6e-3;

   const std::vector<std::pair<Float64, Float64>> NoMoment{ std::make_pair(0.0, 1.0) };

   void SetSection(Losses& loss, const TestSection& s)
   {
      loss.SetNoncompositeProperties(s.A, s.Yb, s.Ixx, s.Iyy, s.Ixy);
      loss.SetNetNoncompositeProperties(s.A, s.Yb, s.Ixx, s.Iyy, s.Ixy);
   }

   void SetEccentricities(Losses& loss, const Point2d& ePerm, const Point2d& eTemp)
   {
      loss.SetEccPermanentRelease(ePerm);
      loss.SetEccPermanentFinal(ePerm);
      loss.SetEccTemporary(eTemp);
   }

   // Centroid of all the strands (pretensioned temporary strands)
   Point2d AllStrands(const Point2d& ePerm, const Point2d& eTemp)
   {
      Float64 Aps = ApsPerm + ApsTemp;
      return Point2d((ApsPerm * ePerm.X() + ApsTemp * eTemp.X()) / Aps, (ApsPerm * ePerm.Y() + ApsTemp * eTemp.Y()) / Aps);
   }

   std::shared_ptr<CreepCoefficient2005> CreateDeckCreep()
   {
      auto pDeckCreep = std::make_shared<CreepCoefficient2005>();
      pDeckCreep->SetCuringMethod(CreepCoefficient2005::CuringMethod::Normal);
      pDeckCreep->SetCuringMethodTimeAdjustmentFactor(WBFL::Units::ConvertToSysUnits(7, WBFL::Units::Measure::Day));
      pDeckCreep->SetFci(0.8 * 27579029.172680002);
      pDeckCreep->SetRelHumidity(75);
      pDeckCreep->SetSurfaceArea(1.8288000000760127);
      pDeckCreep->SetVolume(0.32516064001351508);
      pDeckCreep->SetK1(1.0);
      pDeckCreep->SetK2(1.0);
      return pDeckCreep;
   }

   template <class T>
   void SetGirderCreepParameters(std::shared_ptr<T>& pGirderCreep)
   {
      pGirderCreep->SetCuringMethod(T::CuringMethod::Accelerated);
      pGirderCreep->SetCuringMethodTimeAdjustmentFactor(WBFL::Units::ConvertToSysUnits(7, WBFL::Units::Measure::Day));
      pGirderCreep->SetFci(35852736.609413415);
      pGirderCreep->SetRelHumidity(75);
      pGirderCreep->SetSurfaceArea(6.9711699425657105);
      pGirderCreep->SetVolume(0.56485774124999988);
      pGirderCreep->SetK1(1.0);
      pGirderCreep->SetK2(1.0);
   }

   std::unique_ptr<RefinedLosses2005> CreateRefinedLosses2005(Losses::TempStrandUsage usage)
   {
      auto pGirderCreep = std::make_shared<CreepCoefficient2005>();
      SetGirderCreepParameters(pGirderCreep);

      return std::make_unique<RefinedLosses2005>(19.5072, 39.0144, Losses::SectionPropertiesType::Gross,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         FpjPerm, FpjTemp, ApsPerm, ApsTemp, aps,
         Point2d(0, 0.73344249937779116), Point2d(0, 0.73344249937779116), Point2d(0, -0.81870344656815441),
         usage,
         0.0095250000000000005, 0.00065616797900200005, 0.25, 0, // anchor set, wobble, friction, angle change
         1, 1, 1, 1, // K1, K2 for girder and deck
         41368543.759020001, 35852736.609413415, 27579029.172680002,
         35668801112.349388, 33205846111.428368, 29123454154.024353,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.34838640001448046, -0.65196774325551399, 1.0,
         2701223.1744837998,
         std::vector<std::pair<Float64, Float64>>{std::make_pair(Madlg, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)},
         75, 86400.0, 864000.0, 10368000.0, 172800000.0,
         false, true, RefinedLosses2005::RelaxationLossMethod::Refined,
         std::shared_ptr<const CreepCoefficient2005>(pGirderCreep),
         std::shared_ptr<const CreepCoefficient2005>(CreateDeckCreep()));
   }

   std::unique_ptr<PCIUHPCLosses> CreatePCIUHPCLosses()
   {
      auto pGirderCreep = std::make_shared<PCIUHPCCreepCoefficient>();
      SetGirderCreepParameters(pGirderCreep);

      return std::make_unique<PCIUHPCLosses>(19.5072, 39.0144, Losses::SectionPropertiesType::Gross,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         FpjPerm, FpjTemp, ApsPerm, ApsTemp, aps,
         Point2d(0, 0.73344249937779116), Point2d(0, 0.73344249937779116), Point2d(0, -0.81870344656815441),
         Losses::TempStrandUsage::Pretensioned,
         0.0095250000000000005, 0.00065616797900200005, 0.25, 0,
         1, 1, // K1, K2 for girder
         AutogenousShrinkage,
         1, 1, // K1, K2 for deck
         41368543.759020001, 35852736.609413415, 27579029.172680002,
         35668801112.349388, 33205846111.428368, 29123454154.024353,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.34838640001448046, -0.65196774325551399, 1.0,
         2701223.1744837998,
         std::vector<std::pair<Float64, Float64>>{std::make_pair(Madlg, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)},
         75.0, 86400.0, 864000.0, 10368000.0, 172800000.0,
         false, true, RefinedLosses2005::RelaxationLossMethod::Refined,
         std::shared_ptr<const CreepCoefficient2005>(std::dynamic_pointer_cast<const CreepCoefficient2005>(pGirderCreep)),
         std::shared_ptr<const CreepCoefficient2005>(CreateDeckCreep()),
         true, false); // UHPC girder, no PCTT
   }

   std::unique_ptr<RefinedLosses> CreateRefinedLosses()
   {
      return std::make_unique<RefinedLosses>(19.5072, 39.0144, Losses::SectionPropertiesType::Gross,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         FpjPerm, FpjTemp, ApsPerm, ApsTemp, aps,
         Point2d(0, 0.73344249937779116), Point2d(0, 0.73344249937779116), Point2d(0, -0.81870344656815441),
         Losses::TempStrandUsage::Pretensioned,
         0.0095250000000000005, 0.00065616797900200005, 0.25, 0,
         41368543.759020001, 35852736.609413415, 27579029.172680002,
         35668801112.349388, 33205846111.428368, 29123454154.024353,
         2701223.1744837998,
         std::vector<std::pair<Float64, Float64>>{std::make_pair(Madlg, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)},
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         75, 86400.0, -0.5, true);
   }

   std::unique_ptr<ApproximateLosses> CreateApproximateLosses()
   {
      return std::make_unique<ApproximateLosses>(ApproximateLosses::BeamType::IBeam, -0.50, 1.0,
         17.5, 39.0144, Losses::SectionPropertiesType::Gross,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         FpjPerm, FpjTemp, ApsPerm, ApsTemp, aps,
         Point2d(0, 0.73344249937779116), Point2d(0, 0.73344249937779116), Point2d(0, -0.81870344656815441),
         Losses::TempStrandUsage::Pretensioned,
         0.0095250000000000005, 0.00065616797900200005, 0.25, 0,
         WBFL::Materials::ConcreteType::Normal,
         41368543.759020001, 35852736.609413415, 27579029.172680002,
         35668801112.349388, 33205846111.428368, 29123454154.024353,
         2701223.1744837998,
         std::vector<std::pair<Float64, Float64>>{std::make_pair(Madlg, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)},
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         75, 86400.0, false, true);
   }

   std::unique_ptr<ApproximateLosses2005> CreateApproximateLosses2005()
   {
      return std::make_unique<ApproximateLosses2005>(17.5, 39.0144, Losses::SectionPropertiesType::Gross,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None,
         FpjPerm, FpjTemp, ApsPerm, ApsTemp, aps,
         Point2d(0, 0.73344249937779116), Point2d(0, 0.73344249937779116), Point2d(0, -0.81870344656815441),
         Losses::TempStrandUsage::Pretensioned,
         0.0095250000000000005, 0.00065616797900200005, 0.25, 0,
         41368543.759020001, 35852736.609413415, 27579029.172680002,
         35668801112.349388, 33205846111.428368, 29123454154.024353,
         2701223.1744837998,
         std::vector<std::pair<Float64, Float64>>{std::make_pair(Madlg, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
         std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)},
         0.56485774124999988, // gross area of girder for the approximate loss equation
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         0.56485774124999988, 0.23197765412628035, 0.23197765412628035, 0.0, 0.80689655343184530,
         0.83035029207347855, 0.39856959307884982, 1.1133322567444859,
         75, 86400.0, false, true);
   }

   // Puts the asymmetric section and offset strands into a loss object, with no superimposed
   // dead load so the change in concrete stress at deck placement is due to Madlg alone.
   void SetupForDeckPlacement(Losses& loss, const TestSection& s)
   {
      SetSection(loss, s);
      SetEccentricities(loss, PermanentStrandEcc(s), TemporaryStrandEcc(s));
      loss.SetSidlMoment1(NoMoment);
      loss.SetSidlMoment2(NoMoment);
   }
}

namespace LrfdUnitTests
{
   TEST_CLASS(TestAsymmetricLosses)
   {
   public:

      TEST_METHOD(ReferenceCalculation)
      {
         // For a symmetric section the reference stress is the familiar uniaxial result
         TestSection rect;
         rect.A = 0.5;
         rect.Ixx = 0.1;
         rect.Iyy = 0.02;
         rect.Ixy = 0.0;
         Point2d from(0.1, 0.3), at(-0.05, 0.2);
         AssertClose(1 / rect.A + 0.3 * 0.2 / rect.Ixx + 0.1 * -0.05 / rect.Iyy, ReferenceStress(rect, 1.0, from, at));
         AssertClose(1000.0 * 0.2 / rect.Ixx, ReferenceMomentStress(rect, 1000.0, at));

         // The test section is strongly asymmetric
         auto s = AngleSection();

         // Ixy from the geometry library is the integral of xy dA with Y up. Work it out from the two
         // rectangles that make up the angle: Ixy = sum of A(dx)(dy) since each rectangle has Ixy = 0 about its own centroid.
         auto rectIxy = [&s](Float64 x, Float64 y, Float64 w, Float64 h) { return w * h * (x + w / 2 - s.centroid.X()) * (y + h / 2 - s.centroid.Y()); };
         AssertClose(rectIxy(0.0, 0.0, 1.0, 0.2) + rectIxy(0.0, 0.2, 0.25, 1.3), s.Ixy);
         Assert::IsTrue(s.Ixy < 0); // most of the area is either up and left or down and right of the centroid
         Assert::IsTrue(0.2 < fabs(s.Ixy) / sqrt(s.Ixx * s.Iyy));

         // Reciprocity: the stress at b due to a force at a equals the stress at a due to the same force at b
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         AssertClose(ReferenceStress(s, 1.0, ePerm, eTemp), ReferenceStress(s, 1.0, eTemp, ePerm));

         // The strand locations can tell the corrected sign from the old one, which found the stress
         // at the mirror image of the strand location (-X)
         auto mirror = [](const Point2d& e) { return Point2d(-e.X(), e.Y()); };
         Float64 f = ReferenceStress(s, 1.0, ePerm, ePerm);
         Assert::IsTrue(0.05 < fabs(f - ReferenceStress(s, 1.0, ePerm, mirror(ePerm))) / fabs(f));
         Float64 m = ReferenceMomentStress(s, 1.0, ePerm);
         Assert::IsTrue(0.05 < fabs(m - ReferenceMomentStress(s, 1.0, mirror(ePerm))) / fabs(m));
      }

      TEST_METHOD(ElasticShortening_TransformedProperties)
      {
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         Float64 dfpR1 = 13649830.249787496;
         Float64 Mdlg = 1516937.3391309734;
         Float64 Eci = 34677961973.070450;
         Float64 Ep = 196500582855.34500;

         ElasticShortening es(FpjPerm, FpjTemp, dfpR1, dfpR1, ApsPerm, ApsTemp,
            false, // transformed properties
            s.A, s.Ixx, s.Iyy, s.Ixy, ePerm, eTemp, Mdlg, 1.0, Eci, Ep,
            ElasticShortening::FcgpComputationMethod::Iterative);

         // With transformed properties the prestress force is the force after initial relaxation.
         // fcgp is positive for compression.
         Float64 P = ApsPerm * (FpjPerm - dfpR1) + ApsTemp * (FpjTemp - dfpR1);
         Point2d eps = AllStrands(ePerm, eTemp);
         Float64 fcgpPerm = ReferenceStress(s, P, eps, ePerm) - ReferenceMomentStress(s, Mdlg, ePerm);
         Float64 fcgpTemp = ReferenceStress(s, P, eps, eTemp) - ReferenceMomentStress(s, Mdlg, eTemp);

         AssertClose(fcgpPerm, es.PermanentStrand_Fcgp());
         AssertClose(fcgpTemp, es.TemporaryStrand_Fcgp());
         AssertClose(Ep / Eci * fcgpPerm, es.PermanentStrand_ElasticShorteningLosses());
         AssertClose(Ep / Eci * fcgpTemp, es.TemporaryStrand_ElasticShorteningLosses());
      }

      TEST_METHOD(ElasticShortening_GrossProperties)
      {
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         Float64 dfpR1 = 13649830.249787496;
         Float64 Mdlg = 1516937.3391309734;
         Float64 Eci = 34677961973.070450;
         Float64 Ep = 196500582855.34500;

         ElasticShortening es(FpjPerm, FpjTemp, dfpR1, dfpR1, ApsPerm, ApsTemp,
            true, // gross properties
            s.A, s.Ixx, s.Iyy, s.Ixy, ePerm, eTemp, Mdlg, 1.0, Eci, Ep,
            ElasticShortening::FcgpComputationMethod::Iterative);

         // With gross properties the prestress force is reduced by the elastic shortening loss, so
         // the converged losses must satisfy dfES = (Ep/Eci)fcgp for the force they produce.
         Float64 dfESPerm = es.PermanentStrand_ElasticShorteningLosses();
         Float64 dfESTemp = es.TemporaryStrand_ElasticShorteningLosses();
         Float64 P = ApsPerm * (FpjPerm - dfpR1 - dfESPerm) + ApsTemp * (FpjTemp - dfpR1 - dfESTemp);
         Point2d eps = AllStrands(ePerm, eTemp);
         Float64 fcgpPerm = ReferenceStress(s, P, eps, ePerm) - ReferenceMomentStress(s, Mdlg, ePerm);
         Float64 fcgpTemp = ReferenceStress(s, P, eps, eTemp) - ReferenceMomentStress(s, Mdlg, eTemp);

         AssertClose(fcgpPerm, es.PermanentStrand_Fcgp(), 1.0e-7);
         AssertClose(fcgpTemp, es.TemporaryStrand_Fcgp(), 1.0e-7);
         AssertClose(Ep / Eci * fcgpPerm, dfESPerm, 1.0e-7);
         AssertClose(Ep / Eci * fcgpTemp, dfESTemp, 1.0e-7);
      }

      TEST_METHOD(PostTensionedTemporaryStrands)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::PTBeforeShipping);
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         SetSection(*loss, s);

         // The force in one post-tensioned strand depends on friction and anchor set, not on the
         // section. Find it from the strands at X = 0, where the old and corrected code agree.
         SetEccentricities(*loss, AtXZero(ePerm), AtXZero(eTemp));
         Float64 PptMax = loss->GetFcgpt() / ReferenceStress(s, 1.0, AtXZero(eTemp), AtXZero(eTemp));

         SetEccentricities(*loss, ePerm, eTemp);

         // stress at the temporary strands due to one strand
         AssertClose(ReferenceStress(s, PptMax, eTemp, eTemp), loss->GetFcgpt());

         // stress at the permanent strands due to the average force in all the temporary strands
         Float64 N = ApsTemp / aps;
         Float64 fptAvg = PptMax / aps - (N - 1) * loss->GetDeltaFpt() / 2;
         AssertClose(ReferenceStress(s, ApsTemp * fptAvg, eTemp, ePerm), loss->GetFcgpp());

         // removing the temporary strands releases the force they carry just before removal. The strands are removed all
         // together, so this is the force with the average loss from tensioning them one at a time.
         Float64 Ptr = ApsTemp * (FpjTemp - loss->FrictionLoss() - loss->AnchorSetLoss() - (N - 1) * loss->GetDeltaFpt() / 2);
         AssertClose(-ReferenceStress(s, Ptr, eTemp, ePerm), loss->GetFptr());
      }

      TEST_METHOD(RefinedLosses2005_TransformedSectionCoefficients)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::Pretensioned);
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         SetSection(*loss, s);

         // K = 1/(1 + (Ep/Eci)(Aps)(1 + 0.7psi)f) where f is the stress at the strand due to a unit force
         // at the centroid of all the strands. Everything except f is the same wherever the strands are,
         // so (1/K - 1)/f must be the same for the strands at X = 0 (where the old and corrected code
         // agree) and for the offset strands.
         auto factor = [&s](Float64 K, const Point2d& from, const Point2d& at) { return (1 / K - 1) / ReferenceStress(s, 1.0, from, at); };

         SetEccentricities(*loss, AtXZero(ePerm), AtXZero(eTemp));
         Point2d eRef = AllStrands(AtXZero(ePerm), AtXZero(eTemp));
         Float64 expected = factor(loss->GetKid(), eRef, AtXZero(ePerm));
         AssertClose(expected, factor(loss->GetPermanentStrandKih(), eRef, AtXZero(ePerm)));
         AssertClose(expected, factor(loss->GetTemporaryStrandKih(), eRef, AtXZero(eTemp)));

         SetEccentricities(*loss, ePerm, eTemp);
         Point2d e = AllStrands(ePerm, eTemp);
         AssertClose(expected, factor(loss->GetKid(), e, ePerm));
         AssertClose(expected, factor(loss->GetPermanentStrandKih(), e, ePerm));
         AssertClose(expected, factor(loss->GetTemporaryStrandKih(), e, eTemp));
      }

      TEST_METHOD(RefinedLosses2005_ChangeInConcreteStress)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::Pretensioned);
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         SetupForDeckPlacement(*loss, s);

         // stress at the permanent strands due to the additional dead load on the girder
         Float64 fcd1 = ReferenceMomentStress(s, Madlg, ePerm);
         AssertClose(fcd1, loss->GetDeltaFcd1(true));
         AssertClose(fcd1, loss->GetDeltaFcd1(false));

         // stress at the permanent strands due to the losses from transfer to deck placement
         // (DeltaFcd = -(DeltaFcd1 + DeltaFcd2 + DeltaFcd3), and DeltaFcd2 is zero with no superimposed dead load)
         Float64 P = (loss->ShrinkageLossBeforeDeckPlacement() + loss->CreepLossBeforeDeckPlacement() + loss->RelaxationLossBeforeDeckPlacement()) * ApsPerm;
         Float64 fcd3 = ReferenceStress(s, P, ePerm, ePerm);
         AssertClose(-(fcd1 + fcd3), loss->GetDeltaFcd(), 1.0e-8);
      }

      TEST_METHOD(RefinedLosses_ChangeInConcreteStress)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateRefinedLosses();
         auto s = AngleSection();
         SetupForDeckPlacement(*loss, s);

         // this method reports the stress due to the additional dead load with the opposite sign
         Float64 fcd1 = ReferenceMomentStress(s, Madlg, PermanentStrandEcc(s));
         AssertClose(-fcd1, loss->GetDeltaFcd1(true));
         AssertClose(-fcd1, loss->GetDeltaFcd1(false));
      }

      TEST_METHOD(ApproximateLosses_ChangeInConcreteStress)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::FourthEditionWith2009Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateApproximateLosses();
         auto s = AngleSection();
         SetupForDeckPlacement(*loss, s);

         // this method reports the stress due to the additional dead load with the opposite sign
         Float64 fcd1 = ReferenceMomentStress(s, Madlg, PermanentStrandEcc(s));
         AssertClose(-fcd1, loss->GetDeltaFcd1(true));
         AssertClose(-fcd1, loss->GetDeltaFcd1(false));
      }

      TEST_METHOD(ApproximateLosses2005_ChangeInConcreteStress)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateApproximateLosses2005();
         auto s = AngleSection();
         SetupForDeckPlacement(*loss, s);

         Float64 fcd1 = ReferenceMomentStress(s, Madlg, PermanentStrandEcc(s));
         AssertClose(fcd1, loss->GetDeltaFcd1(true));
         AssertClose(fcd1, loss->GetDeltaFcd1(false));
      }

      TEST_METHOD(PCIUHPCLosses_AutogenousShrinkage)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreatePCIUHPCLosses();
         auto s = AngleSection();
         auto ePerm = PermanentStrandEcc(s);
         auto eTemp = TemporaryStrandEcc(s);
         SetSection(*loss, s);
         SetEccentricities(*loss, ePerm, eTemp);

         // dfpAS = eAS Ep K, where K = 1/(1 + (Ep/Eci)(Aps)f) and f is the stress at the strand
         // due to a unit force at the centroid of all the strands
         Float64 Ep = loss->GetEp();
         Float64 Eci = loss->GetEci();
         Point2d e = AllStrands(ePerm, eTemp);
         auto K = [&](const Point2d& at) { return 1 / (1 + (Ep / Eci) * (ApsPerm + ApsTemp) * ReferenceStress(s, 1.0, e, at)); };

         AssertClose(AutogenousShrinkage * Ep * K(ePerm), loss->PermanentStrand_AutogenousShrinkage());
         AssertClose(AutogenousShrinkage * Ep * K(eTemp), loss->TemporaryStrand_AutogenousShrinkage());
      }

      // Temporary strands are tensioned one at a time. Each strand causes a loss, dfpt, in the strands that are already tensioned:
      // the first of N strands loses (N-1)*dfpt and the last loses nothing. The average is (N-1)/2*dfpt (LRFD 5.9.5.2.3b-1)
      TEST_METHOD(PostTensionedTemporaryStrands_AverageLossFromTensioningOneStrandAtATime)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         for (auto usage : { Losses::TempStrandUsage::PTBeforeShipping, Losses::TempStrandUsage::PTBeforeLifting, Losses::TempStrandUsage::PTAfterLifting })
         {
            for (int N : { 1, 4 })
            {
               auto loss = CreateRefinedLosses2005(usage);
               loss->SetApsTemporary(N * aps);
               const Float64 average = (N - 1) * loss->GetDeltaFpt() / 2;
               Assert::IsTrue(0 < loss->GetDeltaFpt());
               Assert::AreEqual(average, loss->GetDeltaFptAvg(), 1.0);
               Assert::AreEqual(loss->GetFptMax() - average, loss->GetFptAvg(), 1.0);

               // force of all the strands immediately before they are removed
               const Float64 dfpH = (usage == Losses::TempStrandUsage::PTBeforeShipping ? 0.0 : loss->TemporaryStrand_TimeDependentLossesAtShipping());
               Assert::AreEqual(N * aps * (FpjTemp - loss->FrictionLoss() - loss->AnchorSetLoss() - average - dfpH), loss->GetPtr(), 0.1);
            }
         }
      }

      TEST_METHOD(WobbleCoefficient_DefaultIsPerFoot)
      {
         RefinedLosses2005 loss;
         AssertClose(WBFL::Units::ConvertToSysUnits(0.0002, WBFL::Units::Measure::PerFeet), loss.GetWobbleFrictionCoefficient());
      }

      // Without anchor set there isn't an anchor set zone. At the start of the girder the friction loss is zero too.
      TEST_METHOD(PostTensionedTemporaryStrands_NoAnchorSet)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::PTBeforeShipping);
         loss->SetAnchorSet(0.0);
         loss->SetLocation(0.0);
         Assert::AreEqual(0.0, loss->AnchorSetZone());
         Assert::AreEqual(0.0, loss->TotalAnchorSetLoss());
         Assert::AreEqual(0.0, loss->AnchorSetLoss());
         Assert::AreEqual(0.0, loss->FrictionLoss());
         AssertClose(FpjTemp, loss->GetFptMax());

         // away from the start, only friction. fpj(1 - e^-Kx)
         loss->SetLocation(19.5072);
         const Float64 friction = FpjTemp * (1 - exp(-0.00065616797900200005 * 19.5072));
         AssertClose(friction, loss->FrictionLoss());
         Assert::AreEqual(0.0, loss->AnchorSetLoss());
      }

      // Without friction the anchor set loss is the same over the full length of the girder, Ep(anchor set)/Lg
      TEST_METHOD(PostTensionedTemporaryStrands_NoFriction)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         for (auto anchorSet : { 0.0095250000000000005, 0.0 })
         {
            auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::PTBeforeShipping);
            loss->SetWobbleFrictionCoefficient(0.0);
            loss->SetAnchorSet(anchorSet);
            const Float64 Lg = 39.0144;
            for (auto x : { 0.0, Lg / 2, Lg })
            {
               loss->SetLocation(x);
               const Float64 expected = loss->GetEp() * anchorSet / Lg;
               Assert::AreEqual(0.0, loss->FrictionLoss());
               AssertClose(expected, loss->AnchorSetLoss());
               AssertClose(FpjTemp - expected, loss->GetFptMax());
               Assert::AreEqual(0.0 < anchorSet ? Lg : 0.0, loss->AnchorSetZone());
            }
         }
      }

      TEST_METHOD(DeckEccentricity_IsStored)
      {
         auto loss = CreateRefinedLosses2005(Losses::TempStrandUsage::Pretensioned);
         loss->SetDeckEccentricity(-0.5);
         Assert::AreEqual(-0.5, loss->GetDeckEccentricity());
      }
   };
}
