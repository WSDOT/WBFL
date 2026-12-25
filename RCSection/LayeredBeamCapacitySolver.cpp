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
#include <RCSection/LayeredBeamCapacitySolver.h>
#include "LayeredBeamAnalysis.h"
#include "SolverLog.h"
#include <LRFD/ConcreteUtil.h>
#include <algorithm>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::LayeredBeamAnalysis;
using namespace WBFL::RCSection::SolverLog;

namespace
{
   constexpr Float64 CrushingStrain = 0.003; // at the top of the section, positive in compression

   Float64 GetConcreteStrain(Float64 depth, Float64 c)
   {
      return CrushingStrain * (depth / c - 1.0); // positive in tension
   }

   LayeredBeamCapacitySolution::Layer AnalyzeLayer(const ReinforcementLayer& layer, Float64 c)
   {
      LayeredBeamCapacitySolution::Layer result;
      result.Strain = layer.InitialStrain + GetConcreteStrain(layer.Depth, c);
      result.Stress = Min(layer.Material->ComputeStress(result.Strain).first, layer.DevelopmentFactor * layer.Strength);
      result.Force = result.Stress * layer.Area;
      return result;
   }
}

LayeredBeamCapacitySolution::LayeredBeamCapacitySolution(Float64 alpha1, Float64 beta1, Float64 c, const Resultant& flange, const Resultant& web, Float64 et, const LayeredBeam& beam, std::vector<Layer>&& vLayers) :
   m_c(c),
   m_Alpha1(alpha1),
   m_Beta1(beta1),
   m_Flange(flange),
   m_Web(web),
   m_et(et),
   m_vLayers(std::move(vLayers))
{
   PRECONDITION(m_vLayers.size() == beam.GetLayerCount());

   // moments are about the top of the section
   const Float64 C = m_Flange.Force + m_Web.Force;
   const Float64 Mc = m_Flange.Force * m_Flange.Depth + m_Web.Force * m_Web.Depth;
   m_dc = (0 < C ? Mc / C : 0.0);

   Float64 tension = 0.0;
   Float64 tensionMoment = 0.0;
   Float64 Ms = 0.0;
   for (IndexType layerIdx = 0; layerIdx < m_vLayers.size(); layerIdx++)
   {
      const Float64 force = m_vLayers[layerIdx].Force;
      const Float64 moment = force * beam.GetLayer(layerIdx).Depth;
      Ms += moment;
      if (0 < force)
      {
         tension += force;
         tensionMoment += moment;
      }
   }
   m_de = (0 < tension ? tensionMoment / tension : 0.0);
   m_Mn = Ms - Mc;
}

Float64 LayeredBeamCapacitySolution::GetMn() const
{
   return m_Mn;
}

Float64 LayeredBeamCapacitySolution::GetNeutralAxisDepth() const
{
   return m_c;
}

Float64 LayeredBeamCapacitySolution::GetAlpha1() const
{
   return m_Alpha1;
}

Float64 LayeredBeamCapacitySolution::GetBeta1() const
{
   return m_Beta1;
}

IndexType LayeredBeamCapacitySolution::GetLayerCount() const
{
   return m_vLayers.size();
}

const LayeredBeamCapacitySolution::Layer& LayeredBeamCapacitySolution::GetLayer(IndexType layerIdx) const
{
   PRECONDITION_INDEX(layerIdx, m_vLayers.size());
   return m_vLayers[layerIdx];
}

const LayeredBeamCapacitySolution::Resultant& LayeredBeamCapacitySolution::GetFlangeCompression() const
{
   return m_Flange;
}

const LayeredBeamCapacitySolution::Resultant& LayeredBeamCapacitySolution::GetWebCompression() const
{
   return m_Web;
}

Float64 LayeredBeamCapacitySolution::GetDepthToCompressionResultant() const
{
   return m_dc;
}

Float64 LayeredBeamCapacitySolution::GetDepthToTensionResultant() const
{
   return m_de;
}

Float64 LayeredBeamCapacitySolution::GetNetTensileStrain() const
{
   return m_et;
}

LayeredBeamCapacitySolution LayeredBeamCapacitySolver::Solve(const LayeredBeam& beam)
{
   using Resultant = LayeredBeamCapacitySolution::Resultant;

   // the whole section is taken to be made of the weaker concrete
   const Float64 fc = beam.GetSlab() ? Min(beam.GetFc(), beam.GetSlab()->Fc) : beam.GetFc();
   const Float64 alpha1 = WBFL::LRFD::ConcreteUtil::Alpha1(fc);
   const Float64 beta1 = WBFL::LRFD::ConcreteUtil::Beta1(fc);

   const IndexType nLayers = beam.GetLayerCount();
   std::vector<LayeredBeamCapacitySolution::Layer> vLayers(nLayers);

   Float64 capacity = 0.0; // the most tension the reinforcement can develop
   Float64 dt = 0.0; // depth to the extreme layer
   for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
   {
      const auto& layer = beam.GetLayer(layerIdx);
      capacity += layer.DevelopmentFactor * layer.Strength * layer.Area;
      dt = Max(dt, layer.Depth);
   }

   WBFL_LOG(Category, Trace, _T("layered beam capacity: depth {:.4f} in, f'c = {:.4f} ksi, alpha1 = {:.4f}, beta1 = {:.4f}, {} layers that can develop {:.4f} kip"),
      Inch(beam.GetDepth()), KSI(fc), alpha1, beta1, nLayers, Kip(capacity));

   auto getCompression = [&](const Part& part) { return Resultant{ alpha1 * fc * part.Area, part.Depth }; };

   Float64 c = 0.0;
   if (0 < capacity)
   {
      c = FindNeutralAxis(beam, _T("layered beam capacity"), [&](Float64 trial)
         {
            const Float64 a = beta1 * trial;
            Float64 error = getCompression(GetSlabAbove(beam, a)).Force + getCompression(GetBeamAbove(beam, a)).Force;
            for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
            {
               const auto layer = AnalyzeLayer(beam.GetLayer(layerIdx), trial);
               error -= layer.Force;
               WBFL_LOG(SliceCategory, Trace, _T("layer {}: depth {:.4f} in, area {:.4f} in2, strain {:.8f}, stress {:.4f} ksi, force {:.4f} kip"),
                  layerIdx, Inch(beam.GetLayer(layerIdx).Depth), Inch2(beam.GetLayer(layerIdx).Area), layer.Strain, KSI(layer.Stress), Kip(layer.Force));
            }
            return error / capacity;
         });
   }

   if (c <= 0)
   {
      WBFL_LOG(Category, Trace, _T("the section has no reinforcement that can develop tension, so it has no moment capacity"));
      return LayeredBeamCapacitySolution(alpha1, beta1, 0.0, Resultant(), Resultant(), 0.0, beam, std::move(vLayers));
   }

   for (IndexType layerIdx = 0; layerIdx < nLayers; layerIdx++)
   {
      vLayers[layerIdx] = AnalyzeLayer(beam.GetLayer(layerIdx), c);
   }

   const Float64 a = beta1 * c;
   LayeredBeamCapacitySolution solution(alpha1, beta1, c, getCompression(GetSlabAbove(beam, a)), getCompression(GetBeamAbove(beam, a)), GetConcreteStrain(dt, c), beam, std::move(vLayers));

   WBFL_LOG(Category, Trace, _T("solution: Mn = {:.4f} kip-ft, neutral axis depth {:.4f} in, compression {:.4f} kip in the slab and {:.4f} kip in the beam, net tensile strain {:.8f}"),
      KipFeet(solution.GetMn()), Inch(c), Kip(solution.GetFlangeCompression().Force), Kip(solution.GetWebCompression().Force), solution.GetNetTensileStrain());

   return solution;
}
