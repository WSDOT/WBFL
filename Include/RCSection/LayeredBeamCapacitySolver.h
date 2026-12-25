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

#pragma once

#include <RCSection/RCSectionExp.h>
#include <RCSection/LayeredBeam.h>
#include <vector>

namespace WBFL
{
   namespace RCSection
   {
#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes are private

      /// Nominal moment capacity of a LayeredBeam, computed by LayeredBeamCapacitySolver::Solve().
      ///
      /// All forces, moments and depths are zero if the section doesn't have a capacity.
      class RCSCLASS LayeredBeamCapacitySolution
      {
      public:
         /// State of one reinforcement layer
         struct Layer
         {
            Float64 Strain = 0.0; ///< Total strain, including the initial strain. Tension is positive.
            Float64 Stress = 0.0; ///< Tension is positive
            Float64 Force = 0.0; ///< Tension is positive
         };

         /// Resultant of the concrete compression in a part of the section
         struct Resultant
         {
            Float64 Force = 0.0; ///< Compression is positive
            Float64 Depth = 0.0; ///< Distance from the top of the section
         };

         LayeredBeamCapacitySolution() = default;

         LayeredBeamCapacitySolution(
            Float64 alpha1, ///< Stress block intensity factor
            Float64 beta1, ///< Stress block depth factor
            Float64 c, ///< Depth to the neutral axis, 0 if there is no capacity
            const Resultant& flange, ///< Compression in the slab
            const Resultant& web, ///< Compression in the beam
            Float64 et, ///< Net tensile strain
            const LayeredBeam& beam, ///< The beam, for the depth of its layers
            std::vector<Layer>&& vLayers ///< One element for each layer of the beam
         );

         /// Nominal moment capacity
         Float64 GetMn() const;

         /// Distance from the top of the section to the neutral axis
         Float64 GetNeutralAxisDepth() const;

         /// Stress block intensity factor (\f$ \alpha_1 \f$)
         Float64 GetAlpha1() const;

         /// Stress block depth factor (\f$ \beta_1 \f$)
         Float64 GetBeta1() const;

         /// Number of reinforcement layers
         IndexType GetLayerCount() const;

         /// State of a reinforcement layer. The layers are in the same order as those of the beam.
         const Layer& GetLayer(IndexType layerIdx) const;

         /// Concrete compression in the slab, over its full effective width
         const Resultant& GetFlangeCompression() const;

         /// Concrete compression in the beam. Without a slab it's all of the concrete compression.
         const Resultant& GetWebCompression() const;

         /// Distance from the top of the section to the resultant of the concrete compression (\f$ d_c \f$)
         Float64 GetDepthToCompressionResultant() const;

         /// Distance from the top of the section to the resultant force of the layers that are in tension (\f$ d_e \f$)
         Float64 GetDepthToTensionResultant() const;

         /// Strain in the concrete at the deepest layer (\f$ \epsilon_t \f$), used to classify the section as
         /// tension controlled, compression controlled, or in the transition zone
         Float64 GetNetTensileStrain() const;

      private:
         Float64 m_Mn = 0.0;
         Float64 m_c = 0.0;
         Float64 m_Alpha1 = 0.0;
         Float64 m_Beta1 = 0.0;
         Resultant m_Flange;
         Resultant m_Web;
         Float64 m_dc = 0.0;
         Float64 m_de = 0.0;
         Float64 m_et = 0.0;
         std::vector<Layer> m_vLayers;
      };

#pragma warning(pop)

      /// Computes the nominal moment capacity of a LayeredBeam with strain compatibility and the LRFD rectangular stress block.
      /// See \ref WBFL_RCSection_LayeredBeam.
      class RCSCLASS LayeredBeamCapacitySolver
      {
      public:
         LayeredBeamCapacitySolver() = delete;

         /// Computes the nominal moment capacity. A section without reinforcement that can develop tension has no capacity.
         /// Throws XRCSection (NeutralAxisNotBounded) if the concrete can't balance the reinforcement.
         static LayeredBeamCapacitySolution Solve(const LayeredBeam& beam);
      };
   };
};
