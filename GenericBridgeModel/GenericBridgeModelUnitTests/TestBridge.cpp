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
#include <CoordGeom/AlignmentOffsetLayoutLineFactory.h>
#include <CoordGeom/PathSegment.h>
#include <set>
#include <CoordGeom/SingleGirderLineFactory.h>
#include <CoordGeom/SinglePierLineFactory.h>

using namespace WBFL::GenericBridge;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
namespace COGO = WBFL::COGO;

namespace GenericBridgeModelUnitTests
{
   // The alignment is along X, with the station equal to X. Pier 0 is at station 0 and pier 1 at 100, both N 45 W. Pier 2 is at 150, normal.
   // Girders 100 (span 0) and 101 (span 1) are 40 to the left of the alignment.
   TEST_CLASS(TestBridge)
   {
      static std::shared_ptr<COGO::BridgeFramingGeometry> CreateGeometry()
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
         return geometry;
      }

      static std::shared_ptr<const Material> Concrete()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         return material;
      }

      static std::unique_ptr<SuperstructureMember> CreateMember(GirderIDType id)
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(1); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(1);
         beam.SetD1(1); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(1);
         beam.SetHeight(4); beam.SetT1(1); beam.SetT2(1); beam.SetC1(0);
         auto member = std::make_unique<SuperstructureMember>(id);
         member->AddSegment(std::make_unique<PrismaticSegment>(SegmentLayout{ 90.0, 0.0, 0.0 }, FlangedGirderSection(beam), Concrete()));
         return member;
      }

      // Span 0, over pier 1 from 5 before it to 5 after it, span 1
      static std::shared_ptr<CastSlab> CreateDeck(CastingRegionBoundary boundary)
      {
         auto deck = std::make_shared<CastSlab>(0.7);
         deck->SetCastingRegions(boundary, { { 0, 0.0, 1, -5.0, Concrete() }, { 1, -5.0, 1, 5.0, Concrete() }, { 1, 5.0, 2, 0.0, Concrete() } });
         return deck;
      }

      static std::unique_ptr<Bridge> CreateBridge(CastingRegionBoundary boundary = CastingRegionBoundary::ParallelToPiers)
      {
         auto bridge = std::make_unique<Bridge>(CreateGeometry());
         bridge->AddMember(CreateMember(100), { 100 });
         bridge->AddMember(CreateMember(101), { 101 });
         bridge->SetDeck(CreateDeck(boundary));
         return bridge;
      }

      // The region on a girder at X
      static IndexType FindRegion(const Bridge& bridge, GirderIDType memberID, Float64 X, SectionBias bias)
      {
         const Float64 start = bridge.LocatePoint(memberID, 0, 0.0).X();
         return bridge.FindCastingRegion(memberID, 0, X - start, bias).value_or(INVALID_INDEX);
      }

      TEST_METHOD(Lengths)
      {
         const auto bridge = CreateBridge();
         Assert::IsTrue(3 == bridge->GetPierCount());
         Assert::AreEqual(150.0, bridge->GetLength(), 1.0e-9);
         Assert::AreEqual(50.0, bridge->GetSpanLength(1), 1.0e-9);
         Assert::AreEqual(100.0, bridge->FindPierLocation(1), 1.0e-9);
      }

      TEST_METHOD(PointsOnTheGirder)
      {
         const auto point = CreateBridge()->LocatePoint(100, 0, 30.0); // the girder starts where pier 0 is at Y = 40
         Assert::AreEqual(-10.0, point.X(), 1.0e-6);
         Assert::AreEqual(40.0, point.Y(), 1.0e-6);
      }

      // On the girders, the lines between the regions are 40 back of where they cross the alignment, at X = 55 and 65
      TEST_METHOD(RegionsParallelToThePiers)
      {
         const auto bridge = CreateBridge();
         for (const auto bias : { SectionBias::Left, SectionBias::Right })
         {
            Assert::IsTrue(0 == FindRegion(*bridge, 100, -45.0, bias)); // before the bridge
            Assert::IsTrue(0 == FindRegion(*bridge, 100, 40.0, bias));
            Assert::IsTrue(1 == FindRegion(*bridge, 100, 58.0, bias));
            Assert::IsTrue(2 == FindRegion(*bridge, 101, 120.0, bias));
            Assert::IsTrue(2 == FindRegion(*bridge, 101, 155.0, bias)); // after the bridge
         }
         Assert::IsTrue(0 == FindRegion(*bridge, 100, 55.0, SectionBias::Left));
         Assert::IsTrue(1 == FindRegion(*bridge, 100, 55.0, SectionBias::Right));
         Assert::IsTrue(1 == FindRegion(*bridge, 101, 65.0, SectionBias::Left));
         Assert::IsTrue(2 == FindRegion(*bridge, 101, 65.0, SectionBias::Right));
      }

      TEST_METHOD(RegionsNormalToTheAlignment)
      {
         const auto bridge = CreateBridge(CastingRegionBoundary::NormalToAlignment);
         Assert::IsTrue(0 == FindRegion(*bridge, 100, 60.0, SectionBias::Left));
         Assert::IsTrue(1 == FindRegion(*bridge, 101, 98.0, SectionBias::Left));
         Assert::IsTrue(2 == FindRegion(*bridge, 101, 110.0, SectionBias::Left));
         Assert::IsTrue(0 == FindRegion(*bridge, 100, -38.0, SectionBias::Left)); // moved to the alignment along pier 0, X = 2
         Assert::IsTrue(INVALID_INDEX == FindRegion(*bridge, 100, -42.0, SectionBias::Left)); // X = -2
      }

      TEST_METHOD(RegionsAlongTheAlignment)
      {
         const auto bridge = CreateBridge();
         Assert::AreEqual(95.0, bridge->GetCastingRegionRange(1).Start, 1.0e-9);
         Assert::AreEqual(105.0, bridge->GetCastingRegionRange(1).End, 1.0e-9);
         Assert::IsTrue(0 == *bridge->FindCastingRegion(95.0, SectionBias::Left));
         Assert::IsTrue(1 == *bridge->FindCastingRegion(95.0, SectionBias::Right));
         Assert::IsTrue(2 == *bridge->FindCastingRegion(150.0, SectionBias::Right));
         Assert::IsFalse(bridge->FindCastingRegion(151.0, SectionBias::Left).has_value());
      }

      TEST_METHOD(OneRegionIsEverywhere)
      {
         auto bridge = CreateBridge();
         auto deck = std::make_shared<PrecastSlab>(0.3, 0.4);
         deck->SetCastingRegions(CastingRegionBoundary::ParallelToPiers, { { 0, 0.0, 2, 0.0, Concrete() } });
         bridge->SetDeck(deck);
         Assert::IsTrue(0 == *bridge->FindCastingRegion(151.0, SectionBias::Left));
         Assert::IsTrue(0 == FindRegion(*bridge, 101, 200.0, SectionBias::Left));
      }

      static DeckRebar OverPier(PierIDType pierID)
      {
         using MyRebar = WBFL::Materials::Rebar;
         const MyRebar bar(_T("#5"), MyRebar::Grade60, MyRebar::Type::A706, MyRebar::Size::bs5);
         return DeckRebar({ { std::make_shared<Rebar>(bar, 1), 0.5, 0.4 } }, { pierID, 10.0, 15.0 });
      }

      TEST_METHOD(BarsOverASkewedPier)
      {
         const auto bridge = CreateBridge();
         const auto rebar = OverPier(1);
         for (const auto& [Xb, inside] : { std::pair(89.0, false), std::pair(91.0, true), std::pair(114.0, true), std::pair(116.0, false) })
         {
            Assert::AreEqual(inside, bridge->ContainsLocation(rebar, Xb, 0.0));
            Assert::AreEqual(inside, bridge->ContainsLocation(rebar, Xb - 40.0, -40.0)); // to the left the pier is farther back
         }
         Assert::IsTrue(bridge->ContainsLocation(DeckRebar({}), 150.0, 20.0));
         Assert::IsFalse(bridge->ContainsLocation(DeckRebar({}), 151.0, 20.0));
      }

      TEST_METHOD(DeckDepths)
      {
         auto bridge = CreateBridge();
         bridge->SetSacrificialDepth({ 0.05, 3 });
         Assert::AreEqual(0.65, bridge->GetStructuralDeckDepth(), 1.0e-9);
         bridge->SetDeck(std::make_shared<PrecastSlab>(0.3, 0.45));
         Assert::AreEqual(0.70, bridge->GetStructuralDeckDepth(), 1.0e-9);
         bridge->SetDeck(std::make_shared<OverlaySlab>(0.25, Concrete()));
         Assert::AreEqual(0.20, bridge->GetStructuralDeckDepth(), 1.0e-9);
         ExpectThrow<XProgrammingError>([&] { bridge->GetCastingRegionRange(0); }); // not cast in place
      }

      static void AssertReason(XGenericBridge::Reason reason, const std::function<void()>& action)
      {
         try
         {
            action();
         }
         catch (const XGenericBridge& e)
         {
            Assert::IsTrue(reason == e.GetReasonCode());
            Assert::IsFalse(e.GetReasonText().empty());
            return;
         }
         Assert::Fail(L"nothing was thrown");
      }

      TEST_METHOD(PartsThatDoNotFit)
      {
         auto bridge = CreateBridge();
         const auto before = bridge->GetDeck();
         auto rebarDeck = std::make_shared<CastSlab>(0.7);
         rebarDeck->AddRebar(OverPier(7));
         auto regionDeck = std::make_shared<CastSlab>(0.7);
         regionDeck->SetCastingRegions(CastingRegionBoundary::ParallelToPiers, { { 0, 0.0, 7, 0.0, Concrete() } });
         AssertReason(XGenericBridge::Reason::PierLine, [&] { bridge->SetDeck(rebarDeck); });
         AssertReason(XGenericBridge::Reason::PierLine, [&] { bridge->SetDeck(regionDeck); });
         AssertReason(XGenericBridge::Reason::PierLine, [&] { bridge->SetPier(7, std::make_shared<Pier>()); });
         AssertReason(XGenericBridge::Reason::GirderLine, [&] { bridge->AddMember(CreateMember(102), { 102 }); });
         Assert::IsTrue(before == bridge->GetDeck()); // it is as it was
         Assert::IsTrue(size_t(2) == bridge->GetMembers().size());
      }

      TEST_METHOD(PiersOfTheBridge)
      {
         auto bridge = CreateBridge();
         const auto pier = std::make_shared<Pier>();
         bridge->SetPier(1, pier);
         Assert::IsTrue(bridge->FindPier(1) == pier);
         Assert::IsTrue(bridge->FindPier(2) == nullptr);
      }

      TEST_METHOD(PlaceBetweenTheRegions)
      {
         auto bridge = CreateBridge();
         auto deck = std::make_shared<CastSlab>(0.7);
         deck->SetCastingRegions(CastingRegionBoundary::ParallelToPiers, { { 0, 0.0, 1, -5.0, Concrete() }, { 1, 5.0, 2, 0.0, Concrete() } });
         bridge->SetDeck(deck);
         Assert::IsTrue(IndexType(0) == FindRegion(*bridge, 100, 54.0, SectionBias::Left)); // the pier is at 60 here
         Assert::IsTrue(INVALID_INDEX == FindRegion(*bridge, 100, 60.0, SectionBias::Left));
         Assert::IsFalse(bridge->FindCastingRegion(100.0, SectionBias::Left).has_value());
         ExpectThrow<XProgrammingError>([&] { bridge->GetCastingRegionPerimeter(0, 2); }); // the edges of the deck aren't known
      }

      TEST_METHOD(PartsOfTheDeck)
      {
         const PrecastSlab panels(0.3, 0.45);
         Assert::AreEqual(0.3, panels.GetPanelDepth());
         Assert::AreEqual(0.45, panels.GetCastDepth());
         const auto material = Concrete();
         Assert::IsTrue(OverlaySlab(0.25, material).GetMaterial() == material);
         auto bridge = CreateBridge();
         bridge->SetWearingSurface({ 0.2, 1.5, 2 });
         Assert::AreEqual(1.5, bridge->GetWearingSurface().Density);
      }

      TEST_METHOD(EveryReasonHasAText)
      {
         using Reason = XGenericBridge::Reason;
         std::set<std::_tstring> texts;
         for (const auto reason : { Reason::ScallopCount, Reason::CrossBeamArc, Reason::CrossBeamPoints, Reason::EndBlocks, Reason::DepthVariation, Reason::GirderDepth, Reason::PierLine, Reason::GirderLine, Reason::DeckEdge, Reason::Neighbor })
            texts.insert(XGenericBridge(reason, _T("file"), 1).GetReasonText());
         Assert::AreEqual(size_t(10), texts.size());
         Assert::AreEqual(std::_tstring(_T("reason 99")), XGenericBridge(static_cast<Reason>(99), _T("file"), 1).GetReasonText());
      }

      TEST_METHOD(BadInput)
      {
         auto bridge = CreateBridge();
         ExpectThrow<XProgrammingError>([] { Bridge bridge(nullptr); });
         ExpectThrow<XProgrammingError>([&] { bridge->AddMember(CreateMember(100), { 100 }); }); // it has this girder already
         ExpectThrow<XProgrammingError>([&] { bridge->AddMember(CreateMember(102), {}); });
         ExpectThrow<XProgrammingError>([&] { bridge->GetMember(102); });
         ExpectThrow<XProgrammingError>([&] { bridge->GetSpanLength(2); });
         ExpectThrow<XProgrammingError>([&] { bridge->SetSacrificialDepth({ -0.1, 0 }); });
         ExpectThrow<XProgrammingError>([&] { bridge->SetWearingSurface({ 0.1, -1.0, 0 }); });
         ExpectThrow<XProgrammingError>([] { CastSlab(-0.1); });
         ExpectThrow<XProgrammingError>([] { DeckRebar({ { nullptr, 1.0, 0.0 } }); });
      }
   };
}
