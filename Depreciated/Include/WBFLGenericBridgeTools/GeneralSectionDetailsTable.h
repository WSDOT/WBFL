///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipluating the Generic Bridge Modeling
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <WBFLGenericBridgeTools\WBFLGenericBridgeToolsExp.h>
#include <RCSection/GeneralSectionSolution.h>
#include <Reporter\Table.h>
#include <Units\IndirectMeasure.h>
#include <EAF\EAFDisplayUnits.h>

/// @brief Creates a table with the slices of a general section solution
/// @param pSolution The solution, in centroidal coordinates of the section
/// @param Ytg Distance from the centroid to the top of the section. Elevations are reported from the top of the section.
/// @param bSimpleFormat If true, the top and bottom of the slices are listed instead of the points of their shapes
/// @param pDisplayUnits The units of the table
WBFLGENERICBRIDGETOOLSFUNC WBFL::Reporter::Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat,const WBFL::Units::IndirectMeasure* pDisplayUnits);
WBFLGENERICBRIDGETOOLSFUNC WBFL::Reporter::Table* CreateGeneralSectionDetailsTable(const WBFL::RCSection::GeneralSectionSolution* pSolution, Float64 Ytg, bool bSimpleFormat, std::shared_ptr<IEAFDisplayUnits> pDisplayUnits);
