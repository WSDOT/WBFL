# GenericBridgeModel {#WBFL_GenericBridgeModel}

GenericBridgeModel models a bridge: its piers, girders, deck, haunches, strands, tendons and reinforcement, stage by stage. Everything is in the namespace `WBFL::GenericBridge`.

It is the native C++ replacement for the COM libraries GenericBridge and GenericBridgeTools, and is being built one part at a time. Until a part is listed here, use the COM library.

| Part | Classes |
|---|---|
| Materials | WBFL::GenericBridge::Material, WBFL::GenericBridge::StagedMaterial |
| Strands and rebar | WBFL::GenericBridge::ReinforcingSteel, WBFL::GenericBridge::PrestressingStrand, WBFL::GenericBridge::Rebar |
| Girder sections | WBFL::GenericBridge::GirderSection and the classes derived from it, such as WBFL::GenericBridge::FlangedGirderSection |
| Girder segments | WBFL::GenericBridge::GirderSegment, WBFL::GenericBridge::PrismaticSegment, WBFL::GenericBridge::WideWebEndBlockSegment, WBFL::GenericBridge::SolidEndBlockSegment, WBFL::GenericBridge::TaperedSegment, WBFL::GenericBridge::ThickenedFlangeSegment |
| Spliced girders | WBFL::GenericBridge::SplicedGirderSegment, WBFL::GenericBridge::SplicedGirderProfile, WBFL::GenericBridge::DepthVariation, WBFL::GenericBridge::WebThickening |
| Girders | WBFL::GenericBridge::SuperstructureMember |
| Barriers and sidewalks | WBFL::GenericBridge::RailingSystem, WBFL::GenericBridge::Barrier |
| Piers | WBFL::GenericBridge::Pier, WBFL::GenericBridge::CrossBeam and the classes derived from it, WBFL::GenericBridge::CrossBeamGeometry, WBFL::GenericBridge::ColumnLayout, WBFL::GenericBridge::BearingLine |
| Tendons | WBFL::GenericBridge::Tendon, WBFL::GenericBridge::TendonSegment, WBFL::GenericBridge::LinearTendonSegment, WBFL::GenericBridge::ParabolicTendonSegment |
| Rebar layout of a member | WBFL::GenericBridge::RebarLayout, WBFL::GenericBridge::RebarRow, WBFL::GenericBridge::StraightRebarRow, WBFL::GenericBridge::GirderRebarRow, WBFL::GenericBridge::CrossBeamRebarRow |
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

The beam is a class derived from `WBFL::Geometry::Shape`. Its hook point has to be at the bottom of the girder on its centerline: the work point is found from there when the girder is rotated. When the girder is like one in the library, start from that one's base: `SingleWebSection`, `DeckedBulbTeeSectionBase`, `UGirderSectionBase`, `MultiWebSectionBase`, `TwoWebBoxSection` or `VoidedSlabSectionBase`. Give it as the third parameter of `GirderSectionOf`. `LopsidedTee` in the unit tests is a complete example.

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
| `ITendon`, `ITendonCollection` | `Tendon`, a vector | Doesn't know its girder, so the plan angle is an argument of `GetSlope`. There is no `TendonMeasure`; COM accepted it, but always answered for the center of the duct. |
| `ILinearTendonSegment` | `LinearTendonSegment` | Doesn't need its neighbors. The tendon finds the radius where two lines meet. |
| `IParabolicTendonSegment` | `ParabolicTendonSegment` | `put_SlopeEnd` became `FlatEnd`. The slope at that end is always zero. |
| `IOffsetTendon` | None | COM never finished it, and PGSplice doesn't offer it. |
| `ISimpleHaunchDepthFunction` | `SimpleHaunchDepthFunction` | `Initialize` became the constructor. |
| `ICompositeHaunchDepthFunction` | `CompositeHaunchDepthFunction` | `Initialize` became the constructor. |

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_CoordGeom "CoordGeom" and \ref WBFL_GeomModel "GeomModel".
