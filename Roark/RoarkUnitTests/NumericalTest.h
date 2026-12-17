#pragma once

#include <utility>
#include <vector>

namespace RoarkUnitTests
{
   void Test_Numerical(const WBFL::Beams::RoarkBeam& beam);

   /// Checks that a beam's results agree with each other: shear = dM/dx, rotation' = M/EI and deflection' = rotation
   /// (by central differences away from the breaks), rotation and deflection are continuous at the breaks, the
   /// reactions balance the total load and match the steps in the shear at the supports, the end results are the
   /// values at the supports (no deflection, no moment reaction), and a clone gives the same results.
   /// \param totalLoad the beam's total load (positive upward)
   /// \param supports the locations of the left and right supports
   /// \param breaks the locations where the shear or moment has a step or a kink (supports, load ends, point loads)
   void Test_Consistency(const WBFL::Beams::RoarkBeam& beam, Float64 totalLoad, std::pair<Float64, Float64> supports, const std::vector<Float64>& breaks);
}
