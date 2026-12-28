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
#include "ThreeGirderBridge.h"
#include <CoordGeom/Profile.h>
#include <CoordGeom/ProfileSegment.h>
#include <CoordGeom/Surface.h>
#include <CoordGeom/SurfaceTemplate.h>
#include <GeomModel/ElasticProperties.h>
#include <GeomModel/Rectangle.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::Point2d;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
namespace COGO = WBFL::COGO;

namespace GenericBridgeModelUnitTests
{
   // The bridge with three girders. The alignment is level at 100. The roadway falls 2% to the left and 4% to the right. The deck is 0.5 deep, the haunches 0.25, and the fillets 0.1.
   // The area of a girder is 5, with a top flange 2 wide. Its E is 1. E of the deck and the bars in it is zero in stage 0.
   TEST_CLASS(TestSectionModels)
   {
      using Side = BridgeSide;
      static constexpr Float64 Tolerance = 1.0e-9;
      static constexpr Float64 DeckE = 2.0;

      static std::shared_ptr<CastSlab> Deck()
      {
         auto concrete = std::make_shared<StagedMaterial>();
         concrete->SetE(0, 0.0);
         concrete->SetE(1, DeckE);
         concrete->SetDensity(0, 1.0);
         concrete->SetDensity(1, 1.0);
         auto deck = std::make_shared<CastSlab>(0.5);
         deck->SetCastingRegions(CastingRegionBoundary::ParallelToPiers, { { 0, 0.0, 2, 0.0, concrete } });
         for (const auto side : { Side::Left, Side::Right }) deck->SetOverhang(side, { 0.4, CastDeck::Overhang::Taper::None });
         return deck;
      }

      // @param ridge how far right of the alignment the roadway has another ridge, from where it falls 1%, or zero
      static std::unique_ptr<Bridge> Create(const GirderSection& section = ThreeGirderBridge::OneFlange(), Float64 ridge = 0.0)
      {
         auto bridge = ThreeGirderBridge::CreateBridge(section, -14.0, 0.5, [=](COGO::BridgeFramingGeometry& geometry, COGO::Alignment& alignment)
         {
            auto profile = COGO::Profile::Create();
            alignment.AddProfile(0, profile);
            profile->AddProfileElement(COGO::ProfileSegment::Create(COGO::ProfilePoint(0.0, 100.0), COGO::ProfilePoint(100.0, 100.0)));
            auto surface = COGO::Surface::Create();
            profile->AddSurface(0, surface);
            surface->SetSurfaceTemplateSegmentCount(ridge == 0.0 ? 2 : 3);
            surface->SetAlignmentPoint(1);
            surface->SetProfileGradePoint(1);
            auto roadway = surface->CreateSurfaceTemplate(0.0);
            roadway->UpdateSegmentParameters(0, 50.0, 0.02, COGO::SurfaceTemplateSegment::SlopeType::Horizontal);
            roadway->UpdateSegmentParameters(1, ridge == 0.0 ? 50.0 : ridge, -0.04, COGO::SurfaceTemplateSegment::SlopeType::Horizontal);
            if (ridge != 0.0) roadway->UpdateSegmentParameters(2, 50.0, -0.01, COGO::SurfaceTemplateSegment::SlopeType::Horizontal);
            geometry.SetProfileID(0);
            geometry.SetSurfaceID(0);
         });
         for (GirderIDType id = 0; id < 3; id++)
         {
            for (SegmentIndexType segIdx = 0; segIdx < 2; segIdx++)
            {
               auto& segment = bridge->GetMember(id).GetSegment(segIdx);
               segment.SetHaunchDepthFunction(std::make_shared<SimpleHaunchDepthFunction>(0.0, 50.0, std::vector<Float64>{ 0.25 }));
               segment.SetFillet(0.1, FilletShape::Tapered);
            }
         }
         bridge->SetDeck(Deck());
         return bridge;
      }

      static Float64 EA(const WBFL::Geometry::Section& section) { return section.GetElasticProperties().GetEA(); }

      static std::shared_ptr<const PrestressingStrand> Strand()
      {
         using PsStrand = WBFL::Materials::PsStrand;
         return std::make_shared<PrestressingStrand>(PsStrand(_T("My strand"), PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524, 270.0, 243.0, 30.0, 0.05, 0.01), 1);
      }

      static std::shared_ptr<const Rebar> Bar(StageIndexType stageIdx)
      {
         using MyRebar = WBFL::Materials::Rebar;
         return std::make_shared<Rebar>(MyRebar(_T("#5"), MyRebar::Grade60, MyRebar::Type::A706, MyRebar::Size::bs5), stageIdx);
      }

      static const inline GirderSectionModel::Cut Middle{ 1, { 0, 10.0 } }; // of the girder on the alignment

      TEST_METHOD(Roadway)
      {
         const auto bridge = Create();
         const DeckSurface surface(*bridge);
         Assert::AreEqual(99.8, surface.GetElevation(30.0, -10.0), Tolerance);
         Assert::AreEqual(99.6, surface.GetElevation(Point2d(30.0, -10.0)), Tolerance); // 10 right
         Assert::AreEqual(0.02, surface.GetCrossSlope(30.0, -10.0), Tolerance);
         Assert::AreEqual(-0.04, surface.GetCrossSlope(30.0, 10.0), Tolerance);
      }

      TEST_METHOD(TopOfGirder)
      {
         const auto bridge = Create();
         const DeckSurface surface(*bridge);
         auto check = [&](Float64 y)
         {
            const auto top = surface.LocateTopOfGirder(2, { 1, 10.0 });
            Assert::AreEqual(10.0, top.X(), Tolerance);
            Assert::AreEqual(y, top.Y(), Tolerance);
         };
         check(99.6 - 0.75);

         // the overlay is built with the bridge, then in the future on top of the roadway
         bridge->SetWearingSurface({ 0.2, 1.0, 1 });
         check(99.6 - 0.95);
         bridge->SetWearingSurface({ 0.2, 1.0, 3 });
         bridge->SetSacrificialDepth({ 0.05, 2 });
         check(99.6 - 0.75);
         bridge->SetDeck(nullptr);
         check(99.6);
      }

      TEST_METHOD(GirderAlone)
      {
         const auto bridge = Create();
         const GirderSectionModel model(*bridge);
         Assert::AreEqual(0.0, model.CreateGirder(Middle)->GetWorkPoint().Y(), Tolerance);
         auto cut = Middle;
         cut.Coordinates = SectionCoordinates::Bridge;
         Assert::AreEqual(99.25, model.CreateGirder(cut)->GetWorkPoint().Y(), Tolerance);
         for (const auto properties : { SectionProperties::Gross, SectionProperties::Transformed, SectionProperties::Net })
         {
            const auto section = model.CreateGirderSection(cut, 0, properties);
            Assert::AreEqual(5.0, EA(section), Tolerance);
            Assert::AreEqual(99.25, section.GetBoundingBox().Top(), Tolerance);
         }
      }

      // Two strands bonded from end to end, and one debonded 20 from the start
      TEST_METHOD(Strands)
      {
         const auto bridge = Create();
         auto& member = bridge->GetMember(1);
         auto strands = std::make_shared<GirderStrands>(member.GetSegment(0));
         const std::vector<Point2d> points{ { -0.5, -3.5 }, { 0.5, -3.5 }, { 0.0, -3.5 } };
         strands->SetStrands(StrandType::Straight, StrandPath({ { 0.0, points }, { 50.0, points } }, StrandPath::Alignment::FollowsGirder), { {}, {}, { 20.0, 0.0 } });
         SegmentReinforcement reinforcement;
         reinforcement.Strands = strands;
         reinforcement.StrandMaterials[static_cast<size_t>(StrandType::Straight)] = Strand();
         member.SetReinforcement(0, reinforcement);

         const GirderSectionModel model(*bridge);
         auto cut = Middle;
         Assert::AreEqual(5.0, EA(model.CreateGirderSection(cut, 1, SectionProperties::Gross)), Tolerance);
         Assert::AreEqual(5.0 - 0.03, EA(model.CreateGirderSection(cut, 1, SectionProperties::Net)), Tolerance);
         Assert::AreEqual(5.0 + 0.02 * 29 - 0.01, EA(model.CreateGirderSection(cut, 1, SectionProperties::Transformed)), Tolerance);
         cut.At.Xs = 30.0;
         const auto section = model.CreateGirderSection(cut, 1, SectionProperties::Transformed);
         Assert::AreEqual(5.0 + 0.03 * 29, EA(section), Tolerance);
         Assert::AreEqual((5.0 * -2.0 + 0.03 * 29 * -3.5) / 5.87, section.GetElasticProperties().GetCentroid().Y(), Tolerance); // the girder is symmetrical, 4 high
      }

      TEST_METHOD(Tendons)
      {
         const auto bridge = Create();
         const Tendon::Duct duct{ 0.2, 0.18, 0.19 };
         auto create_tendon = [&](Float64 length)
         {
            auto tendon = std::make_shared<Tendon>(duct, Strand(), 2, Tendon::JackingEnd::Left);
            tendon->AddSegment(std::make_shared<LinearTendonSegment>(WBFL::Geometry::Point3d(0, -2, 0), WBFL::Geometry::Point3d(0, -2, length)));
            return tendon;
         };
         bridge->GetMember(1).AddTendon(create_tendon(100.0)); // in both segments
         SegmentReinforcement reinforcement;
         reinforcement.Tendons.push_back(create_tendon(50.0));
         bridge->GetMember(1).SetReinforcement(0, reinforcement);

         const GirderSectionModel model(*bridge);
         for (const auto& [segIdx, nTendons] : { std::pair<SegmentIndexType, int>(0, 2), std::pair<SegmentIndexType, int>(1, 1) })
         {
            const GirderSectionModel::Cut cut{ 1, { segIdx, 10.0 } };
            for (const auto properties : { SectionProperties::Transformed, SectionProperties::Net })
               Assert::AreEqual(5.0 - nTendons * M_PI * 0.01, EA(model.CreateGirderSection(cut, 0, properties)), Tolerance);
            Assert::AreEqual(5.0 + nTendons * 0.02 * 29, EA(model.CreateGirderSection(cut, 1, SectionProperties::Transformed)), Tolerance);
            Assert::AreEqual(5.0 - nTendons * 0.02, EA(model.CreateGirderSection(cut, 1, SectionProperties::Net)), Tolerance);
         }
      }

      TEST_METHOD(GirderBars)
      {
         const auto bridge = Create();
         const auto bar = Bar(0);
         RebarRow::Bars bars{ bar, 3, 0.1 };
         SegmentReinforcement reinforcement;
         reinforcement.Rebar.AddRow(std::make_shared<StraightRebarRow>(0.0, 20.0, Point2d(0, -1), Point2d(0, -1), bars));
         bridge->GetMember(1).SetReinforcement(0, reinforcement);
         const GirderSectionModel model(*bridge);
         const Float64 area = 3 * bar->GetNominalArea();
         Assert::AreEqual(1.0, EA(model.CreateGirderSection(Middle, 0, SectionProperties::Transformed)) / (5.0 + area * (bar->GetE(0) - 1.0)), Tolerance);
         Assert::AreEqual(5.0 - area, EA(model.CreateGirderSection(Middle, 0, SectionProperties::Net)), Tolerance);
         Assert::AreEqual(5.0, EA(model.CreateGirderSection({ 1, { 0, 30.0 } }, 0, SectionProperties::Net)), Tolerance);
      }

      TEST_METHOD(TopOfGirderWearsAwayWithoutDeck)
      {
         const auto bridge = Create();
         bridge->SetSacrificialDepth({ 0.1, 1 });
         auto get_section = [&](StageIndexType stageIdx) { return GirderSectionModel(*bridge).CreateGirderSection(Middle, stageIdx, SectionProperties::Gross); };
         Assert::AreEqual(5.0, EA(get_section(1)), Tolerance);
         bridge->SetDeck(nullptr);
         Assert::AreEqual(5.0, EA(get_section(0)), Tolerance);
         Assert::AreEqual(4.8, EA(get_section(1)), Tolerance);
         Assert::AreEqual(-0.1, get_section(1).GetBoundingBox().Top(), Tolerance);
         Assert::IsFalse(GirderSectionModel(*bridge).CreateCompositeSection(Middle, 1, SectionProperties::Gross).SlabIndex.has_value());
      }

      // The effective width is 7
      TEST_METHOD(CompositeSection)
      {
         const auto bridge = Create();
         const GirderSectionModel model(*bridge);
         const auto before = model.CreateCompositeSection(Middle, 0, SectionProperties::Gross);
         Assert::IsFalse(before.SlabIndex.has_value());
         Assert::AreEqual(5.0, EA(before.Section), Tolerance);

         for (const auto& [method, haunch] : { std::pair(HaunchMethod::None, 0.0), std::pair(HaunchMethod::Fillet, 0.1), std::pair(HaunchMethod::Detailed, 0.25) })
         {
            const auto after = model.CreateCompositeSection(Middle, 1, SectionProperties::Gross, { method });
            Assert::IsTrue(1 == *after.SlabIndex);
            Assert::AreEqual(5.0 + DeckE * (3.5 + 2 * haunch), EA(after.Section), Tolerance);
            const auto box = after.Section.GetBoundingBox();
            Assert::AreEqual(0.5 + haunch, box.Top(), Tolerance);
            Assert::AreEqual(-3.5, box.Left(), Tolerance);
            Assert::AreEqual(3.5, box.Right(), Tolerance);
         }

         auto deck = Deck();
         deck->SetComposite(false);
         bridge->SetDeck(deck);
         Assert::IsFalse(model.CreateDeckSection(Middle, 1, SectionProperties::Gross).has_value());
      }

      TEST_METHOD(DeckBars)
      {
         const auto bridge = Create();
         const auto bar = Bar(0);
         auto deck = Deck();
         deck->AddRebar(DeckRebar({ { bar, 1.0, 0.3 } })); // in the effective width, 7
         deck->AddRebar(DeckRebar({ { bar, 1.0, 0.1, true } }, { 1, 15.0, 10.0 })); // bar area for each unit of width, from 35 to 60
         bridge->SetDeck(deck);
         const GirderSectionModel model(*bridge);

         const auto bars = model.CreateDeckRebarSection(1, { 0, 10.0 });
         Assert::IsTrue(7 == bars.size());
         Assert::AreEqual(-3.0, bars.front().Location.X(), Tolerance);
         Assert::AreEqual(3.0, bars.back().Location.X(), Tolerance);
         Assert::AreEqual(0.3, bars.back().Location.Y(), Tolerance);
         Assert::AreEqual(10.0, bars.back().LeftExtension, Tolerance);
         Assert::AreEqual(90.0, bars.back().RightExtension, Tolerance);

         const auto atPier = model.CreateDeckRebarSection(1, { 0, 40.0 });
         Assert::IsTrue(8 == atPier.size());
         Assert::AreEqual(7 * bar->GetNominalArea(), atPier.back().Rebar->GetNominalArea(), Tolerance);
         Assert::AreEqual(5.0, atPier.back().LeftExtension, Tolerance);
         Assert::AreEqual(20.0, atPier.back().RightExtension, Tolerance);

         const Float64 area = 7 * bar->GetNominalArea();
         Assert::AreEqual(DeckE * (3.5 - area), EA(*model.CreateDeckSection(Middle, 1, SectionProperties::Net)), Tolerance);
         Assert::AreEqual(1.0, EA(*model.CreateDeckSection(Middle, 1, SectionProperties::Transformed)) / (DeckE * 3.5 + area * (bar->GetE(1) - DeckE)), Tolerance);
      }

      TEST_METHOD(SlabShapes)
      {
         const auto bridge = Create();
         const DeckShapeModel model(*bridge);
         using Bottom = DeckShapeModel::Bottom;
         auto get_area = [&](Bottom bottom) { return model.CreateSlabShape(20.0, std::nullopt, bottom)->GetProperties().GetArea(); };

         // The overhangs are 3 x 0.4. Over the flanges, the bottom goes from the outside corner of the girder to the end of the fillet.
         Assert::AreEqual(2 * 1.2 + 2.1 * (0.73 + 0.5) / 2 + 2.1 * (0.71 + 0.5) / 2 + 17.8 * 0.5, get_area(Bottom::Overhangs), Tolerance);

         // The crown over the middle girder makes the haunch thinner
         const Float64 fillet = 0.1 * 0.55;
         Assert::AreEqual(2 * 1.2 + 2 * 2 * 0.75 + 4 * fillet + 2 * 7.8 * 0.5 + 2 * 0.735, get_area(Bottom::Haunches), Tolerance);

         const auto box = model.CreateSlabShape(20.0, std::nullopt, Bottom::Haunches)->GetBoundingBox();
         Assert::AreEqual(-14.0, box.Left(), Tolerance);
         Assert::AreEqual(14.0, box.Right(), Tolerance);
         Assert::AreEqual(100.0, box.Top(), Tolerance);
      }

      TEST_METHOD(OverhangsToTheBottomOfTheFlange)
      {
         const auto bridge = Create();
         const DeckShapeModel model(*bridge);
         auto get_area = [&] { return model.CreateSlabShape(20.0, std::nullopt, DeckShapeModel::Bottom::Haunches)->GetProperties().GetArea(); };
         const Float64 before = get_area();
         auto deck = Deck();
         for (const auto side : { Side::Left, Side::Right }) deck->SetOverhang(side, { 0.4, CastDeck::Overhang::Taper::BottomOfTopFlange });
         bridge->SetDeck(deck);
         // The bottom of the flange, 1 thick, is 0.5 + 0.25 + 1 below the roadway at the centerline of the girder: at 98.05 and 97.85.
         // The edge of the flange is normal to the roadway, so its bottom is 0.02 and 0.04 to the left of its top on the falling side,
         // and to the right on the rising side: at -10.98 and 10.96. The areas are below 100, minus those of the overhangs with a constant depth.
         const Float64 left = 3.02 * (0.68 + 1.95) / 2 - 0.02 * (1.95 + 0.95) / 2 - 3 * (0.68 + 0.62) / 2;
         const Float64 right = 3.04 * (2.15 + 0.96) / 2 - 0.04 * (1.15 + 2.15) / 2 - 3 * (0.84 + 0.96) / 2;
         Assert::AreEqual(before + left + right, get_area(), Tolerance);
      }

      TEST_METHOD(SlabShapeWithARidgeBetweenTheGirders)
      {
         const auto bridge = Create(ThreeGirderBridge::OneFlange(), 5.0);
         const auto shape = DeckShapeModel(*bridge).CreateSlabShape(20.0, std::nullopt, DeckShapeModel::Bottom::Haunches);
         const auto points = shape->GetPolyPoints();
         auto has_point = [&](const Point2d& expected) { return std::any_of(points.begin(), points.end(), [&](const auto& point) { return point.Distance(expected) < Tolerance; }); };
         Assert::IsTrue(has_point({ 5.0, 99.8 }));
         Assert::IsTrue(has_point({ 5.0, 99.3 }));
      }

      // The top flange is 2 wide and 0.1 higher at its center
      static BulbTeeSection CrownedTee()
      {
         WBFL::Geometry::BulbTee beam;
         beam.SetW1(0.25); beam.SetW2(0); beam.SetW3(0.25); beam.SetW4(0); beam.SetW5(1); beam.SetW6(1);
         beam.SetD1(0.5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0.5); beam.SetD5(0); beam.SetD6(0); beam.SetD7(3);
         beam.SetT1(0.5); beam.SetT2(0.5); beam.SetC1(0); beam.SetC2(1); beam.SetN1(0.1); beam.SetN2(-0.1);
         return BulbTeeSection(beam);
      }

      TEST_METHOD(DeckOnACrownedGirder)
      {
         const auto bridge = Create(CrownedTee());
         const GirderSectionModel model(*bridge);
         auto get_area = [&](HaunchMethod haunch, bool followTopFlange) { return EA(*model.CreateDeckSection(Middle, 1, SectionProperties::Gross, { haunch, followTopFlange })) / DeckE; };

         // the same depth across the flange
         Assert::AreEqual(2 * 0.5, get_area(HaunchMethod::None, true), Tolerance);
         Assert::AreEqual(2 * 0.75, get_area(HaunchMethod::Detailed, true), Tolerance);

         // The deck is 7 wide and level. Its haunch is 0.25 at the crown and 0.05 more on average. The bottom goes down 0.1 from the edges of the deck to the haunch.
         Assert::AreEqual(7 * 0.5 + 2 * 0.3 + 2 * 2.5 * 0.05, get_area(HaunchMethod::Detailed, false), Tolerance);
      }

      TEST_METHOD(PerimeterOfACastingRegion)
      {
         const auto bridge = Create();
         WBFL::Geometry::Polygon perimeter;
         perimeter.AddPoints(bridge->GetCastingRegionPerimeter(0, 5));
         Assert::AreEqual(100.0 * 28, perimeter.GetProperties().GetArea(), 1.0e-6);
      }

      // The roadway doesn't change along the bridge, so a cut at 45 degrees is only wider
      TEST_METHOD(SlabShapeInASkewedCut)
      {
         const auto bridge = Create();
         const DeckShapeModel model(*bridge);
         for (const auto bottom : { DeckShapeModel::Bottom::Overhangs, DeckShapeModel::Bottom::Haunches })
         {
            const auto normal = model.CreateSlabShape(50.0, std::nullopt, bottom);
            for (const Float64 direction : { 0.25 * M_PI, 0.75 * M_PI, 1.25 * M_PI })
            {
               const auto skewed = model.CreateSlabShape(50.0, COGO::Direction(direction), bottom);
               Assert::AreEqual(14.0 * sqrt(2.0), skewed->GetBoundingBox().Right(), Tolerance);
               Assert::AreEqual(100.0, skewed->GetBoundingBox().Top(), Tolerance);
               Assert::AreEqual(normal->GetProperties().GetArea() * sqrt(2.0), skewed->GetProperties().GetArea(), Tolerance);
            }
         }
      }

      TEST_METHOD(SlabShapeIsLowerUnderAnOverlay)
      {
         const auto bridge = Create();
         bridge->SetWearingSurface({ 0.2, 1.0, 1 });
         const DeckShapeModel model(*bridge);
         for (const auto bottom : { DeckShapeModel::Bottom::Overhangs, DeckShapeModel::Bottom::Haunches })
            Assert::AreEqual(99.8, model.CreateSlabShape(20.0, std::nullopt, bottom)->GetBoundingBox().Top(), Tolerance);
      }

      TEST_METHOD(HaunchShape)
      {
         const auto bridge = Create();
         const DeckShapeModel model(*bridge);
         const auto middle = model.CreateHaunchShape(1, { 0, 10.0 }, 0);
         Assert::AreEqual(2 * (99.467 - 99.25) + 2 * 0.1 * 0.097 / 2, middle->GetProperties().GetArea(), Tolerance);
         Assert::AreEqual(1.1, middle->GetBoundingBox().Right(), Tolerance);
         Assert::AreEqual(-1.1, middle->GetBoundingBox().Left(), Tolerance);

         // the overhang is outside of an exterior girder, not a fillet
         Assert::AreEqual(-1.0, model.CreateHaunchShape(0, { 0, 10.0 }, 0)->GetBoundingBox().Left(), Tolerance);
         Assert::AreEqual(1.0, model.CreateHaunchShape(2, { 0, 10.0 }, 0)->GetBoundingBox().Right(), Tolerance);
         ExpectThrow<XProgrammingError>([&] { model.CreateHaunchShape(1, { 0, 10.0 }, 1); });
      }

      static std::shared_ptr<const RailingSystem> Railing(bool isStructurallyContinuous)
      {
         WBFL::Geometry::Rectangle shape(Point2d(0, 0), 1.0, 3.0);
         shape.Move(WBFL::Geometry::Shape::LocatorPoint::BottomLeft, { 0.0, 0.0 });
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 0.0);
         material->SetE(1, 3.0);
         material->SetDensity(0, 1.0);
         material->SetDensity(1, 1.0);
         return std::make_shared<RailingSystem>(Side::Left, Barrier(shape, { 0.0, 0.0, 0.0 }, material, isStructurallyContinuous));
      }

      TEST_METHOD(RailingShape)
      {
         const auto bridge = Create();
         bridge->SetRailingSystem(Side::Left, Railing(false));
         const DeckShapeModel model(*bridge);
         const Float64 angle = atan(0.02);
         const auto normal = model.CreateRailingShape(Side::Left, 20.0)->GetBoundingBox();
         Assert::AreEqual(99.72, normal.Bottom(), Tolerance);
         Assert::AreEqual(99.72 + sin(angle) + 3 * cos(angle), normal.Top(), Tolerance);
         Assert::AreEqual(-14.0 - 3 * sin(angle), normal.Left(), Tolerance);
         Assert::AreEqual(-14.0 + cos(angle), normal.Right(), Tolerance);

         const auto skewed = model.CreateRailingShape(Side::Left, 50.0, COGO::Direction(M_PI / 4))->GetBoundingBox();
         Assert::AreEqual(normal.Top(), skewed.Top(), Tolerance);
         Assert::AreEqual(normal.Left() * sqrt(2.0), skewed.Left(), Tolerance);
         Assert::AreEqual(normal.Right() * sqrt(2.0), skewed.Right(), Tolerance);
         ExpectThrow<XProgrammingError>([&] { model.CreateRailingShape(Side::Right, 20.0); });
      }

      TEST_METHOD(DeckQuantities)
      {
         const auto bridge = Create();
         const DeckShapeModel model(*bridge);
         const auto slab = model.CreateSlabShape(20.0, std::nullopt, DeckShapeModel::Bottom::Haunches);
         for (const IndexType nSections : { 1, 10 })
         {
            const auto quantities = model.GetQuantities(nSections);
            Assert::AreEqual(100.0 * slab->GetProperties().GetArea(), quantities.Volume, 1.0e-7);
            Assert::AreEqual(100.0 * slab->GetPerimeter(), quantities.SurfaceArea, 1.0e-7);
         }
         ExpectThrow<XProgrammingError>([&] { model.GetQuantities(0); });
      }

      // A program can use its own rule for the width of the deck, such as the full tributary width
      TEST_METHOD(SectionsWithAnotherFlangeWidth)
      {
         struct FullWidth : public LimitedFlangeWidthRule
         {
            Float64 GetEffectiveWidth(const Bridge& bridge, GirderIDType memberID, const Location& location) const override { return GetTributaryWidth(bridge, memberID, location); }
         };
         const auto bridge = Create();
         const SectionCutTool tool(*bridge, std::make_shared<FullWidth>());
         Assert::AreEqual(5.0 + DeckE * 10 * 0.5, EA(tool.GetGirderSections().CreateCompositeSection(Middle, 1, SectionProperties::Gross).Section), Tolerance);
         Assert::AreEqual(99.8, tool.GetDeckSurface().GetElevation(30.0, -10.0), Tolerance);
         Assert::AreEqual(15.0 + DeckE * 14, EA(tool.GetBridgeSections().CreateSection(20.0, SectionBias::Left, 1, BridgeSectionModel::Railings::None)), Tolerance);
         Assert::AreEqual(28.0, tool.GetDeckShapes().CreateSlabShape(20.0, std::nullopt, DeckShapeModel::Bottom::Haunches)->GetBoundingBox().Width(), Tolerance);
      }

      TEST_METHOD(BridgeSection)
      {
         const auto bridge = Create();
         const BridgeSectionModel model(*bridge);
         using Railings = BridgeSectionModel::Railings;
         constexpr Float64 girders = 3 * 5.0;
         constexpr Float64 deck = DeckE * 28 * 0.5;
         for (const Float64 Xb : { 0.0, 20.0, 50.0, 100.0 }) // at the interior pier, only one of the segments counts
            for (const auto bias : { SectionBias::Left, SectionBias::Right })
               Assert::AreEqual(girders + deck, EA(model.CreateSection(Xb, bias, 1, Railings::All)), Tolerance);

         const auto section = model.CreateSection(20.0, SectionBias::Left, 1, Railings::None);
         Assert::AreEqual(99.75, section.GetBoundingBox().Top(), Tolerance); // the deck is on the highest girder
         Assert::AreEqual(95.25, section.GetBoundingBox().Bottom(), Tolerance);

         // the barrier has its stiffness in the stage of the section
         constexpr Float64 railing = 3.0 * 3.0;
         auto get_EA = [&](Railings railings) { return EA(model.CreateSection(20.0, SectionBias::Left, 1, railings)); };
         bridge->SetRailingSystem(Side::Left, Railing(false));
         Assert::AreEqual(girders + deck + railing, get_EA(Railings::All), Tolerance);
         Assert::AreEqual(girders + deck, get_EA(Railings::StructurallyContinuous), Tolerance);
         bridge->SetRailingSystem(Side::Left, Railing(true));
         Assert::AreEqual(girders + deck + railing, get_EA(Railings::StructurallyContinuous), Tolerance);
         Assert::AreEqual(girders + deck, get_EA(Railings::None), Tolerance);
      }
   };
}
