Slices {#WBFL_RCSection_Slices}
========================================================
The general section solver cuts the shapes of a GeneralSection into slices parallel to the neutral axis. The strain and the stress are computed at the centroid of each slice, and the stress is taken as uniform over the slice. That's accurate if the slices are shallow where the stress changes a lot with the strain. Where it doesn't, a single slice does the job of many.

Slices follow the materials
----------------------------
The materials tell the solver where the slices have to be. WBFL::Materials::StressStrainModel::GetStrainRanges() divides the stress-strain curve into ranges and says how the stress varies in each of them. For every trial position of the neutral axis, the solver:

1. cuts each shape at the elevations where the strain goes from one range to the next, for its foreground and background materials. The neutral axis is one of these elevations, and so is the end of the tension zone of UHPC, where the cracks localize.
2. divides the part of the section in each range of the foreground material into slices of equal height:

| Stress in the range | Slices | Example |
|---|---|---|
| none | 1 | concrete in tension |
| constant | 1 | rebar that yields, UHPC past its peak strain |
| linear | `SetSlices()` | UHPC up to its peak strain |
| nonlinear | `SetSlices()` | concrete in compression |

The solver doesn't know what the materials are, so a new material works without changing it. A material that doesn't override GetStrainRanges() is nonlinear in compression and in tension. The results are right, with more slices than necessary if the curve is simpler.

Slices move with the neutral axis. The internal forces therefore vary smoothly with the strain, which the search for equilibrium depends on.

The cuts are evenly spaced over the depth of the section that's in the range, not over the depth of each shape. Small shapes, such as bars and strands, usually fit between two cuts and stay whole.

Number of slices
-----------------
`SetSlices(10)` is a good choice. These are the greatest errors for girders with 10 slices, compared with 100 slices or more:

| Section | Moment capacity | Curvature |
|---|---|---|
| Conventional concrete | 0.1% positive, 0.3% negative | 0.4% |
| UHPC | 0.1% | 0.3% |

A shape's background material is sliced the same way as its foreground material. A void, for example, is a shape without a foreground material that takes away the force of the concrete it's in, so it needs as many slices as the concrete.

The error decreases with the square of the number of slices. If the stress is linear over a depth, the resultant force is exact and its distance to the neutral axis is off by a factor of 1/(4N<sup>2</sup>), which is 0.25% for N = 10.

Slices that are too shallow
----------------------------
Shapes can't be clipped reliably when two cuts are nearly at the same elevation, because points closer than the geometry tolerance are the same point. Therefore:

* a range that isn't deep enough gets fewer slices, so none is planned with a height less than 0.0005 (0.5 mm if the length unit is meter),
* cuts closer than 0.00002 to the edge of a shape or to a strain limit are left out. The strain limit always wins.

The cracked section solver
---------------------------
WBFL::RCSection::CrackedSectionSolver has no number of slices. Its materials are elastic, with a constant stiffness on each side of the neutral axis, so the only cut it needs is at the neutral axis. The area and the centroid of each part are all it takes for an exact solution.
