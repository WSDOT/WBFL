#include "pch.h"
#include "CppUnitTest.h"
#include "NumericalTest.h"
#include <MathEx.h>
#include <algorithm>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Beams;

namespace RoarkUnitTests
{
   void Test_Numerical(const WBFL::Beams::RoarkBeam& beam)
   {
      Uint16 nIntSteps = 100;
      Uint16 nCheckPnts = 10;
      Float64 sumShear = 0;  // cummulated area under the shear diagram
      Float64 sumMoment = 0; // cummulated area under the moment diagram
      Float64 sumRotation = 0; // cummulated area under the rotation diagram
      Float64 EI = beam.GetEI();
      Float64 Ma, Mb;
      Float64 ra, rb;
      Float64 ya, yb;

      Ma = beam.ComputeMoment(0).Right();
      Mb = beam.ComputeMoment(beam.GetL()).Left();
      ra = beam.ComputeRotation(0);
      rb = beam.ComputeRotation(beam.GetL());
      ya = beam.ComputeDeflection(0);
      yb = beam.ComputeDeflection(beam.GetL());

      Float64 dx = beam.GetL() / nIntSteps;
      Float64 sumx = 0;

      for (Uint16 i = 0; i < nIntSteps; i++)
      {
         Float64 x = i * dx;
         Float64 x_dx = x + dx;

         WBFL::System::SectionValue V = beam.ComputeShear(x);
         WBFL::System::SectionValue V_dV = beam.ComputeShear(x_dx);
         sumShear += (V.Right() + V_dV.Left()) * dx / 2;

         WBFL::System::SectionValue M = beam.ComputeMoment(x);
         WBFL::System::SectionValue M_dM = beam.ComputeMoment(x_dx);
         sumMoment += (M.Right() + M_dM.Left()) * dx / 2;

         Float64 r = beam.ComputeRotation(x);
         Float64 r_dr = beam.ComputeRotation(x_dx);
         sumRotation += (r + r_dr) * dx / 2;

         if (i % nCheckPnts == 0)
         {
            WBFL::System::SectionValue tstM = beam.ComputeMoment(x_dx);
            Assert::IsTrue(IsEqual(tstM.Left(), sumShear + Ma, 0.1));

            Float64 tstR = beam.ComputeRotation(x_dx);
            Assert::IsTrue(IsEqual(tstR, sumMoment / EI + ra, 0.1));

            Float64 tstDelta = beam.ComputeDeflection(x_dx);
            Assert::IsTrue(IsEqual(tstDelta, sumRotation + ya, 0.1));
         }
      }

      auto [yl, yr] = beam.GetDeflections();
      Assert::IsTrue(IsZero(yl));
      Assert::IsTrue(IsZero(yr));
   }

   void Test_Consistency(const WBFL::Beams::RoarkBeam& beam, Float64 totalLoad, std::pair<Float64, Float64> supports, const std::vector<Float64>& breaks)
   {
      const Float64 L = beam.GetL();
      const Float64 EI = beam.GetEI();
      const int nPoints = 200;
      const Float64 h = L * 1.0e-5; // central difference step
      const Float64 tolerance = 1.0e-6; // relative to the largest value along the beam

      auto near_break = [&](Float64 x, Float64 distance)
      {
         return x - distance < 0.0 || L < x + distance ||
            std::any_of(breaks.begin(), breaks.end(), [=](Float64 b) { return fabs(x - b) < distance; });
      };

      // the scale of each result along the beam
      Float64 maxV = 0, maxM = 0, maxR = 0, maxY = 0;
      for (int i = 0; i <= nPoints; i++)
      {
         Float64 x = i * L / nPoints;
         maxV = Max(maxV, fabs(beam.ComputeShear(x).Left()), fabs(beam.ComputeShear(x).Right()));
         maxM = Max(maxM, fabs(beam.ComputeMoment(x).Left()), fabs(beam.ComputeMoment(x).Right()));
         maxR = Max(maxR, fabs(beam.ComputeRotation(x)));
         maxY = Max(maxY, fabs(beam.ComputeDeflection(x)));
      }
      maxV = Max(maxV, 1.0e-12); maxM = Max(maxM, 1.0e-12); maxR = Max(maxR, 1.0e-12); maxY = Max(maxY, 1.0e-12);

      for (int i = 0; i <= nPoints; i++)
      {
         Float64 x = (i + 0.5) * L / (nPoints + 1);
         if (near_break(x, 10 * h))
            continue;

         Float64 dM = (beam.ComputeMoment(x + h).Left() - beam.ComputeMoment(x - h).Left()) / (2 * h);
         Assert::AreEqual(beam.ComputeShear(x).Left(), dM, tolerance * maxV);
         Assert::AreEqual(beam.ComputeShear(x).Left(), beam.ComputeShear(x).Right());

         Float64 dR = (beam.ComputeRotation(x + h) - beam.ComputeRotation(x - h)) / (2 * h);
         Assert::AreEqual(beam.ComputeMoment(x).Left() / EI, dR, tolerance * maxM / EI);

         Float64 dY = (beam.ComputeDeflection(x + h) - beam.ComputeDeflection(x - h)) / (2 * h);
         Assert::AreEqual(beam.ComputeRotation(x), dY, tolerance * maxR);
      }

      // rotation and deflection are continuous where the loading changes
      for (Float64 b : breaks)
      {
         Float64 left = Max(0.0, b - h);
         Float64 right = Min(L, b + h);
         Assert::AreEqual(beam.ComputeRotation(left), beam.ComputeRotation(right), 10 * h * maxM / EI);
         Assert::AreEqual(beam.ComputeDeflection(left), beam.ComputeDeflection(right), 10 * h * maxR);
      }

      // the reactions balance the load and are the steps in the shear at the supports
      auto [Ra, Rb] = beam.GetReactions();
      Assert::AreEqual(0.0, Ra + Rb + totalLoad, tolerance * maxV);
      auto [a, b] = supports;
      Assert::AreEqual(Ra, beam.ComputeShear(a).Right() - beam.ComputeShear(a).Left(), tolerance * maxV);
      Assert::AreEqual(Rb, beam.ComputeShear(b).Right() - beam.ComputeShear(b).Left(), tolerance * maxV);

      // the end results are at the supports
      auto [Ma, Mb] = beam.GetMoments();
      Assert::AreEqual(0.0, Ma);
      Assert::AreEqual(0.0, Mb);
      auto [ra, rb] = beam.GetRotations();
      Assert::AreEqual(beam.ComputeRotation(a), ra, tolerance * maxR);
      Assert::AreEqual(beam.ComputeRotation(b), rb, tolerance * maxR);
      auto [ya, yb] = beam.GetDeflections();
      Assert::AreEqual(0.0, ya, tolerance * maxY);
      Assert::AreEqual(0.0, yb, tolerance * maxY);
      Assert::AreEqual(0.0, beam.ComputeDeflection(a), tolerance * maxY);
      Assert::AreEqual(0.0, beam.ComputeDeflection(b), tolerance * maxY);

      // a clone gives the same results
      auto clone = beam.CreateClone();
      Assert::AreEqual(L, clone->GetL());
      Assert::AreEqual(EI, clone->GetEI());
      Assert::IsTrue(beam.GetReactions() == clone->GetReactions());
      Assert::IsTrue(beam.GetRotations() == clone->GetRotations());
      for (int i = 0; i <= 10; i++)
      {
         Float64 x = i * L / 10;
         Assert::IsTrue(beam.ComputeShear(x) == clone->ComputeShear(x));
         Assert::IsTrue(beam.ComputeMoment(x) == clone->ComputeMoment(x));
         Assert::AreEqual(beam.ComputeRotation(x), clone->ComputeRotation(x));
         Assert::AreEqual(beam.ComputeDeflection(x), clone->ComputeDeflection(x));
      }
   }
}
