# GenericBridgeModel {#WBFL_GenericBridgeModel}

GenericBridgeModel models a bridge: its piers, girders, deck, haunches, strands, tendons and reinforcement, stage by stage. The parts of the bridge are in the namespace `WBFL::GenericBridge`. The tools that answer questions about a bridge are in `WBFL::GenericBridgeTools`.

It is the native C++ replacement for the COM libraries GenericBridge and GenericBridgeTools, and is being built one part at a time. Until a part is listed here, use the COM library.

| Part | Classes |
|---|---|
| Materials | WBFL::GenericBridge::Material, WBFL::GenericBridge::StagedMaterial |
| Strands and rebar | WBFL::GenericBridge::ReinforcingSteel, WBFL::GenericBridge::PrestressingStrand, WBFL::GenericBridge::Rebar |
| Girder sections | WBFL::GenericBridge::GirderSection and the classes derived from it, such as WBFL::GenericBridge::FlangedGirderSection |
| Girder segments | WBFL::GenericBridge::GirderSegment, WBFL::GenericBridge::PrismaticSegment, WBFL::GenericBridge::WideWebEndBlockSegment, WBFL::GenericBridge::SolidEndBlockSegment, WBFL::GenericBridge::TaperedSegment, WBFL::GenericBridge::ThickenedFlangeSegment |
| Spliced girders | WBFL::GenericBridge::SplicedGirderSegment, WBFL::GenericBridge::SplicedGirderProfile, WBFL::GenericBridge::DepthVariation, WBFL::GenericBridge::WebThickening |
| Girders | WBFL::GenericBridge::SuperstructureMember |
| Strand grids | WBFL::GenericBridge::StrandGrid, WBFL::GenericBridge::FilledStrandGrid, WBFL::GenericBridge::StrandDebonding |
| Strands along the girder | WBFL::GenericBridge::HarpingPoints, WBFL::GenericBridge::StrandPath, WBFL::GenericBridge::GirderStrands |
| Harped strand adjustment | WBFL::GenericBridge::HarpedStrandMover |
| Bridge | WBFL::GenericBridge::Bridge |
| Deck | WBFL::GenericBridge::CastSlab, WBFL::GenericBridge::PrecastSlab, WBFL::GenericBridge::OverlaySlab, WBFL::GenericBridge::DeckRebar |
| Barriers and sidewalks | WBFL::GenericBridge::RailingSystem, WBFL::GenericBridge::Barrier |
| Piers | WBFL::GenericBridge::Pier, WBFL::GenericBridge::CrossBeam and the classes derived from it, WBFL::GenericBridge::CrossBeamGeometry, WBFL::GenericBridge::ColumnLayout, WBFL::GenericBridge::BearingLine |
| Tendons | WBFL::GenericBridge::Tendon, WBFL::GenericBridge::TendonSegment, WBFL::GenericBridge::LinearTendonSegment, WBFL::GenericBridge::ParabolicTendonSegment |
| Rebar layout of a member | WBFL::GenericBridge::RebarLayout, WBFL::GenericBridge::RebarRow, WBFL::GenericBridge::StraightRebarRow, WBFL::GenericBridge::GirderRebarRow, WBFL::GenericBridge::CrossBeamRebarRow |
| Tools: plan view | WBFL::GenericBridgeTools::BridgePlanGeometry, WBFL::GenericBridgeTools::EffectiveFlangeWidth |
| Tools: section cuts | WBFL::GenericBridgeTools::SectionCutTool, WBFL::GenericBridgeTools::DeckSurface, WBFL::GenericBridgeTools::GirderSectionModel, WBFL::GenericBridgeTools::BridgeSectionModel, WBFL::GenericBridgeTools::DeckShapeModel |
| Haunch depths | WBFL::GenericBridge::HaunchDepthFunction, WBFL::GenericBridge::SimpleHaunchDepthFunction, WBFL::GenericBridge::CompositeHaunchDepthFunction |

## Stages

A stage is a relative point in time: stage 5 comes after stage 4. A stage has no other meaning in this library. The program that uses it decides what happens in each one. PGSuper uses its intervals.

## Materials

`StagedMaterial` holds a modulus of elasticity and a density for each stage.

~~~cpp
#include <GenericBridgeModel/GenericBridgeModel.h>
using namespace WBFL::GenericBridge;

StagedMaterial deck;
deck.SetE(0, 0.0); // not cured yet: it has weight, but no stiffness
deck.SetDensity(0, density);
deck.SetE(1, Ec);
deck.SetDensity(1, density);

Float64 E = deck.GetE(1);
~~~

Setting a value again replaces it. Asking for a stage without a value throws `XProgrammingError`.

When the values are calculated on request, derive from `Material`:

~~~cpp
class AgeAdjustedMaterial : public Material
{
public:
   Float64 GetE(StageIndexType stageIdx) const override { return m_Ec / (1 + m_AgingCoefficient * GetCreep(stageIdx)); }
   Float64 GetDensity(StageIndexType stageIdx) const override { return m_Density; }
   // ...
};
~~~

## Strands and rebar

`PrestressingStrand` and `Rebar` add one thing to the strands and bars of the Materials library: the stages they are part of the bridge. They have stiffness and weight from the stage they are installed until the stage they are removed.

~~~cpp
const auto* pool = WBFL::LRFD::StrandPool::GetInstance();
const auto* strand = pool->GetStrand(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation,
                                     WBFL::Materials::PsStrand::Coating::None, WBFL::Materials::PsStrand::Size::D1524);

PrestressingStrand permanent(*strand, stressingStage);
PrestressingStrand temporary(*strand, stressingStage, removalStage);

Float64 E = temporary.GetE(removalStage); // zero: it is gone
~~~

Use `Rebar::CreateLumpSum` for reinforcement that is given as an area instead of as bars.

## Rebar layouts

A `RebarLayout` has rows of equally spaced bars. Each row knows where along the member its bars start and end, and where its anchor point is in the cross section. The arrangement tells how the bars are placed relative to the anchor point.

~~~cpp
RebarRow::Bars bars;
bars.Rebar = std::make_shared<Rebar>(*WBFL::LRFD::RebarPool::GetInstance()->GetRebar(type, grade, size), stage);
bars.Count = 4;
bars.Spacing = spacing;
bars.Arrangement = RowArrangement::HorizontallyCentered;

RebarLayout layout;
layout.AddRow(std::make_shared<StraightRebarRow>(start, end, startAnchor, endAnchor, bars));

for (const auto& bar : layout.CreateSection(location, stage))
{
   As += bar.Rebar->GetNominalArea();
}
~~~

For a row that follows something else, such as the surface of a member, derive from `RebarRow` and say where the anchor point is.

## Girder sections

A `GirderSection` is the cross section of a precast girder. It has a beam shape from the GeomModel library, and answers questions about webs, flanges and mating surfaces the same way for every type of girder.

| Girder | Section | Beam shape in WBFL::Geometry |
|---|---|---|
| I-girder | `FlangedGirderSection` | `PrecastBeam` |
| NU girder | `NUGirderSection` | `NUBeam` |
| Decked bulb tees | `BulbTeeSection`, `NUDeckedBulbTeeSection`, `PCIDeckedBulbTeeSection` | `BulbTee`, `NUDeckedIBeam`, `PCIDeckedIBeam` |
| U-girders | `UGirderSection`, `UGirderSection2` | `UBeam`, `UBeam2` |
| Double tees and ribbed girders | `MultiWebSection`, `MultiWebSection2` | `MultiWeb`, `MultiWeb2` |
| Box beam, decked slab beam | `BoxBeamSection`, `DeckedSlabBeamSection` | `BoxBeam`, `DeckedSlabBeam` |
| Voided and solid slabs | `VoidedSlabSection`, `VoidedSlabSection2` | `VoidedSlab`, `VoidedSlab2` |

~~~cpp
WBFL::Geometry::PrecastBeam beam;
beam.SetHeight(height);
// ... the other dimensions

FlangedGirderSection section(beam); // has its own copy of the beam
section.Move(WBFL::Geometry::Shape::LocatorPoint::TopCenter, girderLocation);

const GirderSection& girder = section; // most code doesn't need to know the type
Float64 bv = girder.GetShearWidth();
Float64 A = girder.GetShape().GetProperties().GetArea();
~~~

The shape is in the coordinates it was moved to. The dimensions are not: horizontal locations are from the centerline of the girder, and elevations are from its top.

Some girders can do more. Ask for that with a `dynamic_cast`, not by asking for the type of girder:

~~~cpp
if (auto* decked = dynamic_cast<DeckedSection*>(&section)) decked->AddTopFlangeThickening(thickening);
~~~

| Interface | For a section that |
|---|---|
| `AsymmetricSection` | isn't symmetric about its vertical centerline |
| `JointedSection` | has longitudinal joints along its top flange |
| `FlangePoints` | knows the corners of its flanges |
| `DeckedSection` | has a top flange that is the deck |
| `FillableSection` | can be made solid, as in an end block |
| `WidenableWebSection` | has a web that can be made wider, as in an end block |
| `VariableDepthSection` | can have another depth, as it does along a spliced girder |

### Adding a girder section

A new type of girder doesn't need changes in this library. Derive from `GirderSectionOf`, which gives the class its typed beam and `CreateClone`:

~~~cpp
class MyGirderSection : public GirderSectionOf<MyGirderSection, MyBeam>, public AsymmetricSection
{
public:
   explicit MyGirderSection(const MyBeam& beam) : GirderSectionOf(beam) {}

   Float64 GetNominalHeight() const override { return GetBeam().GetHeight(); }
   // ...
};
~~~

The beam is a class derived from `WBFL::Geometry::Shape`. Its hook point has to be at the bottom of the girder on its centerline: the work point is found from there when the girder is rotated. If it is somewhere else, override `GetWorkPoint`, as `MultiWebSection` does. When the girder is like one in the library, start from that one's base: `SingleWebSection`, `DeckedBulbTeeSectionBase`, `UGirderSectionBase`, `MultiWebSectionBase`, `TwoWebBoxSection` or `VoidedSlabSectionBase`. Give it as the third parameter of `GirderSectionOf`. `LopsidedTee` in the unit tests is a complete example.

## Girder segments

A `GirderSegment` is a girder section along a length, with a material. Ask it for the section at any location:

~~~cpp
SegmentLayout layout{ spanLength, startOffset, endOffset }; // between the supports, and from each support to the end of the segment

EndBlocks endBlocks;
endBlocks.Start = { length, transitionLength, webWidth };
endBlocks.End = endBlocks.Start;

WideWebEndBlockSegment segment(layout, FlangedGirderSection(beam), concrete, endBlocks);

auto girder = segment.CreateGirderSection(Xs, SectionBias::Left); // the shape, with its webs and flanges
auto section = segment.CreateSection(stageIdx, Xs, SectionBias::Left); // the shape with its material, for section properties
auto [volume, surfaceArea] = segment.GetVolumeAndSurfaceArea();
~~~

| Segment | Girder |
|---|---|
| `PrismaticSegment` | the same from end to end |
| `WideWebEndBlockSegment` | an I-girder with a wider web at its ends, with or without transitions |
| `SolidEndBlockSegment` | a box beam, voided slab or U-girder that is solid at its ends |
| `TaperedSegment` | an I-girder with dimensions that change linearly |
| `ThickenedFlangeSegment` | a decked girder with a parabolic top flange, and longitudinal joints |

Locations (Xs) are measured from the start of the segment. Where the section changes suddenly, such as at the face of an end block, `SectionBias` tells which side you want.

A segment doesn't know where it is in the bridge. Its sections are in the coordinates of the girder. Move a section to its place in the bridge, then give it back to the segment to add the material:

~~~cpp
girder->Move(WBFL::Geometry::Shape::LocatorPoint::TopCenter, topCenterInBridge);
auto section = segment.CreateSection(stageIdx, Xs, *girder);
~~~

Every call creates a new section. Keep the section if you have several questions about it.

### Adding a segment

To model another girder, derive from `GirderSegment`. Supply the section at a location, and the locations where it changes. The volume, surface area and elevation view follow from them. This girder has half of its depth in the first 10 feet:

~~~cpp
class DappedEndSegment : public GirderSegment
{
public:
   DappedEndSegment(const SegmentLayout& layout, const VoidedSlabSection& section, std::shared_ptr<const Material> material) :
      GirderSegment(layout, section, std::move(material)) {}

protected:
   std::unique_ptr<GirderSection> OnCreateGirderSection(Float64 Xs, SectionBias bias) const override
   {
      auto slab = dynamic_cast<const VoidedSlabSection&>(GetBaseSection()).GetBeam();
      if (bias == SectionBias::Left ? IsLE(Xs, 10.0) : IsLT(Xs, 10.0)) slab.SetHeight(slab.GetHeight() / 2);
      auto section = std::make_unique<VoidedSlabSection>(slab);
      section->Move(WBFL::Geometry::Shape::LocatorPoint::TopCenter, { 0, 0 });
      return section;
   }
   std::vector<Float64> GetChangePoints() const override { return { 10.0 }; }
};
~~~

A segment doesn't have to know a section class to give it end blocks. A section that is a `WidenableWebSection` or a `FillableSection` works with the end block segments, also if it is from another library.

## Spliced girders

The depth of a spliced girder belongs to the whole girder, because a parabola can start in one segment and end in another. Describe the depth of every segment in a `SplicedGirderProfile`. Its segments share it:

~~~cpp
DepthVariation toPier;
toPier.Variation = DepthVariation::Type::Parabolic;
toPier.LeftConstant = { 0.0, 1.8, 0.2 }; // length, height, bottom flange depth
toPier.RightConstant = { 3.0, 3.0, 0.3 };

DepthVariation fromPier;
fromPier.Variation = DepthVariation::Type::Parabolic;
fromPier.LeftConstant = { 3.0, 3.0, 0.3 };
fromPier.RightConstant = { 0.0, 1.8, 0.2 };

auto profile = std::make_shared<SplicedGirderProfile>(std::vector<SplicedGirderProfile::Segment>{ { layout1, toPier }, { layout2, fromPier } });

SplicedGirderSegment segment(FlangedGirderSection(beam), concrete, profile, 0, endBlocks);
segment.SetClosureJointMaterials(nullptr, closureConcrete);
segment.SetWebThickening(WebThickening{ pierLocation, webWidth, length, transitionLength });
~~~

- The bottom of a parabola is the end where the girder is the least deep. It is level there, or it continues the straight line beside it.
- The section at a location before the start or after the end of the segment is in the closure joint, and has the material of the closure joint.
- A section with another shape works too, if it is a `VariableDepthSection`. For a wider web it must also be a `WidenableWebSection`.
- `GetClosureJointVolumeAndSurfaceArea` gives the quantities of a closure joint.

## Girders

A `SuperstructureMember` is one girder of the bridge. It owns its segments, and has the tendons that go through all of them.

~~~cpp
SuperstructureMember girder(id, leftID, rightID);
girder.AddSegment(std::move(segment1));
girder.AddSegment(std::move(segment2));
girder.AddTendon(tendon);

auto [segIdx, Xs] = girder.FindSegment(Xg); // Xg is measured from the start of the first segment
auto [volume, surfaceArea] = girder.GetVolumeAndSurfaceArea(segIdx); // without the ducts
~~~

Bars along the top or bottom of a segment are a `GirderRebarRow`. They follow the girder where its depth changes:

~~~cpp
layout.AddRow(std::make_shared<GirderRebarRow>(segment, start, end, GirderRebarRow::Face::Bottom, cover + db / 2, bars));
~~~

## Strand grids

A `StrandGrid` has the places in a cross section where strands can be. The girder is symmetric, so the grid has only its right half: a point with X > 0 is two places. The order of the points is the order in which the girder is filled.

A `FilledStrandGrid` has the strands. It doesn't change, so to try other strands, create another one:
```cpp
StrandGrid grid({ { 1.0, 2.0 }, { 3.0, 2.0 }, { 0.0, 4.0 } }); // 5 places
FilledStrandGrid strands(grid, { 2, 0, 1 }); // the number of strands at each point
auto cg = strands.GetCG();
```
Three numbers are easy to confuse:

| Number | Counts | In the example |
|---|---|---|
| Grid index | the points of the grid | 0 to 2 |
| Strand index | the strands in the girder, left before right | 0 and 1 at grid point 0, 2 at grid point 2 |
| Row index | the elevations that have strands, from the bottom | 0 and 1 |

`StrandDebonding` has the debonded length of the strands at each grid point. It doesn't know the strands, so the same debonding can be used while the strands change:
```cpp
StrandDebonding debonding;
debonding.Debond(0, 5.0, 5.0); // grid point 0, at both ends of the girder
auto debonded = debonding.GetDebondedStrands(strands, 2.5, girderLength); // strands 0 and 1
```

`StrandAdjustment` moves all strands. For harped strands that must follow a sloped web, let a `HarpedStrandMover` create it. It also tells how far the strands can move before they are past their limits.

## Strands along the girder

`GirderStrands` has the straight, harped and temporary strands of a segment. A `StrandPath` gives the positions of the strands at a few sections, and how they run between them. It doesn't matter if the positions come from a strand grid or were entered one by one:

~~~{.cpp}
// harped strands, higher at the ends
const HarpingPoints points{ 0.4, 0.4, HarpingPoints::Reference::EndOfGirder, HarpingPoints::Measure::FractionOfGirderLength };
const Float64 length = segment.GetLength();
const auto [hp1, hp2] = points.GetLocations(length, startEndDistance, endEndDistance);

GirderStrands strands(segment); // the segment must exist as long as the strands
strands.SetStrands(StrandType::Harped, StrandPath({ { 0.0, atEnds }, { hp1, atHarpingPoints }, { hp2, atHarpingPoints }, { length, atEnds } }, StrandPath::Alignment::Straight));

// straight strands, the first one debonded for 2 at both ends
strands.SetStrands(StrandType::Straight, StrandPath({ { 0.0, straight }, { length, straight } }, StrandPath::Alignment::FollowsGirder), { { 2.0, 2.0 }, {}, {} });

auto cg = strands.GetCG({ StrandType::Straight, StrandType::Harped }, Xs); // of the bonded strands; empty if there are none
~~~

The alignment matters for a girder with precamber:

| Strands | Alignment | Eccentricity |
|---|---|---|
| Straight. Deviators hold them at a constant distance from the bottom of the form. | `FollowsGirder` | constant |
| Harped | `Straight`, between the harping points | varies along the girder |
| Temporary top strands, post-tensioned in ducts at a constant distance from the top | `FollowsGirder` | constant |

Temporary top strands must be post-tensioned in a girder with precamber. It isn't practical to hold pretensioned ones at a constant distance from the top. The library doesn't know how the strands are tensioned, so the application must check it. See Brice, Seguirant, Mizumori and Khaleghi, "Fabrication and design of precambered precast, prestressed concrete bridge girders", PCI Journal, May-June 2020.

A slope is the rise per length, 0 for level strands. In COM it was the length per rise.

## Barriers and sidewalks

A `RailingSystem` is everything on one edge of the bridge: a barrier, that can have a sidewalk beside it, that can have a second barrier along the roadway. Give it the barriers as they are at the edge of the deck. It puts them in their places.

~~~cpp
Barrier exterior(shape, { curb, interiorToe, exteriorToe }, concrete, isStructurallyContinuous);

RailingSystem::Sidewalk sidewalk{ exteriorDepth, interiorDepth, width, RailingSystem::SidewalkPlacement::BeneathBarriers, false };
RailingSystem railing(BridgeSide::Left, exterior, sidewalk, interior);

auto shape = railing.CreateShape();
auto structuralShape = railing.CreateStructuralShape(); // the structurally continuous parts, or nullptr
Float64 curb = railing.GetCurbWidth(); // from the edge of the deck to the roadway
~~~

The shape is at the edge of the deck: X = 0 is the edge, and Y = 0 is the top of the deck there. On the right side of the bridge, use the mirrored shape.

## Piers

A `Pier` is put together from parts: the deck above it, columns, a cross beam and lines of bearings. Each part only knows its own dimensions. Questions that need more than one part, such as the elevation of the top of a column, are answered by the pier.

~~~cpp
Pier pier;
pier.SetType(PierType::Integral);
pier.SetSkewAngle(skew);
pier.SetCurbLineOffset({ leftCurbLineOffset, rightCurbLineOffset });
pier.SetDeck(deckProfile, deckThickness); // the profile is in the plane of the pier, measured from the alignment

// two columns, the first one 10 left of the alignment
const auto column = Column::FromHeight(20.0);
pier.SetColumnLayout(ColumnLayout({ column, column }, TransverseLayout({ 20.0 }, 0, -10.0), { leftOverhang, rightOverhang }));

CrossBeam::Dimensions dimensions{ upperHeight, upperWidth, lowerWidth, { leftEndHeight, rightEndHeight }, { leftEndTaper, rightEndTaper } };
pier.SetCrossBeam(std::make_shared<BasicCrossBeam>(dimensions));

Float64 elevation = pier.GetTopOfColumnElevation(0);
~~~

The parts can be set in any order and replaced at any time. The next answer uses the new part. A question about a part that isn't set yet throws `XProgrammingError`.

Locations are measured in the plane of the pier, from one of three places:

| Coordinate | Measured from | |
|---|---|---|
| Xp | the alignment | pier coordinate |
| Xcl | the left curb line | curb line coordinate |
| Xxb | the bottom left corner of the lower cross beam | cross beam coordinate |

`CrossBeamGeometry` is the cross beam in its place between the deck and the columns. It gives lengths, depths, surfaces, sections and the profile. Keep the reference only until a part of the pier is replaced.

~~~cpp
const auto& crossBeam = pier.GetCrossBeamGeometry();
Float64 H = crossBeam.GetDepth(Xxb, pier.GetStructuralParts(stage));
auto section = crossBeam.CreateSection(Xxb, CrossBeamParts::All);
~~~

| Cross beam | Bottom |
|---|---|
| `BasicCrossBeam` | follows the top. It may slope up toward the ends. |
| `ScallopedCrossBeam` | arcs that rise between the columns |
| `PointDefinedCrossBeam` | straight lines and arcs through given points |

### Adding a cross beam

The top, the ends, the sections and the rebar are the same for every cross beam. A new type only supplies its bottom: derive from `CrossBeam` and override `CreateBottom`. It gets the top of the lower cross beam and the columns.

~~~cpp
class VCrossBeam : public CrossBeam // deepest at the first column
{
public:
   VCrossBeam(const Dimensions& dimensions, Float64 depth) : CrossBeam(dimensions), m_Depth(depth) {}

   Bottom CreateBottom(const std::vector<WBFL::Geometry::Point2d>& top, const ColumnLayout& columns) const override
   {
      const Float64 x = columns.GetLayout().GetOffset(0);
      const WBFL::Math::PiecewiseFunction topElevation(top);
      return { { GetLeftCorner(top), { x, topElevation.Evaluate(x) - m_Depth }, GetRightCorner(top) }, {} };
   }

private:
   Float64 m_Depth;
};
~~~

### Reinforcement

A `CrossBeamRebarRow` follows the top, the top of the lower cross beam, or the bottom. Its bars are placed for the pier as it is when the row is made, so replacing a part of the pier removes the reinforcement.

~~~cpp
auto layout = std::make_shared<RebarLayout>();
layout->AddRow(std::make_shared<CrossBeamRebarRow>(pier, start, end, CrossBeamSurface::Bottom, cover, bars));
pier.SetRebarLayout(layout);
~~~

`GetHookedProfile` draws the hooks. Get their length from `WBFL::LRFD::Rebar::GetHookExtension`.

## Tendons

A `Tendon` has strands in a duct, and a path of one or more segments. Each segment starts where the last one ends. The points of the path have an X across the girder, a Y up, and a Z along the girder from its start.

~~~cpp
Tendon tendon({ outsideDiameter, insideDiameter, nominalDiameter }, strand, nStrands, Tendon::JackingEnd::Both);

// down from the end of the girder to the low point, and back up
using FlatEnd = ParabolicTendonSegment::FlatEnd;
tendon.AddSegment(std::make_shared<ParabolicTendonSegment>(start, lowPoint, FlatEnd::End));
tendon.AddSegment(std::make_shared<ParabolicTendonSegment>(lowPoint, end, FlatEnd::Start));

auto position = tendon.GetPosition(z); // center of the duct
auto slope = tendon.GetSlope(z);
~~~

A parabola is level at one of its ends. Use `LinearTendonSegment` for straight parts. For another curve, derive from `TendonSegment`.

`Tendon::GetSlope` is meant for the change of direction that friction losses need. In a girder with segments at an angle to each other in plan, give it the angle between the first segment and the one at that location.

The position is the center of the duct. Strands that are pulled to one side of the duct are at a distance from it, which isn't included.

## Haunch depths

A haunch is laid out along a girder segment with one or more depths. The number of depths gives its shape; see WBFL::GenericBridge::SimpleHaunchDepthFunction. When a segment crosses piers and the haunch is laid out by span, use a layout for each span:

~~~cpp
CompositeHaunchDepthFunction haunch(startOffset, span1Length, { 0.25, 0.15, 0.25 }); // a parabola in span 1
haunch.AddLayout(span2Length, { 0.25 });                                             // constant in span 2

Float64 depth = haunch.GetHaunchDepth(Xs); // Xs is measured from the left end of the segment
~~~

## The bridge

`Bridge` puts the parts together. The framing geometry of the CoordGeom library has the lines: the alignment, the piers and the girders. The bridge adds what is on them:

~~~{.cpp}
Bridge bridge(geometry); // std::shared_ptr<const WBFL::COGO::BridgeFramingGeometry>

bridge.AddMember(std::move(member), { girderLineID }); // a girder line for each segment

auto deck = std::make_shared<CastSlab>(grossDepth);
deck->SetOverhang(BridgeSide::Left, { edgeDepth, CastDeck::Overhang::Taper::TopOfTopFlange });
deck->SetCastingRegions(CastingRegionBoundary::ParallelToPiers, { { pier1, 0.0, pier2, -5.0, spanConcrete }, { pier2, -5.0, pier3, 0.0, pierConcrete } });
deck->AddRebar(DeckRebar({ { bar, spacing, location } }, { pier2, leftCutoff, rightCutoff }));
bridge.SetDeck(deck); // complete the deck first

bridge.SetRailingSystem(BridgeSide::Left, railing);
bridge.SetSacrificialDepth({ depth, stage });

auto regionIdx = bridge.FindCastingRegion(memberID, segIdx, Xs, SectionBias::Left); // empty if there is no deck there
~~~

Locations along the bridge, `Xb`, are measured along the alignment from the first pier. Locations on a segment, `Xs`, are measured from its start.

| Deck | Gross depth |
|---|---|
| `CastSlab` | the slab |
| `PrecastSlab` | the panels and the cast in place topping |
| `OverlaySlab` | the overlay. It has one material and no casting regions. |

`GetStructuralDeckDepth` is the gross depth without the sacrificial depth.

## Plan view and flange widths

`BridgePlanGeometry` answers questions about places in the plan view: the edges of the deck, the curbs, the overhangs, the spacing of the girders and the part of the deck that belongs to each girder. Offsets are measured from the alignment, negative to the left.

~~~{.cpp}
BridgePlanGeometry plan(bridge);
auto edge = plan.GetDeckEdgeOffset(BridgeSide::Left, station); // edge.Station, edge.Offset
auto spacing = plan.GetGirderSpacing(memberID, { segIdx, Xs }, neighborID); // empty if the neighbor isn't beside the girder there
auto width = plan.GetTributaryWidth(memberID, { segIdx, Xs }); // width.Left, width.Right
~~~

Most questions take an optional direction. Without one, the cut is normal to the alignment.

`EffectiveFlangeWidth` is the width of LRFD 4.6.2.6.1 as it was before the 2008 interim provisions, with its parts for reports. To use another rule in the sections below, derive a class from `FlangeWidthRule`.

## Section cuts

`SectionCutTool` is the entrance to everything that is cut from a bridge. The alignment must have the profile and the surface with the IDs of the framing geometry.

| Question | Part | Coordinates |
|---|---|---|
| Elevation and slope of the roadway | `GetDeckSurface()` | station and offset, or a point in the plan view |
| Section of a girder, alone or with its part of the deck, for calculations | `GetGirderSections()` | the top of the girder at the origin, or offset and elevation |
| Section of the whole bridge, for its stiffness | `GetBridgeSections()` | offset and elevation |
| True shapes of the slab, the haunches and the barriers, and deck quantities | `GetDeckShapes()` | along the cut from the alignment, and elevation |

~~~{.cpp}
SectionCutTool tool(bridge, rule); // the bridge must exist as long as the tool

GirderSectionModel::Cut cut{ memberID, { segIdx, Xs }, SectionBias::Left, SectionCoordinates::Girder };
auto composite = tool.GetGirderSections().CreateCompositeSection(cut, stageIdx, SectionProperties::Transformed, { HaunchMethod::Detailed });
if (composite.SlabIndex) { /* the deck works together with the girder in this stage */ }

auto section = tool.GetBridgeSections().CreateSection(Xb, SectionBias::Right, stageIdx, BridgeSectionModel::Railings::StructurallyContinuous);

auto slab = tool.GetDeckShapes().CreateSlabShape(station, direction, DeckShapeModel::Bottom::Haunches);
auto quantities = tool.GetDeckShapes().GetQuantities(10); // sections in each span
~~~

What the reinforcement does in a section of a girder:

| `SectionProperties` | Bonded strands, bars, tendons | Debonded strands | Tendons before they are installed |
|---|---|---|---|
| `Gross` | left out | left out | left out |
| `Transformed` | steel in place of concrete | holes | empty ducts |
| `Net` | holes | holes | empty ducts |

`DeckShapeModel::Bottom::Overhangs` leaves the haunches out. That shape has the same points at every cut, also past the ends of the girders, so shapes at a series of stations can be joined into a solid. `CreateHaunchShape` fills the space above each girder. Points closer than 1 mm are one point, because two of them make a degenerate edge.

## Errors

A wrong argument, such as a negative modulus or a layout without length, throws `XProgrammingError`. The calling program made a mistake, and has to be corrected. See \ref WBFL_Implementor_Notes.

Parts can be right on their own and still not fit together. Then the bridge can't be built, and `XGenericBridge` is thrown. Its reason tells what doesn't fit, and its context which item it is:

~~~cpp
try
{
   const auto& crossBeam = pier.GetCrossBeamGeometry();
}
catch (const XGenericBridge& e)
{
   if (e.GetReasonCode() == XGenericBridge::Reason::CrossBeamArc) { /* an arc is too small for its ends, or not below the top */ }
}
~~~

## Coming from the COM library

| COM | Native | What is different |
|---|---|---|
| `IMaterial`, `CLSID_Material` | `Material`, `StagedMaterial` | Setting a stage a second time replaces the value; COM kept the first one. A stage without a value throws; COM gave another stage's value. |
| `IPrestressingStrand` | `PrestressingStrand` | Made from a `WBFL::Materials::PsStrand`, instead of looking one up each time. A temporary strand has no weight in the stage it is removed; in COM it only lost its stiffness. |
| `IRebar`, `IRebarFactory` | `Rebar` | Made from a `WBFL::Materials::Rebar`, so there is no factory and no unit conversion object. Changing the diameter and area for a lump sum became `CreateLumpSum`. The density is the mass per volume, as for the other materials; the COM factory gave the weight per volume. |
| `IRebarLayout` | `RebarLayout` | Use `CreateSection(location)` instead of the stage `INVALID_INDEX` to get the bars of all stages. |
| `IFixedLengthRebarLayoutItem` with an `IRebarPattern` | `RebarRow` | Every item had one pattern, so they are one object. Locations are along the member, not from the start of the bars. |
| `IRebarRowPattern` | `StraightRebarRow` | |
| `RebarRowOrientation` | `RowArrangement` | Named after the anchor point: `rroLeft` is `AnchorAtLeft`, `rroRight` is `AnchorAtRight`, `rroUp` is `AnchorAtBottom`, `rroDown` is `AnchorAtTop`. |
| `IRebarSection`, `IRebarSectionItem` | `RebarSection`, `RebarInSection` | A vector of plain structures. |
| `IGirderSection`, `IPrestressedGirderSection` | `GirderSection` | One class. The section has a shape instead of being one: use `GetShape()`. Shapes can't be added to it. |
| `IFlangedGirderSection`, `IFlangedGirderSection2` | `FlangedGirderSection` | The two differ in the names of the dimensions only. `IPrecastBeam` has D4 and D6 the other way around. |
| `put_Beam` | Constructor | The beam of a section doesn't change. |
| `get_CL2ExteriorWebDistance` | `GetExteriorWebDistance` | It was the same on both sides, so there is no side. |
| `get_BottomFlangeThickness` of `IUGirderSection2` | `GetBottomFlangeThickness` | COM gave the top width of the girder. |
| `get_WebLocation` of a slab with one void | `GetWebLocation` | COM had the second web next to the void instead of in the middle of the concrete beside it. |
| `IAsymmetricSection`, `IFlangePoints`, `IFlangedDeckedSection`, `IJointedSection` | `AsymmetricSection`, `FlangePoints`, `DeckedSection`, `JointedSection` | Joints also move, rotate and lose depth with the section. |
| `ISuperstructureMemberSegment` | `GirderSegment` | Created complete, with one section and one material. COM could have more shapes and background materials; nothing used them. The girder line became `SegmentLayout`. Sections are in girder coordinates only. |
| `IPrismaticSuperstructureMemberSegment` | `PrismaticSegment` | |
| `IFlangedGirderEndBlockSegment` | `WideWebEndBlockSegment` | An end block without a length isn't there; COM had it at the very end if a width was given. |
| `IBoxBeamEndBlockSegment`, `IDeckedSlabBeamEndBlockSegment`, `IVoidedSlabEndBlockSegment`, `IUGirderSection2EndBlockSegment` | `SolidEndBlockSegment` | One class. `GetVoidSurfaceArea` leaves out the end blocks; COM included them for box beams, and used the area of the void instead of its perimeter for decked slab beams. |
| `ITaperedGirderSegment` | `TaperedSegment` | |
| `IThickenedFlangeSegment`, `ILongitudinalJoints` | `ThickenedFlangeSegment`, `LongitudinalJoint` | The bridge makes the shapes of the joints, because they depend on the girders beside it. |
| `IFlangedSplicedGirderSegment` (also for `NUSplicedGirderSegment`), `IUSplicedGirderSegment` | `SplicedGirderSegment` | One class for every section. A U-girder with a constant depth uses it too. |
| `SetVariationParameters`, `put_VariationType` | `DepthVariation` in a `SplicedGirderProfile` | The values of the enumeration are different. |
| `ISuperstructureMember` | `SuperstructureMember` | `FindSegment` also gives a location past the end of the girder; COM returned an error. The end releases are left out, nothing used them. |
| `IItemData` with the name "Tendons" | `AddTendon`, `GetTendon` | The ducts are taken off the volume by the member. COM didn't do it for U-girders. |
| `IStrandGrid`, `IStrandGridFiller` | `StrandGrid`, `FilledStrandGrid`, `StrandDebonding` | Divided in three. For the functions that end in `Ex`, create another `FilledStrandGrid`. More strands than fit are refused; COM ignored them. One strand at a point with X > 0 is always at the center; COM gave X in the debonding functions. |
| `GridIndexToStrandIndex` | `GetStrandsAt` | The strands that are in the girder. COM counted the places that can have strands. |
| `putref_StrandMover` of a grid | `StrandAdjustment::Move` | |
| `IStrandGridModel`, `IStrandPointModel` | `HarpingPoints`, `StrandPath`, `GirderStrands` | One class for strands from a grid and strands entered one by one. The CG leaves out debonded strands at both ends; COM did so only if some were debonded at the start. |
| `IGenericBridge` | `Bridge` | Its framing geometry is complete when the bridge is created. Lengths are measured along the alignment, also over a station equation. |
| `IPierCollection`, `IBridgePier` | `Bridge`, `Pier` | The place of a pier is in the framing geometry, its structure is a `Pier`. |
| `ICastSlab`, `IPrecastSlab`, `IOverlaySlab` | `CastSlab`, `PrecastSlab`, `OverlaySlab` | |
| `ICastingRegions`, `ICastingRegion` | `CastDeck::SetCastingRegions`, `Bridge::FindCastingRegion` | |
| `IBridgeDeckRebarLayout`, `INegativeMomentBridgeDeckRebarLayoutItem` | `DeckRebar`, `Bridge::ContainsLocation` | |
| `IStrandMover`, `IConfigureStrandMover` | `HarpedStrandMover` | A strand outside of its regions moves vertically, as in COM. Use `CanMove` to check it first. |
| `IRebarRowFacePattern` | `GirderRebarRow` | The profile of a row at the bottom stays level where only the top flange gets thicker. In COM it goes down. |
| `IGenericBarrier`, `IFShapeBarrier` | `Barrier` | One class for every shape. Nothing used `IFShapeBarrier`. |
| `ISidewalkBarrier` | `RailingSystem` | Created complete. A copy is the same as the original; COM lifted the barriers on a sidewalk again in each copy. For only the exterior barrier, ask `GetExteriorBarrier`. |
| `get_Profile` | `CreateProfile` | X is measured from the start of the segment, not from the support. |
| End blocks longer than the segment | `XGenericBridge` | COM gave one of them. |
| `IPier`, `IPierEx` | `Pier` | The skew angle is in radians. Every answer follows a change of a part; COM kept the location of the cross beam and the height of a column from the first time it was asked. |
| `IColumnLayout`, `IColumn` | `ColumnLayout`, `Column` | Created complete. Use equal spaces for a uniform layout. Locations and elevations are asked from the pier. |
| `IBearingLayout` | `BearingLine` | A vector with one item for each line. `get_BearingLocation` measured from the top corner of the cross beam; `Pier::GetBearingLocation` uses cross beam coordinates like all others, also for the elevation. |
| `ICrossBeam` | `CrossBeam`, `CrossBeamGeometry` | The dimensions, and the cross beam in its place in the pier. Stages became `CrossBeamParts`; `Pier::GetStructuralParts` gives them for a stage. |
| `IBasicCrossBeam` | `BasicCrossBeam` | The bottom of tapered ends without slopes doesn't go past the corners. |
| `IScallopedCrossBeam` | `ScallopedCrossBeam` | The radii are in one list, from the left overhang to the right overhang. An arc that doesn't fit throws; COM left it out. |
| `IPointDefinedCrossBeam` | `PointDefinedCrossBeam` | Give each point by its distance from the bottom left corner and the depth there. The elevations and both corners are added. |
| `get_Length` of an integral pier with tapered ends | `GetLength` | The length of the surfaces: the upper cross beam is longer. COM made the lower one shorter. |
| `ICrossBeamRebarPattern` | `CrossBeamRebarRow` | `get_DisplayProfile` became `GetHookedProfile`. |
| `IBridgeGeometryTool` | `BridgePlanGeometry`, `Bridge::LocatePoint` | Locations on a girder are measured from its start for all questions. COM measured the location of a girder spacing from the pier. |
| `IEffectiveFlangeWidthTool` | `EffectiveFlangeWidth`, `FlangeWidthRule` | Doesn't remember results. |
| `ISectionCutTool` | `SectionCutTool` and its parts | |
| `CreateBridgeSection` | `BridgeSectionModel::CreateSection` | Barriers have the material of the stage of the section. COM always used stage 0. |
| `CreateSlabShape` with and without haunches | `DeckShapeModel::CreateSlabShape` | The bottom follows the crown between the girders, all fillets are there, and skewed cuts are wider everywhere. The slab without haunches always has its true overhangs, as in `CreateSlabShapeWithoutHaunches`. |
| `GetDeckProperties` | `DeckShapeModel::GetQuantities` | COM left out the last part of each span. |
| `ITendon`, `ITendonCollection` | `Tendon`, a vector | Doesn't know its girder, so the plan angle is an argument of `GetSlope`. There is no `TendonMeasure`; COM accepted it, but always answered for the center of the duct. |
| `ILinearTendonSegment` | `LinearTendonSegment` | Doesn't need its neighbors. The tendon finds the radius where two lines meet. |
| `IParabolicTendonSegment` | `ParabolicTendonSegment` | `put_SlopeEnd` became `FlatEnd`. The slope at that end is always zero. |
| `IOffsetTendon` | None | COM never finished it, and PGSplice doesn't offer it. |
| `ISimpleHaunchDepthFunction` | `SimpleHaunchDepthFunction` | `Initialize` became the constructor. |
| `ICompositeHaunchDepthFunction` | `CompositeHaunchDepthFunction` | `Initialize` became the constructor. |

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_CoordGeom "CoordGeom" and \ref WBFL_GeomModel "GeomModel".
