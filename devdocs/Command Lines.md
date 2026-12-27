# Command Lines {#WBFL_Command_Lines}
The programs with a command line, `BarlistCmd`, `BEToolboxCmd` and `XBeamRateCmd`, read it with `WBFL::System::CommandLine` (`System/CommandLine.h`). A new command line program uses it too, so all of them follow the same rules.

A program describes its commands and their options. The class finds a command, reads its arguments, and makes the help. A mistake is thrown as `BadCommandLine`, with a text for the person who typed it. `Barlist/Bars/BarlistCommand.cpp` is an example.

## The start of a program, the log and progress

`WBFL::EAF::ConsoleProgram` (`EAF/ConsoleProgram.h`) is the first thing in `wmain`. It sets the output to UTF-8, starts COM and the log, and unloads the components at the end. \ref WBFL_EAF_WithoutWindows has an example.

A command that can take long shows its progress:
- It is one line that is overwritten, and it is removed at the end.
- It is on the error stream, so it is never part of the results when they are sent to a file.
- It is only shown in a console window. A scheduled task or a script that catches the error stream doesn't get it.
- `--quiet` (`-q`) turns it off.
- It tells what the program is doing. It has no percentage, because the agents don't know how much work is left.

`ConsoleProgram::GetProgressHandler` does all but `--quiet`.

## What must stay the same

Users write scripts, and other people write plug-ins. Neither may break when this class changes.

**For users**
- `--out file`, `--out=file` and `-o file` are the same. So are upper and lower case in the names of commands and options.
- After `--` nothing is an option.
- `--help`, `-h`, `-?` and `/?` show help, even if there is a mistake later in the line.
- Names, exit codes and what goes to standard output or standard error don't change. New ones can be added.

A line that is accepted today must keep its meaning. A line that is an error today can get a meaning later, so when in doubt the class says no:
- A name can't be shortened (`--fa` for `--fast`). A new option could make the short form mean something else.
- A value can't be joined to a short name (`-ofile`).
- The next argument isn't a value if it starts with a dash. `--out --fast` is a forgotten file name. `--out=-1` is a value.

**For plug-ins**
- Plug-ins never see `CommandLine`, or any type of a parser. They tell what they are in plain texts: `IBarlistPlugin` and `ToolDescription` (`BEToolboxCommand.h`). Don't add a parser's type to those interfaces.
- `CommandLine.h` doesn't include Boost, and must not.

## Why this isn't Boost.Program_options

Boost.Program_options is a good library that many programs use, and it was considered in December 2026.
- It would only replace `CommandLine::Parse`, about 45 lines. It doesn't have commands such as `report`, so these, the help for each command and plug-in, and the texts of the errors would still be our own.
- It isn't only headers. A compiled library, made for the version of the compiler and of Boost, would be needed to link `WBFLSystem.dll`.
- The options so far are texts and switches. Its typed values, configuration files and environment variables aren't needed.

What is lost: Boost is tested by far more people, others maintain it, and developers may know it already.

## When to change to Boost

Think about it again when one of these is needed, instead of adding it to `CommandLine`:
- input that is changed from the command line, with many options, or options with numbers and units
- an option that can be given more than once, or with several values
- options from a configuration file or environment variables
- a second fault in `Parse` that Boost doesn't have

## How to change to Boost

Only the body of `CommandLine::Parse` changes, in `CommandLine.cpp`. The header, the programs and the plug-ins stay as they are.

1. Look for a help option before `--` first. Boost reports a mistake before it tells about help.
2. Make a `po::options_description` from `Command::Options`: `po::wvalue<std::wstring>()` for an option with a value, nothing for a switch. The arguments without a name are positional.
3. Use `po::wcommand_line_parser` with this style. Boost's default style lets names be shortened, so don't use it.

       allow_long | long_allow_next | long_allow_adjacent | allow_short | allow_dash_for_short | short_allow_next | case_insensitive

4. Turn Boost's exceptions into `BadCommandLine` with the texts of today. Keep the rules above that are stricter than Boost's, or allow more on purpose.
5. The tests in `TestCommandLine.cpp`, and those of the programs' commands, must pass without a change.

This was tried with 8421 command lines, all combinations of up to three arguments with the options in the unit tests and the common mistakes. Every line that `Parse` accepts means the same to Boost 1.92 with that style. The differences are step 1, and 1149 lines that Boost accepts and `Parse` rejects.
