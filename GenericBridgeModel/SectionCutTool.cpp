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
#include <GenericBridgeModel/SectionCutTool.h>

using namespace WBFL::GenericBridgeTools;

SectionCutTool::SectionCutTool(const WBFL::GenericBridge::Bridge& bridge, std::shared_ptr<const FlangeWidthRule> rule) :
   m_DeckSurface(bridge), m_GirderSections(bridge, std::move(rule)), m_BridgeSections(bridge), m_DeckShapes(bridge)
{
}

const DeckSurface& SectionCutTool::GetDeckSurface() const
{
   return m_DeckSurface;
}

const GirderSectionModel& SectionCutTool::GetGirderSections() const
{
   return m_GirderSections;
}

const BridgeSectionModel& SectionCutTool::GetBridgeSections() const
{
   return m_BridgeSections;
}

const DeckShapeModel& SectionCutTool::GetDeckShapes() const
{
   return m_DeckShapes;
}
