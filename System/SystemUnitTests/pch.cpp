// pch.cpp: source file corresponding to the pre-compiled header

#include "pch.h"

// When you are using pre-compiled headers, this source file is necessary for compilation to succeed.

// Writes this test DLL's leak report, <DLL name>.leaks.txt, when the tests finish (Debug builds; see System/LeakReport.h)
#include <System/LeakReport.h>
WBFL_TEST_LEAK_REPORT();

// These tests make checks fail on purpose, so a failed check doesn't break into the debugger here.
// OpenCppCoverage runs the tests as a debugger does, and never got past the first break.
#include <CppUnitTest.h>
#include <System/Checks.h>
TEST_MODULE_INITIALIZE(SystemUnitTestsInitialize)
{
   WBFL::Debug::Checks::EnableDebuggerBreak(false);
}
