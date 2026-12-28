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

#include "pch.h"
#include "TestHelpers.h"
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <CoordGeom/AlignmentOffsetLayoutLineFactory.h>
#include <CoordGeom/PathSegment.h>
#include <CoordGeom/Profile.h>
#include <CoordGeom/ProfileSegment.h>
#include <CoordGeom/SimpleDeckBoundaryFactory.h>
#include <CoordGeom/SingleGirderLineFactory.h>
#include <CoordGeom/SinglePierLineFactory.h>
#include <CoordGeom/Surface.h>
#include <CoordGeom/SurfaceTemplate.h>
#include <CoordGeom/UniformSpacingLayoutLineFactory.h>
#include <GeomModel/ElasticProperties.h>
#include <GeomModel/Rectangle.h>
#include <format>

namespace Native = WBFL::GenericBridge;
namespace COGO = WBFL::COGO;
using WBFL::GenericBridgeTools::BridgePlanGeometry;

namespace GenericBridgeToolsUnitTests
{
   // The same bridge in both libraries: one span, from a pier with a skew to one with another skew, and three girders that spread out
   TEST_CLASS(TestNativePlanGeometry)
   {
      static constexpr IDType Edge = -500;
      static constexpr IDType Layout = 10;
      inline static const std::vector<std::pair<Float64, const TCHAR*>> Piers{ { 0.0, _T("N 60 W") }, { 100.0, _T("N 10 E") } };
      bool m_IsUGirder = false;
      Float64 m_BearingOffset = 0.0; // from the pier to the end of the girder, too

      static constexpr Float64 EdgeOffset = 14.0;
      static constexpr Float64 StartSpacing = 6.0;
      static constexpr Float64 EndSpacing = 9.0;

      CComPtr<IGenericBridge> CreateCOM() const
      {
         CComPtr<IGenericBridge> bridge;
         CreateBasicBridge(&bridge);
         CComPtr<IBridgeGeometry> geometry;
         bridge->get_BridgeGeometry(&geometry);
         PierIDType pierID = 0;
         for (const auto& [station, direction] : Piers)
         {
            CComPtr<ISinglePierLineFactory> factory;
            factory.CoCreateInstance(CLSID_SinglePierLineFactory);
            factory->put_PierLineID(pierID++);
            factory->put_AlignmentID(0);
            factory->put_Station(CComVariant(station));
            factory->put_Direction(CComBSTR(direction));
            factory->put_Length(80);
            factory->put_Offset(40);
            for (const auto face : { pfBack, pfAhead }) factory->put_BearingOffset(face, m_BearingOffset);
            geometry->AddPierLineFactory(factory);
         }

         CComPtr<IUniformSpacingLayoutLineFactory> layout;
         layout.CoCreateInstance(CLSID_UniformSpacingLayoutLineFactory);
         layout->put_AlignmentID(0);
         layout->put_LayoutLineID(Layout);
         layout->put_LayoutLineIDInc(1);
         layout->put_StartPierID(0);
         layout->put_EndPierID(1);
         layout->put_StartSpacingOffset(-StartSpacing);
         layout->put_EndSpacingOffset(-EndSpacing);
         CComPtr<IDblArray> start, end;
         start.CoCreateInstance(CLSID_DblArray);
         end.CoCreateInstance(CLSID_DblArray);
         for (int i = 0; i < 2; i++)
         {
            start->Add(StartSpacing);
            end->Add(EndSpacing);
         }
         layout->put_StartSpacing(start);
         layout->put_EndSpacing(end);
         geometry->AddLayoutLineFactory(layout);

         for (IDType id = 0; id < 3; id++)
         {
            CComPtr<ISingleGirderLineFactory> factory;
            factory.CoCreateInstance(CLSID_SingleGirderLineFactory);
            factory->put_GirderLineID(id);
            factory->put_LayoutLineID(Layout + id);
            factory->put_Type(glChord);
            factory->put_StartPierID(0);
            factory->put_EndPierID(1);
            geometry->AddGirderLineFactory(factory);
         }

         CComPtr<IBridgeDeck> deck;
         CreateDeck(CIP_DECK, 2 * EdgeOffset, 0.0, geometry, 0, 0, 1, &deck);
         bridge->putref_Deck(deck);

         for (IDType id = 0; id < 3; id++)
         {
            CComPtr<ISuperstructureMember> member;
            bridge->CreateSuperstructureMember(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1, &member);
            CComPtr<IPrismaticSuperstructureMemberSegment> segment;
            segment.CoCreateInstance(CLSID_PrismaticSuperstructureMemberSegment);
            CComPtr<IGirderLine> girderLine;
            geometry->FindGirderLine(id, &girderLine);
            segment->putref_GirderLine(girderLine);
            CComPtr<IShape> shape;
            if (m_IsUGirder)
            {
               CComPtr<IUGirderSection> section;
               section.CoCreateInstance(CLSID_UGirderSection);
               DimensionUG(section);
               section.QueryInterface(&shape);
            }
            else
            {
               CComPtr<IFlangedGirderSection> section;
               section.CoCreateInstance(CLSID_FlangedGirderSection);
               DimensionWFG(section);
               section.QueryInterface(&shape);
            }
            CComPtr<IMaterial> material;
            material.CoCreateInstance(CLSID_Material);
            material->put_E(0, 1.0);
            material->put_Density(0, 1.0);
            material->put_E(1, 1.0);
            material->put_Density(1, 1.0);
            segment->AddShape(shape, material, nullptr);
            member->AddSegment(segment);
         }
         return bridge;
      }

      std::unique_ptr<Native::Bridge> CreateNative() const
      {
         auto alignment = COGO::Alignment::Create();
         alignment->AddPathElement(COGO::PathSegment::Create(0, 0, 100, 0));
         auto geometry = COGO::BridgeFramingGeometry::Create(0, alignment);
         geometry->SetProfileID(0);
         geometry->SetSurfaceID(0);
         PierIDType pierID = 0;
         for (const auto& [station, direction] : Piers)
         {
            auto factory = std::make_shared<COGO::SinglePierLineFactory>();
            factory->SetPierLineID(pierID++);
            factory->SetAlignmentID(0);
            factory->SetStation(COGO::Station(station));
            factory->SetDirection(direction);
            factory->SetLength(80);
            factory->SetOffset(40);
            COGO::ConnectionGeometry connection;
            connection.BearingOffset = m_BearingOffset;
            for (const auto face : { COGO::PierFaceType::Back, COGO::PierFaceType::Ahead }) factory->SetConnectionGeometry(face, connection);
            geometry->AddPierLineFactory(factory);
         }

         auto layout = std::make_shared<COGO::UniformSpacingLayoutLineFactory>();
         layout->SetAlignmentID(0);
         layout->SetLayoutLineID(Layout);
         layout->SetLayoutLineIDIncrement(1);
         layout->SetStartPierLineID(0);
         layout->SetEndPierLineID(1);
         layout->SetStartSpacingOffset(-StartSpacing);
         layout->SetEndSpacingOffset(-EndSpacing);
         layout->SetStartSpacing({ StartSpacing, StartSpacing });
         layout->SetEndSpacing({ EndSpacing, EndSpacing });
         geometry->AddLayoutLineFactory(layout);

         for (IDType id = 0; id < 3; id++)
         {
            auto factory = std::make_shared<COGO::SingleGirderLineFactory>();
            factory->SetGirderLineID(id);
            factory->SetLayoutLineID(Layout + id);
            factory->SetPierID(COGO::EndType::Start, 0);
            factory->SetPierID(COGO::EndType::End, 1);
            geometry->AddGirderLineFactory(factory);
         }

         auto edges = std::make_shared<COGO::AlignmentOffsetLayoutLineFactory>();
         edges->SetLayoutLineParameters(0, Edge, -1, 2, -EdgeOffset, 2 * EdgeOffset);
         geometry->AddLayoutLineFactory(edges);
         auto boundary = std::make_shared<COGO::SimpleDeckBoundaryFactory>();
         boundary->SetTransverseEdgeID(COGO::EndType::Start, 0);
         boundary->SetTransverseEdgeType(COGO::EndType::Start, COGO::TransverseEdgeType::Pier);
         boundary->SetTransverseEdgeID(COGO::EndType::End, 1);
         boundary->SetTransverseEdgeType(COGO::EndType::End, COGO::TransverseEdgeType::Pier);
         boundary->SetEdgeID(COGO::SideType::Left, Edge);
         boundary->SetEdgeID(COGO::SideType::Right, Edge - 1);
         geometry->SetDeckBoundaryFactory(boundary);

         auto bridge = std::make_unique<Native::Bridge>(geometry);
         auto material = std::make_shared<Native::StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         material->SetE(1, 1.0);
         material->SetDensity(1, 1.0);
         const auto section = CreateNativeSection();
         bridge->SetDeck(std::make_shared<Native::CastSlab>(9. / 12));
         for (GirderIDType id = 0; id < 3; id++)
         {
            auto member = std::make_unique<Native::SuperstructureMember>(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1);
            member->AddSegment(std::make_unique<Native::PrismaticSegment>(Native::SegmentLayout{ geometry->FindGirderLine(id)->GetGirderLength(), 0.0, 0.0 }, *section, material));
            bridge->AddMember(std::move(member), { id });
         }
         return bridge;
      }

      std::unique_ptr<Native::GirderSection> CreateNativeSection() const
      {
         if (m_IsUGirder)
         {
            CComPtr<IUGirderSection> section;
            section.CoCreateInstance(CLSID_UGirderSection);
            DimensionUG(section);
            CComPtr<IUBeam> com;
            section->get_Beam(&com);
            WBFL::Geometry::UBeam beam;
            auto copy = [&](auto get, auto set) { Float64 value; ((*com).*get)(&value); (beam.*set)(value); };
            using B = WBFL::Geometry::UBeam;
            copy(&IUBeam::get_W1, &B::SetW1); copy(&IUBeam::get_W2, &B::SetW2); copy(&IUBeam::get_W3, &B::SetW3); copy(&IUBeam::get_W4, &B::SetW4);
            copy(&IUBeam::get_W5, &B::SetW5); copy(&IUBeam::get_D1, &B::SetD1); copy(&IUBeam::get_D2, &B::SetD2); copy(&IUBeam::get_D3, &B::SetD3);
            copy(&IUBeam::get_D4, &B::SetD4); copy(&IUBeam::get_D5, &B::SetD5); copy(&IUBeam::get_D6, &B::SetD6); copy(&IUBeam::get_D7, &B::SetD7);
            copy(&IUBeam::get_T, &B::SetT);
            return std::make_unique<Native::UGirderSection>(beam);
         }
         CComPtr<IFlangedGirderSection> section;
         section.CoCreateInstance(CLSID_FlangedGirderSection);
         DimensionWFG(section);
         CComPtr<IPrecastBeam> com;
         section->get_Beam(&com);
         WBFL::Geometry::PrecastBeam beam;
         auto copy = [&](auto get, auto set) { Float64 value; ((*com).*get)(&value); (beam.*set)(value); };
         using B = WBFL::Geometry::PrecastBeam;
         copy(&IPrecastBeam::get_W1, &B::SetW2); copy(&IPrecastBeam::get_W2, &B::SetW3); copy(&IPrecastBeam::get_W3, &B::SetW5);
         copy(&IPrecastBeam::get_D1, &B::SetD1); copy(&IPrecastBeam::get_D2, &B::SetD2); copy(&IPrecastBeam::get_D3, &B::SetD3);
         copy(&IPrecastBeam::get_D4, &B::SetD6); copy(&IPrecastBeam::get_D5, &B::SetD5); copy(&IPrecastBeam::get_D6, &B::SetD4);
         copy(&IPrecastBeam::get_T1, &B::SetT1); copy(&IPrecastBeam::get_T2, &B::SetT2);
         Float64 webDepth; // between the fillets
         com->get_D7(&webDepth);
         beam.SetHeight(webDepth + beam.GetD1() + beam.GetD2() + beam.GetD3() + beam.GetD4() + beam.GetD5() + beam.GetD6());
         return std::make_unique<Native::FlangedGirderSection>(beam);
      }

      static void AreSame(Float64 com, Float64 native, const wchar_t* what, IDType id, Float64 X)
      {
         Assert::AreEqual(com, native, 1.0e-6, std::format(L"{} girder {} at {}", what, id, X).c_str());
      }

      static void AreSame(IPoint2d* com, const WBFL::Geometry::Point2d& native, const wchar_t* what, IDType id, Float64 X)
      {
         Float64 x, y;
         com->Location(&x, &y);
         AreSame(x, native.X(), what, id, X);
         AreSame(y, native.Y(), what, id, X);
      }

      void Compare(bool compareSpacing) const
      {
         const auto com = CreateCOM();
         const auto bridge = CreateNative();
         const BridgePlanGeometry native(*bridge);
         CComPtr<IBridgeGeometryTool> tool;
         tool.CoCreateInstance(CLSID_BridgeGeometryTool);
         CComPtr<IEffectiveFlangeWidthTool> widthTool;
         widthTool.CoCreateInstance(CLSID_EffectiveFlangeWidthTool);
         CComPtr<IDirection> direction;
         direction.CoCreateInstance(CLSID_Direction);
         direction->put_Value(2.0);

         for (Float64 X = 0.0; X <= 90.0; X += 7.5)
         {
            for (IDType id = 0; id < 3; id++)
            {
               CComPtr<IPoint2d> point;
               Assert::AreEqual(S_OK, tool->PointBySegment(com, id, 0, X, &point));
               AreSame(point, bridge->LocatePoint(id, 0, X), L"point", id, X);

               Float64 value;
               Assert::AreEqual(S_OK, tool->GirderPathOffset(com, id, 0, CComVariant(X), &value));
               AreSame(value, native.GetSegmentOffset(id, 0, X), L"path offset", id, X);

               for (const auto& [side, nativeSide] : { std::pair(qcbLeft, Native::BridgeSide::Left), std::pair(qcbRight, Native::BridgeSide::Right) })
               {
                  Assert::AreEqual(S_OK, tool->DeckOverhangBySegment(com, id, 0, X, nullptr, side, &value));
                  AreSame(value, native.GetDeckOverhang(nativeSide, id, { 0, X }), L"overhang on girder", id, X);
                  Assert::AreEqual(S_OK, tool->DeckOverhang(com, X, id, nullptr, side, &value));
                  AreSame(value, native.GetDeckOverhangAtStation(nativeSide, id, X), L"overhang at station", id, X);
                  Assert::AreEqual(S_OK, tool->DeckOverhang(com, X, id, direction, side, &value));
                  AreSame(value, native.GetDeckOverhangAtStation(nativeSide, id, X, COGO::Direction(2.0)), L"overhang along a direction", id, X);
               }

               point.Release();
               const bool found = SUCCEEDED(tool->GirderPathPoint(com, id, 0, CComVariant(X), CComVariant(direction), VARIANT_FALSE, &point)) && point;
               const auto nativePoint = native.FindSegmentPoint(id, 0, X, COGO::Direction(2.0), false);
               Assert::AreEqual(found, nativePoint.has_value());
               if (found) AreSame(point, *nativePoint, L"point on path", id, X);

               if (!compareSpacing) continue;
               for (IDType other = 0; other < 3; other++)
               {
                  if (other == id) continue;
                  Assert::AreEqual(S_OK, tool->GirderSpacingBySegment(com, id, 0, X, other, &value));
                  AreSame(value, *native.GetGirderSpacing(id, { 0, X }, other), L"spacing", id, X);
               }
               Float64 left, right;
               Assert::AreEqual(S_OK, widthTool->TributaryFlangeWidthBySegmentEx(com, id, 0, X, &left, &right, &value));
               const auto width = native.GetTributaryWidth(id, { 0, X });
               AreSame(left, width.Left, L"left width", id, X);
               AreSame(right, width.Right, L"right width", id, X);
            }

            for (const auto& [side, nativeSide] : { std::pair(qcbLeft, Native::BridgeSide::Left), std::pair(qcbRight, Native::BridgeSide::Right) })
            {
               CComPtr<IPoint2d> edge;
               Assert::AreEqual(S_OK, tool->DeckEdgePoint(com, X, direction, side, &edge));
               AreSame(edge, native.GetDeckEdgePoint(nativeSide, X, COGO::Direction(2.0)), L"edge", 0, X);
               CComPtr<IStation> station;
               Float64 offset;
               Assert::AreEqual(S_OK, tool->DeckOffset(com, X, direction, side, &station, &offset));
               const auto nativeOffset = native.GetDeckEdgeOffset(nativeSide, X, COGO::Direction(2.0));
               Float64 value;
               station->get_Value(&value);
               AreSame(value, nativeOffset.Station.GetValue(), L"edge station", 0, X);
               AreSame(offset, nativeOffset.Offset, L"edge offset", 0, X);
            }
         }
      }

      static constexpr Float64 DeckE = 1.5;
      static constexpr Float64 Haunch = 0.3;
      static constexpr Float64 Fillet = 0.1;
      static constexpr Float64 Grade = 0.03;
      struct Lane { Float64 Width; Float64 Slope; };
      inline static const std::vector<Lane> Lanes{ { 50.0, 0.02 }, { 6.5, -0.05 }, { 50.0, -0.03 } };

      // The roadway with two ridge lines, the deck material, its overhangs, the haunches, an overlay, and a barrier on the left
      void AddDetails(IGenericBridge* bridge, DeckOverhangTaper taper, Float64 overlay) const
      {
         CComPtr<IBridgeGeometry> geometry;
         bridge->get_BridgeGeometry(&geometry);
         CComPtr<IAlignment> alignment;
         bridge->get_Alignment(&alignment);
         CComPtr<IProfile> profile;
         alignment->GetProfile(0, &profile);
         CComPtr<IProfileSegment> grade;
         grade.CoCreateInstance(CLSID_ProfileSegment);
         CComPtr<IProfilePoint> start, end;
         start.CoCreateInstance(CLSID_ProfilePoint);
         end.CoCreateInstance(CLSID_ProfilePoint);
         start->put_Station(CComVariant(0.0));
         start->put_Elevation(100.0);
         end->put_Station(CComVariant(100.0));
         end->put_Elevation(100.0 + 100.0 * Grade);
         grade->Move(start, end);
         CComQIPtr<IProfileElement> element(grade);
         Assert::AreEqual(S_OK, profile->AddProfileElement(element));
         CComPtr<ISurface> surface;
         surface.CoCreateInstance(CLSID_Surface);
         surface->put_SurfaceTemplateSegmentCount((IndexType)Lanes.size());
         surface->put_AlignmentPoint(1);
         surface->put_ProfileGradePoint(1);
         Assert::AreEqual(S_OK, profile->AddSurface(0, surface));
         for (const Float64 station : { -100.0, 200.0 })
         {
            CComPtr<ISurfaceTemplate> roadway;
            surface->CreateSurfaceTemplate(CComVariant(station), &roadway);
            for (IndexType i = 0; i < Lanes.size(); i++) roadway->UpdateSegmentParameters(i, Lanes[i].Width, Lanes[i].Slope, tsHorizontal);
         }
         geometry->put_ProfileID(0);
         geometry->put_SurfaceID(0);

         CComPtr<IBridgeDeck> deck;
         bridge->get_Deck(&deck);
         deck->put_Composite(VARIANT_TRUE);
         CComPtr<IMaterial> material;
         material.CoCreateInstance(CLSID_Material);
         for (StageIndexType i = 0; i < 2; i++)
         {
            material->put_E(i, i * DeckE);
            material->put_Density(i, i * 1.0);
         }
         CComQIPtr<ICastSlab> slab(deck);
         slab->put_OverhangDepth(qcbLeft, 0.5);
         slab->put_OverhangDepth(qcbRight, 0.6);
         slab->put_OverhangTaper(qcbLeft, taper);
         slab->put_OverhangTaper(qcbRight, taper);
         CComPtr<ICastingRegions> regions;
         slab->get_CastingRegions(&regions);
         regions->put_Boundary(crbParallelToPier);
         CComPtr<ICastingRegion> region;
         regions->CreateRegion(0, 0, 1, 0, material, &region);

         for (IDType id = 0; id < 3; id++)
         {
            CComPtr<ISuperstructureMember> member;
            bridge->get_SuperstructureMember(id, &member);
            CComPtr<ISuperstructureMemberSegment> segment;
            member->get_Segment(0, &segment);
            CComPtr<ISimpleHaunchDepthFunction> function;
            function.CoCreateInstance(CLSID_SimpleHaunchDepthFunction);
            CComPtr<IDblArray> depths;
            depths.CoCreateInstance(CLSID_DblArray);
            depths->Add(Haunch);
            Assert::AreEqual(S_OK, function->Initialize(0.0, 200.0, depths));
            segment->SetHaunchDepthFunction(function);
            segment->put_Fillet(Fillet);
            segment->put_FilletShape(flsAngled);
         }
         bridge->put_WearingSurfaceDepth(overlay);
         bridge->put_WearingSurfaceStage(1);
      }

      void AddDetails(Native::Bridge& bridge, Native::CastDeck::Overhang::Taper taper, Float64 overlay) const
      {
         auto alignment = std::const_pointer_cast<COGO::Alignment>(bridge.GetGeometry().GetBridgeAlignment());
         auto profile = COGO::Profile::Create();
         alignment->AddProfile(0, profile);
         profile->AddProfileElement(COGO::ProfileSegment::Create(COGO::ProfilePoint(0.0, 100.0), COGO::ProfilePoint(100.0, 100.0 + 100.0 * Grade)));
         auto surface = COGO::Surface::Create();
         profile->AddSurface(0, surface);
         surface->SetSurfaceTemplateSegmentCount((IndexType)Lanes.size());
         surface->SetAlignmentPoint(1);
         surface->SetProfileGradePoint(1);
         for (const Float64 station : { -100.0, 200.0 })
         {
            auto roadway = surface->CreateSurfaceTemplate(station);
            for (IndexType i = 0; i < Lanes.size(); i++) roadway->UpdateSegmentParameters(i, Lanes[i].Width, Lanes[i].Slope, COGO::SurfaceTemplateSegment::SlopeType::Horizontal);
         }

         auto material = std::make_shared<Native::StagedMaterial>();
         for (StageIndexType i = 0; i < 2; i++)
         {
            material->SetE(i, i * DeckE);
            material->SetDensity(i, i * 1.0);
         }
         auto deck = std::make_shared<Native::CastSlab>(9. / 12);
         deck->SetOverhang(Native::BridgeSide::Left, { 0.5, taper });
         deck->SetOverhang(Native::BridgeSide::Right, { 0.6, taper });
         deck->SetCastingRegions(Native::CastingRegionBoundary::ParallelToPiers, { { 0, 0.0, 1, 0.0, material } });
         bridge.SetDeck(deck);
         for (IDType id = 0; id < 3; id++)
         {
            auto& segment = bridge.GetMember(id).GetSegment(0);
            segment.SetHaunchDepthFunction(std::make_shared<Native::SimpleHaunchDepthFunction>(0.0, 200.0, std::vector<Float64>{ Haunch }));
            segment.SetFillet(Fillet, Native::FilletShape::Tapered);
         }
         bridge.SetWearingSurface({ overlay, 1.0, 1 });
      }

      static void AreSame(ISection* com, const WBFL::Geometry::Section& native, const wchar_t* what, IDType id, Float64 X)
      {
         CComPtr<IElasticProperties> properties;
         com->get_ElasticProperties(&properties);
         const auto expected = native.GetElasticProperties();
         Float64 value;
         properties->get_EA(&value);
         AreSame(value, expected.GetEA(), std::format(L"{} EA", what).c_str(), id, X);
         properties->get_EIxx(&value);
         AreSame(value, expected.GetEIxx(), std::format(L"{} EIxx", what).c_str(), id, X);
         properties->get_EIyy(&value);
         AreSame(value, expected.GetEIyy(), std::format(L"{} EIyy", what).c_str(), id, X);
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         AreSame(centroid, expected.GetCentroid(), std::format(L"{} centroid", what).c_str(), id, X);
      }

      static void AreSame(IShape* com, const WBFL::Geometry::Shape& native, const wchar_t* what, IDType id, Float64 X)
      {
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         Float64 value;
         properties->get_Area(&value);
         AreSame(value, native.GetProperties().GetArea(), std::format(L"{} area", what).c_str(), id, X);
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         AreSame(centroid, native.GetProperties().GetCentroid(), std::format(L"{} centroid", what).c_str(), id, X);
         com->get_Perimeter(&value);
         AreSame(value, native.GetPerimeter(), std::format(L"{} perimeter", what).c_str(), id, X);
      }

      TEST_METHOD(Sections)
      {
         using namespace WBFL::GenericBridgeTools;
         for (const bool isUGirder : { false, true })
         {
            m_IsUGirder = isUGirder;
            const auto com = CreateCOM();
            AddDetails(com, dotNone, 0.2);
            const auto bridge = CreateNative();
            AddDetails(*bridge, Native::CastDeck::Overhang::Taper::None, 0.2);
            CComPtr<ISectionCutTool> tool;
            tool.CoCreateInstance(CLSID_SectionCutTool);
            const GirderSectionModel model(*bridge);
            for (IDType id = 0; id < 3; id++)
            {
               const Float64 X = 40.0;
               for (const auto& [system, coordinates] : { std::pair(cstGirder, SectionCoordinates::Girder), std::pair(cstBridge, SectionCoordinates::Bridge) })
               {
                  for (StageIndexType stageIdx = 0; stageIdx < 2; stageIdx++)
                  {
                     for (const auto& [comMethod, method] : { std::pair(hdmHaunchIsZero, HaunchMethod::None), std::pair(hdmHaunchEqualsFillet, HaunchMethod::Fillet), std::pair(hdmDetailedDescription, HaunchMethod::Detailed) })
                     {
                        const GirderSectionModel::Cut cut{ id, { 0, X }, Native::SectionBias::Left, coordinates };
                        IndexType beamIdx, slabIdx;
                        CComPtr<ISection> section;
                        Assert::AreEqual(S_OK, tool->CreateGirderSectionBySegment(com, id, 0, X, sbLeft, system, stageIdx, spmGross, comMethod, FALSE, &beamIdx, &slabIdx, &section));
                        const auto native = model.CreateCompositeSection(cut, stageIdx, SectionProperties::Gross, { method });
                        AreSame(section, native.Section, L"composite", id, X);
                        Assert::AreEqual(slabIdx != INVALID_INDEX, native.SlabIndex.has_value());
                     }
                  }
               }
            }

            for (const Float64 Xb : { 40.0, 60.0 })
            {
               CComPtr<ISection> section;
               Assert::AreEqual(S_OK, tool->CreateBridgeSection(com, Xb, sbLeft, 1, bscNone, &section));
               AreSame(section, BridgeSectionModel(*bridge).CreateSection(Xb, Native::SectionBias::Left, 1, BridgeSectionModel::Railings::None), L"bridge", 0, Xb);
            }
         }
      }

      // The bottom of the slab without haunches is below the top of the slab at the edges of the lanes, and there are as many points in every cut,
      // whether it is normal to the alignment or not
      TEST_METHOD(SlabWithoutHaunchesHasTheRidgePoints)
      {
         const auto com = CreateCOM();
         AddDetails(com, dotNone, 0.0);
         CComPtr<ISectionCutTool> tool;
         tool.CoCreateInstance(CLSID_SectionCutTool);
         for (const bool isNormal : { true, false })
         {
            CComPtr<IDirection> direction;
            if (!isNormal)
            {
               direction.CoCreateInstance(CLSID_Direction);
               direction->put_Value(1.9);
            }
            CComPtr<IShape> slab;
            Assert::AreEqual(S_OK, tool->CreateSlabShape(com, 40.0, direction, VARIANT_FALSE, &slab));
            CComPtr<IPoint2dCollection> points;
            slab->get_PolyPoints(&points);
            IndexType nPoints;
            points->get_Count(&nPoints);
            Assert::AreEqual((IndexType)8, nPoints); // two at each edge and two at each ridge line
            auto get_point = [&](IndexType idx)
            {
               CComPtr<IPoint2d> point;
               points->get_Item(idx, &point);
               Float64 x, y;
               point->Location(&x, &y);
               return WBFL::Geometry::Point2d(x, y);
            };
            // right to left on the top, and left to right at the bottom
            for (const auto& [top, bottom] : { std::pair<IndexType, IndexType>(2, 7), std::pair<IndexType, IndexType>(3, 6) })
            {
               Assert::AreEqual(get_point(top).X(), get_point(bottom).X(), 1.0e-6);
               Assert::AreEqual(get_point(top).Y() - 0.75, get_point(bottom).Y(), 1.0e-6);
            }
         }
      }

      // In a skewed cut, COM doesn't widen the fillets, and it takes some elevations beside the cut instead of on it
      static void AreAboutSame(IShape* com, const WBFL::Geometry::Shape& native, const wchar_t* what, Float64 X, Float64 tolerance)
      {
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         Float64 area, perimeter;
         properties->get_Area(&area);
         com->get_Perimeter(&perimeter);
         Assert::AreEqual(1.0, native.GetProperties().GetArea() / area, tolerance, std::format(L"{} area at {}", what, X).c_str());
         Assert::AreEqual(1.0, native.GetPerimeter() / perimeter, tolerance, std::format(L"{} perimeter at {}", what, X).c_str());
         CComPtr<IRect2d> box;
         com->get_BoundingBox(&box);
         Float64 left, right;
         box->get_Left(&left);
         box->get_Right(&right);
         AreSame(left, native.GetBoundingBox().Left(), what, 0, X);
         AreSame(right, native.GetBoundingBox().Right(), what, 0, X);
      }

      TEST_METHOD(DeckShapes)
      {
         using WBFL::GenericBridgeTools::DeckShapeModel;
         using Taper = Native::CastDeck::Overhang::Taper;
         for (const bool isUGirder : { false, true })
         {
            m_IsUGirder = isUGirder;
            for (const auto& [comTaper, taper] : { std::pair(dotNone, Taper::None), std::pair(dotTopTopFlange, Taper::TopOfTopFlange), std::pair(dotBottomTopFlange, Taper::BottomOfTopFlange) })
            {
               const auto com = CreateCOM();
               AddDetails(com, comTaper, 0.2);
               const auto bridge = CreateNative();
               AddDetails(*bridge, taper, 0.2);
               CComPtr<ISectionCutTool> tool;
               tool.CoCreateInstance(CLSID_SectionCutTool);
               const DeckShapeModel model(*bridge);
               for (const Float64 station : { 40.0, 60.0 })
               {
                  for (const std::optional<Float64> direction : { std::optional<Float64>(), std::optional<Float64>(1.9), std::optional<Float64>(1.2) })
                  {
                     CComPtr<IDirection> comDirection;
                     DeckShapeModel::OptionalDirection nativeDirection;
                     if (direction)
                     {
                        comDirection.CoCreateInstance(CLSID_Direction);
                        comDirection->put_Value(*direction);
                        nativeDirection = COGO::Direction(*direction);
                     }
                     const auto what = std::format(L"{} taper {} direction {}", isUGirder ? L"U" : L"I", (int)taper, direction.value_or(0.0));
                     using Bottom = DeckShapeModel::Bottom;
                     CComPtr<IShape> haunches, overhangs;
                     Assert::AreEqual(S_OK, tool->CreateSlabShape(com, station, comDirection, VARIANT_TRUE, &haunches));
                     Assert::AreEqual(S_OK, tool->CreateSlabShapeWithoutHaunches(com, station, comDirection, &overhangs));
                     const auto nativeHaunches = model.CreateSlabShape(station, nativeDirection, Bottom::Haunches);
                     const auto nativeOverhangs = model.CreateSlabShape(station, nativeDirection, Bottom::Overhangs);
                     const Float64 tolerance = direction ? 0.02 : 1.0e-5; // two of the girders aren't quite parallel to the alignment
                     AreAboutSame(haunches, *nativeHaunches, (what + L" haunches").c_str(), station, (std::max)(tolerance, isUGirder || taper == Taper::BottomOfTopFlange ? 0.005 : 0.0)); // COM leaves out the crown between girders, and with this taper the fillets of interior girders
                     AreAboutSame(overhangs, *nativeOverhangs, (what + L" overhangs").c_str(), station, (std::max)(tolerance, taper == Taper::BottomOfTopFlange ? 5.0e-4 : 0.0)); // COM moves the bottom of the flange the wrong way at the left overhang
                  }
               }
               for (IDType id = 0; id < 3; id++)
               {
                  for (MatingSurfaceIndexType surfaceIdx = 0; surfaceIdx < (isUGirder ? 2u : 1u); surfaceIdx++)
                  {
                     CComPtr<IShape> haunch;
                     Assert::AreEqual(S_OK, tool->CreateHaunchShape(com, id, 0, 40.0, surfaceIdx, &haunch));
                     AreSame(haunch, *model.CreateHaunchShape(id, { 0, 40.0 }, surfaceIdx), L"haunch", id, 40.0);
                  }
               }
            }
         }
      }

      TEST_METHOD(EffectiveFlangeWidths)
      {
         for (const bool isUGirder : { false, true })
         {
            m_IsUGirder = isUGirder;
            const auto com = CreateCOM();
            const auto bridge = CreateNative();
            CComPtr<IEffectiveFlangeWidthTool> tool;
            tool.CoCreateInstance(CLSID_EffectiveFlangeWidthTool);
            for (IDType id = 0; id < 3; id++)
            {
               for (const Float64 X : { 5.0, 33.0, 80.0 })
               {
                  CComPtr<IEffectiveFlangeWidthDetails> details;
                  Assert::AreEqual(S_OK, tool->EffectiveFlangeWidthBySegmentEx(com, id, 0, X, &details));
                  const WBFL::GenericBridgeTools::EffectiveFlangeWidth native(*bridge, id, { 0, X });
                  FlangeIndexType nFlanges;
                  details->get_FlangeCount(&nFlanges);
                  Assert::AreEqual((size_t)nFlanges, native.GetFlanges().size());
                  for (FlangeIndexType i = 0; i < nFlanges; i++)
                  {
                     Float64 web, flange, left, right;
                     details->GetFlangeParameters(i, &web, &flange, &left, &right);
                     AreSame(web, native.GetFlanges()[i].WebThickness, L"web", id, X);
                     AreSame(flange, native.GetFlanges()[i].Width, L"flange", id, X);
                     AreSame(left, native.GetFlanges()[i].SlabWidth.Left, L"left slab", id, X);
                     AreSame(right, native.GetFlanges()[i].SlabWidth.Right, L"right slab", id, X);
                  }
                  Float64 width;
                  details->EffectiveFlangeWidth(&width);
                  AreSame(width, native.GetWidth(), L"width", id, X);
               }
            }
         }
      }

      TEST_METHOD(GirdersFromPierToPier)
      {
         Compare(true);
      }

      // COM measures the location of a spacing from the pier instead of the start of the girder
      TEST_METHOD(GirdersThatStartPastThePier)
      {
         m_BearingOffset = 2.5;
         Compare(false);

         const auto com = CreateCOM();
         const auto bridge = CreateNative();
         CComPtr<IBridgeGeometryTool> tool;
         tool.CoCreateInstance(CLSID_BridgeGeometryTool);
         const auto girderLine = bridge->GetGirderLine(1, 0);
         const Float64 start = girderLine->GetPierPoint(COGO::EndType::Start).Distance(girderLine->GetEndPoint(COGO::EndType::Start));
         Assert::IsTrue(2.0 < start);
         Float64 comAtLocation, comPastPier;
         tool->GirderSpacingBySegment(com, 1, 0, 40.0, 0, &comAtLocation);
         tool->GirderSpacingBySegment(com, 1, 0, 40.0 + start, 0, &comPastPier);
         const Float64 native = *BridgePlanGeometry(*bridge).GetGirderSpacing(1, { 0, 40.0 }, 0);
         Assert::AreEqual(comPastPier, native, 1.0e-6);
         Assert::AreNotEqual(comAtLocation, native, 0.01);
      }
   };
}
