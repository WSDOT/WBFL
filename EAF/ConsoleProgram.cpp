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

#include "stdafx.h"
#include <EAF\ConsoleProgram.h>
#include <EAF\ComponentManager.h>
#include <System\CrashDump.h>
#include <System\Logger.h>
#include <System\LogSinks.h>
#include <System\SessionFiles.h>
#include <algorithm>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <ShlObj.h>

using namespace WBFL::EAF;
using WBFL::System::Logger;

namespace
{
   constexpr IndexType LogsKept = 1000; // as for BridgeLink's command line: a batch file can have many runs
   constexpr IndexType DumpsKept = 3;

   std::wstring StartLog(const std::wstring& name)
   {
      std::wstring file;
      try
      {
         LPWSTR path = nullptr;
         const HRESULT hr = ::SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, nullptr, &path);
         const std::filesystem::path appData(SUCCEEDED(hr) ? path : L"");
         ::CoTaskMemFree(path);

         const WBFL::System::SessionFiles files(appData / L"BridgeLink" / L"Logs" / L"CommandLine", name);
         file = files.GetFile(L".log").wstring();
         Logger::AddSink(std::make_shared<WBFL::System::TextFileLogSink>(file));
         files.Prune(L".log", LogsKept);
         WBFL::System::CrashDump::Configure(files, DumpsKept);
      }
      catch (const std::exception&) // the folder or the file can't be created
      {
         file.clear(); // the program works without a log
      }
      WBFL::System::CrashDump::InstallUnhandledExceptionFilter();
      if (::IsDebuggerPresent())
         Logger::AddSink(std::make_shared<WBFL::System::DebugWindowLogSink>());
      Logger::ConfigureFromEnvironment();
      WBFL_LOG(_T("EAF.Console"), Info, _T("Command line: {}"), ::GetCommandLine());
      return file;
   }
}

ConsoleProgram::ConsoleProgram(const std::wstring& name, int argc, wchar_t* argv[]) :
   m_Arguments(argv + (std::min)(1, argc), argv + argc)
{
   _setmode(_fileno(stdout), _O_U8TEXT);
   _setmode(_fileno(stderr), _O_U8TEXT);
   m_LogFile = StartLog(name);
   m_bComStarted = SUCCEEDED(::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
}

ConsoleProgram::~ConsoleProgram()
{
   ComponentManager::Terminate();
   if (m_bComStarted)
      ::CoUninitialize();
   Logger::Flush();
}

std::function<void(const std::wstring&)> ConsoleProgram::GetProgressHandler()
{
   DWORD mode;
   if (!::GetConsoleMode(::GetStdHandle(STD_ERROR_HANDLE), &mode))
      return {};
   return [this](const std::wstring& message) { ShowProgress(message); };
}

void ConsoleProgram::ShowProgress(const std::wstring& message)
{
   CONSOLE_SCREEN_BUFFER_INFO info;
   if (!::GetConsoleScreenBufferInfo(::GetStdHandle(STD_ERROR_HANDLE), &info))
      return;

   const auto columns = (std::max)(2, info.srWindow.Right - info.srWindow.Left + 1);
   std::wcerr << L'\r' << FitProgressText(message, columns - 1, m_ProgressLength) << (message.empty() ? L"\r" : L"") << std::flush;
}

std::wstring WBFL::EAF::FitProgressText(const std::wstring& message, size_t width, size_t& previousLength)
{
   auto text = message.substr(0, width);
   std::replace_if(text.begin(), text.end(), [](wchar_t c) { return c < L' '; }, L' '); // one line
   const auto length = text.size();
   if (length < previousLength)
      text.append((std::min)(previousLength, width) - length, L' ');
   previousLength = length;
   return text;
}
