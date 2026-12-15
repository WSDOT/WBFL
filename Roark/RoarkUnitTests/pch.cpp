// pch.cpp: source file corresponding to the pre-compiled header

#include "pch.h"

// When you are using pre-compiled headers, this source file is necessary for compilation to succeed.

// Writes this test DLL's leak report, <DLL name>.leaks.txt, when the tests finish (Debug builds; see System/LeakReport.h)
#include <System/LeakReport.h>
WBFL_TEST_LEAK_REPORT();
