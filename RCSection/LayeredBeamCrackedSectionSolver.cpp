///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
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

#include <RCSection/RCSectionLib.h>
#include <RCSection/LayeredBeamCrackedSectionSolver.h>
#include "LayeredBeamAnalysis.h"
#include "SolverLog.h"

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::LayeredBeamAnalysis;
using namespace WBFL::RCSection::SolverLog;

LayeredBeamCrackedSectionSolution::LayeredBeamCrackedSectionSolution(Float64 c, Float64 Icr) :
   m_c(c),
   m_Icr(Icr)
{
}

Float64 LayeredBeamCrackedSectionSolution::GetNeutralAxisDepth() const
{
   return m_c;
}

Float64 LayeredBeamCrackedSectionSolution::GetMomentOfInertia() const
{
   return m_Icr;
}

LayeredBeamCrackedSectionSolution LayeredBeamCrackedSectionSolver::Solve(const LayeredBeam& beam, Float64 Ec)
{
   return Solve(beam, Ec, Ec);
}

LayeredBeamCrackedSectionSolution LayeredBeamCrackedSectionSolver::Solve(const LayeredBeam& beam, Float64 EcBeam, Float64 EcSlab)
{
   PRECONDITION(0 < EcBeam);
   PRECONDITION(0 < EcSlab);

   const Float64 hf = beam.GetSlab() ? beam.GetSlab()->Thickness : 0.0;
   const IndexType nLayers = beam.GetLayerCount();

   // EA of a layer. In compression it takes the place of concrete that is otherwise counted: (n-1)As. In tension that concrete is cracked: nAs.
   auto getEA = [&](const ReinforcementLayer& layer, Float64 c)
   {
      const Float64 Edisplaced = (layer.Depth < c ? (layer.Depth < hf ? EcSlab : EcBeam) : 0.0);
      return (layer.Material->GetModulusOfElasticity() - Edisplaced) * layer.DevelopmentFactor * layer.Area;
   };

   Float64 stiffness = 0.0; // of all reinforcement
   for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
   {
      stiffness += getEA(beam.GetLayer(layerIdx), 0.0);
   }

   WBFL_LOG(Category, Trace, _T("layered beam cracked section: depth {:.4f} in, Ec = {:.4f} ksi beam, {:.4f} ksi slab, {} layers"),
      Inch(beam.GetDepth()), KSI(EcBeam), KSI(EcSlab), nLayers);

   Float64 c = 0.0;
   if (0 < stiffness)
   {
      // the neutral axis is where the first moment of the transformed section is zero
      c = FindNeutralAxis(beam, _T("layered beam cracked section"), [&](Float64 trial)
         {
            const auto slab = GetSlabAbove(beam, trial);
            const auto web = GetBeamAbove(beam, trial);
            Float64 moment = EcSlab * slab.Area * (trial - slab.Depth) + EcBeam * web.Area * (trial - web.Depth);
            for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
            {
               const auto& layer = beam.GetLayer(layerIdx);
               moment += getEA(layer, trial) * (trial - layer.Depth);
            }
            return moment / (stiffness * beam.GetDepth());
         });
   }

   if (c <= 0)
   {
      WBFL_LOG(Category, Trace, _T("the section has no developed reinforcement, so nothing is left of it when it cracks"));
      return LayeredBeamCrackedSectionSolution();
   }

   auto getEI = [c](Float64 E, const Part& part) { return E * (part.Ixx + part.Area * (c - part.Depth) * (c - part.Depth)); };
   Float64 EI = getEI(EcSlab, GetSlabAbove(beam, c)) + getEI(EcBeam, GetBeamAbove(beam, c));
   for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
   {
      const auto& layer = beam.GetLayer(layerIdx);
      const Float64 EA = getEA(layer, c);
      EI += EA * (c - layer.Depth) * (c - layer.Depth);
      WBFL_LOG(SliceCategory, Trace, _T("layer {}: depth {:.4f} in, area {:.4f} in2, transformed area {:.4f} in2"),
         layerIdx, Inch(layer.Depth), Inch2(layer.Area), Inch2(EA / EcBeam));
   }

   WBFL_LOG(Category, Trace, _T("solution: neutral axis depth {:.4f} in, Icr = {:.4f} in4"), Inch(c), Inch2(Inch2(EI / EcBeam)));
   return LayeredBeamCrackedSectionSolution(c, EI / EcBeam);
}
