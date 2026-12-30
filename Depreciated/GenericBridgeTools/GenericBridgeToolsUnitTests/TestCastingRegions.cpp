///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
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
#include <format>
#include <CoordGeom/AlignmentOffsetLayoutLineFactory.h>
#include <CoordGeom/PathSegment.h>
#include <CoordGeom/SingleGirderLineFactory.h>
#include <CoordGeom/SinglePierLineFactory.h>

namespace Native = WBFL::GenericBridge;
namespace COGO = WBFL::COGO;

namespace GenericBridgeToolsUnitTests
{
   TEST_CLASS(TestCastingRegions)
   {
   public:
      TEST_METHOD(TestFindRegionExParallelToPiers);
   };

// The bridge of the test in the native library
static std::unique_ptr<Native::Bridge> CreateNativeBridge(Native::CastingRegionBoundary boundary)
{
   auto alignment = COGO::Alignment::Create();
   alignment->AddPathElement(COGO::PathSegment::Create(0, 0, 100, 0));
   auto geometry = COGO::BridgeFramingGeometry::Create(0, alignment);
   PierIDType pierID = 0;
   for (const auto& [station, direction] : { std::pair(0.0, _T("N 45 W")), std::pair(100.0, _T("N 45 W")), std::pair(150.0, _T("NORMAL")) })
   {
      auto factory = std::make_shared<COGO::SinglePierLineFactory>();
      factory->SetPierLineID(pierID++);
      factory->SetAlignmentID(0);
      factory->SetStation(COGO::Station(station));
      factory->SetDirection(direction);
      factory->SetLength(200);
      factory->SetOffset(100);
      geometry->AddPierLineFactory(factory);
   }
   auto layout = std::make_shared<COGO::AlignmentOffsetLayoutLineFactory>();
   layout->SetLayoutLineParameters(0, 900, 1, 1, -40.0, 0.0);
   geometry->AddLayoutLineFactory(layout);
   for (IDType spanIdx = 0; spanIdx < 2; spanIdx++)
   {
      auto factory = std::make_shared<COGO::SingleGirderLineFactory>();
      factory->SetGirderLineID(100 + spanIdx);
      factory->SetLayoutLineID(900);
      factory->SetPierID(COGO::EndType::Start, spanIdx);
      factory->SetPierID(COGO::EndType::End, spanIdx + 1);
      geometry->AddGirderLineFactory(factory);
   }

   auto bridge = std::make_unique<Native::Bridge>(geometry);
   auto material = std::make_shared<Native::StagedMaterial>();
   material->SetE(0, 1.0);
   material->SetDensity(0, 1.0);
   WBFL::Geometry::PrecastBeam beam;
   beam.SetW1(1); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(1);
   beam.SetD1(1); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(1);
   beam.SetHeight(4); beam.SetT1(1); beam.SetT2(1); beam.SetC1(0);
   for (GirderIDType id : { 100, 101 })
   {
      auto member = std::make_unique<Native::SuperstructureMember>(id);
      member->AddSegment(std::make_unique<Native::PrismaticSegment>(Native::SegmentLayout{ 90.0, 0.0, 0.0 }, Native::FlangedGirderSection(beam), material));
      bridge->AddMember(std::move(member), { id });
   }
   auto deck = std::make_shared<Native::CastSlab>(0.7);
   deck->SetCastingRegions(boundary, { { 0, 0.0, 1, -5.0, material }, { 1, -5.0, 1, 5.0, material }, { 1, 5.0, 2, 0.0, material } });
   bridge->SetDeck(deck);
   return bridge;
}

void TestCastingRegions::TestFindRegionExParallelToPiers()
{
   // Regression test for ICastingRegions::FindRegionEx when the region boundaries are parallel to the piers and
   // adjacent piers have different skews. FindRegionEx used to project the point onto the alignment along a line
   // parallel to the closest pier and look up the distance along the alignment. On a girder far from the alignment
   // that projection can put the point in the wrong region or past the end of the bridge (no region found, E_FAIL).
   //
   // The alignment runs east along the X axis (station = X). Piers:
   //    Pier 0, Sta 0,   N 45 W
   //    Pier 1, Sta 100, N 45 W
   //    Pier 2, Sta 150, NORMAL
   // Casting regions:
   //    Region 0 - Span:  Pier 0         to Pier 1 - 5 ft
   //    Region 1 - Pier:  Pier 1 - 5 ft  to Pier 1 + 5 ft
   //    Region 2 - Span:  Pier 1 + 5 ft  to Pier 2
   // A girder runs parallel to the alignment, 40 ft left of it (Y = 40). On this girder line the N 45 W
   // region boundaries are 40 ft back of where they cross the alignment:
   //    Region 0/1 boundary at X = 55, Region 1/2 boundary at X = 65
   CComPtr<IGenericBridge> bridge;
   CreateBasicBridge(&bridge);

   CComPtr<IBridgeGeometry> geometry;
   bridge->get_BridgeGeometry(&geometry);

   const Float64 girderOffset = 40.0; // left of alignment
   std::vector<std::pair<Float64, CComBSTR>> piers{ {0.0,CComBSTR("N 45 W")}, {100.0,CComBSTR("N 45 W")}, {150.0,CComBSTR("NORMAL")} };
   PierIDType pierID = 0;
   for (const auto& [station, orientation] : piers)
   {
      CComPtr<ISinglePierLineFactory> pier_line_factory;
      pier_line_factory.CoCreateInstance(CLSID_SinglePierLineFactory);
      pier_line_factory->put_PierLineID(pierID++);
      pier_line_factory->put_AlignmentID(0);
      pier_line_factory->put_Station(CComVariant(station));
      pier_line_factory->put_Direction(orientation);
      pier_line_factory->put_Length(200);
      pier_line_factory->put_Offset(100);
      geometry->AddPierLineFactory(pier_line_factory);
   }

   // layout line for the girder
   const IDType girderLayoutLineID = 900;
   CComPtr<IAlignmentOffsetLayoutLineFactory> girderLayoutLineFactory;
   girderLayoutLineFactory.CoCreateInstance(CLSID_AlignmentOffsetLayoutLineFactory);
   girderLayoutLineFactory->put_LayoutLineID(girderLayoutLineID);
   girderLayoutLineFactory->put_LayoutLineIDIncrement(1);
   girderLayoutLineFactory->put_LayoutLineCount(1);
   girderLayoutLineFactory->put_Offset(-girderOffset); // - is left of alignment
   girderLayoutLineFactory->put_OffsetIncrement(0);
   girderLayoutLineFactory->put_AlignmentID(0);
   geometry->AddLayoutLineFactory(girderLayoutLineFactory);

   // one girder line, and one superstructure member, in each span
   const GirderIDType ssmbrID[2] = { 100, 101 };
   for (SpanIndexType spanIdx = 0; spanIdx < 2; spanIdx++)
   {
      CComPtr<ISingleGirderLineFactory> girderLineFactory;
      girderLineFactory.CoCreateInstance(CLSID_SingleGirderLineFactory);
      girderLineFactory->put_GirderLineID(ssmbrID[spanIdx]);
      girderLineFactory->put_LayoutLineID(girderLayoutLineID);
      girderLineFactory->put_Type(glChord);
      girderLineFactory->put_StartPierID((PierIDType)spanIdx);
      girderLineFactory->put_EndPierID((PierIDType)(spanIdx + 1));
      geometry->AddGirderLineFactory(girderLineFactory);
   }

   for (SpanIndexType spanIdx = 0; spanIdx < 2; spanIdx++)
   {
      CComPtr<ISuperstructureMember> ssmbr;
      Assert::AreEqual(S_OK, bridge->CreateSuperstructureMember(ssmbrID[spanIdx], INVALID_ID, INVALID_ID, &ssmbr));

      CComPtr<IPrismaticSuperstructureMemberSegment> segment;
      segment.CoCreateInstance(CLSID_PrismaticSuperstructureMemberSegment);

      CComPtr<IGirderLine> girderLine;
      geometry->FindGirderLine(ssmbrID[spanIdx], &girderLine);
      Assert::IsTrue(girderLine != nullptr);
      segment->putref_GirderLine(girderLine);
      Assert::AreEqual(S_OK, ssmbr->AddSegment(segment));
   }

   // deck, edges 45 ft left and right of the alignment, ends at Pier 0 and Pier 2
   CComPtr<IBridgeDeck> deck;
   CreateDeck(CIP_DECK, 80.0, 5.0, geometry, 0, 0, 2, &deck);
   bridge->putref_Deck(deck);

   CComQIPtr<ICastSlab> slab(deck);
   CComPtr<ICastingRegions> castingRegions;
   slab->get_CastingRegions(&castingRegions);
   castingRegions->put_Boundary(crbParallelToPier);
   CComPtr<IMaterial> material;
   material.CoCreateInstance(CLSID_Material);
   CComPtr<ICastingRegion> region;
   Assert::AreEqual(S_OK, castingRegions->CreateRegion(0, 0.0, 1, -5.0, material, &region)); region.Release();
   Assert::AreEqual(S_OK, castingRegions->CreateRegion(1, -5.0, 1, 5.0, material, &region)); region.Release();
   Assert::AreEqual(S_OK, castingRegions->CreateRegion(1, 5.0, 2, 0.0, material, &region)); region.Release();

   // Finds the region for the point on the girder at X, in the given span
   auto find_region = [&](SpanIndexType spanIdx, Float64 X, SectionBias bias)
   {
      CComPtr<IGirderLine> girderLine;
      geometry->FindGirderLine(ssmbrID[spanIdx], &girderLine);
      CComPtr<IPoint2d> pntStart;
      girderLine->get_EndPoint(etStart, &pntStart);
      Float64 xStart, yStart;
      pntStart->Location(&xStart, &yStart);
      Assert::AreEqual(girderOffset, yStart, TOLERANCE); // girder is parallel to the alignment, so Xs is measured along X

      IndexType regionIdx = INVALID_INDEX;
      CComPtr<ICastingRegion> region;
      HRESULT hr = castingRegions->FindRegionEx(ssmbrID[spanIdx], 0, X - xStart, bias, &regionIdx, &region);
      return SUCCEEDED(hr) ? regionIdx : INVALID_INDEX;
   };

   // The native library finds the same regions, for both directions of the lines between them
   for (const auto& [com_boundary, boundary] : { std::pair(crbParallelToPier, Native::CastingRegionBoundary::ParallelToPiers), std::pair(crbNormalToAlignment, Native::CastingRegionBoundary::NormalToAlignment) })
   {
      castingRegions->put_Boundary(com_boundary);
      const auto native = CreateNativeBridge(boundary);
      for (SpanIndexType spanIdx = 0; spanIdx < 2; spanIdx++)
      {
         const Float64 start = native->LocatePoint(ssmbrID[spanIdx], 0, 0.0).X();
         for (Float64 X = -60.0; X <= 175.0; X += 2.5)
         {
            for (const auto& [com_bias, bias] : { std::pair(sbLeft, Native::SectionBias::Left), std::pair(sbRight, Native::SectionBias::Right) })
            {
               const auto expected = find_region(spanIdx, X, com_bias);
               const auto actual = native->FindCastingRegion(ssmbrID[spanIdx], 0, X - start, bias).value_or(INVALID_INDEX);
               Assert::IsTrue(expected == actual, std::format(L"span {} X {} COM {} native {}", spanIdx, X, expected, actual).c_str());
            }
         }
      }
   }
   castingRegions->put_Boundary(crbParallelToPier);

   // Span 0 girder
   Assert::IsTrue(find_region(0, 40.0, sbLeft) == 0);
   Assert::IsTrue(find_region(0, 40.0, sbRight) == 0);
   Assert::IsTrue(find_region(0, 55.0, sbLeft) == 0);  // on the Region 0/1 boundary
   Assert::IsTrue(find_region(0, 55.0, sbRight) == 1);
   Assert::IsTrue(find_region(0, 58.0, sbLeft) == 1);
   Assert::IsTrue(find_region(0, -45.0, sbLeft) == 0); // back of Pier 0 (X = -40 on this girder), start of first region is not bounded

   // Span 1 girder
   Assert::IsTrue(find_region(1, 62.0, sbRight) == 1);
   Assert::IsTrue(find_region(1, 65.0, sbLeft) == 1);  // on the Region 1/2 boundary
   Assert::IsTrue(find_region(1, 65.0, sbRight) == 2);

   // This is the case that failed. Pier 1 (20 ft away) is closer than Pier 2 (30 ft away). Projecting the point onto the
   // alignment parallel to Pier 1 gives X = 160, past the end of the bridge, so no region was found.
   Assert::IsTrue(find_region(1, 120.0, sbLeft) == 2);
   Assert::IsTrue(find_region(1, 120.0, sbRight) == 2);

   Assert::IsTrue(find_region(1, 150.0, sbRight) == 2); // at Pier 2, the end of the last region
   Assert::IsTrue(find_region(1, 155.0, sbRight) == 2); // ahead of Pier 2, end of last region is not bounded
}
}
