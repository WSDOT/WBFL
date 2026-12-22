///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <FEA2D\FEA2DLib.h>
#include <System\Checks.h>
#include "Beam.h"
#include <cmath>

using namespace WBFL::FEA2D::Internals;

Beam::Beam(Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC) :
   m_L(l), m_EA(ea), m_EI(ei), m_LeftBC(leftBC), m_RightBC(rightBC)
{
   CHECK(0.0 < l);
   CHECK(0.0 < ea);
   CHECK(0.0 < ei);
}

////////////////////////////////////////////////////////////////////////////////
// ConcLdBeam

ConcLdBeam::ConcLdBeam(Float64 q, Float64 la, LoadDir dir, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC) :
   Beam(l, ea, ei, leftBC, rightBC), m_Q(q), m_a(la), m_b(l - la), m_Dir(dir)
{
   if (m_Dir == LoadDir::ForceX)
      SolveForceX();
   else if (m_Dir == LoadDir::ForceY)
      SolveForceY();
   else
      SolveMomentZ();
}

void ConcLdBeam::SolveForceX()
{
   auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   if (IsLeftAxialReleased())
   {
      Fxr = -m_Q;
      Dxl = m_Q * m_b / m_EA;
   }
   else if (IsRightAxialReleased())
   {
      Fxl = -m_Q;
      Dxr = m_Q * m_a / m_EA;
   }
   else
   {
      Fxl = -m_Q * m_b / m_L;
      Fxr = -m_Q * m_a / m_L;
   }
}

void ConcLdBeam::SolveForceY()
{
   auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   const Float64 L2 = m_L * m_L;
   const Float64 L3 = L2 * m_L;
   const Float64 a2 = m_a * m_a;
   const Float64 b2 = m_b * m_b;
   const Float64 b3 = b2 * m_b;

   if (IsLeftPinned() && IsRightPinned())
   {
      Fyl = -m_Q * m_b / m_L;
      Fyr = -m_Q * m_a / m_L;

      Rzl = m_Q * (m_b * m_L - b3 / m_L) / (6 * m_EI);
      Rzr = -m_Q * (2 * m_b * m_L + b3 / m_L - 3 * b2) / (6 * m_EI);
   }
   else if (IsLeftPinned())
   {
      Fyl = m_Q * (b3 - 3 * b2 * m_L) / (2 * L3);
      Fyr = -(Fyl + m_Q);
      Mzr = Fyl * m_L + m_Q * m_b;

      Rzl = m_Q * m_a * b2 / (4 * m_EI * m_L);
   }
   else if (IsRightPinned())
   {
      Fyl = -m_Q * m_b * (3 * L2 - b2) / (2 * L3);
      Mzl = -m_Q * m_a * m_b * (m_b + m_L) / (2 * L2);
      Fyr = -m_Q * a2 * (m_b + 2 * m_L) / (2 * L3);

      Rzr = (m_Q * (L2 - 2 * m_L * m_a + a2) + Fyl * L2 - 2 * m_L * Mzl) / (2 * m_EI);
   }
   else
   {
      Fyl = -m_Q * b2 * (3 * m_a + m_b) / L3;
      Mzl = -m_Q * m_a * b2 / L2;
      Fyr = -m_Q * a2 * (3 * m_b + m_a) / L3;
      Mzr = m_Q * a2 * m_b / L2;
   }
}

void ConcLdBeam::SolveMomentZ()
{
   auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   const Float64 L2 = m_L * m_L;
   const Float64 L3 = L2 * m_L;
   const Float64 a2 = m_a * m_a;
   const Float64 b2 = m_b * m_b;

   if (IsLeftPinned() && IsRightPinned())
   {
      Fyl = m_Q / m_L;
      Fyr = -m_Q / m_L;

      Rzl = m_Q * (2 * m_L - 6 * m_a + 3 * a2 / m_L) / (6 * m_EI);
      Rzr = -m_Q * (m_L - 3 * a2 / m_L) / (6 * m_EI);
   }
   else if (IsLeftPinned())
   {
      Fyl = 3 * m_Q * (L2 - a2) / (2 * L3);
      Fyr = -3 * m_Q * (L2 - a2) / (2 * L3);
      Mzr = Fyl * m_L - m_Q;

      Rzl = (m_Q * (m_L - m_a) - Fyl * L2 / 2) / (m_EI);
   }
   else if (IsRightPinned())
   {
      Fyl = 3 * m_Q * (L2 - b2) / (2 * L3);
      Mzl = Fyl * m_L - m_Q;
      Fyr = -3 * m_Q * (L2 - b2) / (2 * L3);

      Rzr = (Fyl * L2 - 2 * Mzl * m_L - 2 * m_Q * (m_L - m_a)) / (2 * m_EI);
   }
   else
   {
      Fyl = 6 * m_Q * (m_a * m_L - a2) / L3;
      Mzl = m_Q * (4 * m_L * m_a - 3 * a2 - L2) / L2;
      Fyr = -6 * m_Q * (m_a * m_L - a2) / L3;
      Mzr = m_Q * (2 * m_L * m_a - 3 * a2) / L2;
   }
}

BeamDeflection ConcLdBeam::GetFixedEndDeflection(Float64 x) const
{
   const Float64 L2 = m_L * m_L;
   const Float64 L3 = L2 * m_L;
   const Float64 x2 = x * x;

   BeamDeflection d;
   if (m_Dir == LoadDir::ForceX)
   {
      if (x < m_a)
         d.Dx = m_Q * m_b * x / (m_EA * m_L);
      else
         d.Dx = m_Q * m_a * (m_L - x) / (m_EA * m_L);
   }
   else if (m_Dir == LoadDir::ForceY)
   {
      if (x < m_a)
      {
         const Float64 b2 = m_b * m_b;
         d.Dy = m_Q * b2 * x2 * (3 * m_a * m_L - 3 * m_a * x - m_b * x) / (6 * m_EI * L3);
         d.Rz = m_Q * b2 * x * (2 * m_a * m_L - 3 * m_a * x - m_b * x) / (2 * m_EI * L3);
      }
      else
      {
         const Float64 a2 = m_a * m_a;
         d.Dy = m_Q * a2 * pow(m_L - x, 2) * (3 * m_b * m_L - (3 * m_b + m_a) * (m_L - x)) / (6 * m_EI * L3);
         d.Rz = m_Q * a2 * (m_L - x) * (m_a * m_L + m_b * m_L - 3 * m_b * x - m_a * x) / (2 * m_EI * L3);
      }
   }
   else
   {
      const Float64 Fyl = m_Reactions[1];
      const Float64 Mzl = m_Reactions[2];
      const Float64 x3 = x2 * x;
      if (x < m_a)
      {
         d.Dy = (Fyl * x3 - 3 * Mzl * x2) / (6 * m_EI);
         d.Rz = (3 * Fyl * x2 - 6 * Mzl * x) / (6 * m_EI);
      }
      else
      {
         d.Dy = (Fyl * (x3 + 2 * L3 - 3 * L2 * x) + (m_Q + Mzl) * (6 * m_L * x - 3 * x2 - 3 * L2)) / (6 * m_EI);
         d.Rz = (6 * (m_Q + Mzl) * (m_L - x) - 3 * Fyl * (L2 - x2)) / (6 * m_EI);
      }
   }
   return d;
}

////////////////////////////////////////////////////////////////////////////////
// TrapezoidalLdBeam

TrapezoidalLdBeam::TrapezoidalLdBeam(Float64 wa, Float64 wb, Float64 la, Float64 lb, LoadDir dir, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC) :
   Beam(l, ea, ei, leftBC, rightBC), m_wa(wa), m_wb(wb), m_La(la), m_Lb(lb), m_Dir(dir)
{
   CHECK(0.0 <= la && la < lb && lb <= l);

   if (m_Dir == LoadDir::ForceX)
      SolveForceX();
   else if (IsLeftPinned() && IsRightPinned())
      SolvePinnedPinned();
   else if (IsLeftPinned())
      SolvePinnedFixed();
   else if (IsRightPinned())
      SolveFixedPinned();
   else
      SolveFixedFixed();
}

BeamDeflection TrapezoidalLdBeam::GetFixedEndDeflection(Float64 x) const
{
   if (m_Dir == LoadDir::ForceX)
      return { GetFixedEndDx(x), 0, 0 };
   else
      return GetFixedEndBending(x);
}

void TrapezoidalLdBeam::SolveForceX()
{
   auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   const Float64 W = 0.5 * (m_wb + m_wa) * (m_Lb - m_La); // force resultant

   // Deflection at the end if only the start is fixed. There is no load beyond Lb.
   const Float64 dL = ComputeFreeEndDeltaX(m_Lb);

   if (IsLeftAxialReleased())
   {
      Fxr = -W;
      Dxl = W * m_L / m_EA - dL;
   }
   else if (IsRightAxialReleased())
   {
      Fxl = -W;
      Dxr = dL;
   }
   else
   {
      Fxr = -dL * m_EA / m_L; // reaction required to fully restrain deflection at L
      Fxl = -(W + Fxr);       // Fxl + W + Fxr = 0
   }
}

void TrapezoidalLdBeam::SolvePinnedPinned()
{
   const Float64 L = m_L;
   const Float64 a = m_La;
   const Float64 b = m_Lb;
   const Float64 c = b - a; // length of load
   const Float64 L2 = L * L;
   const Float64 c2 = c * c;
   const Float64 c3 = c2 * c;

   // uniform portion (formulas 14 and 16)
   Float64 d = L - 0.5 * b - 0.5 * a; // distance from the right end to the center of the load
   Float64 d2 = d * d;
   Float64 d3 = d2 * d;
   Float64 W = m_wa * c;              // total load
   m_Fyl_u = -W * d / L;
   m_Fyr_u = -W / L * (a + 0.5 * c);
   const Float64 Rzl_u = -1 / (48. * m_EI) * ((8. * m_Fyl_u * L2) + W * (8. * d3 / L - 2. * b * c2 / L + c3 / L + 2. * c2));
   const Float64 Rzr_u = -1 / (48. * m_EI) * ((-16. * m_Fyl_u * L2) - W * (24. * d2 - 8. * d3 / L + 2. * b * c2 / L - c3 / L));

   // triangular portion, varying from zero at a to wb-wa at b (formulas 16)
   d = L - a / 3. - 2. / 3. * b;
   d2 = d * d;
   d3 = d2 * d;
   W = 0.5 * (m_wb - m_wa) * c;
   m_Fyl_t = -W * d / L;
   const Float64 Fyr_t = -W * (L - d) / L;
   const Float64 Rzl_t = -1. / (6. * m_EI) * (m_Fyl_t * L2 + W * (d3 / L + 1. / 6. * c2 + 17. / 270. * c3 / L - 1 / 6. * c2 * b / L));
   const Float64 Rzr_t = -1. / (6. * m_EI) * (-2. * m_Fyl_t * L2 + W * (d3 / L + 17. / 270. * c3 / L - 1 / 6. * c2 * b / L - 3. * d2));

   m_Reactions = { 0, m_Fyl_u + m_Fyl_t, 0, 0, m_Fyr_u + Fyr_t, 0 };
   m_Deflections = { 0, 0, Rzl_u + Rzl_t, 0, 0, Rzr_u + Rzr_t };
}

namespace
{
   // One end pinned and the other fixed, with a and b measured from the fixed end (formulas 24 and 26)
   struct ProppedCantilever
   {
      Float64 PinnedFy = 0; // reaction at the pinned end
      Float64 FixedFy = 0;  // reaction at the fixed end
      Float64 FixedMz = 0;  // moment at the fixed end, as if the fixed end is the end of the beam
      Float64 PinnedRz = 0; // rotation at the pinned end, times EI, as if the pinned end is the start of the beam
   };

   // wPinned: load at the end nearer the pinned end (at b). wFixed: load at the end nearer the fixed end (at a)
   ProppedCantilever SolveProppedCantilever(Float64 wPinned, Float64 wFixed, Float64 a, Float64 b, Float64 L)
   {
      const Float64 L2 = L * L;
      const Float64 L3 = L2 * L;
      const Float64 a2 = a * a;
      const Float64 a3 = a2 * a;
      const Float64 b2 = b * b;
      const Float64 b3 = b2 * b;
      const Float64 c = b - a; // length of load
      const Float64 c2 = c * c;

      // uniform portion
      Float64 W = wPinned * c; // total load
      const Float64 Pinned_u = -W / (8. * L3) * (4. * L * (a2 + a * b + b2) - a3 - a * b2 - a2 * b - b3);
      const Float64 Fixed_u = -Pinned_u - W;
      const Float64 Moment_u = Pinned_u * L + 0.5 * W * (a + b);
      const Float64 Rotation_u = -1 * (Pinned_u * L2 / 2. + W * (a2 / 2. + a * c / 2. + c2 / 6.));

      // triangular portion, varying from zero at b to wFixed-wPinned at a
      W = 0.5 * (wFixed - wPinned) * c;
      const Float64 Pinned_t = -W / (20. * L3) * ((10. * a * b + 15. * a2 + 5. * b2) * L - 4. * a3 - 2. * a * b2 - 3. * a2 * b - b3);
      const Float64 Fixed_t = -W - Pinned_t;
      const Float64 Moment_t = Pinned_t * L + W / 3. * (2. * a + b);
      const Float64 Rotation_t = -1 * (Pinned_t * L2 / 2. + W * (c2 / 12. + a * c / 3. + a2 / 2.));

      return { Pinned_u + Pinned_t, Fixed_u + Fixed_t, Moment_u + Moment_t, Rotation_u + Rotation_t };
   }
}

void TrapezoidalLdBeam::SolvePinnedFixed()
{
   const auto r = SolveProppedCantilever(m_wa, m_wb, m_L - m_Lb, m_L - m_La, m_L);
   m_Reactions = { 0, r.PinnedFy, 0, 0, r.FixedFy, r.FixedMz };
   m_Deflections = { 0, 0, r.PinnedRz / m_EI, 0, 0, 0 };
}

void TrapezoidalLdBeam::SolveFixedPinned()
{
   // the mirror image of pinned-fixed: moments and rotations change sign
   const auto r = SolveProppedCantilever(m_wb, m_wa, m_La, m_Lb, m_L);
   m_Reactions = { 0, r.FixedFy, -r.FixedMz, 0, r.PinnedFy, 0 };
   m_Deflections = { 0, 0, 0, 0, 0, -r.PinnedRz / m_EI };
}

void TrapezoidalLdBeam::SolveFixedFixed()
{
   const Float64 L = m_L;
   const Float64 a = m_La;
   const Float64 b = m_Lb;
   const Float64 c = b - a; // length of load
   const Float64 L2 = L * L;
   const Float64 c2 = c * c;
   const Float64 c3 = c2 * c;

   // uniform portion (formulas 34)
   Float64 d = L - a / 2. - b / 2.; // distance from the right end to the center of the load
   Float64 d2 = d * d;
   Float64 d3 = d2 * d;
   Float64 W = m_wa * c;            // total load
   m_Fyl_u = -W / (4. * L2) * (12. * d2 - 8. * d3 / L + 2. * b * c2 / L - c3 / L - c2);
   m_Fyr_u = -W - m_Fyl_u;
   m_Mzl_u = W / 24. / L * (24. * d3 / L - 6. * b * c2 / L + 3. * c3 / L + 4. * c2 - 24. * d2);
   m_Mzr_u = W / 24. / L * (24. * d3 / L - 6. * b * c2 / L + 3. * c3 / L + 2. * c2 - 48. * d2 + 24. * d * L);

   // triangular portion, varying from zero at a to wb-wa at b (formulas 36)
   d = L - a / 3. - 2. / 3. * b;
   d2 = d * d;
   d3 = d2 * d;
   W = 0.5 * (m_wb - m_wa) * c;
   m_Fyl_t = -W / L / L * (3. * d2 - c2 / 6. + b * c2 / 3. / L - 17. * c3 / 135. / L - 2. * d3 / L);
   m_Mzl_t = W / L * (d3 / L + c2 / 9. + 51. / 810. * c3 / L - c2 * b / 6. / L - d2);
   const Float64 Mzr_t = W / L * (d3 / L + c2 / 18. + 51. / 810. * c3 / L - c2 * b / 6. / L - 2. * d2 + d * L);

   m_Reactions = { 0, m_Fyl_u + m_Fyl_t, m_Mzl_u + m_Mzl_t, 0, m_Fyr_u - W - m_Fyl_t, m_Mzr_u + Mzr_t };
}

Float64 TrapezoidalLdBeam::GetFixedEndDx(Float64 x) const
{
   const Float64 Fxl = m_Reactions[0];
   const Float64 Fxr = m_Reactions[3];
   if (x <= m_La)
      return -Fxl / m_EA * x;
   else if (x < m_Lb)
      return ComputeFreeEndDeltaX(x) + Fxr / m_EA * x;
   else
      return -Fxr / m_EA * (m_L - x);
}

BeamDeflection TrapezoidalLdBeam::GetFixedEndBending(Float64 x) const
{
   const Float64 L = m_L;
   const Float64 a = m_La;
   const Float64 b = m_Lb;
   const Float64 c = b - a; // length of load
   const Float64 x2 = x * x;
   const Float64 x3 = x2 * x;

   // uniform portion (formulas 34)
   Float64 W = m_wa * c; // total load
   Float64 dy, rz;
   if (x < a)
   {
      dy = 1. / (6. * m_EI) * (m_Fyl_u * x3 - 3. * m_Mzl_u * x2);
      rz = 1. / (6. * m_EI) * (m_Fyl_u * 3. * x2 - 6. * m_Mzl_u * x);
   }
   else if (x < b)
   {
      dy = 1. / (6. * m_EI) * (m_Fyl_u * x3 - 3. * m_Mzl_u * x2 + W / 4. * pow(x - a, 4.) / c);
      rz = 1. / (6. * m_EI) * (3. * m_Fyl_u * x2 - 6. * m_Mzl_u * x + W * pow(x - a, 3.) / c);
   }
   else
   {
      dy = 1. / (6. * m_EI) * (m_Fyr_u * pow(L - x, 3.) + 3. * m_Mzr_u * pow(L - x, 2.));
      rz = 1. / (6. * m_EI) * (-3. * m_Fyr_u * pow(L - x, 2.) - 6. * m_Mzr_u * (L - x));
   }

   // triangular portion, varying from zero at a to wb-wa at b (formulas 36)
   if (m_wb != m_wa)
   {
      Float64 dyt, rzt;
      W = 0.5 * (m_wb - m_wa) * c; // total load
      if (x < a)
      {
         dyt = 1. / (6. * m_EI) * (m_Fyl_t * x3 - 3. * m_Mzl_t * x2);
         rzt = 1. / (6. * m_EI) * (3. * m_Fyl_t * x2 - 6. * m_Mzl_t * x);
      }
      else if (x < b)
      {
         dyt = 1. / (m_EI) * (1. / 6. * m_Fyl_t * x3 - .5 * m_Mzl_t * x2 + 1. / 60. * W * pow(x - a, 5.) / c / c);
         rzt = 1. / (m_EI) * (1. / 2. * m_Fyl_t * x2 - m_Mzl_t * x + 1. / 12. * W * pow(x - a, 4.) / c / c);
      }
      else
      {
         const Float64 d = L - a / 3. - 2. / 3. * b; // distance from the right end to the center of the load
         const Float64 L2 = L * L;
         const Float64 L3 = L2 * L;
         const Float64 d2 = d * d;
         const Float64 d3 = d2 * d;
         dyt = 1. / (6. * m_EI) * (m_Fyl_t * (x3 - 3. * L2 * x + 2 * L3) - 3. * m_Mzl_t * pow(L - x, 2.) - W * (3. * d2 * x + d3 - 3. * d2 * L - pow(x - L + d, 3.)));
         rzt = 1. / (6. * m_EI) * (m_Fyl_t * (3. * x2 - 3. * L2) + 6. * m_Mzl_t * (L - x) - W * (3. * d2 - 3. * pow(x - L + d, 2.)));
      }
      dy += dyt;
      rz += rzt;
   }

   return { 0, dy, rz };
}

// Deflection at x, between a and b, of a bar that is fixed at 0 and free at L
Float64 TrapezoidalLdBeam::ComputeFreeEndDeltaX(Float64 x) const
{
   const Float64 a = m_La;
   const Float64 b = m_Lb;
   const Float64 W = (m_wb + m_wa) / 2. * (b - a); // force resultant

   const Float64 x2 = x * x;
   const Float64 x3 = x2 * x;
   const Float64 a2 = a * a;
   const Float64 a3 = a2 * a;
   const Float64 d = W * x - (m_wb - m_wa) / (b - a) * (x3 / 6. - a * x2 / 2. + a2 * x / 2. - a3 / 6.) - m_wa * (x2 / 2. - a * x + a2 / 2.);
   return d / m_EA;
}

////////////////////////////////////////////////////////////////////////////////
// MemberStrainBeam
// Equations taken from Roark's Formulas for Stress and Strain, 6th Edition, Table 3, Equations 6c-6e

MemberStrainBeam::MemberStrainBeam(Float64 qAxial, Float64 qCurvature, Float64 a, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC) :
   Beam(l, ea, ei, leftBC, rightBC), m_A(a), m_Qx(qAxial), m_Qz(qCurvature)
{
   auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   // axial strain: a positive strain lengthens the beam
   if (IsLeftAxialReleased())
   {
      Dxl = -m_Qx * (m_L - m_A);
   }
   else if (IsRightAxialReleased())
   {
      Dxr = m_Qx * (m_L - m_A);
   }
   else
   {
      Fxl = m_Qx * m_EA * (m_L - m_A) / m_L;
      Fxr = -Fxl;
   }

   // curvature
   if (IsLeftPinned() && IsRightPinned())
   {
      // Equation 6e. There are no reactions.
      Rzl = -m_Qz * (m_L - m_A) * (m_L - m_A) / (2 * m_L);
      Rzr = m_Qz * (m_L * m_L - m_A * m_A) / (2 * m_L);
   }
   else if (IsLeftPinned())
   {
      // Equation 6c
      Fyl = (-3.0 * m_EI * m_Qz) * (m_L * m_L - m_A * m_A) / (2.0 * m_L * m_L * m_L);
      Fyr = -Fyl;
      Mzr = Fyl * m_L;
      Rzl = m_Qz * (m_L - m_A) * (3 * m_A - m_L) / (4 * m_L);
   }
   else if (IsRightPinned())
   {
      // Derived from Equation 6c. The curvature is applied at the pinned end (in Equation 6c it is at the fixed end),
      // so this is the mirror image of Equation 6c with a = 0 minus the mirror image of Equation 6c with a measured
      // from the right hand side.
      Fyr = -3 * m_EI * m_Qz * (m_L - m_A) * (m_L - m_A) / (2.0 * m_L * m_L * m_L);
      Fyl = -Fyr;
      Mzl = -Fyr * m_L;
      const Float64 b = m_L - m_A;
      Rzr = m_Qz * m_L / 4 + m_Qz * (m_L - b) * (3 * b - m_L) / (4 * m_L);
   }
   else
   {
      // Equation 6d
      Fyl = -6 * m_EI * m_A * m_Qz * (m_L - m_A) / (m_L * m_L * m_L);
      Mzl = -m_EI * m_Qz * (m_L - m_A) * (3 * m_A - m_L) / (m_L * m_L);
      Fyr = -Fyl;
      Mzr = -m_EI * m_Qz * (m_L - m_A) * (3 * m_A + m_L) / (m_L * m_L);
   }
}

BeamDeflection MemberStrainBeam::GetDeflection(Float64 x) const
{
   const auto& [Fxl, Fyl, Mzl, Fxr, Fyr, Mzr] = m_Reactions;
   const auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_Deflections;

   const Float64 x2 = x * x;
   const Float64 x3 = x2 * x;

   BeamDeflection d;
   d.Dx = Dxl - Fxl * x / m_EA;
   d.Dy = Dyl + Rzl * x - Mzl * x2 / (2 * m_EI) + Fyl * x3 / (6 * m_EI);
   d.Rz = Rzl - Mzl * x / m_EI + Fyl * x2 / (2 * m_EI);
   if (m_A < x)
   {
      d.Dx += m_Qx * (x - m_A);
      d.Dy += m_Qz * (x - m_A) * (x - m_A) / 2;
      d.Rz += m_Qz * (x - m_A);
   }
   return d;
}

////////////////////////////////////////////////////////////////////////////////
// UniformMemberDistortionBeam

UniformMemberDistortionBeam::UniformMemberDistortionBeam(Float64 qAxial, Float64 qCurvature, Float64 a, Float64 b, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC) :
   m_FromA(qAxial, qCurvature, a, l, ea, ei, leftBC, rightBC),
   m_FromB(qAxial, qCurvature, b, l, ea, ei, leftBC, rightBC)
{
}

BeamEnds UniformMemberDistortionBeam::GetReactions() const
{
   BeamEnds r = m_FromA.GetReactions();
   for (size_t i = 0; i < r.size(); i++) r[i] -= m_FromB.GetReactions()[i];
   return r;
}

BeamEnds UniformMemberDistortionBeam::GetDeflections() const
{
   BeamEnds d = m_FromA.GetDeflections();
   for (size_t i = 0; i < d.size(); i++) d[i] -= m_FromB.GetDeflections()[i];
   return d;
}

BeamDeflection UniformMemberDistortionBeam::GetDeflection(Float64 x) const
{
   const auto a = m_FromA.GetDeflection(x);
   const auto b = m_FromB.GetDeflection(x);
   return { a.Dx - b.Dx, a.Dy - b.Dy, a.Rz - b.Rz };
}
