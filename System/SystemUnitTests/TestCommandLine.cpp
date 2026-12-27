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

#include "pch.h"
#include <CppUnitTest.h>
#include <System/CommandLine.h>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   TEST_CLASS(TestCommandLine)
   {
      const CommandLine m_Line{ L"Test", L"Tests things.", { { L"run", L"<file> [--out <file>]", L"Run it", L"More.\n", { { L"--out", L"-o" }, { L"--fast", L"-f", false } } }, { L"help", L"", L"Show help" } }, L"\nThe end.\n" };

      CommandArguments Parse(const std::vector<std::wstring>& arguments) const { return m_Line.Parse(*m_Line.Find(L"run"), arguments); }

      std::wstring GetProblem(const std::vector<std::wstring>& arguments) const
      {
         try
         {
            Parse(arguments);
         }
         catch (const BadCommandLine& bad)
         {
            Assert::AreEqual(std::wstring(L"run"), bad.Command);
            return bad.Message;
         }
         Assert::Fail(L"The command line isn't right");
      }

   public:
      TEST_METHOD(Parse_ReadsEveryForm)
      {
         for (const std::vector<std::wstring>& arguments : std::vector<std::vector<std::wstring>>{ { L"a", L"--out", L"b", L"--fast" }, { L"-o", L"b", L"-f", L"a" }, { L"--OUT=b", L"-F", L"a" }, { L"-f", L"-o", L"b", L"--", L"a" } })
         {
            const auto parsed = Parse(arguments);
            Assert::AreEqual(size_t(1), parsed.Values.size());
            Assert::AreEqual(std::wstring(L"a"), parsed.Values.front());
            Assert::AreEqual(std::wstring(L"b"), parsed.Get(L"--out"));
            Assert::IsTrue(parsed.Has(L"--fast"));
            Assert::IsFalse(parsed.bHelp);
         }

         // after -- a dash isn't special, and a value can start with one or have an equal sign
         Assert::AreEqual(std::wstring(L"--out"), Parse({ L"--", L"--out" }).Values.front());
         Assert::AreEqual(std::wstring(L"a=b"), Parse({ L"--out=a=b" }).Get(L"--out"));
         Assert::IsFalse(Parse({}).Has(L"--out"));
         Assert::AreEqual(std::wstring(), Parse({}).Get(L"--out"));
      }

      TEST_METHOD(Parse_SaysWhatIsWrong)
      {
         Assert::AreEqual(std::wstring(L"\"--slow\" isn't an option of run."), GetProblem({ L"--slow" }));
         Assert::AreEqual(std::wstring(L"\"--fast=yes\" isn't an option of run."), GetProblem({ L"--fast=yes" }));
         Assert::AreEqual(std::wstring(L"\"-out\" isn't an option of run."), GetProblem({ L"-out", L"b" }));
         Assert::AreEqual(std::wstring(L"--out needs a value."), GetProblem({ L"a", L"--out" }));
         Assert::AreEqual(std::wstring(L"--out needs a value."), GetProblem({ L"--out=" }));

         // the next argument isn't a value if it starts with a dash
         Assert::AreEqual(std::wstring(L"--out needs a value."), GetProblem({ L"a", L"--out", L"--fast" }));
         Assert::AreEqual(std::wstring(L"-o needs a value."), GetProblem({ L"-o", L"-1" }));
         Assert::AreEqual(std::wstring(L"-1"), Parse({ L"--out=-1" }).Get(L"--out"));

         // names can't be shortened, and a value can't be joined to a short name
         Assert::AreEqual(std::wstring(L"\"--fa\" isn't an option of run."), GetProblem({ L"--fa" }));
         Assert::AreEqual(std::wstring(L"\"-ofile\" isn't an option of run."), GetProblem({ L"-ofile" }));
      }

      TEST_METHOD(Help)
      {
         for (auto option : { L"--help", L"-h", L"-H", L"/?", L"-?" })
            Assert::IsTrue(Parse({ L"a", option }).bHelp);
         Assert::IsFalse(Parse({ L"--", L"--help" }).bHelp);

         Assert::AreEqual(std::wstring(L"Tests things.\n\nUsage: Test <command> [options]\n\nCommands:\n  run       Run it\n  help      Show help\n\nThe end.\n"), m_Line.GetUsage());
         Assert::AreEqual(std::wstring(L"Run it.\n\nUsage: Test run <file> [--out <file>]\n\nMore.\n"), m_Line.GetUsage(*m_Line.Find(L"RUN")));
         Assert::AreEqual(std::wstring(L"Show help.\n\nUsage: Test help\n"), m_Line.GetUsage(*m_Line.Find(L"help")));
         Assert::IsNull(m_Line.Find(L"walk"));

         Assert::AreEqual(std::wstring(L"Wrong.\n\nSee \"Test --help\".\n"), m_Line.GetMessage({ L"Wrong." }));
         Assert::AreEqual(std::wstring(L"Wrong:\n  a\n\nSee \"Test help run\".\n"), m_Line.GetMessage({ L"Wrong:\n  a\n", L"run" }));
      }

      TEST_METHOD(WriteTextFile_IsUtf8)
      {
         const auto file = std::filesystem::temp_directory_path() / (L"CommandLine" + std::to_wstring(::GetCurrentProcessId()) + L".txt");
         Assert::IsTrue(WriteTextFile(file.wstring(), L"\x03A9\n"));
         std::string bytes;
         {
            std::ifstream stream(file, std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
         }
         std::filesystem::remove(file);
         Assert::AreEqual(std::string("\xEF\xBB\xBF\xCE\xA9\r\n"), bytes);
         Assert::IsFalse(WriteTextFile((file / L"a.txt").wstring(), L"a"));
      }
   };
}
