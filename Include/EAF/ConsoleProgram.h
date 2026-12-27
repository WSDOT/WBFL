///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

/// \file ConsoleProgram.h
/// What command line programs that aren't EAF applications have in common: the console, COM and the log

#include <EAF\EAFExp.h>
#include <functional>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes

namespace WBFL::EAF
{
   /// Sets up a command line program. Make one first in wmain, after AfxWinInit:
   ///
   ///    int wmain(int argc, wchar_t* argv[])
   ///    {
   ///       AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0);
   ///       WBFL::EAF::ConsoleProgram program(L"XBeamRateCmd", argc, argv);
   ///       return static_cast<int>(RunXBeamRateCommand(program.GetArguments(), std::wcout, std::wcerr, program.GetProgressHandler(), folders));
   ///    }
   ///
   /// - The output is UTF-8, so any character can be shown or sent to a file.
   /// - COM is started.
   /// - The log is with those of BridgeLink's command line runs: `%APPDATA%/BridgeLink/Logs/CommandLine`. The name starts with name. The newest
   ///   1000 of a program are kept. The WBFL_LOG environment variable sets its levels.
   /// - A crash writes a dump next to the log.
   ///
   /// At the end the components are unloaded, so nothing that a component made can be used after it.
   class EAFCLASS ConsoleProgram
   {
   public:
      ConsoleProgram(const std::wstring& name, int argc, wchar_t* argv[]);
      ~ConsoleProgram();
      ConsoleProgram(const ConsoleProgram&) = delete;
      ConsoleProgram& operator=(const ConsoleProgram&) = delete;

      /// Returns the command line without the program's name
      const std::vector<std::wstring>& GetArguments() const { return m_Arguments; }

      /// Returns the log's file. Empty if it can't be written.
      const std::wstring& GetLogFile() const { return m_LogFile; }

      /// Returns what shows the progress of long commands (HeadlessDocument::SetProgressHandler) as one line that is overwritten. An empty
      /// text removes it. It is on the error stream, so it isn't in the results if they are sent to a file. The function is empty if the
      /// error stream isn't a console window: then nobody watches.
      std::function<void(const std::wstring&)> GetProgressHandler();

   private:
      std::vector<std::wstring> m_Arguments;
      std::wstring m_LogFile;
      size_t m_ProgressLength = 0;
      bool m_bComStarted;

      void ShowProgress(const std::wstring& message);
   };

   /// Returns the text that is shown for progress: message, cut to fit in a line of width characters, and with enough spaces to cover the previous text
   /// \param message The text
   /// \param width The characters in a line
   /// \param previousLength The number of characters that are shown now. It is changed to that of the new text.
   EAFFUNC std::wstring FitProgressText(const std::wstring& message, size_t width, size_t& previousLength);
}

#pragma warning(pop)
