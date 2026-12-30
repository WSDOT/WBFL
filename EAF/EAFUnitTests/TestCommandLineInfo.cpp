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

// Tests for CEAFCommandLineInfo's logging options (/v, /v:<settings>, /log:json): they're start-up options,
// so they don't count as parameters and don't decide whether the run is a command-line run.

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EAFCommandLineInfo.h>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
   // Parses arguments as CWinApp::ParseCommandLine does: a leading / or - marks a flag, which is passed without it
   void Parse(CEAFCommandLineInfo& info, const std::vector<std::_tstring>& args)
   {
      for (size_t i = 0; i < args.size(); i++)
      {
         const auto& arg = args[i];
         bool bFlag = !arg.empty() && (arg[0] == _T('/') || arg[0] == _T('-'));
         info.ParseParam(bFlag ? arg.c_str() + 1 : arg.c_str(), bFlag, i + 1 == args.size());
      }
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestCommandLineInfo)
   {
   public:
      TEST_METHOD(NoLoggingOptions)
      {
         CEAFCommandLineInfo info;
         Parse(info, { _T("Bridge.pgs") });
         Assert::IsFalse(info.m_bVerboseLogging);
         Assert::IsFalse(info.m_bJsonLog);
         Assert::IsTrue(info.m_LogSettings.empty());
         Assert::IsFalse(info.m_bCommandLineMode ? true : false);
      }

      TEST_METHOD(Verbose_AloneIsNotACommandLineRun)
      {
         CEAFCommandLineInfo info;
         Parse(info, { _T("/v") });
         Assert::IsTrue(info.m_bVerboseLogging);
         Assert::AreEqual(0u, info.m_nParams);
         Assert::IsFalse(info.m_bCommandLineMode ? true : false);
      }

      TEST_METHOD(Verbose_WithAFile_OpensTheFile)
      {
         for (const auto& args : std::vector<std::vector<std::_tstring>>{ { _T("/v"), _T("Bridge.pgs") }, { _T("Bridge.pgs"), _T("/v") } })
         {
            CEAFCommandLineInfo info;
            Parse(info, args);
            Assert::IsTrue(info.m_bVerboseLogging);
            Assert::AreEqual(1u, info.m_nParams);
            Assert::IsTrue(CCommandLineInfo::FileOpen == info.m_nShellCommand);
            Assert::AreEqual(_T("Bridge.pgs"), (LPCTSTR)info.m_strFileName);
            Assert::IsFalse(info.m_bCommandLineMode ? true : false); // opens the file in the UI
         }
      }

      TEST_METHOD(Verbose_Last_KeepsACommandLineRun)
      {
         CEAFCommandLineInfo info;
         Parse(info, { _T("/TestR"), _T("Bridge.pgs"), _T("Bridge.test"), _T("/v") });
         Assert::IsTrue(info.m_bVerboseLogging);
         Assert::AreEqual(3u, info.m_nParams);
         Assert::IsTrue(info.m_bCommandLineMode ? true : false);
      }

      TEST_METHOD(RestartByWindows_IsNotACommandLineRun)
      {
         // Windows adds its option to the command line the program was started with
         const std::_tstring restart(_T("/RestartByRestartManager:76CCE1FD-49BB-48fe-9865-168D3A2659CF"));
         for (const auto& args : std::vector<std::vector<std::_tstring>>{ { restart }, { _T("/v"), restart }, { restart, _T("/v") }, { _T("Bridge.pgs"), restart } })
         {
            CEAFCommandLineInfo info;
            Parse(info, args);
            Assert::IsTrue(CCommandLineInfo::RestartByRestartManager == info.m_nShellCommand);
            Assert::AreEqual(_T("76CCE1FD-49BB-48fe-9865-168D3A2659CF"), (LPCTSTR)info.m_strRestartIdentifier);
            Assert::IsFalse(info.m_bCommandLineMode ? true : false);
         }
      }

      TEST_METHOD(CategorySettings_AndJson)
      {
         CEAFCommandLineInfo info;
         Parse(info, { _T("/v:PGS.Designer=Trace"), _T("/log:json"), _T("/v:WBFL.Math=Debug+"), _T("Bridge.pgs") });
         Assert::IsFalse(info.m_bVerboseLogging);
         Assert::IsTrue(info.m_bJsonLog);
         Assert::AreEqual((size_t)2, info.m_LogSettings.size());
         Assert::AreEqual(std::_tstring(_T("PGS.Designer=Trace")), info.m_LogSettings[0]);
         Assert::AreEqual(std::_tstring(_T("WBFL.Math=Debug+")), info.m_LogSettings[1]);
         Assert::AreEqual(1u, info.m_nParams);
         Assert::IsFalse(info.m_bCommandLineMode ? true : false);
      }
   };
}
