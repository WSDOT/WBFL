// pch.cpp: source file that includes just the standard includes
#include "pch.h"

// Writes this test DLL's leak report, <DLL name>.leaks.txt, when the tests finish (Debug builds; see System/LeakReport.h)
#include <System/LeakReport.h>
WBFL_TEST_LEAK_REPORT();
