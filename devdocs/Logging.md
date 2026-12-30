# Logging {#WBFL_Logging}

This page is the standard for logging in WBFL's libraries, in EAF and in the applications built on them. It goes with \ref WBFL_Error_Handling, which says who throws, who catches and who logs a failure.

> **Status (December 2026):** the facade is in WBFL System (`System/Logger.h`, `System/LogSinks.h`): severities, categories and their levels, sinks, scopes, timed blocks, `Logger::Exception`, the flight recorder, and configuration through the API and the `WBFL_LOG` environment variable. WBFL's own libraries log through it. EAF sets it up for every session (`CEAFApp::InitLogging`): the session files and their retention (`System/SessionFiles.h`), `/v`, `/v:<settings>` and `/log:json`, crash dumps and the unhandled-exception filter (`System/CrashDump.h`). Replacing the older mechanisms listed at the end is still to come where the table doesn't say it's done. New code follows this page.

## What the log is for

For any failure, the log a user sends should hold:

- the operation that failed (for example "Edit Girder" or "Report: Details"),
- the error, with its reason, context and the chain of causes,
- the detail recorded just before the error (the flight recorder),
- the edits made in the session.

Most problems can then be diagnosed from that log, without asking the user to reproduce the problem with `/v`.

## The design

### One facade

`WBFL::System::Logger` is the only logging API. It has no MFC, and libraries, EAF, applications and plug-ins all use it. Where the records go is decided by the **host**, which configures **sinks**. A library never knows whether it runs in the UI, on the command line, in a Python script or in a server.

### Severities

| Severity | Use it for |
|---|---|
| Trace | high-volume detail: designer iterations, per-load-case analysis. Off even under `/v` unless its category is asked for; may be compiled out of Release builds |
| Debug | detail that helps a developer follow what happened; kept in the flight recorder |
| Info | things worth knowing in a normal session: a committed edit, a file opened or saved, a validation finding that appears or clears |
| Warning | something was refused or rolled back: a rejected input, an abandoned edit |
| Error | a request failed (UNWIND) or a precondition failed |
| Critical | SHUTDOWN, an unknown exception at a boundary, a crash. Also writes a crash dump |

### Categories

Every record has a category, and each category can have its own level, so detail can be turned on for one area only.

| Category | Who |
|---|---|
| `WBFL.<Library>` | a WBFL library, e.g. `WBFL.FEA2D`, `WBFL.LRFD` |
| `EAF.<Area>` | the framework, e.g. `EAF.Broker`, `EAF.Edits`, `EAF.Events` |
| `PGS.<Agent>`, `PGS.Edits`, `PGS.Events`, `PGS.Designer` | PGSuper and PGSplice |
| `TOGA`, `XBR...` | the other applications |

### Who logs what

| Who | Logs |
|---|---|
| Libraries | **Debug and Trace only.** A library reports failures by throwing, never by logging (\ref WBFL_Error_Handling, rule zero) |
| Input owners | edits: committed at Info, rejected or rolled back at Warning |
| Boundaries | failures, **once**, with `Logger::Exception` |
| Validation | findings when they appear and when they clear |
| Event dispatch | each event at Debug: which event, how many sinks, fired or cancelled |

**Log or throw, never both.** Code that throws or rethrows doesn't log the exception; the boundary that ends its journey does.

### The macros

~~~
WBFL_LOG(category, severity, format, args...)   // formats only if some sink, or the flight recorder, will keep it
WBFL_LOG_SCOPE(name)                            // adds a scope (document, operation, iteration) to every record inside it
WBFL_LOG_SCOPE(name, format, args...)           // ... with its details: "Flexure design (segment 3)"
WBFL_LOG_TIMED(category, name)                  // logs the time a block took, at Debug
Logger::Exception(category, ex)                 // for boundaries: the exception with its reason, context and causes
~~~

`severity` is the bare name: `Trace`, `Debug`, `Info`, `Warning`, `Error` or `Critical`. Categories and format strings are `_T("...")` strings.

For example:

~~~
void Designer::DesignForFlexure(const SegmentKey& segmentKey)
{
   WBFL_LOG_SCOPE(_T("Flexure design"), _T("segment {}"), segmentKey.segmentIndex);
   WBFL_LOG_TIMED(_T("PGS.Designer"), _T("DesignForFlexure"));
   for (auto iteration = 0; ...; iteration++)
   {
      WBFL_LOG(_T("PGS.Designer"), Trace, _T("iteration {}: strands {}, fc {}"), iteration, nStrands, fc);
      ...
   }
}
~~~

Formatting uses `std::format`, and the level is checked before anything is formatted, so a record nobody will keep costs almost nothing: a Trace record costs one integer comparison when no category has asked for Trace, and a check of the category under the logger's lock when one has. A kept record is formatted when it's logged, in the module that logs it: records hold text, never code, because the flight recorder keeps them after a plug-in may have been unloaded (one that fails to load is unloaded at once).

### Records

Each record (`LogRecord`) has: the time (to the millisecond), the severity, the category, the message, the file and line that logged it, the scope stack (document, operation, ...), the thread, and for an exception its type, reason, file, line, context fields (name = value) and cause chain.

### Sinks

The host chooses which sinks are on (`Logger::AddSink`). A sink takes a record when its severity is at least the category's level, if the category has one, or else the sink's own level; a sink with no level of its own follows the default level (`Logger::Verbosity`). A sink can also be limited to one category and its sub-categories.

| Sink | Class | Notes |
|---|---|---|
| Session log file | `TextFileLogSink` | text, UTF-8, one line per record, then the exception's details |
| Debug window | `DebugWindowLogSink` | `OutputDebugString` |
| JSON Lines file | `JsonLinesFileLogSink` | one JSON object per record, for tools, support scripts and MCP. Off by default in the UI; on for headless hosts, MCP servers and with `/v`; can be switched on alone (`/log:json`) |
| Capture | `CaptureLogSink` | for unit tests: tests check what was logged (\ref WBFL_Testing) |
| Stream | `StreamLogSink` | any `std::ostream`; `Logger::SetOutput` uses one in the earlier one-line format |
| `.err` file | not a sink: `WBFL::EAF::CommandLine` writes it (Error Handling, "The command-line host's boundary") | command-line runs: the failures, and the log's path for the details |
| Host callback | `CallbackLogSink` | Python's `logging` module, an MCP server |
| Per-category file | `TextFileLogSink` with a category filter | a category with its own reader, e.g. the designer trace |

The file sinks buffer what they write, and save it to the disk with every Warning, Error and Critical record, so the log of a program that is stopped from outside still has its failures.

A sink that throws doesn't stop the others, and a sink that logs while writing doesn't re-enter the logger (that record is dropped).

Writes are locked, so any thread can log. Sinks write on the calling thread; an asynchronous sink can be added later if measurement shows a need.

### The flight recorder

A ring buffer of the last 2,000 records at Debug and above is kept **whatever the verbosity**. When a boundary logs an Error or Critical with `Logger::Exception`, the buffered records of the failing operation that no sink has written (those logged on the same thread since the outermost active scope began, or all of this thread's records when no scope is active) are written first, under "context before the error", whatever the sinks' levels. Each record is written as context once only.

A buffered record keeps its formatted text. Trace records aren't buffered unless their category asks for it (`Logger::SetRecordTrace`, or a trailing `+` in the settings). The buffer size can be changed through the API (`Logger::SetFlightRecorderSize`).

The flight recorder is why there are no "developer-only" logs: the detail is always there when something fails.

## Configuration

| Setting | Effect |
|---|---|
| `/v` | everything at Debug goes to the session log (and the JSON Lines file) |
| `/v:<category>=<level>` | one category, e.g. `/v:PGS.Designer=Trace` |
| `/log:json` | the JSON Lines file only |
| `WBFL_LOG` environment variable | the same settings, for headless hosts and tests, read by `Logger::ConfigureFromEnvironment` |
| The API | the same settings, for hosts: `Logger::Configure`, `Verbosity`, `SetCategoryLevel`, `SetRecordTrace` |

The settings text is a list separated by `;` or `,`: a bare severity sets the default level, `category=severity` a category's level (covering its sub-categories), and a trailing `+` keeps that category's Trace records in the flight recorder. For example `WBFL_LOG=Debug;PGS.Designer=Trace+`.

EAF's logging-verbosity command keeps working. EAF reads `WBFL_LOG` first and then the command line, so the command line wins. `/v`, `/v:` and `/log:json` are start-up options: they don't count as command-line parameters, so `BridgeLink file.pgs /v` opens the file as usual and `/TestR ... /v` is still a command-line run.

## Files

- **Session logs:** `%APPDATA%\<app>\Logs\<app>_<yyyymmdd_hhmmss>_<pid>.log`, one per run, so two copies running at once never share a file. The 10 newest are kept; older ones are deleted at start-up. `WBFL::System::SessionFiles` names the files and deletes the old ones; it leaves alone any file that doesn't follow the naming. The `<app>.log` of earlier versions is deleted at start-up.
- **Command-line and test runs** (`/TestR`, the regression runner) write to `%APPDATA%\<app>\Logs\CommandLine` and keep the 1,000 newest (a whole regression run writes one log per model), so they never push out interactive sessions.
- **JSON Lines files** use the same names (`.jsonl`) and retention. They're written with `/v` or `/log:json`, in command-line runs too.
- **Crash dumps:** `WBFL::System::CrashDump` writes a small minidump (thread information and stacks, a few hundred KB) named to match the session log (`.dmp`; a session's second dump gets `_2`), and the last 3 are kept. It's written for Critical outcomes (`Boundary::Handle`, which gives it to the host in `Failure::DumpFile`; the terminate handler; MFC's `CXShutDown` and out-of-memory path) and for crashes (the unhandled-exception filter EAF installs, which also logs the crash at Critical and then lets Windows handle it as before). A dump written inside the catch block shows the stack where the exception was thrown. Command-line runs write dumps too, and their `.err` file gives the path. Nothing is uploaded: the Critical message gives the file's path and asks the user to send it with the log. Full-memory dumps are a developer setting: the environment variable `WBFL_CRASHDUMP=full`.
- Files are UTF-8.
- Messages that mention the log give its full path (`CEAFApp::GetLogFileName`), and Help has "Open Log Folder" (`EAFID_OPEN_LOG_FOLDER`).
- When a debugger is attached, EAF also adds the debug-window sink.

## Problem reports

`WBFL::System::ProblemReport` collects files and texts, lets the user leave items out, and writes the rest in a zip file. It has no windows, so any host can use it. Nothing is sent.

- `CEAFApp::AddToProblemReport` adds the open documents, the logs and crash dumps of this session and the one before (`AddSessionFiles`), and the versions of Windows and of every loaded DLL that isn't part of Windows (`AddVersions`). *Help > Create Problem Report* shows the result in a window. The MCP server's `app.problem_report` saves it directly.
- `CEAFDocument::AddToProblemReport` adds a copy of the document with its unsaved changes. Neither the document's file nor its modified state changes. Override it, and call the base class, for a document type that needs other files too. Files that are made only for the report go in `ProblemReport::GetTemporaryFolder`, which is deleted with the report.
- The window can open a message with the report in the user's mail program (`WBFL::EAF::OpenMailMessage`, Simple MAPI, with a `mailto:` address if that fails). The address is `SupportEmail` in the application's `Settings` registry key: the user's, or else the machine's, which the installer writes (`SupportEmail` in `Installer/Include/CustomizationVariables.wxi`). Without either it is blank.
- Something that can't be added is noted in the report's `Report.txt`, and the rest goes on (`ProblemReport::Collect`). A project that can't be copied is replaced by its last saved file, and the note says so.
- If the session before this one left a crash dump, `CEAFApp::OfferProblemReport` offers a report at the start. That is after the project is opened or recovered, so the project is in it.

What to do with a report that a user sends is in \ref WBFL_Reported_Errors.

The zip code (`System/zip.h`, `System/unzip.h`) is Info-ZIP's, as repackaged by Lucian Wischik. PGSuper's configuration packages use it too.

## What replaces what

| Today | Becomes |
|---|---|
| `WBFL::System::Logger` (one stream, one global level) | the facade, with sinks, categories, scopes and the flight recorder |
| EAF's `%APPDATA%\<app>\<app>.log`, overwritten at start | the session log files (done in EAF; the old file is deleted at start-up) |
| `IEAFProjectLog::LogMessage` | a severity argument and the document scope, or direct `Logger` calls (done: `LogMessage(severity, text)` logs in `EAF.Project` with the document as its scope) |
| `Debug::Diagnostics` (`WATCH`, `WARN`) | `WBFL_LOG` at Debug or Warning in the component's category (done in WBFL; libraries use Debug or Trace) |
| `Debug::LogContext` | retired |
| PGSuper's agent logs (`LOG`, `LOGX`, Debug builds only) | Debug records in `PGS.<Agent>` |
| `LOG_EXECUTION_TIME` | `WBFL_LOG_TIMED` |
| The designer log (`DLOG`, ...) | the `PGS.Designer` category with its own file sink |
| `TxnManager::WriteTransactionLog` | each committed transaction logged as it happens (`EAF.Edits`, `PGS.Edits`) |
| The command line's `.err` file | `WBFL::EAF::CommandLine` (the failures only; the details are in the log) |

## Checklist

- [ ] Only `Logger` and the `WBFL_LOG...` macros; no `OutputDebugString`, `TRACE`, `std::cout` or private log files
- [ ] The component's own category
- [ ] Libraries log at Debug and Trace only
- [ ] Thrown exceptions aren't logged; boundaries log them once
- [ ] High-volume detail at Trace
- [ ] Tests that depend on a log record check it with the capture sink
