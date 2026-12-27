///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

/// \file CommandLine.h
/// The command line of a program with commands, such as "BarlistCmd report a.bar --out a.pdf". It follows the usual rules:
/// - options start with two dashes, and can have a short form with one: --out and -o
/// - the value of an option is the next argument, or comes after an equal sign: --units SI and --units=SI. A value that starts with a dash
///   needs the equal sign.
/// - an argument after -- isn't an option, even if it starts with a dash
/// - --help, -h, -? and /? ask for help, alone or after a command
/// - upper and lower case are the same in the names of commands and options
///
/// These rules, and the texts, are what users and their scripts depend on. devdocs/Command Lines.md tells why this isn't Boost.Program_options, when
/// that would be better, and how to change to it without users or plug-ins noticing. For that reason Boost must not be in this header, and
/// this header must not be in the interface of a plug-in.

#include <System\SysExportMacros.h>
#include <map>
#include <optional>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes

namespace WBFL::System
{
   /// An option of a command
   struct CommandOption
   {
      std::wstring Name;       ///< with the dashes, such as --out
      std::wstring ShortName;  ///< such as -o
      bool bHasValue = true;   ///< false for a switch
   };

   /// A command of the program. The texts are for its help.
   struct Command
   {
      std::wstring Name;
      std::wstring Arguments;  ///< such as "<file> [--out <file>]"
      std::wstring Summary;    ///< one line, without a period
      std::wstring Details;    ///< what else users need to know, such as the options. The lines end with a line feed.
      std::vector<CommandOption> Options;
   };

   /// What is wrong with a command line. The messages are for the person who typed it.
   struct BadCommandLine
   {
      std::wstring Message;
      std::wstring Command; ///< the command with the problem. Empty if it isn't known.
   };

   /// The arguments of a command
   class SYSCLASS CommandArguments
   {
   public:
      /// Returns true if the option is there
      bool Has(const std::wstring& option) const;

      /// Returns the value of an option, or an empty text if it isn't there
      std::wstring Get(const std::wstring& option) const;

      std::vector<std::wstring> Values;            ///< the arguments that aren't options, in their order
      std::map<std::wstring, std::wstring> Options; ///< the value of each option, by the option's Name
      bool bHelp = false;                          ///< help was asked for. The other members can be incomplete then.
   };

   /// The commands of a program
   class SYSCLASS CommandLine
   {
   public:
      /// \param program The name users type
      /// \param description What the program does, in one line
      /// \param commands All commands, in the order for the help
      /// \param notes Text for the end of the help, such as the exit codes. The lines end with a line feed.
      CommandLine(std::wstring program, std::wstring description, std::vector<Command> commands, std::wstring notes);

      /// Returns the command with this name, or nullptr
      const Command* Find(const std::wstring& name) const;

      /// Reads the arguments of a command. Throws BadCommandLine.
      /// \param arguments The arguments after the name of the command
      CommandArguments Parse(const Command& command, const std::vector<std::wstring>& arguments) const;

      std::wstring GetUsage() const;
      std::wstring GetUsage(const Command& command) const;

      /// Returns the text to show for a bad command line: what is wrong, and where the help is
      std::wstring GetMessage(const BadCommandLine& bad) const;

      static bool IsHelpOption(const std::wstring& argument);

      /// Compares names. Upper and lower case are the same.
      static bool IsSame(const std::wstring& a, const std::wstring& b);

   private:
      std::wstring m_Program;
      std::wstring m_Description;
      std::vector<Command> m_Commands;
      std::wstring m_Notes;
   };

   /// Writes a text as a UTF-8 file, with a mark at the start that tells programs so. Returns false if it can't be written.
   bool SYSFUNC WriteTextFile(const std::wstring& file, const std::wstring& text);
}

#pragma warning(pop)
