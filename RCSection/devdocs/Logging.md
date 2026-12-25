Logging {#WBFL_RCSection_Logging}
========================================================
The solvers can log the strain compatibility analysis: the problem, each iteration, the result, and the state of every slice. It works in Debug and Release builds, and is switched on while the program runs. See \ref WBFL_Logging for the logging facility.

Everything is logged at the Trace level, so nothing is logged unless it's asked for. Then a record costs one comparison and its values aren't computed.

| Category | Contents |
|---|---|
| `WBFL.RCSection` | the problem, the iterations and the solution of each analysis |
| `WBFL.RCSection.Slices` | for each iteration: the area, centroid, strain, stress and force of each slice, or of each reinforcement layer of a LayeredBeam |

A category's level also applies to the categories below it, so this logs both:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~{.cpp}
WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection"), WBFL::System::LogSeverity::Trace);
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
and this leaves out the slices, which are most of the output:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~{.cpp}
WBFL::System::Logger::SetCategoryLevel(_T("WBFL.RCSection.Slices"), WBFL::System::LogSeverity::Debug);
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Lengths, forces, stresses and moments are in inch, kip, ksi and kip-ft, whatever the system units are. Values marked "system units" are the solver's own, because they are a strain or a curvature depending on the solution method.

A solver that can't find a solution doesn't log it. It throws an XRCSection, and the caller logs it if it isn't handled.
