# Working on a Reported Error {#WBFL_Reported_Errors}

This page is for a developer who gets an error report from a user and hasn't done this before. It goes from the user's message to a fix with a test. It is for BridgeLink, all of its applications, and the plug-ins. A worked example is at the end.

## 1. What to ask the user for

Ask for a **problem report**: *Help > Create Problem Report*. It is one zip file, and it has everything that the program can collect by itself. Ask also for what it can't know:

- What did you do just before the error? Which window, which button?
- What did you expect, and what happened?
- Does it happen every time?

If the program doesn't start, ask for the newest `.log` and `.dmp` files in `%APPDATA%\BridgeLink\Logs`, and the project file. Only the 10 newest logs and 3 newest dumps are kept, so ask soon.

**The report is private.** It has the user's project, and the logs have names of files and folders, often with the user's name. Keep it out of the repositories, out of public issue trackers and forums, and delete it when the work is done. A project can be used as a regression test only if the user agrees. A small project of your own that shows the same error is better.

## 2. What is in the report

| File | What it tells you |
|---|---|
| `Report.txt` | the user's description, the list of files, and notes about anything that couldn't be added |
| `Versions.txt` | the versions of Windows, the program and each loaded DLL that isn't part of Windows |
| `Project/...` | the project as it was, with unsaved changes. After a crash, it is the recovered or the last saved project |
| `Logs/*.log` | what happened, in this session and the one before. After a crash, the error is in the one before |
| `Logs/*.dmp` | the state of the program at a crash or an internal error. Its name is the same as the log's |
| `Logs/*.jsonl` | the log for tools, if the user started the program with `/v` or `/log:json` |

## 3. Get the same source

1. Read BridgeLink's version in `Versions.txt`, for example 10.0.0.1. Check that our DLLs all have it. A DLL with another version is a finding: the installation is mixed.
2. The release tag is `release_10.0.0.1`, or `beta_10.0.0.1` for a beta release. Every repository has it (see `Release Procedures.md` in BridgeLink).
3. Look at the source of that tag, not at today's: `git show release_10.0.0.1:EAF/EAFApp.cpp`. To have all of it, make a second working folder: `git worktree add ..\WBFL_10.0.0.1 release_10.0.0.1`. Your own work isn't touched.

Look in the release notes and the history whether it's fixed already: `git log release_10.0.0.1.. -- EAF/EAFApp.cpp`.

## 4. Read the log first

Many errors are solved here, without a debugger. Go to the end and look for `[Error]` and `[Critical]`:

- **Error**: a request failed and the program went on. The lines below it have the message, the file and line that threw it, the reason, the context (such as the girder or the file) and the causes, the original error last.
- **"context before the error"**: the detail recorded just before it, even if the user's log was at its normal level.
- **Critical, "The program crashed"**: the exception code, the address and the name of the dump. `0xC0000005` is an access violation, usually a null or deleted object. Go to step 6.
- **Warning**: an edit or a file that was refused. Often normal, and a hint of what the user was doing.

Then read upwards: which file was opened, which edits were made, in which order. \ref WBFL_Logging has the format and the categories.

## 5. Try to repeat it

Copy the project out of the zip file and open the copy in the *same version* of the program. Do what the log and the user say. If it happens, use the debugger on your own build and skip step 6.

If it doesn't happen, compare: the version, the plug-ins in `Versions.txt`, the order of the edits, the size of the project.

## 6. Read the crash dump

A dump has addresses. The symbol files (`.pdb`) turn them into functions and source lines. They must be from exactly the build that the user has, so each release saves them in `\ARP_SYMBOLS` (see "Symbol files" in `Release Procedures.md`). `\ARP_SYMBOLS\Releases\10.0.0.1.txt` shows whether that release is there. In the paths below, use the drive or the server where the folder is.

### With Visual Studio

1. *File > Open > File* and choose the `.dmp`. Visual Studio shows a summary: the exception, the time and the modules.
2. *Set symbol paths*, and add the folder `\ARP_SYMBOLS`. Switch on Microsoft's symbol server too: it has the symbols of MFC and Windows.
3. *Debug with Native Only*. It stops at the instruction that crashed.
4. *Debug > Windows > Call Stack*. Read from the top down to the first function of ours. That's where to start. The cause can be further down: the caller that passed the null.
5. If Visual Studio asks for the source file, choose the one from the release tag (step 3). With today's source, the lines can be wrong.
6. *Debug > Windows > Parallel Stacks* shows what the other threads were doing.

### With WinDbg

WinDbg is free, from the Microsoft Store or with `winget install Microsoft.WinDbg`. Open the dump and enter:

~~~
.sympath srv*\ARP_SYMBOLS;srv*C:\Symbols*https://msdl.microsoft.com/download/symbols
.exepath srv*\ARP_SYMBOLS
.reload
.ecxr
k
~~~

`.ecxr` goes to the place of the crash and `k` shows the call stack. `.frame 2` followed by `dv /t` shows the parameters and local variables of the third line. `~*k` shows the stacks of all threads. `!analyze -v` does the first steps by itself and explains the exception.

### What a small dump can and can't show

It has the stacks of all threads, the registers and the list of loaded modules. So you can see where the program was, and many parameters and local variables. It *doesn't* have the objects in memory: the bridge, the strings and the lists that a pointer leads to show as `????`. Release code is optimized as well: small functions are part of their callers (`Inline Function`), and some variables show an older value or none. For the data, use the project file.

### When the symbols don't load

`lm v m WBFLEAF` (WinDbg), or *Debug > Windows > Modules* (Visual Studio), shows for each module the symbol file or the reason. For a file that was found, WinDbg says `private pdb symbols` and gives its path.

| What you see | Reason |
|---|---|
| the version in the module list isn't the one you expected | another release. Look for its files |
| no matching file in `\ARP_SYMBOLS` | the user has a build that wasn't released with the scripts, such as a developer's or a test build. Ask where it came from |
| only Windows' modules or MFC have no names | Microsoft's symbol server isn't switched on, or can't be reached |
| a module of another company has no names | normal. Look at which function of ours called it |

Building that version again doesn't help. The new `.pdb` files have another identification, and the debuggers refuse them.

### Plug-ins and extensions

- **BridgeLink Professional:** its files are saved in `\ARP_SYMBOLS` too, by its own `UpdateBinFiles.bat`. Its source is in the BSDev repositories.
- **Plug-ins of others:** `Versions.txt` and the module list show them. If the first function of ours was called from one, or one is at the top, try without it. If the error is gone, send its author the call stack, but never the user's report.

## 7. From the cause to the fix

1. Write a test that fails for this reason, before changing the code (\ref WBFL_Testing). Build it with the smallest data that shows the error, not with the user's project.
2. Look for the same mistake elsewhere: search for the pattern, not only the line.
3. Fix the cause. A null pointer check that hides it isn't a fix: ask why the pointer was null. \ref WBFL_Error_Handling says what should be thrown, and who catches it.
4. Was the log enough? If not, add the context that you missed to the exception, so that the next report is easier.
5. Run the unit tests and the regression tests. Then try the user's project again.
6. Add a line to the release notes, tell the user in which version it is fixed, and delete the report.

## Worked example

A null object was passed to `ProblemReport::Collect` on purpose, in a Release build. The dump was copied to another folder and read with Windows' debug engine, the one WinDbg uses, with only the saved symbol files.

**The log** ends with:

~~~
2026-12-30 07:09:57.917 [Critical] [WBFL.System.CrashDump] The program crashed: exception 0xC0000005 at 0xae96d6. Diagnostic file: ...\BridgeLink_20261230_070949_30068.dmp
~~~

An access violation, with nothing in the log that explains it. The lines above it show that `SimpleSpan.pgs` had been opened three seconds before. So the dump is next.

**The call stack**, after `.ecxr` and `k` (shortened):

~~~
(Inline Function)  WBFLSystem!std::_Func_class<void,WBFL::System::ProblemReport &>::_Empty       [...\include\functional @ 1076]
(Inline Function)  WBFLSystem!std::_Func_class<void,WBFL::System::ProblemReport &>::operator()   [...\include\functional @ 1053]
                   WBFLSystem!WBFL::System::ProblemReport::Collect+0x26                          [...\WBFL\System\ProblemReport.cpp @ 225]
                   kernel32!BaseThreadInitThunk+0x17
                   ntdll!RtlUserThreadStart+0x2c
~~~

The top two lines are the standard library, so the error isn't there. The first function of ours is `Collect`, line 225:

~~~
provider(*this);
~~~

**The parameters**, with `.frame 2` (its number in the stack, counted from 0) and `dv /t`:

~~~
class WBFL::System::ProblemReport * this = 0x00000000`00000000
class std::basic_string<...> * what = 0x00000000`00ae96b0
class std::function<void __cdecl(WBFL::System::ProblemReport &)> * provider = 0x00000000`00000000
~~~

`this` and `provider` are both null. Reading `provider` caused the crash. But the function isn't wrong: it was called on an object that doesn't exist. So the search goes on with the caller, the next line down. Here there is only Windows' start of a thread, because the test started the thread directly at this function. In a real case, the line that passed the null is there.
