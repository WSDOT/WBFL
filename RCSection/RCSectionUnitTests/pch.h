// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#pragma once

// add headers that you want to pre-compile here
#include <RCSection\RCSection.h>
#include <Units\Units.h>
#include <Materials/Materials.h>

/// Compares a result with its reference value, which comes from a solution with 2000 slices of equal height.
/// The solvers must be this accurate with the number of slices the tests use.
inline bool IsClose(Float64 value, Float64 reference)
{
   constexpr Float64 accuracy = 0.0025; // 0.25%
   constexpr Float64 zero = 1.0e-4;
   return fabs(value - reference) <= Max(accuracy * fabs(reference), reference == 0.0 ? zero : 0.0);
}
