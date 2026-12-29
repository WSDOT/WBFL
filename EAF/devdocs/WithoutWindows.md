Programs Without Windows {#WBFL_EAF_WithoutWindows}
==========================
An application's agents can do their work without the application: in a command line program, a script, a server or a unit test. The results are the same, because the agents are the same. Three classes and a function make this possible.

| Part | Header | What it does |
|------|--------|--------------|
| `HeadlessDocument` | `EAF/HeadlessDocument.h` | A broker with the application's agents and one file, a Status Center, an Undo list, display units and reports |
| `LoadAgents` | `EAF/ComponentLoader.h` | Creates the agents that the manifests in the program's folder list |
| `RunFileRequest` | `EAF/HeadlessDocument.h` | Runs a request and turns the errors that a user can do something about into text |
| `ConsoleProgram` | `EAF/ConsoleProgram.h` | Starts a command line program: the console, COM, the log and the progress line |

An application puts a **session** of its own on top, so nobody else has to know which agents and which file format it has. `xbrSession` in XBeamRate is an example.

~~~
using namespace WBFL::EAF;

HeadlessDocument document({ _T("XBeamRate"), 1.0, version }, LoadAgents(CATID_XBeamRateAgent, folders));
document.Open(file);
document.SetUnitMode(UnitMode::SI);
const auto report = document.CreateReport(document.GetReportNames().front());
WBFL::ReportMgr::SaveReportAsHtml(*report, reportFile);
~~~

## What an agent must do

- **Get everything from the broker.** An agent has a pointer to it. `EAFGetDocument()`, `EAFGetApp()`, `EAFGetMainFrame()` and `AfxGetApp()` have nothing to give. An object that isn't an agent, such as a chapter builder, gets the broker from whoever creates or calls it. If that isn't possible in older code, `Broker::GetCurrent()` returns the broker of the open project, with or without windows (`EAFGetBroker()` calls it). It doesn't know which project is meant if several are open, so new code doesn't use it.
- **Do what is for windows in `IntegrateWithUI` and `IntegrateWithGraphing`.** A `HeadlessDocument` only asks for `IntegrateWithReporting`. What is needed always goes in `Init`, such as `IEAFTransactions::SetEditTarget`.
- **Expect that some interfaces aren't there.** `IEAFMainMenu`, `IEAFToolbars`, `IEAFViewRegistrar` and `IEAFGraphManager` belong to windows.
- **Set up what it needs itself.** The styles of reports are an example: call `StyleManager::InitStyles()` when the reports are added. Don't count on another application to have done it.
- **Never show a message.** Throw, or put it in the Status Center.

The interfaces that are there are `IEAFDisplayUnits`, `IEAFDocument`, `IEAFStatusCenter`, `IEAFTransactions`, `IEAFProgress`, `IEAFProjectLog` and `IEAFReportManager`.

## Edits

Each call that changes the input is an edit of its own. `HeadlessDocument::Edit` makes several into one:

~~~
auto edit = document.Edit(_T("Shift piers"));
pBridge->SetPierLocation(1, 350); // past pier 2 for a moment
pBridge->SetPierLocation(2, 450);
edit.Commit();                    // checked here; one step in the Undo list
~~~

Without the `Commit`, everything is put back, also when something throws. A file can't be saved and a report can't be created while an edit is open, because the input may be incomplete. "Edits and Undo" in \ref WBFL_Error_Handling has the rules.

## Errors

~~~
if (const auto error = RunFileRequest(_T("XBR.Command"), _T("open"), file, [&] { document.Open(file); }))
{
   std::wcerr << error->UserMessage << L"\n"; // for the user
   return 2;                                  // error->Details is for the developer, and is in the log
}
~~~

| What goes wrong | What is thrown | `RunFileRequest` |
|---|---|---|
| A file can't be opened or written, or an agent can't read its data | `XDocumentFile` | returns a text |
| Something in the file isn't right | `XStructuredLoad`, `XStructuredSave` | returns a text |
| A report can't be written | `WBFL::ReportMgr::XReportFile` | returns a text |
| An agent is missing | `XComponent` | returns a text: repair the installation |
| An edit would add an error to the input | `WBFL::System::XValidation` | lets it go on: the caller made the edit |
| A fault in the program | anything else | lets it go on to the program's boundary |

Use `RunFileRequest` in everything that works without windows, so that users get the same message for the same problem everywhere. A document reads one file. If that fails, make a new document.

## Progress

Agents report their progress with `IEAFProgress`, as they do for the progress window:

~~~
GET_IFACE(IEAFProgress, pProgress);
CEAFAutoProgress ap(pProgress);
pProgress->UpdateMessage(_T("Load rating the cross beam"));
~~~

`SetProgressHandler` decides who gets the messages. Nobody does if it isn't called. The handler runs in the thread that does the work and can be called many times, so it must be fast and must not throw. A script or a server can pass the messages on. For a command line program, `ConsoleProgram::GetProgressHandler` shows them as one line that is overwritten.

## A command line program

~~~
int wmain(int argc, wchar_t* argv[])
{
   AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0);
   WBFL::EAF::ConsoleProgram program(L"XBeamRateCmd", argc, argv);
   return static_cast<int>(RunXBeamRateCommand(program.GetArguments(), std::wcout, std::wcerr, program.GetProgressHandler(), folders));
}
~~~

Everything else goes in a DLL, in a function that writes to the streams it is given, so unit tests can run it. The rules for commands and options are in \ref WBFL_Command_Lines.

The log is in `%APPDATA%\BridgeLink\Logs\CommandLine`, with those of BridgeLink's own command line runs. The name starts with the name of the program.

A program that uses WBFL's COM objects needs `WBFL\RegFreeCOM\WBFL.manifest` in its own manifest (`AdditionalManifestFiles` in the project).

## Testing

- `TestHeadlessDocument.cpp` in `EAFUnitTests` has a small agent to start from.
- A test runs in Visual Studio's program, which doesn't have the manifest for COM objects. Add the manifest to the test DLL and activate it, as the class `ComObjects` in XBeamRate's `SessionTests.cpp` does.
- Compare the results with files that the application itself wrote. XBeamRate's test runs all models of its regression test and compares them with the Datum.
