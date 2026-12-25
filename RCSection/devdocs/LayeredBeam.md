Layered Beams {#WBFL_RCSection_LayeredBeam}
========================================================
WBFL::RCSection::LayeredBeam models a beam of any symmetric shape, with an optional slab and with its reinforcement in layers. It has two solvers:

| Solver | Result |
|---|---|
| WBFL::RCSection::LayeredBeamCapacitySolver | nominal moment capacity, with the stress in each layer |
| WBFL::RCSection::LayeredBeamCrackedSectionSolver | depth of the neutral axis and moment of inertia of the cracked section |

Use it when the LRFD rectangular stress block is wanted, or when the stress in each layer matters. WBFL::RCSection::RCSolver is simpler, but it lumps the reinforcement together. WBFL::RCSection::MomentCapacitySolver analyzes sections of any kind, with bending about any axis.

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~{.cpp}
using namespace WBFL::RCSection;

LayeredBeam beam(WBFL::Geometry::Rectangle(WBFL::Geometry::Point2d(0, 0), 12.0, 24.0), 4.0); // 12 x 24 in, 4 ksi
beam.AddRebar( 3.0, 2.0, 29000.0, 60.0);
beam.AddRebar(21.0, 4.0, 29000.0, 60.0);

auto capacity = LayeredBeamCapacitySolver::Solve(beam);
Float64 Mn = capacity.GetMn();
Float64 fs = capacity.GetLayer(1).Stress;

auto cracked = LayeredBeamCrackedSectionSolver::Solve(beam, 29000.0 / 8); // modular ratio of 8
Float64 Icr = cracked.GetMomentOfInertia();
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Depths are measured from the top of the section, which is the compression side. Model a beam in negative bending upside down.

Moment capacity
----------------
* The concrete strain at the top of the section is 0.003, and strains vary linearly over the depth.
* The concrete has the LRFD rectangular stress block. The whole section is taken to be made of the weaker of the slab and beam concrete. That is conservative: a rectangular stress block isn't reliable when it covers two concretes of different strengths. When an accurate strength is needed for such a section, use WBFL::RCSection::MomentCapacitySolver. See "Flexural Strength of Reinforced and Prestressed Concrete T-Beams", Seguirant, S., Brice, R., and Khaleghi, B., PCI Journal, January-February 2005, pp. 44-73.
* The stress in a layer comes from its strain, plus its initial strain for strand. In tension it's limited to the development factor times the strength.
* The concrete displaced by reinforcement in compression isn't deducted.

Strand uses the power formula. Don't combine an initial strain with WBFL::Materials::LRFDPrestressModel: that formula, \f$ f_{ps} = f_{pu}(1 - k c/d_p) \f$, already includes the effect of the prestress.

Cracked section
----------------
Only the concrete above the neutral axis is counted. A layer counts as \f$ nA_s \f$ in tension and as \f$ (n-1)A_s \f$ in compression, where it takes the place of concrete, both times its development factor. Give the modulus of elasticity that belongs to the modular ratio: \f$ E_s/n \f$, or \f$ E_s/2n \f$ for permanent loads.

Finding the neutral axis
-------------------------
In both analyses the compression grows and the tension becomes smaller as the neutral axis moves down, so there is one solution. It's found with WBFL::Math::BrentsRootFinder. The search ends when the depth is known, not when the forces are equal: with a material that has a jump in its stress-strain curve, such as WBFL::Materials::LRFDPrestressModel at zero strain, there may not be a depth where they are.

The neutral axis is below the section if nearly all of the concrete is needed to balance a large prestress. If all of the concrete isn't enough, XRCSection is thrown with the reason NeutralAxisNotBounded.

A section without developed reinforcement has no capacity and nothing is left of it when it cracks. Its solutions are zero.
