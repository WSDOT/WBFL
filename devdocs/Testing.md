# Unit Testing {#WBFL_Testing}

This page is the unit-test standard for WBFL, EAF and the applications built on them. How to create a test project is described in \ref WBFL_Unit_Tests; errors and logging in \ref WBFL_Error_Handling and \ref WBFL_Logging.

> **Status (December 2026):** this standard has been decided and applies to new and changed code. Coverage baselines for each library are measured as the error-handling work starts; the coverage gate and the conformance checker are *(planned)*.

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
   - for every loader, **damaged files**: a seeded generator deletes, duplicates and moves units and properties, puts text where a number belongs, uses negative, zero and huge counts, out-of-range enum values and unknown names, and truncates files. Each damaged file must load with findings or be rejected with its location, never crash, in the AddressSanitizer configuration. A file that ever crashed the program becomes a test file before the fix (see \ref WBFL_Error_Handling, "Loading files")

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
    - **global state restored** (for example the process-wide LRFD edition, with `BDSAutoVersion`)
12. **No dialogs, and fast:** a library's suite runs in seconds to minutes, so it runs on every build. Failed preconditions don't show a dialog in test hosts, so tests no longer need `Message::EnablePopup(false)`.
13. **Every bug fix starts with a failing test.**
14. **Tests are documentation:** they are usage examples, also for Python and MCP users, and are reviewed like product code.

### Testing failures

~~~
TEST_METHOD(GetGraphBuilder_IndexPastEnd_Precondition)
{
   GraphManager manager;
   manager.AddGraphBuilder(std::make_unique<FakeGraphBuilder>());

   auto e = ExpectThrow<WBFL::System::XProgrammingError>([&] { manager.GetGraphBuilder(1); }); // (planned helper)
   Assert::IsTrue(e.GetReason() == WBFL::System::XProgrammingError::Reason::IndexOutOfRange);
}

TEST_METHOD(SetSpanLength_Negative_RejectedAndNothingChanged)
{
   auto capture = WBFL::System::Logger::Capture();          // (planned) capture sink
   auto before = project.GetSpanLength(0);

   Assert::ExpectException<PGS::XInput>([&] { project.SetSpanLength(0, -10.0); });

   Assert::AreEqual(before, project.GetSpanLength(0));     // state unchanged
   Assert::AreEqual(0u, events.FiredCount());              // no event fired
   Assert::IsTrue(capture.Contains(Severity::Warning, _T("PGS.Edits")));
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
| `Microsoft.CodeCoverage.Console` | line and branch coverage of a test run; `CodeCoverage.h` for exclusions |
| AddressSanitizer (`/fsanitize=address`) | a test configuration run for every step: out-of-bounds access, use after free |
| MSVC Code Analysis, clang-tidy | periodic static analysis (\ref WBFL_Error_Handling, "Enforcement") |

Measuring coverage of a test DLL from a Developer Command Prompt:

~~~
Microsoft.CodeCoverage.Console collect --output Math.cobertura.xml --output-format cobertura ^
   "vstest.console.exe RegFreeCOM\x64\Release\MathUnitTests.dll"
~~~

Not adopted: mutation testing (no Windows tool for C++) and property-based testing libraries (seeded loops written by hand do the job).

## Regression tests

The applications' regression suites (PGSuper's `RegressionTest`) compare whole-program results with saved results. They catch unintended changes in output but don't replace unit tests: a regression difference says *that* something changed, a unit test says *what* is wrong. A full regression run is required before a change is committed, and differences are reviewed in WinMerge.

## Checklist

- [ ] Typical cases, boundaries (at, below, above), combinations and every failure tested
- [ ] Reference values cited, tolerances justified, US and SI where units matter
- [ ] One behaviour per test, named for it; independent, deterministic, no dialogs, global state restored
- [ ] A failing test first for every bug fix
- [ ] 100% line and branch coverage of new and changed code; exclusions have a reason
- [ ] AddressSanitizer configuration clean
