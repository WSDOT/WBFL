// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#pragma once

// add headers that you want to pre-compile here
#include <Units/Units.h>

// The UnitsXML schema types are exported from WBFLUnits and derive from std::wstring, so the DLL exports
// std::wstring's members too. Every test file sees them as imported (none defines its own copy), or the
// link finds them twice.
#include "..\Schema\WBFLUnits.hxx"

