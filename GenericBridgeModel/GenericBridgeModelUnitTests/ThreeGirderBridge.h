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

#include <functional>
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <CoordGeom/AlignmentOffsetLayoutLineFactory.h>
#include <CoordGeom/PathSegment.h>
#include <CoordGeom/Profile.h>
#include <CoordGeom/ProfileSegment.h>
#include <CoordGeom/Surface.h>
#include <CoordGeom/SurfaceTemplate.h>
#include <CoordGeom/SurfaceTemplateSegment.h>
#include <CoordGeom/SimpleDeckBoundaryFactory.h>
#include <CoordGeom/SingleGirderLineFactory.h>
#include <CoordGeom/SinglePierLineFactory.h>
#include <GeomModel/Rectangle.h>

namespace GenericBridgeModelUnitTests
{
   // The alignment is along X, with the station equal to X. The piers are normal to it at 0, 50 and 100. Girders 0, 1 and 2 are at 10 left
   // of the alignment, on it, and 10 right of it. Each has a segment in both spans. The edges of the deck are 14 from the alignment.
   namespace ThreeGirderBridge
   {
      using namespace WBFL::GenericBridge;
      namespace COGO = WBFL::COGO;
      using AddRoadway = std::function<void(COGO::BridgeFramingGeometry&, COGO::Alignment&)>;

      // Level, 100 above the datum
      inline void LevelRoadway(COGO::BridgeFramingGeometry& geometry, COGO::Alignment& alignment)
      {
         auto profile = COGO::Profile::Create();
         alignment.AddProfile(0, profile);
         profile->AddProfileElement(COGO::ProfileSegment::Create(COGO::ProfilePoint(0.0, 100.0), COGO::ProfilePoint(100.0, 100.0)));
         auto surface = COGO::Surface::Create();
         profile->AddSurface(0, surface);
         surface->SetSurfaceTemplateSegmentCount(2);
         surface->SetAlignmentPoint(1);
         surface->SetProfileGradePoint(1);
         auto roadway = surface->CreateSurfaceTemplate(0.0);
         for (IndexType i = 0; i < 2; i++) roadway->UpdateSegmentParameters(i, 50.0, 0.0, COGO::SurfaceTemplateSegment::SlopeType::Horizontal);
         geometry.SetProfileID(0);
         geometry.SetSurfaceID(0);
      }

      inline std::shared_ptr<COGO::BridgeFramingGeometry> CreateGeometry(Float64 leftEdge, const AddRoadway& addRoadway)
      {
         auto alignment = COGO::Alignment::Create();
         alignment->AddPathElement(COGO::PathSegment::Create(0, 0, 100, 0));
         auto geometry = COGO::BridgeFramingGeometry::Create(0, alignment);
         if (addRoadway) addRoadway(*geometry, *alignment);
         for (PierIDType pierID = 0; pierID < 3; pierID++)
         {
            auto factory = std::make_shared<COGO::SinglePierLineFactory>();
            factory->SetPierLineID(pierID);
            factory->SetAlignmentID(0);
            factory->SetStation(COGO::Station(50.0 * pierID));
            factory->SetDirection(_T("NORMAL"));
            factory->SetLength(80);
            factory->SetOffset(40);
            geometry->AddPierLineFactory(factory);
         }

         auto layout = std::make_shared<COGO::AlignmentOffsetLayoutLineFactory>();
         layout->SetLayoutLineParameters(0, 100, 1, 3, -10.0, 10.0);
         geometry->AddLayoutLineFactory(layout);
         auto edges = std::make_shared<COGO::AlignmentOffsetLayoutLineFactory>();
         edges->SetLayoutLineParameters(0, 200, 1, 2, leftEdge, 14.0 - leftEdge);
         geometry->AddLayoutLineFactory(edges);

         for (IDType girderID = 0; girderID < 3; girderID++)
         {
            for (IDType spanID = 0; spanID < 2; spanID++)
            {
               auto factory = std::make_shared<COGO::SingleGirderLineFactory>();
               factory->SetGirderLineID(10 * girderID + spanID);
               factory->SetLayoutLineID(100 + girderID);
               factory->SetPierID(COGO::EndType::Start, spanID);
               factory->SetPierID(COGO::EndType::End, spanID + 1);
               geometry->AddGirderLineFactory(factory);
            }
         }

         auto boundary = std::make_shared<COGO::SimpleDeckBoundaryFactory>();
         boundary->SetTransverseEdgeID(COGO::EndType::Start, 0);
         boundary->SetTransverseEdgeType(COGO::EndType::Start, COGO::TransverseEdgeType::Pier);
         boundary->SetTransverseEdgeID(COGO::EndType::End, 2);
         boundary->SetTransverseEdgeType(COGO::EndType::End, COGO::TransverseEdgeType::Pier);
         boundary->SetEdgeID(COGO::SideType::Left, 200);
         boundary->SetEdgeID(COGO::SideType::Right, 201);
         geometry->SetDeckBoundaryFactory(boundary);
         return geometry;
      }

      inline std::shared_ptr<const Material> Concrete()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetE(1, 1.0);
         material->SetDensity(0, 1.0);
         material->SetDensity(1, 1.0);
         return material;
      }

      // Top flange 2 wide, web 0.5
      inline FlangedGirderSection OneFlange()
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(0.75); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(0.75);
         beam.SetD1(1); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(1);
         beam.SetHeight(4); beam.SetT1(0.5); beam.SetT2(0.5); beam.SetC1(0);
         return FlangedGirderSection(beam);
      }

      inline std::unique_ptr<Bridge> CreateBridge(const GirderSection& section, Float64 leftEdge = -14.0, Float64 deckDepth = 0.5, const AddRoadway& addRoadway = {})
      {
         auto bridge = std::make_unique<Bridge>(CreateGeometry(leftEdge, addRoadway));
         for (GirderIDType id = 0; id < 3; id++)
         {
            auto member = std::make_unique<SuperstructureMember>(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1);
            for (int i = 0; i < 2; i++) member->AddSegment(std::make_unique<PrismaticSegment>(SegmentLayout{ 50.0, 0.0, 0.0 }, section, Concrete()));
            bridge->AddMember(std::move(member), { 10 * id, 10 * id + 1 });
         }
         bridge->SetDeck(std::make_shared<CastSlab>(deckDepth));
         return bridge;
      }
   }
}
