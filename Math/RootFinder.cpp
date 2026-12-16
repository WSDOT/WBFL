///////////////////////////////////////////////////////////////////////
// Math - Utility library of mathematical services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <Math\MathLib.h>
#include <System\Logger.h>
#include <Math\RootFinder.h>
#include <Math\Function.h>
#include <Math\XRootFinder.h>

using namespace WBFL::Math;

const int NTRY = 50;
const Float64 FACTOR = 1.6;
const Float64 EPS = 3.0e-10; // from Ken P.

Float64 RootFinder::FindRoot(const Function& f, Float64 xNearest, Float64 tol) const
{
   return FindRoot([&f](Float64 x) {return f.Evaluate(x); }, xNearest, tol);
}

Float64 RootFinder::FindRoot(const std::function<Float64(Float64)>& f, Float64 xNearest, Float64 tol) const
{
   // This form of findRoot attempts to find a root by geometrically expanding a range out 
   // in the vicinity of "xNearest".
   // 
   // ensure that the root is bracketed
   Float64 x[] = {xNearest, xNearest};

   BracketOutcome outcome = Bracket(f, x, tol);

   if (outcome == RootFinder::BracketOutcome::Bracketted)
   {
      return FindRootInRange(f, x[0], x[1], tol);
   }

   if (outcome == RootFinder::BracketOutcome::FoundRoot)
   {
      return x[0];
   }

   THROW_ROOTFINDER(BracketFailed, {{_T("x0"), x[0]}, {_T("x1"), x[1]}});
}

void RootFinder::SetMaxIter(Uint32 maxIter)
{
   m_MaxIter = maxIter;
}

Uint32 RootFinder::GetMaxIter() const
{
   return m_MaxIter;
}

RootFinder::BracketOutcome RootFinder::Bracket(const std::function<Float64(Float64)>& f, Float64 x[], Float64 tol) const
{
   if (x[0] == x[1])
   {
      // start with a range of width 1 at 0, otherwise FACTOR times x
      x[1] = (x[0] == 0.0 ? 1.0 : FACTOR*x[0]);
   }
   
   Float64 f0 = f(x[0]);
   if (fabs(f0)<tol)
   {
      x[1] = f0;
      return BracketOutcome::FoundRoot;
   }

   Float64 f1 = f(x[1]);
   if (fabs(f1)<tol)
   {
      x[0] = x[1];
      x[1] = f1;
      return BracketOutcome::FoundRoot;
   }

   for (int j = 1; j <= NTRY; j++) 
   {
   
      if (f0*f1 < 0.0)
      {
         WBFL_LOG(_T("WBFL.Math"), Trace, _T("bracket complete, n = {}"), j);
         return BracketOutcome::Bracketted; // normal return
      }

      if (fabs(f0) < fabs(f1))
      {
         x[0] += FACTOR*(x[0] - x[1]);
         f0 = f(x[0]);
         if (fabs(f0)<tol)
         {
            x[1] = f0;
            return BracketOutcome::FoundRoot;
         }
      }
      else 
      {
         x[1] += FACTOR*(x[1] - x[0]);
         f1 = f(x[1]);
         if (fabs(f1)<tol)
         {
            x[0] = x[1];
            x[1] = f1;
            return BracketOutcome::FoundRoot;
         }
      }
   }
   // root not present
   return BracketOutcome::Failed;
}

