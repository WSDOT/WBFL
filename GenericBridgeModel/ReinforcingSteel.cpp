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

#include <GenericBridgeModel/GenericBridgeModelLib.h>
#include <GenericBridgeModel/ReinforcingSteel.h>
#include <Units/Units.h>

using namespace WBFL::GenericBridge;

ReinforcingSteel::ReinforcingSteel(StageIndexType installationStageIdx, StageIndexType removalStageIdx) :
   m_InstallationStageIdx(installationStageIdx), m_RemovalStageIdx(removalStageIdx)
{
   PRECONDITION(installationStageIdx <= removalStageIdx); // INVALID_INDEX is larger than every stage
}

StageIndexType ReinforcingSteel::GetInstallationStage() const
{
   return m_InstallationStageIdx;
}

StageIndexType ReinforcingSteel::GetRemovalStage() const
{
   return m_RemovalStageIdx;
}

bool ReinforcingSteel::IsInstalled(StageIndexType stageIdx) const
{
   PRECONDITION(stageIdx != INVALID_INDEX);
   return m_InstallationStageIdx <= stageIdx && stageIdx < m_RemovalStageIdx;
}

Float64 ReinforcingSteel::GetE(StageIndexType stageIdx) const
{
   return IsInstalled(stageIdx) ? GetModulusOfElasticity() : 0.0;
}

Float64 ReinforcingSteel::GetDensity(StageIndexType stageIdx) const
{
   return IsInstalled(stageIdx) ? WBFL::Units::ConvertToSysUnits(490.0, WBFL::Units::Measure::LbfPerFeet3) : 0.0;
}

//////////////////////////////////////////////////////////////////////

PrestressingStrand::PrestressingStrand(const WBFL::Materials::PsStrand& strand, StageIndexType installationStageIdx, StageIndexType removalStageIdx) :
   ReinforcingSteel(installationStageIdx, removalStageIdx), m_Strand(strand)
{
}

const WBFL::Materials::PsStrand& PrestressingStrand::GetStrand() const
{
   return m_Strand;
}

std::_tstring PrestressingStrand::GetName() const
{
   return m_Strand.GetName();
}

Float64 PrestressingStrand::GetNominalDiameter() const
{
   return m_Strand.GetNominalDiameter();
}

Float64 PrestressingStrand::GetNominalArea() const
{
   return m_Strand.GetNominalArea();
}

Float64 PrestressingStrand::GetUltimateStrength() const
{
   return m_Strand.GetUltimateStrength();
}

Float64 PrestressingStrand::GetYieldStrength() const
{
   return m_Strand.GetYieldStrength();
}

Float64 PrestressingStrand::GetModulusOfElasticity() const
{
   return m_Strand.GetE();
}

//////////////////////////////////////////////////////////////////////

Rebar::Rebar(const WBFL::Materials::Rebar& rebar, StageIndexType installationStageIdx) :
   ReinforcingSteel(installationStageIdx, INVALID_INDEX), m_Rebar(rebar)
{
}

Rebar Rebar::CreateLumpSum(const WBFL::Materials::Rebar& rebar, Float64 area, StageIndexType installationStageIdx)
{
   PRECONDITION(0.0 <= area);
   Rebar lumpSum(rebar, installationStageIdx);
   lumpSum.m_LumpSumArea = area;
   return lumpSum;
}

const WBFL::Materials::Rebar& Rebar::GetRebar() const
{
   return m_Rebar;
}

bool Rebar::IsLumpSum() const
{
   return m_LumpSumArea.has_value();
}

std::_tstring Rebar::GetName() const
{
   return m_Rebar.GetName();
}

Float64 Rebar::GetNominalDiameter() const
{
   return IsLumpSum() ? 0.0 : m_Rebar.GetNominalDimension();
}

Float64 Rebar::GetNominalArea() const
{
   return m_LumpSumArea.value_or(m_Rebar.GetNominalArea());
}

Float64 Rebar::GetUltimateStrength() const
{
   return m_Rebar.GetUltimateStrength();
}

Float64 Rebar::GetYieldStrength() const
{
   return m_Rebar.GetYieldStrength();
}

Float64 Rebar::GetModulusOfElasticity() const
{
   return m_Rebar.GetE();
}
