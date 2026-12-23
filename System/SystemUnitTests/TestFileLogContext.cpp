#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <System/FileLogContext.h>
#include <filesystem>
#include <fstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   TEST_CLASS(TestFileLogContext)
   {
   public:
      TEST_METHOD(WritesEveryType)
      {
         using WBFL::Debug::endl;
         auto path = std::filesystem::temp_directory_path() / (std::to_wstring(::GetCurrentProcessId()) + _T("WBFLSystemTestContext.log"));
         {
            WBFL::Debug::FileLogContext file(path.native());
            WBFL::Debug::LogContext& log = file;
            log << std::_tstring(_T("a ")) << _T("b ") << _T('c') << (DWORD)1 << true << false << (Int16)-2 << (Uint16)3 << (Int32)-4 << (Uint32)5
                << (Int64)-6 << (Uint64)7 << (Float32)1.5 << (Float64)2.5 << (Float80)3.5 << SectionValue(1, 2) << (void*)nullptr << endl;
            file.GetStream() << _T("stream");
            static_cast<std::_tostream&>(file) << _T("!");
         }
         {
            std::_tifstream is(path);
            std::_tstring line;
            std::getline(is, line);
            Assert::IsTrue(line.find(_T("a b c1TrueFalse-23-45-671.52.53.5")) == 0, line.c_str());
            std::getline(is, line);
            Assert::AreEqual(_T("stream!"), line.c_str());
         }
         std::error_code ec;
         std::filesystem::remove(path, ec);
         WBFL::Debug::FileLogContext notOpen;
         notOpen << _T("nothing");
      }
   };
}
