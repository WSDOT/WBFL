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
#include <GeomModel/Shape.h>
#include <Materials/MaterialTypes.h>
#include <Materials/StressStrainModel.h>
#include <memory>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace RCSection
   {
#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes are private

      /// Reinforcement at one depth of a LayeredBeam
      struct ReinforcementLayer
      {
         Float64 Depth = 0.0; ///< Distance from the top of the section to the centroid of the reinforcement
         Float64 Area = 0.0; ///< Area of the reinforcement
         std::shared_ptr<const WBFL::Materials::StressStrainModel> Material; ///< Stress-strain model of the reinforcement
         Float64 Strength = 0.0; ///< Tensile strength of fully developed reinforcement: yield strength of bars, ultimate strength of strand
         Float64 DevelopmentFactor = 1.0; ///< Fraction of the strength the reinforcement can develop, 0 to 1. The tension stress is limited to DevelopmentFactor*Strength
         Float64 InitialStrain = 0.0; ///< Strain in the reinforcement when the concrete around it has none, for strand the effective prestress divided by the modulus of elasticity
      };

      /// A beam of any shape, symmetric about the vertical axis, with an optional slab and with reinforcement in layers.
      ///
      /// The beam is in positive bending: compression is at the top. Model a beam in negative bending upside down.
      ///
      /// This is the problem description for LayeredBeamCapacitySolver and LayeredBeamCrackedSectionSolver. See \ref WBFL_RCSection_LayeredBeam.
      class RCSCLASS LayeredBeam
      {
      public:
         /// A rectangular slab, centered on top of the beam
         struct Slab
         {
            Float64 Width = 0.0; ///< Effective width
            Float64 Thickness = 0.0;
            Float64 Fc = 0.0; ///< Compressive strength of the concrete
         };

         /// A beam without a slab
         LayeredBeam(
            const WBFL::Geometry::Shape& beam, ///< Shape of the beam, located anywhere. The shape is copied.
            Float64 fc ///< Compressive strength of the beam concrete
         );

         /// A beam with a slab
         LayeredBeam(
            const WBFL::Geometry::Shape& beam, ///< Shape of the beam, located anywhere. The shape is copied.
            Float64 fc, ///< Compressive strength of the beam concrete
            const Slab& slab
         );

         /// Adds a layer of bars with an elastic-plastic stress-strain relationship
         void AddRebar(
            Float64 depth, ///< Distance from the top of the section to the bars
            Float64 area, ///< Total area of the bars
            Float64 Es, ///< Modulus of elasticity
            Float64 fy, ///< Yield strength
            Float64 developmentFactor = 1.0 ///< Fraction of the yield strength the bars can develop, 0 to 1
         );

         /// Adds a layer of prestressing strand with a power formula stress-strain relationship (see WBFL::Materials::PSPowerFormulaModel)
         void AddStrand(
            Float64 depth, ///< Distance from the top of the section to the strand
            Float64 area, ///< Total area of the strand
            WBFL::Materials::StrandGrade grade,
            WBFL::Materials::StrandType type,
            Float64 fpe, ///< Effective prestress
            Float64 developmentFactor = 1.0 ///< Fraction of the ultimate strength the strand can develop, 0 to 1
         );

         /// Adds a layer of any material
         void AddLayer(const ReinforcementLayer& layer);

         /// Number of reinforcement layers
         IndexType GetLayerCount() const;

         /// Returns a layer. Layers are in the order they were added.
         const ReinforcementLayer& GetLayer(IndexType layerIdx) const;

         /// Shape of the beam without the slab. The top of the section is at Y = 0 and the shape is centered on X = 0.
         const WBFL::Geometry::Shape& GetBeam() const;

         /// The slab, if there is one
         const std::optional<Slab>& GetSlab() const;

         /// Compressive strength of the beam concrete
         Float64 GetFc() const;

         /// Total depth of the section, slab and beam
         Float64 GetDepth() const;

      private:
         std::shared_ptr<const WBFL::Geometry::Shape> m_Beam; // never changed, so copies share it
         Float64 m_Fc;
         std::optional<Slab> m_Slab;
         Float64 m_Depth;
         std::vector<ReinforcementLayer> m_Layers;

         LayeredBeam(const WBFL::Geometry::Shape& beam, Float64 fc, const std::optional<Slab>& slab);
      };

#pragma warning(pop)
   };
};
