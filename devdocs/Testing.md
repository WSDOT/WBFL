# Unit Testing {#WBFL_Testing}

This page is the unit-test standard for WBFL, EAF and the applications built on them. How to create a test project is described in \ref WBFL_Unit_Tests; errors and logging in \ref WBFL_Error_Handling and \ref WBFL_Logging.

> **Status (December 2026):** this standard has been decided and applies to new and changed code. Coverage baselines for each library are measured as the error-handling work starts; the conformance checker runs as a build step (\ref WBFL_Error_Handling, "Enforcement"); the coverage gate is *(planned)*.

100% coverage shows that every line ran, not that the answer was checked. So this standard is about values and assertions as well as coverage.

## A. What every public function is tested for

1. **Typical cases:** at least one for each behaviour (each method, each regime, each meaningful path).
2. **Boundaries, explicitly: at, just below and just above each one.**
   - sizes and indices: empty, one, `n-1`, `n`
   - numbers: zero, negative, very large and very small, NaN and infinity where they can arrive
   - **specification boundaries:** edition breakpoints, the applicability limits of code equations, transitions between regimes
   - **continuity at a breakpoint:** the same value from both sides, or the jump is intended and the test says so
3. **Combinations:** decision tables; exhaustive when small, pairwise when large.
4. **Every failure:**
   - each `Reason` of the library's exception
   - each precondition, with its kind and captured values
   - for every edit, the all-or-nothing guarantee: state unchanged, no event fired, the expected record logged (checked with the capture sink)
   - for every loader, **damaged files**: a seeded generator (`XmlMutator` and `CheckLoadRobustness` in `System/XmlMutator.h`; System's `TestCheckedRead.cpp` shows a loader tested this way) deletes, duplicates and moves units and properties, puts text where a number belongs, uses negative, zero and huge counts, out-of-range enum values and unknown names, and truncates files. Each damaged file must load with findings or be rejected with its location, never crash, in the AddressSanitizer configuration. A file that ever crashed the program becomes a test file before the fix (see \ref WBFL_Error_Handling, "Loading files")

## B. How correctness is shown

5. **Independent reference values:** hand calculations, AASHTO and PCI design examples, published results, **with the source cited in the test**. Numbers pasted from the program's own output are a regression check, and the test says so.
6. **Explicit, justified tolerances,** relative or absolute, sized to the reference's precision. No exact floating-point comparison unless exactness is designed in.
7. **Units:** US and SI wherever the code converts units or depends on the unit system.
8. **Invariants and properties** as well as point values: equilibrium, symmetry, monotonicity, round trips (save and load, unit conversion, angle text formatted then parsed), over **seeded** random inputs where useful.

~~~
// Illustration only. Cite the real source, e.g.
// "<reference>, <example or article>: <quantity> = <value> <unit> (published to <precision>)"
TEST_METHOD(ElasticShortening_ReferenceExample)
{
   ...
   Assert::AreEqual(expected_ksi, WBFL::Units::ConvertFromSysUnits(loss, WBFL::Units::Measure::KSI), tolerance_ksi); // tolerance: half the published precision
}
~~~

## C. How tests are written

9. **One behaviour per test,** with a name that says it (`GetHookExtension_TransverseHook90_OverNo8_Precondition`), laid out as set-up, act, check.
10. **Test the public contract, not the implementation,** so refactoring doesn't break tests. Make seams by dependency injection; prefer simple fakes to mocking frameworks.
11. **Independent and deterministic:**
    - no dependence on test order
    - no dependence on the clock, the machine, the locale or the code page
    - files only in a temporary folder
    - **global state restored** (for example the LRFD edition, with `BDSAutoVersion`, or a `SpecificationContext` for a test that needs the settings of a new project)
12. **No dialogs, and fast:** a library's suite runs in seconds to minutes, so it runs on every build. Failed preconditions show no dialog in test hosts.
13. **Every bug fix starts with a failing test.**
14. **Tests are documentation:** they are usage examples, also for Python and MCP users, and are reviewed like product code.

### Testing failures

~~~
TEST_METHOD(GetGraphBuilder_IndexPastEnd_Precondition)
{
   GraphManager manager;
   manager.AddGraphBuilder(std::make_unique<FakeGraphBuilder>());

   auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { manager.GetGraphBuilder(1); }); // System/ExpectThrow.h
   Assert::IsTrue(e.GetReasonCode() == WBFL::System::XProgrammingError::Reason::IndexOutOfRange);
}

TEST_METHOD(SetSpanLength_Negative_RejectedAndNothingChanged)
{
   auto capture = std::make_shared<WBFL::System::CaptureLogSink>(); // System/LogSinks.h
   WBFL::System::Logger::AddSink(capture);
   auto before = project.GetSpanLength(0);

   Assert::ExpectException<PGS::XInput>([&] { project.SetSpanLength(0, -10.0); });

   Assert::AreEqual(before, project.GetSpanLength(0));     // state unchanged
   Assert::AreEqual(0u, events.FiredCount());              // no event fired
   Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("PGS.Edits"), _T("")));
}
~~~

## D. Measured goals: the definition of done

15. **100% line and branch coverage of new and changed code.**
    - An exclusion is marked `// coverage: <reason>` (and with `CodeCoverage.h`'s exclusion macros), and the checker lists them.
    - **Baseline and ratchet:** each library's coverage is measured once; it never goes down; when the library is brought in line with \ref WBFL_Error_Handling it is raised to 100%.
    - COM libraries that are being deleted or ported aren't covered first; their native replacements are built to 100%.
    - MFC user-interface code moves its logic into MFC-free, testable code; the thin MFC layer that remains is excluded with a reason.
16. **100% of reasons and precondition kinds tested,** and every edit path tested for rollback. The checker counts them.
17. **No test without a check.** The checker flags test methods with no assertion.
18. **Every work item lists its test deliverables,** and the coverage report is part of its done criteria.

## Tools

All of these come with Visual Studio Professional.

| Tool | Use |
|---|---|
| Microsoft Native Unit Test Framework | the tests (\ref WBFL_Unit_Tests) |
| OpenCppCoverage | line coverage of the unit tests (`Testing\Run-Coverage.ps1`, below, installs it). It doesn't measure branches. |
| AddressSanitizer (`/fsanitize=address`) | the unit tests run under it for every step: out-of-bounds access, use after free (below) |
| MSVC Code Analysis, clang-tidy | periodic static analysis (\ref WBFL_Error_Handling, "Enforcement") |

Visual Studio's own coverage tools (`Microsoft.CodeCoverage.Console`, vstest's "Code Coverage" collector) don't work for WBFL: they measure the test DLL but not the library DLL it tests, and they can't instrument a library that isn't linked with `/PROFILE`. `Run-Coverage.ps1` uses OpenCppCoverage instead, which reads the PDBs of the normal Debug build.

Not adopted: mutation testing (no Windows tool for C++) and property-based testing libraries (seeded loops written by hand do the job).

### Running the unit tests from a script

Test Explorer is the everyday way to run the tests. Three scripts in `Testing` run them for the periodic checks and the coverage report, and Visual Studio's Tools menu runs them (below), so their options don't need remembering:

| Script | Tools menu | What it does |
|---|---|---|
| `Run-UnitTests.ps1` | WBFL Unit Tests and Leak Check | Runs the unit tests of the last Debug build (build WBFL.sln first), each test DLL in its own process, and lists the tests that failed and the test DLLs that leaked (leak reports, below). `-Configuration Release` runs the Release tests, without a leak check; `-TestCaseFilter` narrows the run. |
| `Run-ASanUnitTests.ps1` | WBFL Unit Tests under ASan | Builds the committed code with AddressSanitizer in a separate folder and runs the unit tests (below). The first run takes as long as a full build. |
| `Run-Coverage.ps1` | WBFL Unit Test Coverage (asks for the arguments) | Runs unit tests of the last Debug build under OpenCppCoverage and writes an HTML report (`RegFreeCOM\x64\Debug\Coverage\html\index.html`), the line coverage of each file, and every changed line (since `-Base`, default `HEAD`: the uncommitted changes) that no test runs. `-Library Math` measures one library (its test DLL and `WBFL<Library>.dll`); without it, all of them. A line that ends with `// coverage: <reason>` is listed as excluded, and so is a closing brace that doesn't run right after one (the end of a switch or function, which the compiler places after the excluded code); the totals don't count excluded lines. Code generated from XML schemas (`Schema` folders, such as `Units\Schema`) isn't measured. On first use it installs OpenCppCoverage for the current user, without administrator rights: the pinned setup program, checked against the SHA-512 in the script. OpenCppCoverage runs the tests under a debugger, so a `CHECK` that a test triggers breaks into it and the run carries on; the script judges the tests by vstest's results. |

Each lists what went wrong as `file(line): error: ...` lines, which the Output window opens on a double-click, and exits with 1 if anything failed. The command lines on this page are for PowerShell; in a Command Prompt, write `%ARPDIR%` in place of `$env:ARPDIR`.

#### Adding them to the Tools menu

Once per computer. Importing a `.vssettings` file replaces Visual Studio's whole External Tools list, so `Testing\New-ToolsMenuSettings.ps1` writes one from the list the computer already has, with the three WBFL tools added:

1. Run `powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Testing\New-ToolsMenuSettings.ps1"`. It writes `WBFL Test Tools.vssettings` on the Desktop (`-Path` chooses another file; `-Version` another Visual Studio) and lists the tools in it. If all three tools are already there, it says there is nothing to import.
2. In Visual Studio, **Tools > Import and Export Settings...**, **Import selected environment settings**, **No, just import new settings**, **Browse...** to the file, leave only **All Settings > General Settings > External Tools** ticked, and **Finish**. The three tools are then on the Tools menu.

The script reads `CurrentSettings.vssettings`, which Visual Studio writes when it closes, so a tool added since then is missing from the file: close Visual Studio before running the script, or add the three tools by hand instead. By hand, in **Tools > External Tools...**, **Add** each of these, with the same values except the title and script name:

| Field | Value |
|---|---|
| Title | `WBFL Unit Tests and Leak Check` (or `WBFL Unit Tests under ASan`, or `WBFL Unit Test Coverage`) |
| Command | `%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe` |
| Arguments | `-NoProfile -ExecutionPolicy Bypass -Command "& (Join-Path $env:ARPDIR 'WBFL\Testing\Run-UnitTests.ps1')"` (or `Run-ASanUnitTests.ps1`, or `Run-Coverage.ps1`) |
| Initial directory | (empty) |
| Use Output window | checked |
| Prompt for arguments | checked for `WBFL Unit Test Coverage` only: type e.g. `-Library Math`, or nothing for every library |

The entries stay in Visual Studio's settings; they don't need to be added again after an update.

### Running the unit tests under AddressSanitizer

`Testing\Run-ASanUnitTests.ps1` builds WBFL with AddressSanitizer and runs every unit test DLL:

~~~
powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Testing\Run-ASanUnitTests.ps1"
~~~

- The ASan build goes in a separate git worktree, `ASAN\WBFL` next to `%ARPDIR%` by default (`-Root` chooses another folder), so it never replaces the normal Debug build that the applications use. It builds a commit (`-Commit`, default `HEAD`): commit a change before testing it this way. The first run creates the worktree and builds everything; later runs rebuild what changed.
- It is a Debug x64 build with `/p:EnableASAN=true`. `Directory.Build.targets` turns off the run-time checks (`/RTC`) and Edit and Continue (`/ZI`) that ASan can't be combined with, and the standard library's container annotations (`_DISABLE_STL_ANNOTATION`), because the prebuilt Boost libraries don't have them and every library linked together must agree. ASan still catches reads and writes outside allocated memory, use after free and double frees; it doesn't catch access to a vector's or string's unused capacity.
- An ASan error fails the test at the line that touched the wrong memory. The reports are in the worktree's `ASanLogs` folder, and the script lists them.
- A test that fails because of a known memory bug that isn't fixed yet is listed in `Testing\ASanKnownFailures.txt`, with the bug, and skipped, so every run is pass or fail. Remove the line when the bug is fixed.
- `-NoBuild` reruns the tests of the last build; `-TestCaseFilter` narrows them (e.g. `FullyQualifiedName~TestLogger`); `-MaxCpuCount` limits how many projects build at once on a computer short of memory.
- ASan finds memory that is used wrongly, not memory that is never freed: on Windows it has no leak detector (LeakSanitizer is Linux only). Leaks are found by the leak report, below (it doesn't work in an ASan build, which replaces the debug heap; `Run-UnitTests.ps1` checks for leaks).

### Leak reports

Every unit test DLL turns on the C run time's leak report in its `pch.cpp` (`System/LeakReport.h`):

~~~
#include <System/LeakReport.h>
WBFL_TEST_LEAK_REPORT();
~~~

- `Run-UnitTests.ps1` reads the reports and lists each test DLL that leaked; in Test Explorer, look at the files.
- In a Debug build, when the test process exits, the C run time lists every block allocated with `malloc` or `new` that was never freed, in `<test DLL name>.leaks.txt` next to the DLL (`%ARPDIR%\WBFL\RegFreeCOM\x64\Debug`) and in the debugger's Output window. The file is rewritten by each run and gets only what is reported after the tests finish (messages written as the DLLs unload, then the leaks): **without a "Detected memory leaks!" line, nothing leaked.** Release builds do nothing.
- Each leaked block shows its allocation number, `{1234}`. To find where it was allocated, call `_CrtSetBreakAlloc(1234)` at the start of the test module and rerun under the debugger.
- An object that is deliberately never freed (state that must survive static destruction, like the logger's) is created inside a `WBFL::Debug::UntrackedAllocations` scope, so it isn't reported. The logger's flight recorder is freed when the test DLL unloads (`Logger::ReleaseMemory`), before any dump.
- The report covers the whole test process: a leak can come from the library under test or from a library it uses. Run each test DLL in its own process, as `vstest.console` does, for a report of one library. If several test DLLs share a process (Visual Studio's Test Explorer may do that), the last of them to unload writes the report for all of them, and the others' files say so.
- In a test DLL that uses MFC (EAF, Graphing, ReportManager), the report is MFC's: MFC dumps the leaks when it unloads and turns off the C run time's later dump. Other DLLs' static objects that are freed after MFC unloads appear in it, so treat a block reported by those DLLs as a lead to check, not proof of a leak.

## Regression tests

The applications' regression suites (PGSuper's `RegressionTest`) compare whole-program results with saved results. They catch unintended changes in output but don't replace unit tests: a regression difference says *that* something changed, a unit test says *what* is wrong. A full regression run is required before a change is committed, and differences are reviewed in WinMerge.

## Checklist

- [ ] Typical cases, boundaries (at, below, above), combinations and every failure tested
- [ ] Reference values cited, tolerances justified, US and SI where units matter
- [ ] One behaviour per test, named for it; independent, deterministic, no dialogs, global state restored
- [ ] A failing test first for every bug fix
- [ ] 100% line and branch coverage of new and changed code; exclusions have a reason
- [ ] AddressSanitizer configuration clean
