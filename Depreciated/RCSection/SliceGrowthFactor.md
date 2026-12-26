Slice Growth Factor {#WBFL_RCSection_SliceGrowthFactor}
========================================================
WBFL::RCSection::CrackedSectionSolver cuts the section into slices whose heights don't need to be uniform. Thinner slices in the compression region and taller (and thus fewer) slices in the cracked tension region, which doesn't contribute anything, make the analysis faster.

The other solvers don't have a slice growth factor. They find out from the materials where slices are needed, see \ref WBFL_RCSection_Slices.

The slice growth factor makes the height of each slice progressively larger (or smaller) over the depth of the section. The slices heights are such that the height of the last slice is a multiple of the height of the first slice. The slice heights vary linearly.

* \f$H\f$ = overall height of the section
* \f$N\f$ = number of slices
* \f$g\f$ = slice growth factor (less than 1 slices get thinner, greater than 1 slices get wider, equal to 1 all slices are the same height)
* \f$h_i\f$ = height of the \f$i^{th}\f$ slice
* \f$h_0\f$ = height of the first slice

The height of the first slice is
\f[ h_0 = \frac{H}{N + \left(\frac{g-1}{N-1}\right)\frac{(N-1)^2 + (N-1)}{2}} \f]

The height of all subsequent slices are
\f[ h_i = \left[1 + \left(\frac{g-1}{N-1}\right)i \right]h_0 \f]