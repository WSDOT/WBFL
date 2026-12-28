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
#include <GenericBridgeModel/Material.h>

using namespace WBFL::GenericBridge;

namespace
{
   Float64 GetStageValue(const std::map<StageIndexType, Float64>& values, StageIndexType stageIdx)
   {
      const auto found = values.find(stageIdx);
      PRECONDITION_FOUND(found != values.end(), stageIdx);
      return found->second;
   }

   void SetStageValue(std::map<StageIndexType, Float64>& values, StageIndexType stageIdx, Float64 value)
   {
      PRECONDITION(stageIdx != INVALID_INDEX);
      PRECONDITION(0.0 <= value);
      values.insert_or_assign(stageIdx, value);
   }
}

void StagedMaterial::SetE(StageIndexType stageIdx, Float64 E)
{
   SetStageValue(m_E, stageIdx, E);
}

void StagedMaterial::SetDensity(StageIndexType stageIdx, Float64 density)
{
   SetStageValue(m_Density, stageIdx, density);
}

Float64 StagedMaterial::GetE(StageIndexType stageIdx) const
{
   return GetStageValue(m_E, stageIdx);
}

Float64 StagedMaterial::GetDensity(StageIndexType stageIdx) const
{
   return GetStageValue(m_Density, stageIdx);
}
