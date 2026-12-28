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

#include <GenericBridgeModel/Material.h>
#include <Materials/PsStrand.h>
#include <Materials/Rebar.h>
#include <optional>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Steel that is part of the bridge from the stage it is installed until the stage it is removed
      ///
      /// Before it is installed, and from the stage it is removed on, its modulus of elasticity and density are zero.
      class GENERICBRIDGEMODELCLASS ReinforcingSteel : public Material
      {
      public:
         /// @brief The stage the steel is installed. INVALID_INDEX when it is never installed.
         StageIndexType GetInstallationStage() const;

         /// @brief The first stage without the steel. INVALID_INDEX when it is never removed.
         StageIndexType GetRemovalStage() const;

         /// @brief Returns true if the steel is in the bridge in a stage
         bool IsInstalled(StageIndexType stageIdx) const;

         Float64 GetE(StageIndexType stageIdx) const override;
         Float64 GetDensity(StageIndexType stageIdx) const override;

         virtual std::_tstring GetName() const = 0;
         virtual Float64 GetNominalDiameter() const = 0;
         virtual Float64 GetNominalArea() const = 0;
         virtual Float64 GetUltimateStrength() const = 0;
         virtual Float64 GetYieldStrength() const = 0;

         /// @brief Modulus of elasticity of the steel itself, in any stage
         virtual Float64 GetModulusOfElasticity() const = 0;

      protected:
         /// @param installationStageIdx the stage the steel is installed
         /// @param removalStageIdx the stage the steel is removed, not before it is installed
         ReinforcingSteel(StageIndexType installationStageIdx, StageIndexType removalStageIdx);

      private:
         StageIndexType m_InstallationStageIdx;
         StageIndexType m_RemovalStageIdx;
      };

      /// @brief A prestressing strand, in a girder or a tendon
      class GENERICBRIDGEMODELCLASS PrestressingStrand : public ReinforcingSteel
      {
      public:
         /// @param strand the strand, for example from WBFL::LRFD::StrandPool
         /// @param installationStageIdx the stage the strand is stressed
         /// @param removalStageIdx the stage a temporary strand is removed
         PrestressingStrand(const WBFL::Materials::PsStrand& strand, StageIndexType installationStageIdx, StageIndexType removalStageIdx = INVALID_INDEX);

         const WBFL::Materials::PsStrand& GetStrand() const;

         std::_tstring GetName() const override;
         Float64 GetNominalDiameter() const override;
         Float64 GetNominalArea() const override;
         Float64 GetUltimateStrength() const override;
         Float64 GetYieldStrength() const override;
         Float64 GetModulusOfElasticity() const override;

      private:
         WBFL::Materials::PsStrand m_Strand;
      };

      /// @brief A reinforcing bar
      class GENERICBRIDGEMODELCLASS Rebar : public ReinforcingSteel
      {
      public:
         /// @param rebar the bar, for example from WBFL::LRFD::RebarPool
         /// @param installationStageIdx the stage the bar starts to work, which is after the concrete around it has cured
         Rebar(const WBFL::Materials::Rebar& rebar, StageIndexType installationStageIdx);

         /// @brief Creates reinforcement that is given as an area ("lump sum") instead of as bars. Its diameter is zero.
         /// @param rebar supplies the material. The size doesn't matter.
         /// @param area area of the reinforcement
         /// @param installationStageIdx the stage the reinforcement starts to work
         static Rebar CreateLumpSum(const WBFL::Materials::Rebar& rebar, Float64 area, StageIndexType installationStageIdx);

         const WBFL::Materials::Rebar& GetRebar() const;

         /// @brief Returns true if this is an area of reinforcement, not a bar. See CreateLumpSum.
         bool IsLumpSum() const;

         std::_tstring GetName() const override;
         Float64 GetNominalDiameter() const override;
         Float64 GetNominalArea() const override;
         Float64 GetUltimateStrength() const override;
         Float64 GetYieldStrength() const override;
         Float64 GetModulusOfElasticity() const override;

      private:
         WBFL::Materials::Rebar m_Rebar;
         std::optional<Float64> m_LumpSumArea;
      };
   }; // GenericBridge
}; // WBFL
