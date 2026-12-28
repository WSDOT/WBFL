///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <map>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The modulus of elasticity and density of a part of the bridge, stage by stage
      ///
      /// A stage is a relative point in time: stage 5 comes after stage 4. Use StagedMaterial when the values are known. Derive from
      /// this class when they are calculated on request, such as an age adjusted modulus.
      class GENERICBRIDGEMODELCLASS Material
      {
      public:
         virtual ~Material() = default;

         /// @brief Modulus of elasticity in a stage. It is zero while the part doesn't have stiffness.
         virtual Float64 GetE(StageIndexType stageIdx) const = 0;

         /// @brief Density in a stage, as mass per volume. Multiply by the gravitational acceleration for the weight.
         virtual Float64 GetDensity(StageIndexType stageIdx) const = 0;
      };

      /// @brief A material with a value for each stage
      class GENERICBRIDGEMODELCLASS StagedMaterial : public Material
      {
      public:
         /// @brief Sets the modulus of elasticity in a stage, replacing the previous value
         /// @param stageIdx the stage
         /// @param E the modulus, zero or more
         void SetE(StageIndexType stageIdx, Float64 E);

         /// @brief Sets the density in a stage, replacing the previous value
         /// @param stageIdx the stage
         /// @param density the density, zero or more
         void SetDensity(StageIndexType stageIdx, Float64 density);

         /// @brief Modulus of elasticity in a stage. The stage must have one.
         Float64 GetE(StageIndexType stageIdx) const override;

         /// @brief Density in a stage. The stage must have one.
         Float64 GetDensity(StageIndexType stageIdx) const override;

      private:
         std::map<StageIndexType, Float64> m_E;
         std::map<StageIndexType, Float64> m_Density;
      };
   }; // GenericBridge
}; // WBFL
