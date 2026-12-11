# Logging {#WBFL_Logging}

This page is the standard for logging in WBFL's libraries, in EAF and in the applications built on them. It goes with \ref WBFL_Error_Handling, which says who throws, who catches and who logs a failure.

> **Status (December 2026):** this standard has been decided but is still being implemented. Today `WBFL::System::Logger` is one stream with one global level, EAF writes one `<app>.log` that is overwritten at every start, and several older mechanisms (listed at the end) are still in use. Names marked *(planned)* don't exist yet. New code follows this page.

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

### The macros *(planned)*

~~~
WBFL_LOG(category, severity, format, args...)   // formats only if some sink, or the flight recorder, will keep it
WBFL_LOG_SCOPE(name, fields...)                 // adds a scope (document, operation, iteration) to every record inside it
WBFL_LOG_TIMED(category, name)                  // logs the time a block took, at Debug
Logger::Exception(category, ex)                 // for boundaries: the exception with its reason, context and causes
~~~

For example:

~~~
void Designer::DesignForFlexure(const SegmentKey& segmentKey)
{
   WBFL_LOG_SCOPE(_T("Flexure design"), {{_T("segment"), segmentKey}});
   WBFL_LOG_TIMED(_T("PGS.Designer"), _T("DesignForFlexure"));
   for (auto iteration = 0; ...; iteration++)
   {
      WBFL_LOG(_T("PGS.Designer"), Severity::Trace, _T("iteration {}: strands {}, fc {}"), iteration, nStrands, fc);
      ...
   }
}
~~~

Formatting uses `std::format`, and the level is checked before anything is formatted, so a record nobody will read costs almost nothing.

### Records

Each record has: the time (to the millisecond), the severity, the category, the message, its fields (name = value), the scope stack (document, operation, ...), the thread, and for an exception its type, reason, file, line, context and cause chain.

### Sinks

Each sink has its own level, and the host chooses which sinks are on.

| Sink | Notes |
|---|---|
| Session log file | text, UTF-8, one line per record with its fields |
| Debug window | `OutputDebugString` |
| JSON Lines file | one JSON object per record, for tools, support scripts and MCP. Off by default in the UI; on for headless hosts, MCP servers and with `/v`; can be switched on alone (`/log:json`) |
| Capture | for unit tests: tests check what was logged (\ref WBFL_Testing) |
| `.err` file | command-line runs |
| Host callback | Python's `logging` module, an MCP server |
| Per-category file | a category with its own reader, e.g. the designer trace |

Writes are locked, so any thread can log. Sinks write on the calling thread; an asynchronous sink can be added later if measurement shows a need.

### The flight recorder

A ring buffer of the last 2,000 records at Debug and above is kept **whatever the verbosity**. When a boundary logs an Error or Critical, it writes the failing operation's buffered records to the log under "context before the error".

A buffered record keeps its format string and a copy of its arguments; the text is formatted only if the record is written out. Trace records aren't buffered unless their category asks for it. The buffer size can be changed through the API or `WBFL_LOG`.

The flight recorder is why there are no "developer-only" logs: the detail is always there when something fails.

## Configuration

| Setting | Effect |
|---|---|
| `/v` | everything at Debug goes to the session log (and the JSON Lines file) |
| `/v:<category>=<level>` | one category, e.g. `/v:PGS.Designer=Trace` |
| `/log:json` | the JSON Lines file only |
| `WBFL_LOG` environment variable | the same settings, for headless hosts and tests |
| The API | the same settings, for hosts |

EAF's logging-verbosity command keeps working.

## Files

- **Session logs:** `%APPDATA%\<app>\Logs\<app>_<yyyymmdd_hhmmss>_<pid>.log`, one per run, so two copies running at once never share a file. The 10 newest are kept; older ones are deleted at start-up.
- **Command-line and test runs** (`/TestR`, the regression runner) write to `%APPDATA%\<app>\Logs\CommandLine` with their own limit, so they never push out interactive sessions.
- **JSON Lines files** use the same names (`.jsonl`) and retention.
- **Crash dumps:** a small minidump (thread information and stacks, a few hundred KB) for Critical outcomes and for unhandled crashes, named to match the session log; the last 3 are kept. Command-line and headless hosts write them too. Nothing is uploaded: the Critical message gives the file's path and asks the user to send it with the log. Full-memory dumps only through a developer setting.
- Files are UTF-8.
- Messages that mention the log give its full path, and Help has "Open log folder".

## What replaces what

| Today | Becomes |
|---|---|
| `WBFL::System::Logger` (one stream, one global level) | the facade, with sinks, categories, scopes and the flight recorder |
| EAF's `%APPDATA%\<app>\<app>.log`, overwritten at start | the session log files (the old file is deleted once) |
| `IEAFProjectLog::LogMessage` | a severity argument and the document scope, or direct `Logger` calls |
| `Debug::Diagnostics` (`WATCH`, `WARN`) | `WBFL_LOG` at Debug or Warning in the component's category |
| `Debug::LogContext` | retired |
| PGSuper's agent logs (`LOG`, `LOGX`, Debug builds only) | Debug records in `PGS.<Agent>` |
| `LOG_EXECUTION_TIME` | `WBFL_LOG_TIMED` |
| The designer log (`DLOG`, ...) | the `PGS.Designer` category with its own file sink |
| `TxnManager::WriteTransactionLog` | each committed transaction logged as it happens (`EAF.Edits`, `PGS.Edits`) |
| The command line's `.err` file | a sink |

## Checklist

- [ ] Only `Logger` and the `WBFL_LOG...` macros; no `OutputDebugString`, `TRACE`, `std::cout` or private log files
- [ ] The component's own category
- [ ] Libraries log at Debug and Trace only
- [ ] Thrown exceptions aren't logged; boundaries log them once
- [ ] High-volume detail at Trace
- [ ] Tests that depend on a log record check it with the capture sink
