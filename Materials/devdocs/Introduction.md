Introduction {#WBFL_Materials}
================
This library provides the WBFL Engineering Services Layer with engineering materials modeling services.

The engineering material modeling services provides product models for common civil engineering materials like concrete and steel.

The sign convension used for the material models is compressive stresses and strains are less than zero and tensile stresses and strains are greater than zero.

## Stress-strain models

Stress-strain models implement WBFL::Materials::StressStrainModel. ComputeStress() gives the stress for a strain, and GetStrainRanges() describes the shape of the curve: the ranges of strain where the stress is zero, constant, linear, or nonlinear. The solvers of the RCSection library use it to put slices where they are needed, see \ref WBFL_RCSection_Slices.

For a new model, override GetStrainRanges() if a part of the curve isn't nonlinear, or if the stress jumps at a strain. Each range starts where the one before it ends. The first range starts at -Float64_Max and the last one ends at Float64_Max. The unit test TestStrainRanges checks that the ranges agree with ComputeStress(); add new models to it.

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_Units "Units" and \ref WBFL_Types "WBFLTypes".
