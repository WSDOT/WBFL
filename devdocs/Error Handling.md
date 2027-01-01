# Error Handling {#WBFL_Error_Handling}

This page is the standard for errors, checks, validation and state changes in WBFL's libraries, in EAF and in the applications built on them (PGSuper, PGSplice, TOGA, XBeamRate, BEToolbox, ...). Logging is described in \ref WBFL_Logging and unit testing in \ref WBFL_Testing. An application's own documentation describes only what it adds.

> **Status (December 2026):** this standard has been decided but is still being implemented. Names marked *(planned)* don't exist yet; they arrive with the System and EAF work that follows this page. Until a library has been brought in line, its code may still do things this page says not to do. New code follows this page.

A user has reported an error? \ref WBFL_Reported_Errors goes through it step by step.

## The model

Every operation is either an **edit** (it changes input) or a **query** (it reads input and computes). Both end at a **boundary** that belongs to the host (the UI, the command line, a script, a server).

~~~
EDIT   caller -> input owner (e.g. PGSuper's ProjectAgent)
               |- check the argument -------------- wrong on its own -> reject: nothing changed
               |- edit scope opens: snapshot, hold events
               |- step 1 ... step n --------------- a step fails ----> roll back, cancel events, rethrow
               '- commit: log the edit, fire the held events once
                    '- event sinks: invalidate caches, mark views and validation stale (never compute)

QUERY  caller -> agent
               |- validate the model (read-only, tiered) -> ValidationReport -> Status Center (a view of it)
               |      errors -> XUnwind(ModelHasErrors), naming the findings
               |- compute with WBFL libraries ---- library exception -> translate: XUnwind(reason, cause)
               '- cache the result (a guard invalidates it if anything fails)

BOUNDARY (one per host) -> log the failure once -> tell the user/caller in their terms -> UNWIND or SHUTDOWN
~~~

## Principles

1. **Every operation ends in exactly one outcome** (table below). Each outcome has one mechanism, one log severity and one way of reaching the user or caller.
2. **Detect where the knowledge is, decide where the context is, report at the boundary.** Libraries detect problems and throw with data. Agents translate into the application's terms. The host's boundary logs and notifies. **Log or throw, never both:** an exception is logged once, by the boundary that handles it.
3. **State changes are transactional.** An edit completes, or leaves everything as it was. Calling a setter is a transaction, whether it runs directly or through EAF's transaction objects. **Events describe committed changes only.** Event sinks only invalidate and mark; computation is lazy.
4. **Validation reads, reports and never changes anything.**
5. **The core has no MFC.** Exceptions, validation, edit scopes, events, logging and notifications work in any host. Only the UI host's boundary and notifications use MFC.
6. **One record of what happened** (see \ref WBFL_Logging).
7. **Simple for developers:** a handful of tools (see "The toolkit"); boundaries, failure logging, rollback and event handling need no per-call code.
8. **Defensive programming:** preconditions, postconditions and invariants are checked at run time, and `static_assert` is used where a check can be made at compile time.

## Outcomes

| Outcome | Example | Who can fix it | Mechanism | Logged at | UI shows | API caller (Python, MCP) gets |
|---|---|---|---|---|---|---|
| Success with findings | unusual skew; a very deep fill | the user, in their own time | `ValidationReport` -> Status Center | Info/Warning when an item appears or clears | Status Center items | the report |
| **Rejected** (nothing changed) | negative span length; unknown library entry; an edit that leaves the piers out of order | whoever supplied the value | the input owner throws its input exception (application) or the library's reason (library input) | Warning | a message at the point of input | `InputError` with reason, where, value |
| Lookup that may legitimately fail | find by name | the caller | `Find...()` returns `nullptr`/`std::nullopt` | - | - | `None` |
| **Request failed** (UNWIND) | model has errors; no convergence; outside the range of a code equation | the user (input) or developers | the library's exception, translated by the agent into the application's `XUnwind` (keeping the cause) | Error, plus the flight recorder | the application's message | `RequestFailed` with reason and cause |
| **Fatal** (SHUTDOWN) | a required component can't be created; corrupt state | developers | the application's `XShutDown` | Critical, plus the flight recorder and a crash dump | save prompt, then quit | `FatalError`; the document is discarded |
| Programming error | bad index; null; called in the wrong state (never data read from a file: that's a rejected file) | the caller's programmer | `PRECONDITION` -> `XProgrammingError` (always on) | Error, plus the flight recorder | "An internal error occurred..." | depends on the kind (see "Hosts and boundaries") |
| Internal invariant | a library's own state is inconsistent | library developers | `CHECK` (Debug only) | Error in Debug builds | - | - |
| **Unknown** (a bug) | anything else reaching a boundary | developers | the boundary's last catch | Critical, plus the flight recorder and a crash dump | as for a programming error | `ProgrammingError` |

An unknown exception at a boundary is treated as a programming error: it's logged at Critical with the flight recorder and a crash dump, and API callers get `ProgrammingError`. What the program does next depends on whether its state can be shown to be still valid ("After an unexpected error"). A command-line run always ends, with exit code 2. Crashes (access violations, stack overflows) are not exceptions; they go to the unhandled-exception filter, which writes a crash dump (\ref WBFL_Logging, "Files").

## Exceptions

### Rule zero

**WBFL exceptions never reach the user as text.** Users shouldn't be able to tell that WBFL is used. A library exception carries **structured data**: a reason, plus context such as IDs, locations and values. Its message text is written for developers and the log. The **application** writes what the user reads.

### The hierarchy

~~~
std::exception
'- WBFL::System::XBase
   |- library exceptions: XFEA2D, XLRFD, XCoordGeom, ...          (input and calculation failures)
   |- WBFL::System::XProgrammingError                           (PRECONDITION)
   |- WBFL::EAF::XUnwind            recoverable: the request failed, nothing changed
   |    '- application classes, e.g. PGS::XInput, PGS::XUnwind
   '- WBFL::EAF::XShutDown          unrecoverable: the document can't be trusted
        '- application classes, e.g. PGS::XShutDown
~~~

- `XBase` derives from `std::exception`, so one `catch (const std::exception&)` at a boundary covers WBFL and standard-library exceptions alike.
- `what()` returns the message as **UTF-8**. It is built the first time it's called, cached, never throws, and falls back to a fixed ASCII text if building fails. For wide text (a `CString` or `std::wstring`), use `GetErrorMessage()`. **Never convert `what()` with the ANSI code page** (`CString(e.what())`, `A2T(e.what())`): characters are lost and the result varies between machines. The UI never shows `what()` anyway (rule zero).
- `XUnwind` and `XShutDown` (`EAF/EAFExceptions.h`) are native, thrown by value, and live in MFC-free code next to the broker. They replace MfcTools' `CXUnwind`/`CXShutDown`, which the UI boundary accepts until nothing throws them.
  - Both carry **the application's message for the user** (`GetUserMessage()`, virtual, and `SetUserMessage()`); an application's class usually overrides `GetUserMessage()` with its message table. An empty message means the host shows its generic one.
  - `XUnwind::GetLogSeverity()` is Error; an application's rejection class (`PGS::XInput`) overrides it to return Warning.
  - `XShutDown::AttemptSave()` says whether the host offers to save before closing (true unless `SetAttemptSave(false)`, for when the data itself may be damaged).
  - Reasons: `XUnwind` General, ModelHasErrors; `XShutDown` General, ComponentCreationFailed, CorruptState. Applications add their own on their own classes.

### One exception class per library

Each library has **one** exception class, built on the System template `XBaseT<Derived, ReasonT, Base = XBase>` (`System/Exception.h`). The template supplies:

- `GetReason()` and a typed `GetReasonCode()`
- a message table (developer text for each reason): override `GetReasonText()`
- **context fields**: name/value pairs that logging writes out (`GetContext()`, `AddContext()`, `FindContextValue()`); a value is formatted as text when the field is made, by `ToContextString`
- an optional **cause**: the exception it translated, kept as a `std::exception_ptr`, so the log shows the whole chain (`GetCause()`; `GetErrorMessage()` and `what()` end with "Caused by: ...")
- file and line, recorded by the library's `THROW_<LIB>` macro, built on `WBFL_THROW`

Reasons are always an `enum class`, used as the class's nested `Reason`. Integer constants, string reasons, bit-flag `#define`s and plain enums are not used. Numbers that must match an old COM HRESULT are kept only while a COM wrapper needs them, and the mapping lives in the wrapper.

C++ can't name a class's nested type in its own base-class list, so the enum is declared just before the class and made its `Reason` with a type alias. `XProgrammingError`, `XStructuredLoad` and `XStructuredSave` in System are built this way:

~~~
namespace WBFL::FEA2D
{
   enum class XFEA2DReason { InvalidModel, MissingJoint, MissingMember, UnstableStructure /* ... */ };

   class FEA2DCLASS XFEA2D : public WBFL::System::XBaseT<XFEA2D, XFEA2DReason>
   {
   public:
      using Reason = XFEA2DReason;
      using XBaseT::XBaseT;
      std::_tstring GetReasonText() const override; // the message table
   };
}

#define THROW_FEA2D(reason, ...) WBFL_THROW(WBFL::FEA2D::XFEA2D, reason, __VA_ARGS__)

// throwing, with context
THROW_FEA2D(MissingJoint, {{_T("member"), memberID}, {_T("joint"), jointID}});

// translating, with the cause kept
catch (const WBFL::FEA2D::XFEA2D&)
{
   throw PGS::XUnwind(PGS::XUnwind::Reason::AnalysisFailed, _T(__FILE__), __LINE__, {}, std::current_exception());
}
~~~

A class built on `XBaseT` can itself be the `Base` of another (EAF's `XUnwind` and an application's `PGS::XUnwind`); a handler for the base class catches both, and `GetReason()` gives the most-derived class's reason.

### What to throw, and when

| Situation | Do this |
|---|---|
| The caller broke the API contract (bad index, null, wrong state) | `PRECONDITION` (see "Checks") |
| Input or a calculation failed in a way the caller couldn't prevent (no convergence, a value outside a code equation's range) | throw the library's exception with a reason and context |
| A lookup may legitimately find nothing | `Find...()` returning `nullptr`/`std::nullopt` (see "Lookups") |
| A standard-library function may throw (`std::vector::at`, allocation) | let it propagate |

**WBFL code never throws `std::` exceptions itself** (`std::invalid_argument`, `std::runtime_error`, ...). A string is all they carry: no reason, context, file or line.

### No pass/fail results

**A function returns only if it did its job. Otherwise it throws.** A `bool` that reports success is easy to ignore (a Release build does so silently when the call is in `VERIFY`), says nothing about what went wrong, and lets the caller carry on without the result. The same goes for `HRESULT`s and status codes.

| Instead of returning `false` when | Do this |
|---|---|
| the caller broke the contract (unknown ID, wrong state) | `PRECONDITION`; return `void` or the result |
| the input is bad, or the request can't be done | throw, with a reason and context; return `void` or the result |
| there isn't one, and that's a normal outcome | `Find...()` returning `std::optional`, `nullptr` or `INVALID_INDEX`, not a `bool` with an output argument |
| nothing (the function always returns `true`) | return `void` |

Return `bool` only for an **answer**: a yes/no question (`IsSupported()`, `Passed()`), whether an event was handled, OK or Cancel in a dialog, or whether there was something to remove. The comment says what the answer is, not "true if successful".

Interfaces that others dictate (MFC overrides, COM) keep their return types. The code behind them follows this rule and translates at the edge.

### Catching

- **Throw by value, catch by `const` reference.** Never throw or catch a pointer. The only exception is MFC's `CException` types, which MFC throws by pointer; they stay in the UI layer and are released with `pEx->Delete()`, never `delete`.
- `catch (...)` only at a boundary, and in RAII guards that rethrow.
- A function that turns a failure into an empty result (`std::optional`), or into the result an MFC or COM interface requires, catches the **specific** exception, never everything.
- Rethrow with `throw;`, never `throw e;` (which copies and can slice).
- Translate with the cause attached: the application's exception takes the current exception as its cause.
- **Don't log what you throw or rethrow.** Only the boundary that ends the exception's journey logs it.
- **Catch order:** catch WBFL exceptions before `std::exception`. Since `XBase` derives from `std::exception`, a `catch (const std::exception&)` placed first also catches WBFL exceptions.

### noexcept and nodiscard

- Functions that can't fail are `noexcept`.
- **A function with a precondition is not `noexcept`.** A precondition throws, and throwing from a `noexcept` function calls `std::terminate`: a programming error becomes a crash in every host.
- Functions that return results are `[[nodiscard]]`.

## Checks

### PRECONDITION

`PRECONDITION` checks an API contract. It is **always on**, in Debug and Release, and throws `XProgrammingError`.

- **Values are captured.** For a simple comparison, the failure records the condition and both operands: "`idx < m_Bundles.size()` failed: 7 < 5" (`XProgrammingError::GetCondition()`, `GetValues()`, `GetFunction()`).
- **Typed forms** say which contract failed. Each throws `XProgrammingError` with the **kind** as its reason, the values as context fields and the function name:

| Macro | Kind | A Python caller gets |
|---|---|---|
| `PRECONDITION_INDEX(i, count)` | IndexOutOfRange | `IndexError` |
| `PRECONDITION_RANGE(v, lo, hi)` | OutOfRange | `ValueError` |
| `PRECONDITION_NOT_NULL(p)` | NullArgument | `ValueError` |
| `PRECONDITION_FOUND(found, key)` | NotFound | `KeyError` |
| `PRECONDITION(cond)` | General | `ProgrammingError` |

`PRECONDITION_INDEX` and `PRECONDITION_RANGE` compare signed and unsigned integers by value (a negative index is out of range), and `PRECONDITION_RANGE` treats NaN as out of range. `PRECONDITIONX(cond, text)` is a plain precondition with your own text and no value capture.

Use the typed form whenever one fits; the conformance checker flags plain `PRECONDITION`s that look like an index, range or null check.

- **Compound conditions:** a top-level `&&` or `||` doesn't compile, because capturing values would lose short-circuiting (`p && p->IsValid()` would call `p->IsValid()` on a null `p`). Split it into two preconditions, use `PRECONDITION_RANGE`, or wrap it in extra parentheses: `PRECONDITION((a && b))` is checked without capturing values.
- **No dialog, except where the host asks for one.** By default a failed precondition breaks into the debugger if one is attached (Debug builds) and otherwise just throws. The **UI host** (EAF's `CEAFApp`) turns on a dialog for interactive Debug runs with no debugger attached, with `WBFL::Debug::Checks::EnablePreconditionDialog(true)`; its *Retry* button attaches a debugger with the stack intact and *Ignore* throws. Command-line, test, script and server hosts never show it, and Release builds never do. Under "Debug Tests", a test of a precondition breaks into the debugger before the precondition throws; continuing lets the test pass. A test project that tests many failed checks turns the break off with `WBFL::Debug::Checks::EnableDebuggerBreak(false)` in its `TEST_MODULE_INITIALIZE` (as `SystemUnitTests` does); it is on by default. A tool that runs the program as a debugger, such as OpenCppCoverage, would otherwise stop at every failed check.

~~~
const GraphBuilder& GraphManager::GetGraphBuilder(IndexType index) const
{
   PRECONDITION_INDEX(index, m_GraphBuilders.size());
   return *m_GraphBuilders[index];
}
~~~

### CHECK

`CHECK` checks a library's own invariants. It runs in Debug builds only, reports through `Logger` at Error (and to the debugger's output) and breaks into an attached debugger; it shows no dialog and doesn't throw. It is not for checking a caller's arguments (use `PRECONDITION`) or bad data from a file (that's input: reject it or report it).

### Not used

- Raw `assert`, `ASSERT` and `ATLASSERT`, except in MFC framework code that hasn't been converted yet. An assert that guards a public function's arguments becomes a `PRECONDITION` or input validation; any other assert becomes a `CHECK`.
- `Debug::Diagnostics` (`WATCH`, `WARN`) and `Debug::LogContext`: use `Logger` categories at Debug or Trace instead.

## Lookups: Find and Get

The naming rule itself, with how to choose between the two and the exceptions to it, is in \ref WBFL_Find_And_Get. This section covers what each does when the item is missing.

- `Find...()` returns nothing when the item isn't found: `nullptr` or `std::nullopt`. Python callers get `None`. Use it wherever "not found" is a legitimate result, e.g. a name read from a file.
- `Get...()` requires the item to exist. A missing item is a programming error: a precondition with the NotFound kind (Python `KeyError`).
- A lookup by index is never a legitimate "not found": `PRECONDITION_INDEX`.
- Parsing text that came from a file is a `Find`: the library doesn't judge files. The loader decides that an unknown value means a bad file and throws its own load error.

~~~
if (auto edition = BDSManager::FindEdition(strEdition.c_str()))   // (planned name)
{
   criteria.Edition = *edition;
}
else
{
   THROW_LOAD(InvalidFileFormat, pLoad);
}
~~~

## Loading files

Every file a BridgeLink application, plug-in or extension reads (project files, templates, library files, configuration packages, an extension's own data) is XML that people can and do edit by hand. **A file is input from outside**, like a value typed in a dialog: a bad file is rejected or reported, never a crash.

- **Data read from a file never reaches a `PRECONDITION`.** Values read from a file are checked before they index, size or select anything: a count against a sane maximum before allocating, an index against what it indexes, an enum value against the enum's values, a name with a `Find...()`. A failed check is a **load error**, thrown as `XStructuredLoad` with a reason (`InvalidFileFormat`, `MissingProperty`, `BadValue`, `BadVersion`, ...), never `XProgrammingError`.
- **Load errors say where.** `XStructuredLoad` carries the location as context fields: the open units with their indices (`units`, e.g. "Bridge > Span[2] > Girder", from `IStructuredLoad::GetUnitPath()`, which `THROW_LOAD` records when it is given a `WBFL::System::IStructuredLoad`), the unit's `version`, the property and the text found (`property`, `text`, with the checked reads), and the `line` and `column` when the parser knows them (XML syntax errors). The application writes the message ("The file can't be opened: line 1234, Bridge > Span 3 > Girder B: 'NumStrands' is 'abc', a number was expected"); the log records it at Warning with the file's path, the file's version and the program's version.
- **Readable but inconsistent data is reported, not rejected:** after loading, the same validators that check edits run on the loaded model, and their findings go to the Status Center (see "Validation").
- **Checked reads** (`System/CheckedRead.h`) make the checks short. Each throws `XStructuredLoad` with the loader's file and line and the location in the file:

  | Function | Reads | Throws |
  |---|---|---|
  | `Read(pLoad, name, &value)`, `Read<T>(pLoad, name)` | a required property | `MissingProperty` if it isn't the next item |
  | `ReadOptional<T>(pLoad, name)` | a property that may be absent (one added in a later version); `std::nullopt` if it isn't there | |
  | `ReadEnum(pLoad, name, {a, b, ...})`, `ReadEnum(pLoad, name, first, last)` | an enumerator saved as its integer value | `BadValue` if it isn't one of the values |
  | `ReadCount(pLoad, name, max)` | a count, before anything is sized by it | `BadValue` unless 0 <= count <= max |
  | `ReadIndex(pLoad, name, count)` | an index | `BadValue` unless 0 <= index < count |
  | `BeginRequiredUnit(pLoad, name)` | a required unit; returns its version | `MissingProperty` if it isn't the next item |

  All of them, and `IStructuredLoad::Property` itself, throw `BadValue` when a property is there but its text isn't a value of the type read (text where a number belongs, a number too large for a 32- or 64-bit type); `Property` returns false, leaving the value unchanged, only when the property isn't the next item. Numbers and unit versions are read in the "C" locale, as `StructuredSaveXml` writes them. **Every value that loaded before loads the same way**, so existing files keep working: a negative for an unsigned type wraps (older versions write "not used" markers such as `INVALID_INDEX` as -1, which reads back as the largest value), a 16-bit value is read as 32 bits and truncated, an empty real number is 0, "1.#INF"-style values from old files read as before, and a unit version is the number it starts with (some older files have versions such as "08.08.02.40"; a decimal comma is read as a point). A loader checks such values itself: `ReadIndex` and `ReadCount` reject -1, so a "not used" index is read as it is today and compared with `INVALID_INDEX`.
- **Ignoring a read is a warning** in a project whose loaders are converted: setting `WBFLCheckedReads` to `true` in the project (`WBFL.props` then defines `WBFL_CHECKED_READS`) makes `IStructuredLoad::Property` `[[nodiscard]]` there. System, psgLib, the ProjectAgents of PGSuper and XBeamRate, TxDOTAgent and XBeamRateExt have it on.
- **Loaders use the native interfaces.** A loader or saver that is converted reads and writes through `WBFL::System::IStructuredLoad` and `IStructuredSave`, not the COM `get_Property`/`put_Property`, which go away with the COM libraries.
- **COM loaders** are left only in LBAM. The data classes of psgLib, the ProjectAgents, TOGA and XBeamRate have been native since 2026-12-31: `Load` and `Save` return `void` and throw. `RequireFound` (in `CheckedRead.h`) is for something that the file refers to by name, such as a library entry, and `MaxCount` is the limit for `ReadCount` when a loader has no better one. `WBFL::EAF::Broker::Load` adds the open units to a load error that doesn't have them.
- **An index that isn't used is saved as -1.** `StructuredSaveXml` writes `INVALID_INDEX` as -1, as the files have always had it, and it reads back as `INVALID_INDEX`.
- **Real numbers are finite.** `inf`, `nan` and the old spellings such as `1.#INF` are refused with `BadValue` when they are read. When they are written, `StructuredSaveXml` remembers the first one, and `EndSave` throws `XStructuredSave` (`BadValue`, with the units and the property) before anything is written. It doesn't throw at the property, because LBAM's savers use COM and don't check its result, and the file would be written without the property. The file that was saved before stays as it was, and the user is told which value to correct. Save "no limit" as a flag, not as an infinite value.
- **A failed open leaves nothing behind.** `CEAFDocument::OpenTheDocument` lets nothing escape except a fatal error (`XShutDown`, MFC's `CXShutDown` and `CMemoryException`, which go on to the UI boundary): a load error keeps its reason (logged at Warning), an `XUnwind` or `CXUnwind` shows its message, anything else is logged and reported as an unknown error. It reports the error once, after the attempt (`HandleConvertDocumentError` or `HandleOpenDocumentError`; an override may throw, as TOGA's does), and returns FALSE, so MFC destroys the document with its broker and plug-in data. A file `ConvertTheDocument` converted into a temporary file is deleted on every path. Agents must not register anything global, start threads or write files while loading.
- **Saving can't produce a broken file.** `CEAFDocument::OnSaveDocument` saves through `WBFL::EAF::SafeSave` (`EAF/SafeSave.h`): `SaveTheDocument` writes a temporary file in the file's folder, which replaces the file in one step (`ReplaceFile`, keeping its attributes and permissions) only when it returns TRUE. A save that fails, throws or is cut short leaves the file as it was, and the temporary file is deleted (anything thrown is passed on). No backup copy is kept. A read-only file isn't written. An override of `SaveTheDocument` names the file in its messages with `GetSavePathName(lpszPathName)`, the file the user knows, not the temporary file. After an error that closes the program, the document goes to a recovery file instead ("After an unexpected error").
- **A value that a library entry refuses** (a failed precondition while the entry is loaded) makes the file a damaged file: `XStructuredLoad` (BadValue) with the library, the entry and the value. It isn't an unexpected error.
- Robustness tests damage valid files (see \ref WBFL_Testing): every damaged file either loads with findings or is rejected with a location. `System/XmlMutator.h` has the seeded generator (`XmlMutator`) and `CheckLoadRobustness`, which runs a loader on a number of damaged copies of a valid file and lists every one that ended any other way, with the seed and index that reproduce it. Run them in the AddressSanitizer configuration too.

## Validation

- **`WBFL::System::ValidationReport`** (`System/ValidationReport.h`) holds entries with a severity (Info, Warning, Error), a stable rule identifier, an optional reason, a message, and the IDs and values involved.
- **Tiers:** a tier runs only if the tiers before it found no errors. Checks within a tier are independent. Validation only reads. `report.Tier(checkSpans, checkPiers) && report.Tier(checkGirders)` runs the second tier only if the first found no errors.
- **Calculations never run on a model with errors.** They throw (the application's `XUnwind`, naming the findings; in a library, the library's reason).
- **One rule, one place.** A rule lives in a validator next to the data it checks. The input owner, the dialogs and the Status Center all call the same validator. `ThrowIfErrors(report)` turns a report into a rejection: it throws `XValidation`, which carries the report, if the report has errors. `ThrowIfErrors<X>(report, reason)` throws the library's or application's own exception `X` instead, with the errors' context and the `XValidation` as its cause. Warnings and Info findings never throw.
- **Reject or report?** A value that is **wrong on its own** is rejected when it's set (negative length, unknown entry). A value that is **inconsistent with other data** is accepted and reported, so an edit can pass through invalid intermediate states (moving piers one at a time in one edit). If the model still can't be built when the edit commits, the whole edit is refused (see "Input in parts"). Library setters follow the same rule: they reject an impossible value and leave cross-checks to the validator.
- Corrupted models produce a report and never crash; robustness tests prove it.

## Changing state

### The guarantees

- **Edits are all-or-nothing.** A single setter checks before it changes anything. A multi-step edit (a transaction, an importer, a script, a template fill) runs in an **edit scope**: if step 4 of 7 fails, steps 1-3 are rolled back.
- **Queries leave nothing half-computed.** An agent filling a cache uses a guard that invalidates the cache if anything throws: `InvalidateOnException` (`System/InvalidateOnException.h`).

### Edit scopes

`WBFL::EAF::EditScope` (`EAF/EditScope.h`) is an RAII object with a nesting count:

- The outermost scope takes a **snapshot** and **holds events** when it opens.
- `Commit()` on the outermost scope keeps the changes, **logs the edit** and **fires the held events once**.
- Destroyed without `Commit()` (an exception, or a deliberate rollback), it **restores the snapshot and cancels the held events**.
- Inner scopes only join the outermost one.

The input owner supplies the snapshot and restore once, by deriving from `WBFL::EAF::EditTarget`:

- `BeginEdit()`: take the snapshot and start holding events. If it throws, the scope doesn't open.
- `CheckEdit()`: called as the outermost scope commits, while the edit can still be refused. Throw to refuse it; the edit rolls back. It does nothing unless overridden, and isn't called for Undo and Redo.
- `CommitEdit()`: discard the snapshot and fire the held events once. The data is committed when it's called; if it throws, `Commit()` throws `XShutDown` (CorruptState, with the failure as its cause), because whoever should have been told of the change may not have been.
- `RollbackEdit() noexcept`: restore the snapshot and cancel the held events. It must not fail: swap the snapshot back in rather than rebuilding the data.
- `GetEditLogCategory()`: the category edits are logged in ("EAF.Edits" unless overridden; PGSuper uses "PGS.Edits"). A commit is logged at Info, a rollback at Warning (saying whether an exception caused it), and every record logged inside the edit carries the scope "Edit: <name>".

If an inner scope ends without a commit (its failure was caught and ignored), the whole edit can't be kept: the outermost `Commit()` fails a precondition and the edit rolls back. Edits are made on one thread at a time.

An owner rarely writes these itself: deriving from `EditableInput` (next section) supplies them.

An abandoned scope is also a **dry run**: a dialog or a server can try an edit, read the validation report, and roll it back (`Rollback()`, or let the scope end).

~~~
void CProjectAgentImp::SetSpanLength(SpanIndexType spanIdx, Float64 length)
{
   PRECONDITION_INDEX(spanIdx, GetSpanCount());
   if (length <= 0)
   {
      THROW_INPUT(SpanLengthMustBePositive, {{_T("span"), spanIdx}, {_T("length"), length}}); // rejected, nothing changed
   }

   EditScope edit(*this, _T("Set span length"));
   ... change the data, possibly in several steps ...
   edit.Commit(); // logs the edit and fires the held events
}
~~~

### Input in parts

`WBFL::EAF::EditableInput` (`EAF/EditableInput.h`) is an `EditTarget` that does the work. The input is divided into **parts** that make sense on their own (the piers, the load factors, the alignment), each an `EditPart<T>` member. The owner supplies `Validate` and the events; snapshots, rollback, checking and Undo come with the class.

~~~
class Culvert : public WBFL::EAF::EditableInput
{
public:
   const Barrel& GetBarrel() const { return m_Barrel.Get(); }

   void SetSpan(Float64 span)
   {
      EditScope edit(*this, _T("Set span"));
      m_Barrel.Edit().Span = span; // the first Edit() of a part in an edit copies it
      edit.Commit();               // checks the culvert, adds "Set span" to the Undo list, fires the events once
   }

protected:
   void Validate(ValidationReport& report) const override
   {
      if (m_Barrel->Span <= 0) report.AddError(_T("Culvert.Span"), _T("The span must be greater than zero"));
      if (m_Loads->Fill > 20)  report.AddWarning(_T("Culvert.DeepFill"), _T("The fill is unusually deep"));
   }
   void HoldEvents() override;
   void FireHeldEvents(const std::vector<const EditPartBase*>& changed) override; // changed: the parts with new values
   void CancelHeldEvents() noexcept override;

private:
   EditPart<Barrel> m_Barrel{ *this };
   EditPart<Loads> m_Loads{ *this };
};
~~~

- **Only the parts an edit changes are copied**, once per edit. Keep parts small enough that a copy is cheap, and large enough that data that must agree is together.
- **`Edit()` only works in an open `EditScope`.** Otherwise it fails a precondition.
- **A part must copy everything it owns.** A copied pointer would share its data with the value the edit has to put back.
- **Get references again after an edit.** `Get()` returns the current value; after the part is changed, an older reference is out of date and may refer to an object that is gone.
- **`WatchedPart<T>` is for data that existed before edits did,** in a variable that is changed in many places and that others have pointers to. The variable stays where it is, and nobody calls `Edit()`: it is copied when an edit opens and compared when it ends. Every edit costs a copy of every `WatchedPart`, so use `EditPart` for new data.
- **`CompleteEdit()` runs when an edit is committed, before the check.** Override it to bring other input in line with the change. What it changes belongs to the edit. It isn't called by Undo and Redo, which put everything back anyway.
- **Loading a file isn't an edit.** `EditPart::Load()` replaces a value without checking it, so a file with problems can be opened and repaired. Clear the transaction manager afterwards; `CEAFDocument` does this when it opens a document.

What happens to a bad value depends on what is wrong:

| The problem | Example | What happens |
|---|---|---|
| The value is wrong on its own | a negative span | the setter throws at once |
| The model can't be built from it | pier 2 is before pier 1 | `Validate` adds an **Error**; the edit is refused when it commits, and everything is put back |
| The model can be built, but something is unusual or fails a check | a very deep fill | `Validate` adds a **Warning** or **Info**; the edit is kept and the Status Center shows it |

A refused edit throws `XValidation` with the errors the edit would add; override `RefuseEdit` to throw the application's own exception. Errors the input already had (from an old file) don't refuse an edit, so they can be fixed one at a time. An error is an old one if the rule and the message are the same. Override `GetAddedErrors` if the message has the place, and an edit can copy or move the wrong data to another place.

### Edits and Undo

An edit and a transaction are two sides of one thing: the edit scope makes a change safe, and the Undo list remembers it. When the document's `TxnManager` has the input owner as its edit target (`SetEditTarget`, or `IEAFTransactions::SetEditTarget` from an agent), **every committed edit is a step in the Undo list, under the edit's name**. There's no transaction class to write.

**An edit that changes nothing isn't a step.** OK in a dialog without a change must not add to the Undo list, end the Redo list, start a calculation, or make the program ask to save the file. What decides is the input when the edit ends, compared with the input when it opened:
- `WatchedPart` compares with `operator==`. So does `EditPart`, if its type has one; without it, every call of `Edit()` counts as a change. Give your types an `operator==` that covers every saved member. A change that it doesn't see can't be undone.
- A transaction that changes only input is derived from `InputTransaction`, and is then left out too if nothing changed. One derived from `Transaction` is always a step, because it can have changed something that the edit target doesn't know of, such as the display units.
- A library entry is compared by what it saves (`LibraryEntry::IsSavedTheSame`), so a new member can't be forgotten.
- An edit control shows fewer digits than the value has. `DDX_UnitValue`, `DDX_UnitValueAndTag`, `DDX_OffsetAndTag` and `DDX_Station` leave the variable as it is if the user didn't touch the control. A dialog that reads its controls in another way must do that itself, or OK rounds the value.

**One change.** Call the setter. It is a complete edit.

~~~
culvert.SetSpan(3.5);
txnManager.UndoName(); // "Set span"
~~~

**Changes of a library.** `WBFL::Library::LibraryManager` doesn't know about edits. Give it a change handler (`SetChangeHandler`), and it hands every change of an entry to it with a name for the Undo list, such as "Rename library entry X". The handler opens an edit scope, makes the change and commits. `GetContents` and `SetContents` are for an `EditPartBase` that keeps the libraries as they were. Without a handler the changes are made at once.

**Several changes as one edit.** Open a scope around them. The setters' own scopes join it, so the model is checked once, at the end, the events fire once, and there is one Undo step. Use it when the model is wrong part way through:

~~~
EditScope edit(bridge, _T("Shift piers"));
bridge.SetPierLocation(1, 350); // past pier 2 for a moment
bridge.SetPierLocation(2, 450);
edit.Commit();                  // checked here
~~~

**Several input owners.** A document can have input in more than one object: its own, and that of its extension agents. Each owner after the first joins the edits with `TxnManager::JoinEdits` (`IEAFTransactions::JoinEdits` from an agent), and leaves with `LeaveEdits`. The order doesn't matter. They are then edited together:

~~~
txnManager.SetEditTarget(&bridge);
txnManager.JoinEdits(crossBeams);

EditScope edit(bridge, _T("Edit pier")); // also opens an edit of crossBeams
bridge.SetColumnSpacing(1, 3.0);
crossBeams.SetRebar(1, rebar);
edit.Commit();                           // both are kept, or both are put back; one step in the Undo list
~~~

- **Only the owners whose data changed are checked.** An extension can refuse a change to its own input, but not a change to the bridge that makes its input wrong. It reports that as a problem in its validation report.
- **What a transaction changes in the input of an owner is part of its Undo step.** A transaction that changes only `EditableInput` data needs no `Undo()`.
- **`EditPart::CreateTransaction(name, value)` makes a transaction that gives a part a new value,** or returns `nullptr` if it has that value already. Use it when the change is part of someone else's edit, such as a page that an extension adds to a dialog. The part's type needs an `operator==`.
- **`TxnManager::GetValidationReport` checks every owner.** From the broker it is `IEAFValidation::Validate`, and without windows `HeadlessDocument::Validate`.
- **The document lists the problems of every owner in the Status Center** when it is opened and after every edit, Undo and Redo (`ValidationStatus`). An owner needs no code for that. One that lists its own, because its items do more than show a message, returns nothing from `GetProblemsToList`.
- **The events of an edit can't start another edit.** Some of the owners haven't been told of the first one yet.
- **Leaving clears the histories**, because they have the owner's data. An owner that is destroyed leaves by itself, but an agent leaves while its DLL is still loaded.

**Every edit that is kept is a transaction,** whoever made it: a dialog, a script or an importer. There is no edit "without Undo", because Undo can't go back past a change that it can't put back: all the older steps would be lost with it.

`Undo` and `Redo` fail a precondition while an edit is open.

**Without the input owner.** Code that only has the broker's interfaces, such as a script or a test, opens the scope with `HeadlessDocument::Edit` (\ref WBFL_EAF_WithoutWindows).

**Trying an edit.** Leave out the commit:

~~~
ValidationReport report;
{
   EditScope trial(bridge, _T("Try a longer span"));
   bridge.SetPierLocation(1, 350);
   report = bridge.GetValidationReport();
} // everything is as it was; no events, nothing in the Undo list
~~~

### Edits in scripts

*(planned: the script interface arrives with the applications' own work, XBeamRate first)*

A script has the same choices, and the same rules apply.

~~~{.py}
# One change: a complete edit, and one Undo step
project.bridge.piers[1].station = 350.0

# Several changes as one edit
with project.edit("Shift piers"):
    project.bridge.piers[1].station = 350.0
    project.bridge.piers[2].station = 450.0

# Try it: everything is put back at the end of the block
with project.try_edit("Longer span") as trial:
    project.bridge.piers[1].station = 350.0
    for problem in trial.validate():
        print(problem.severity, problem.message)

# A refused edit changes nothing
try:
    project.bridge.piers[1].station = 9999.0
except bridgelink.ValidationError as e:
    print(e)
~~~

- An exception inside a `with` block rolls the whole block back.
- Results, reports and exports are refused inside a block, because the model may be incomplete there. `validate()` is allowed.
- `validate()` returns the whole list, errors and warnings: the same list the Status Center shows.
- A server request (MCP) and a command line's changes are one edit each.

### Transactions

Write a `Transaction` class only when the input owner doesn't use edits yet, or for something that isn't an edit of its input. Both kinds are in the same Undo list.

A transaction's `Execute()` and `Undo()` **complete or throw** (`void Execute()`; there is no `false` to return). Undo and Redo are transactions too.

- **Each document has its own `TxnManager`** (`CEAFDocument::GetTransactionManager()`), so documents, and the brokers of headless hosts, keep separate histories. An application that wants its own manager overrides `CEAFDocument::CreateTransactionManager()`. Code outside the document executes transactions through `IEAFTransactions`.
- **The histories change only when a step succeeds.** If `Execute`, `Undo` or `Redo` throws, the transaction stays where it was (not in the history; still in the history; still in the undo history), so the history matches the data and the step can be tried again. `Execute(std::unique_ptr<Transaction>&&)` leaves the caller's pointer owning a transaction that threw.
- **Undo goes in reverse order and skips nothing.** A transaction that can't be undone (`IsUndoable()` is false, which is the default) stops Undo there.
- **A new transaction or edit empties the Redo list.** What was undone belongs to a state that no longer exists.
- **A transaction executed inside an open edit is part of that edit.** It isn't in the history on its own.
- **With an edit target, each step runs in an edit scope.** The input owner registers itself with `TxnManager::SetEditTarget` or `JoinEdits`; `Execute`, `Undo` and `Redo` then run in an `EditScope` on it (named "Set span length", "Undo Set span length", "Redo Set span length"), so a step that throws leaves the data as it was, and its events fire once, when it commits. Until the input owner does this (Part 4 for PGSuper), a failed step can leave the data partly changed.
- **Each step is logged as it happens:** "Transaction executed/undone/redone: \<name\>" at Info, and "\<Transaction|Undo|Redo\> failed: \<name\> (the transaction history is unchanged)" at Warning before the exception goes on, in the edit target's category (`EAF.Edits` without one).
- **"Transaction changed nothing: \<name\>"** is logged at Info for an `InputTransaction` that is left out of the Undo list.
- **`MacroTxn`** executes its steps in order and undoes them in reverse. If a step throws, the steps already done are reversed (undone after a failed `Execute`, executed again after a failed `Undo`) and the exception goes on unchanged. A step that isn't undoable, or that throws while it's being reversed, is logged at Error and the other steps are still reversed; the edit scope, when there is one, restores the data anyway.

### Events

- Events tell other components that **committed input** changed. Only the input owner fires them, once, when the outermost edit scope commits.
- **Event sinks are `noexcept` and only invalidate:** clear caches, discard stale results, mark views and validation stale. They never compute, show UI or edit. Work happens later, when someone asks for results.
- `EventSinkManager::Fire(eventName, f, args...)` calls `f(sink, args...)` for every sink that still exists: `f` is a member function of the sink interface or a function taking the sink. The live sinks are copied first, so a sink may register or unregister sinks while it's called. If a sink throws anyway (a bug), the failure is logged once at Error with the event and the sink's type, the sink's `InvalidateAll()` is called if it implements `WBFL::EAF::IInvalidateAll`, and the other sinks still get the event. A sink that throws and **can't** discard its results leaves stale results nothing can clear, so after every sink has been called `Fire` throws `XShutDown` (CorruptState). Agents that receive events implement `IInvalidateAll`.
  ~~~
  Fire(_T("UnitsChanged"), &IEAFDisplayUnitsEventSink::OnUnitsChanged, newUnitsMode);
  ~~~
- Firing is logged at Debug in the manager's category ("EAF.Events" unless `SetEventLogCategory` sets another).

### Deleting stale caches in the background

A sink may hand a stale cache to the document's `WBFL::System::DeferredDeleter` (`System/DeferredDeleter.h`) so the application doesn't wait for a large deletion:

~~~
void CBridgeAgentImp::InvalidateSectionProperties(pgsTypes::SectionPropertyType type) noexcept
{
   m_Deleter.Dispose(std::exchange(m_pSectProps[type], std::make_unique<SectPropContainer>()));
}
~~~

- `Dispose()` takes a `std::unique_ptr` of any type and is `noexcept`. One worker thread per document deletes the objects in order. If it can't queue the object, it deletes it on the calling thread.
- A destructor that throws on the worker is caught and logged; the worker carries on.
- Destroying a deleter waits for its deletions (`Drain()` waits on demand); `DeferredDeleter::DrainAll()` waits for every deleter. Each document's broker owns one (`Broker::GetDeferredDeleter()`), which `Broker::ShutDown` and the broker's destructor drain, and `CEAFApp::ExitInstance` calls `DrainAll()` before the plug-in DLLs are unloaded.
- A deleter is never a static or global object: its destructor waits for a thread, which would hang while a DLL is unloaded.
- **A disposed object must not refer back to its agent or the broker:** they may be gone by the time it's deleted.

## Hosts and boundaries

| Host | Examples | Boundary | Notifications | SHUTDOWN |
|---|---|---|---|---|
| UI | BridgeLink with PGSuper, PGSplice, TOGA | the message loop, EAF's window procedures and the terminate handler (see "The UI host's boundary") | message boxes | save prompt, quit |
| Command line and tests | `/TestR`, `/Tx...`, `/Configuration`, the regression runner | the whole command line and each command's handler (see "The command-line host's boundary") | the `.err` file and the log; never a message box | write the `.err` file, exit with an error code |
| Embedded script | Python inside BridgeLink | the pybind11 exception translators | Python exceptions and the console | the document is discarded; the script gets `FatalError` |
| Headless (no MFC) | the standalone broker, an MCP server, Python outside BridgeLink, agent unit tests | the API call | returned to the caller and logged | the document is discarded; the call fails with `FatalError` |

Outside the UI, SHUTDOWN discards only the failed document; the process and any other documents keep running.

**The boundary helper**, one per host on one shared core (`EAF/Boundary.h`; the hosts' own helpers are being built):

1. opens an **operation scope** (an ID and a name such as "Edit Girder" or "script: design.py") that every log record inside it carries;
2. runs the call;
3. on failure, logs it **once** (`Logger::Exception`) with the flight recorder's recent detail;
4. turns it into the host's form (a message, an `.err` line, a Python exception, an MCP error result), using the application's message for its own exceptions and a generic one otherwise;
5. UNWINDs or SHUTs DOWN.

The shared core:

- `WBFL::EAF::OperationScope` names the request and gives it an ID; every record logged while it's open carries "<name> #<id>", and the flight recorder's "context before the error" is that operation's detail.
- `Boundary::Classify(ex)` sorts an exception into a `Failure`: `XUnwind` is RequestFailed (logged at its `GetLogSeverity()`), `XShutDown` is Fatal (Critical), `XProgrammingError` is ProgrammingError (Error), and anything else is Unknown (Critical), including a library exception nobody translated and running out of memory. The failure carries the application's user message, if any, `AttemptSave`, and the operation. `Boundary::Handle` also writes a crash dump for a Critical failure (`Failure::DumpFile`; \ref WBFL_Logging, "Files"), and the host's message gives its path.
- `Boundary::Handle(category, ex)` classifies and logs the exception once; `Boundary::Run(category, name, f)` opens the operation, calls `f` and returns the failure, if any. None of them throw.
- `Failure::IsUnexpected()` is true for ProgrammingError and Unknown. What a host does after an unexpected failure is its policy. The UI's is in "After an unexpected error".
- `Failure::EditPutBack` is true if the failure was made inside an edit that was put back completely.
- MFC's `CException*` never reaches the core: the UI host's boundary handles it first.

### The UI host's boundary

`EAF/EAFUIBoundary.h` and `CEAFApp`. Windows calls some window procedures from inside the kernel (painting, sizing, creating a window, focus, keyboard accelerators, a menu opening), and an exception can't unwind through the kernel: it ends the program in `std::terminate`. So the UI host catches failures in four places:

1. **The message loop**: `CEAFApp::PumpMessage`, which modal dialogs' loops call too, and `CEAFApp::OnIdle` (idle-time `ON_UPDATE_COMMAND_UI` handlers run there, outside `PumpMessage`).
2. **EAF's window procedures**: `CEAFMainFrame`, `CEAFChildFrame` and the frames derived from it, `CEAFView` and the report and graph views, and `CEAFStatusBar` override `WindowProc` with `UI::GuardWindowProc`. DManip's `CDisplayView`, which doesn't link EAF, guards its own and hands the failure to its top-level window with the registered message `"WBFL.WindowProcException"`.
3. **EAF's other threads** (the progress window and the help window): their `PumpMessage` reports failures to the main thread.
4. **The terminate handler**, the last resort for a failure nothing catches, such as one in an application's own dialog or control (their guards come later): it logs the failure at Critical, tells the user the program must close (a command-line run only logs), and ends it with exit code 3. It can't offer to save. The C++ run time keeps a terminate handler for each thread, so every thread EAF starts installs it.

Each place logs the failure once (`UI::ReportException`, category `EAF.UI`) and queues it; the main thread presents it after the callback has returned (`CEAFApp::OnFailure`): a request that failed (`XUnwind`) shows its message and the program carries on; `XShutDown` goes to `OnFatalError` and anything unexpected to `OnUnexpectedError`. Both show the message with the log's path, offer to save in a recovery file (where the failure allows it) and close the program (exit code 1 or 2). `OnUnexpectedError` goes on instead when it is known that nothing was damaged (see below). A command-line run shows nothing: it logs and closes. MFC's `CException*` (`CXUnwind`, `CXShutDown`) passes through the guards to `ProcessWndProcException`, which takes the same paths. Each command runs in an operation scope named "Command <id>".

**After an unexpected error** the program goes on only where it is known that nothing was damaged. Anywhere else it closes, because a wrong result is worse than a closed program. The decision is in one place, `CEAFApp::OnUnexpectedError`.

Where the error happened | What the program does
---|---
Inside an edit that was put back completely, and every document can discard its results (`CEAFDocument::DiscardResults`) | Discards the results, says that the change couldn't be made, and goes on
In a view that is updated or drawn | Shows the message in the view, and goes on (the table below)
In a modal dialog, outside an edit | Closes. The message box is shown over the dialog, and the dialog then ends as if it were canceled, so its input isn't applied
On another thread | The thread's own boundary reports it to the main thread, and the program closes. A new thread needs a boundary and `UI::InstallTerminateHandler()`, because the C++ run time keeps a terminate handler for each thread
Anywhere else | Closes

*How it is known that the error was inside the edit.* Exceptions that derive from `XBase` are numbered in the order they're made (`XBase::GetSequence`). `EditScope` remembers the numbers that were given out while the edit was open, and `EditScope::WasPutBack(ex)` compares. An error before or after the edit has another number. Exceptions of the standard library have no number, so the program closes after them. The same is true if `EditTarget::IsRollbackComplete` returns false.

*The recovery file.* When the program closes, it offers to save each changed document with `CEAFDocument::SaveRecoveryFile`: "Bridge (recovered).pgs" next to "Bridge.pgs", or in the Documents folder if that folder can't be written or the document has no file yet. The original file is never replaced, because the project may be damaged.

*Restart by Windows.* With AutoSave on, the program is registered with Windows' Restart Manager (`CEAFApp::SetAutoSaveState`). After a crash, Windows starts it again with `/RestartByRestartManager:<id>`, if it had run for at least a minute. That is an interactive run, never a command-line run (`CEAFCommandLineInfo::FinishRestart`). `CEAFApp::RestartInstance` asks whether to recover the autosaved project. If there is none, or the user declines, the project opens as it was last saved (`CEAFDataRecoveryHandler::RestoreAutosavedDocuments`). Until the user saves a recovered project, AutoSave writes only the temporary copy and not the project file (`CEAFDataRecoveryHandler::AutosaveDocumentInfo`), because saving would replace the file, and convert an old one, without asking. An error that the program catches itself offers the recovery file above and closes, and Windows doesn't restart it.

*No memory left.* `Boundary::SetAsideMemory` sets 64 MB aside at the start. It is released when the failure is `std::bad_alloc` or MFC's `CMemoryException`, so the log, the message and the recovery file still work.

### A window that can't be updated

`EAF/EAFViewGuard.h`. An edit is complete before the views hear of it, so a failing view must not undo the edit, stop the other views or close the program. `CEAFDocument::UpdateAllViews` hides MFC's function (which stops at the first view that throws) and updates each view under its own guard. `CEAFDocument::UpdateView` does the same for one view, such as for Update Now. Painting, sizing and the first update of a view go through `UI::HandleViewException`. `CEAFDocument::OnViewFailed` then decides:

| Exception | Input view (`UI::IInputView`) | Output view |
| --- | --- | --- |
| `XUnwind`, `CXUnwind*` | Valid input can always be drawn, so it is logged as a programming error. With an error in the Status Center, as an output view | The message in the view |
| Anything unexpected | `DiscardResults`, then a message in the view. If the document can't discard its results, the exception goes on and the application closes | The same |
| `XShutDown`, other MFC exceptions | They go on | They go on |

The view gets the message with the hint `EAF_HINT_UPDATEERROR` (`pHint` is a `CString*`), and the next successful update removes it. No other view is told, and a request that failed elsewhere (`CEAFApp::OnFailure`) doesn't change any view. A view that can't show the message leaves it to the application.

`CEAFDocument::DiscardResults` returns false unless a document overrides it, so an application chooses to carry on only when it can make sure that no half-finished result is shown.

"Can't be calculated" is a different state than "out of date" (AutoCalc is off): `CEAFAutoCalcReportView` and `CEAFAutoCalcGraphView` show the license plate frame only for the second.

### The command-line host's boundary

`EAF/EAFCommandLineBoundary.h` and `CEAFApp`. A command-line run is the whole GUI program started with options (`BridgeLink /TestR file.pgs out.test`), with its window hidden (`/NoUI`, `/NoUIS`) or not: BridgeLink has no true headless mode yet, and the command-line boundary makes this workaround dependable rather than replacing it. The command line runs in `InitInstance`, before the message loop, so the UI host's `PumpMessage` boundary doesn't cover it:

1. **The whole command line** runs inside `CommandLine::Run` (`CEAFApp::RunCommandLine`): anything that escapes, from opening the file to the last command, is logged once (category `EAF.CommandLine`) and written to the `.err` file, and the program closes.
2. **Each command's handler** names its own `.err` file and first line with `CommandLine::Run(errorFile, header, operation, f)` (PGSuper's test report, the 1250 tests and TOGA's report keep the names and headers they always had). Until a handler has named one, failures go to `<input file>.err` next to the input file (in the log's folder when there's no input file), headed "Error running the command line: ...".
3. **No message box is shown.** `CEAFApp::DoMessageBox`, which `AfxMessageBox` calls, writes the message to the `.err` file and the log, marks the run failed, and returns the cautious answer (`CommandLine::GetCautiousAnswer`: No, Cancel or Abort when there's a choice, otherwise OK). A message box that doesn't go through it (`AfxMessageBox` in a regular MFC DLL, whose `AfxGetApp()` is the DLL's own `CWinApp`, and `::MessageBox`) is closed the same way by a hook on the main thread (`CommandLine::InstallMessageBoxHook`), which recognizes a message box by its dialog procedure (in `user32.dll`) and leaves other dialogs alone. The `/?` usage message is still shown. With `/NoUI` each failure is also written to the console.
4. **The failures the UI boundaries catch** in a command-line run (`CEAFApp::OnFailure`) and **the terminate handler** write to the `.err` file too.

The `.err` file is text: the header line, "Details are in the log: <full path>", then one line (or more) per failure. Failures are appended, so lines a handler writes to the same file itself (PGSuper's test report writes "Design Failed for span ...") are kept; a file left by an earlier run is replaced. The regression runner deletes empty `.err` files and treats any other as a failed test.

**Exit codes:** 0 the command succeeded; 1 a fatal error (`XShutDown`); 2 an unexpected error; 3 the terminate handler ended the program; 4 the command failed (`CommandLine::CommandFailedExitCode`): its reason is in the `.err` file. The regression runner records the exit code in its timing file (`exit_code`).

A file named on the command line without other options (a double-click) is the UI host: a failure opening it is presented once the message loop runs.

### Programming errors by host

The same `XProgrammingError` (kind, values, function, file, line) reaches each kind of caller in its own form:

| Host | What the caller gets |
|---|---|
| C++ (application code, C++ plug-ins, a program using the standalone broker) | in Debug with a debugger attached, a break at the failing line; otherwise the exception, which the boundary logs once; then the host's policy for unexpected failures ("After an unexpected error") |
| Python | by kind: `IndexError`, `ValueError`, `KeyError`, otherwise `ProgrammingError`, with the message. The Python wrappers stay thin and don't check arguments themselves |
| MCP server | an error *result* (`isError: true`) with the message and the structured fields. **MCP tools check their own arguments**, so every `XProgrammingError` that reaches the MCP boundary is reported as `InternalError`, with the kind as detail: the calling agent can tell "my argument was wrong" from "the server has a bug" |
| Command line and tests | the message in the `.err` file and the full record in the log; never a dialog |
| UI | "An internal error occurred..." with the log's path (rule zero) |

### Telling the user something outside a dialog

The notification service, an MFC-free interface next to the broker (`WBFL::EAF::INotificationService`, `EAF/NotificationService.h`), has `Notify(severity, message)` and `Ask(question, choices, default)`. The UI host shows message boxes; other hosts log the message and take the default, or return the question to the caller. Code that can run outside a dialog (an agent loading a file, a library's entry dialog, the Status Center) uses it instead of `AfxMessageBox`. `LoggingNotificationService` is the implementation for hosts with no one to ask: it logs messages at the matching severity, and logs a question with the default answer and returns it. An EAF application's service is `CEAFApp::GetNotificationService()`, a `WBFL::EAF::UI::NotificationService` (`EAF/EAFUINotificationService.h`): it logs every message (category `EAF.Notifications`); in an interactive session it shows a message box, or a task dialog whose buttons are the choices; in a command-line run an Error goes to the `.err` file and fails the run, Information and Warning are only logged, and a question takes its default. EAF's own document messages use it (open, save, convert, read-only file, `InitFailMessage`); the applications' own messages move to it in their turn.

An agent gets the service from its broker (`IEAFNotification`, `EAF/EAFNotification.h`). `INotificationService::CanAsk` tells if there is a user. Code with a window of its own for a question asks this first. `SetAnswer` gives the answer to a question beforehand, for a script or a command line option, and `GetAnswer` returns it.

## The toolkit

| Situation | Tool |
|---|---|
| A library's failure | the library's `XBaseT`-based class and its `THROW_<LIB>(Reason, context...)` |
| A broken contract | `PRECONDITION_INDEX`, `PRECONDITION_RANGE`, `PRECONDITION_NOT_NULL`, `PRECONDITION` |
| A broken internal invariant | `CHECK` |
| A lookup that may fail | `Find...()` |
| Model checks | a validator writing to `ValidationReport`; `ThrowIfErrors(report)` |
| An edit | `EditScope` on the input owner, which derives from `EditableInput` |
| Filling a cache | an `InvalidateOnException` guard |
| Translating a library's exception | a mapping table plus `TRANSLATE_LIBRARY_ERRORS` (the cause is kept) |
| Firing events | `EventSinkManager::Fire` |
| Deleting a stale cache without waiting | `DeferredDeleter::Dispose` |
| A host's entry point | the host's boundary helper |
| Telling the user something outside a dialog | the notification service |
| Logging detail | `WBFL_LOG`, `WBFL_LOG_SCOPE`, `WBFL_LOG_TIMED` (\ref WBFL_Logging) |

## Enforcement

- **A conformance checker** (`Conformance/Check-Conformance.ps1`) runs as a build step from `WBFL.props`, on each project's sources and headers when they change. It fails the build on **new** violations; existing ones are listed in `Conformance/Baseline.txt` until their library is converted (E3 uses the baseline as each library's to-do list). A comment containing `conformance: <reason>` on the line marks a deliberate exception, and a file containing `// conformance-file: boundary` may use `catch (...)`. It checks:
  - plain `PRECONDITION`s that should be typed (index, null and range patterns), and ternaries inside a precondition
  - `throw std::...`
  - raw `assert`, `ASSERT`, `ATLASSERT`, `_ASSERT` and `_ASSERTE` (MFC code converts them in E3b; until then they're in the baseline)
  - `throw e;` of the caught exception inside its catch
  - `throw new`, and `catch` of a pointer other than MFC's `CException*`
  - `catch (...)` outside boundaries and guards
  - `noexcept` functions containing a precondition
  - `what()` converted with the ANSI code page

  *(planned)*: non-ASCII characters outside the files allowed to have them, and unit tests with no assertion (see \ref WBFL_Testing).

  The checker matches text, line by line, so it can miss a violation split over several lines and can flag one that isn't (mark those with `conformance:`). To skip it in a build, pass `/p:WBFLConformance=false`. When code is fixed, or to start over, rewrite the baseline:

  ~~~
  powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Conformance\Check-Conformance.ps1" -UpdateBaseline
  ~~~

  `-Report` lists every violation, in the baseline or not.
- **Compiler analysis**, run periodically rather than on every build: MSVC Code Analysis (e.g. C26440 and C26447 for `noexcept`) and clang-tidy (`misc-throw-by-value-catch-by-reference`, `bugprone-exception-escape`, `bugprone-empty-catch`, `modernize-use-nodiscard`).
- **Judgment calls** (precondition or input rejection? reject or report?) are made in review, against the checklist below, and every public precondition has a test that checks its kind.

## Checklist for every change

- [ ] Exception class on `XBaseT`, `enum class Reason`, context fields; the cause kept when translating
- [ ] `PRECONDITION` on the public API (the typed form where one fits); `CHECK` inside; no raw asserts
- [ ] `catch (...)` only at boundaries and in rethrowing guards; `throw;`; throw by value, catch by `const&`; WBFL catches before `std::exception`
- [ ] No logging of thrown exceptions; Debug/Trace logging in the component's category only
- [ ] `Find...`/`Get...` convention for lookups
- [ ] `ValidationReport` where models are built from user input; the reject-or-report rule followed
- [ ] Edits in an edit scope; event sinks `noexcept` and invalidate-only; caches guarded
- [ ] `noexcept` where nothing can fail, never on a function with a precondition; `[[nodiscard]]` on functions that return results
- [ ] The unit-test standard met (\ref WBFL_Testing): every reason, precondition kind and rollback tested; 100% coverage of new and changed code
- [ ] The conformance checker passes; client code updated in the same change
