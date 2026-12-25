Internals {#WBFL_RCSection_Internals}
========================================================
This topic discuss some of the internal implementation details of the RCSection services.

Pimpl Idiom
------------
The pimpl idiom is used throughout this library. The idea of the pimpl idiom is to shield users of this library from the internal implementation details. Changes in implementation should not affect users of this library and should not necessitate recompiling when the internal implementation details are modified.

* https://docs.microsoft.com/en-us/cpp/cpp/pimpl-for-compile-time-encapsulation-modern-cpp
* https://www.geeksforgeeks.org/pimpl-idiom-in-c-with-examples/


Section Slicing
----------------
The general section solver “slices” the shapes that are composed into a GeneralSection for the fiber-based strain compatibility analysis. The section must be discretized into slices that are parallel to the neutral axis. 

![](SectionSlicing.png)

The WBFL::Geometry::Shape::CreateClippedShape function is used, passing it a clipping rectangle for each slice. The sides of the clipping rectangle must be aligned with the globally X-Y coordinate system. 

For cases when the neutral axis is rotated, the shape must be rotated in the opposite direction until the neutral axis is aligned with the positive X-axis.

![](SectionSlicingRotated.png)

Once rotated, the shape can be clipped. The individual slices are then rotated back to the original coordinate system and the strain compatibility solution is carried out.

WBFL::RCSection::SectionSlicer does this for both the general section solver and the cracked section solver. When the neutral axis passes through a slice, the slice is cut in two so the tension and compression parts are analyzed separately.

The slices are kept from one analysis to the next as long as the direction of the neutral axis, the number of slices and the growth factor are the same. This is why a section must be given to the solver again after it's changed.

Finding the neutral axis
-------------------------
All solution methods are the same problem: the strain at one point of the section is known and one value is varied until the axial force is in equilibrium. WBFL::RCSection::TrialStrains has the difference between the methods, so MomentCapacitySolver has none of it. For a trial value it gives the plane

strain = known strain - curvature x (distance from the known point towards the compression side)

| Solution method | Known point | Known strain | Trial value |
|---|---|---|---|
| FixedCurvature | (0,0) | the trial value | strain at (0,0) |
| FixedCompressionStrain | extreme compression point | fixed value | strain at the extreme tension point |
| FixedTensionStrain | extreme tension point | fixed value | strain at the extreme compression point |
| FixedStrain | (0, strainLocation) | fixed value | curvature |

First two trial values with the solution between them are found, then the Illinois variant of the method of false position closes in on it.
