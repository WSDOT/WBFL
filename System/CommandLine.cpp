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

#include <System\SysLib.h>
#include <System\CommandLine.h>
#include <Windows.h>
#include <algorithm>
#include <cwchar>
#include <format>
#include <fstream>

using namespace WBFL::System;

bool CommandArguments::Has(const std::wstring& option) const
{
   return Options.contains(option);
}

std::wstring CommandArguments::Get(const std::wstring& option) const
{
   const auto found = Options.find(option);
   return found == Options.end() ? std::wstring() : found->second;
}

CommandLine::CommandLine(std::wstring program, std::wstring description, std::vector<Command> commands, std::wstring notes) :
   m_Program(std::move(program)), m_Description(std::move(description)), m_Commands(std::move(commands)), m_Notes(std::move(notes))
{
}

bool CommandLine::IsSame(const std::wstring& a, const std::wstring& b)
{
   return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

bool CommandLine::IsHelpOption(const std::wstring& argument)
{
   return IsSame(argument, L"--help") || IsSame(argument, L"-h") || argument == L"-?" || argument == L"/?";
}

const Command* CommandLine::Find(const std::wstring& name) const
{
   const auto found = std::find_if(m_Commands.begin(), m_Commands.end(), [&](const auto& command) { return IsSame(name, command.Name); });
   return found == m_Commands.end() ? nullptr : &*found;
}

CommandArguments CommandLine::Parse(const Command& command, const std::vector<std::wstring>& arguments) const
{
   CommandArguments parsed;
   bool bOptions = true; // false after --
   for (std::size_t i = 0; i < arguments.size(); i++)
   {
      std::wstring argument = arguments[i];
      if (bOptions && IsHelpOption(argument))
      {
         parsed.bHelp = true;
         return parsed;
      }
      if (bOptions && argument == L"--")
      {
         bOptions = false;
         continue;
      }
      if (!bOptions || !argument.starts_with(L"-"))
      {
         parsed.Values.push_back(argument);
         continue;
      }

      std::optional<std::wstring> value;
      if (const auto equal = argument.find(L'='); argument.starts_with(L"--") && equal != std::wstring::npos)
      {
         value = argument.substr(equal + 1);
         argument.erase(equal);
      }

      const auto option = std::find_if(command.Options.begin(), command.Options.end(), [&](const auto& o) { return IsSame(argument, o.Name) || (!o.ShortName.empty() && IsSame(argument, o.ShortName)); });
      if (option == command.Options.end() || (value && !option->bHasValue))
         throw BadCommandLine{ std::format(L"\"{}\" isn't an option of {}.", arguments[i], command.Name), command.Name };

      if (option->bHasValue)
      {
         if (!value && i + 1 < arguments.size() && !arguments[i + 1].starts_with(L"-"))
            value = arguments[++i];
         if (!value || value->empty())
            throw BadCommandLine{ std::format(L"{} needs a value.", argument), command.Name };
      }
      parsed.Options[option->Name] = value.value_or(std::wstring());
   }
   return parsed;
}

std::wstring CommandLine::GetUsage() const
{
   auto text = std::format(L"{}\n\nUsage: {} <command> [options]\n\nCommands:\n", m_Description, m_Program);
   for (const auto& command : m_Commands)
      text += std::format(L"  {:<10}{}\n", command.Name, command.Summary);
   return text + m_Notes;
}

std::wstring CommandLine::GetUsage(const Command& command) const
{
   auto text = std::format(L"{}.\n\nUsage: {} {}{}{}\n", command.Summary, m_Program, command.Name, command.Arguments.empty() ? L"" : L" ", command.Arguments);
   if (!command.Details.empty())
      text += L"\n" + command.Details;
   return text;
}

std::wstring CommandLine::GetMessage(const BadCommandLine& bad) const
{
   return std::format(L"{}{}See \"{} {}{}\".\n", bad.Message, bad.Message.ends_with(L"\n") ? L"\n" : L"\n\n", m_Program, bad.Command.empty() ? L"--help" : L"help ", bad.Command);
}

bool WBFL::System::WriteTextFile(const std::wstring& file, const std::wstring& text)
{
   const int count = static_cast<int>(text.size());
   std::string bytes(::WideCharToMultiByte(CP_UTF8, 0, text.data(), count, nullptr, 0, nullptr, nullptr), '\0');
   ::WideCharToMultiByte(CP_UTF8, 0, text.data(), count, bytes.data(), static_cast<int>(bytes.size()), nullptr, nullptr);

   std::ofstream stream(file); // text mode
   stream << "\xEF\xBB\xBF" << bytes; // the UTF-8 mark
   stream.close();
   return !stream.fail();
}
