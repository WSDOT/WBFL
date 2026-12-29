///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <WBFLGenericBridgeTools\WBFLGenericBridgeToolsExp.h>
#include <atlbase.h>
#include <Materials/SimpleConcrete.h>
#include <WBFLGeometry.h>
#include <GeomModel/Primitives3d.h>
#include <WBFLGenericBridge.h>
#include <GeomModel/Shape.h>
#include <RCSection/GeneralSectionSolution.h>
#include <memory>

/*****************************************************************************
CLASS 
   gbtAlternativeTensileStressCalculator

   Utility class for dealing with alternative tensile stress in casting yard and at lifting
*****************************************************************************/

struct WBFLGENERICBRIDGETOOLSCLASS gbtAlternativeTensileStressRequirements
{
   // Input

   // reinforcement stress properties
   Float64 fy; // yield stress of rebar
   bool bLimitBarStress; // if true, allowable bar stress cannot exceed fsMax
   Float64 fsMax; // maximum bar stress if bLimitBarStress is true

   // concrete properties (only used if bAdjustForDevelopmentLength is true)
   WBFL::Materials::ConcreteType concreteType;
   Float64 fc;
   bool bHasFct;
   Float64 Fct;
   Float64 density;
   bool bAdjustForDevelopmentLength;
   Float64 MaxCoverToUseHigherTensionStressLimit; // Bars must have at least this much cover to always be used
                                                  // in resisting tensile forces to compute higher tensile limit

   CComPtr<IShape> shape; // shape of girder (must be in Centroidal/Stress Point coordinates)
   CComPtr<IRebarSection> rebarSection; // longitudinal rebar in the girder (in Section coordinates)
   Float64 Ytg; // Ytop of Girder... added to Y location of rebar to convert it into centroidal coordinates
   
   // coordinate and stress on top and bottom, left and right of girder section
   // Z = stress
   WBFL::Geometry::Point3d pntTopLeft;
   WBFL::Geometry::Point3d pntTopRight;
   WBFL::Geometry::Point3d pntBottomLeft;
   WBFL::Geometry::Point3d pntBottomRight;

   // Output (all of it is updated by gbtComputeAlternativeStressRequirements)
   CComPtr<IShape> tensionArea; // area in tension (nullptr if there is none)
   Float64 AreaTension; // area in tension computed from tensionArea

   std::shared_ptr<const WBFL::RCSection::GeneralSectionSolution> tensionForceSolution; // slices of the tension area (nullptr if there is none)
   Float64 T; // tension force

   Float64 Yna; // vertical location of neutral axis line, measure in Section Coordinates (0,0 at top CL of girder)
   Float64 NAslope; // slope of neutral axis

   Float64 AsProvided; // area of steel provided in the tension zone
   Float64 AsRequired; // area of steel required in the tension zone
   bool bIsAdequateRebar; // if true, the area of steel provide is adequate to use the higher tension stress limit

   gbtAlternativeTensileStressRequirements();
   gbtAlternativeTensileStressRequirements(const gbtAlternativeTensileStressRequirements& other) = default;
   gbtAlternativeTensileStressRequirements& operator=(const gbtAlternativeTensileStressRequirements& other) = default;

   Float64 GetAllowableBarStress() const;
};

void WBFLGENERICBRIDGETOOLSFUNC gbtComputeAlternativeStressRequirements(gbtAlternativeTensileStressRequirements* pRequirements);

