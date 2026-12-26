#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <System/LogSinks.h>
#include <System/XLogger.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   class TempFile
   {
   public:
      TempFile(LPCTSTR name) : Path(std::filesystem::temp_directory_path() / (std::to_wstring(::GetCurrentProcessId()) + name)) {}
      ~TempFile() { std::error_code ec; std::filesystem::remove(Path, ec); }
      std::string Read() const
      {
         std::ifstream file(Path, std::ios::binary);
         return std::string(std::istreambuf_iterator<char>(file), {});
      }
      std::filesystem::path Path;
   };

   LogRecord MakeRecord()
   {
      LogRecord record(LogSeverity::Error, _T("WBFL.Test"), _T("line 1\nline 2\r\x01"), _T("File.cpp"), 7);
      LogExceptionInfo info{ _T("XTest") };
      info.Reason = 3;
      info.File = _T("Test.cpp");
      info.Line = 12;
      info.Context = { { _T("girder"), _T("A") }, { _T("span"), _T("2") } };
      info.Causes = { _T("first"), _T("second") };
      record.Exception = info;
      return record;
   }

   TEST_CLASS(TestLogSinks)
   {
   public:
      TEST_METHOD(TextFile)
      {
         TempFile file(_T("WBFLSystemTest.log"));
         {
            TextFileLogSink sink(file.Path);
            Assert::IsTrue(file.Path == sink.GetPath());
            sink.Write(MakeRecord());
            sink.Flush();
         }
         auto text = file.Read();
         Assert::IsTrue(text.find("line 1\r\nline 2") != std::string::npos);
         Assert::IsTrue(text.find("exception: XTest, reason 3, thrown at Test.cpp(12)") != std::string::npos);
         Assert::IsTrue(text.find("context: girder = A") != std::string::npos);
         Assert::IsTrue(text.find("caused by: first") != std::string::npos);
         Assert::IsTrue(text.find("caused by: second") != std::string::npos);

         auto size = text.size();
         { TextFileLogSink sink(file.Path, true); sink.Write(MakeRecord()); } // append
         Assert::AreEqual(2 * size, file.Read().size());
         { TextFileLogSink sink(file.Path); } // start again
         Assert::AreEqual((size_t)0, file.Read().size());
      }

      TEST_METHOD(FileSinks_SaveWarningsAtOnce)
      {
         auto record = [](LogSeverity severity) {return LogRecord(severity, _T("WBFL.Test"), _T("message"), nullptr, 0); };

         TempFile textFile(_T("WBFLSystemTestSave.log"));
         TextFileLogSink text(textFile.Path);
         TempFile jsonFile(_T("WBFLSystemTestSave.jsonl"));
         JsonLinesFileLogSink json(jsonFile.Path);
         for (LogSink* pSink : { (LogSink*)&text, (LogSink*)&json })
         {
            const auto& file = (pSink == &text ? textFile : jsonFile);
            pSink->Write(record(LogSeverity::Info));
            Assert::AreEqual((size_t)0, file.Read().size()); // buffered

            size_t last = 0;
            for (auto severity : { LogSeverity::Warning, LogSeverity::Error, LogSeverity::Critical })
            {
               pSink->Write(record(severity));
               const auto size = file.Read().size();
               Assert::IsTrue(last < size);
               last = size;
            }
         }
      }

      TEST_METHOD(JsonLinesFile)
      {
         TempFile file(_T("WBFLSystemTest.jsonl"));
         {
            JsonLinesFileLogSink sink(file.Path);
            Assert::IsTrue(file.Path == sink.GetPath());
            sink.Write(MakeRecord());
            sink.Flush();
         }
         auto text = file.Read();
         Assert::IsTrue(text.find("line 1\\nline 2\\r\\u0001") != std::string::npos);
         Assert::IsTrue(text.find("\"exception\":{\"type\":\"XTest\",\"reason\":3,\"file\":\"Test.cpp\",\"line\":12") != std::string::npos);
         Assert::IsTrue(text.find("\"context\":{\"girder\":\"A\",\"span\":\"2\"}") != std::string::npos);
         Assert::IsTrue(text.find("\"causes\":[\"first\",\"second\"]") != std::string::npos);
         Assert::AreEqual((ptrdiff_t)1, std::count(text.begin(), text.end(), '\n')); // one record, one line
      }

      TEST_METHOD(FileCantBeOpened)
      {
         auto path = std::filesystem::temp_directory_path() / _T("WBFL no such folder") / _T("a.log");
         auto e = ExpectThrow<XLogger>([&] { TextFileLogSink sink(path); });
         Assert::IsTrue(e.GetReasonCode() == XLogger::Reason::CantOpenFile);
         Assert::IsTrue(std::string(e.what()).find("a.log") != std::string::npos);
         ExpectThrow<XLogger>([&] { JsonLinesFileLogSink sink(path); });
      }

      TEST_METHOD(OtherSinks)
      {
         auto record = MakeRecord();

         std::ostringstream os;
         StreamLogSink stream(os);
         stream.Write(record);
         stream.Flush();
         Assert::IsTrue(os.str().find("line 1") != std::string::npos);

         DebugWindowLogSink window; // writes to the debugger's output window, which a test can't read
         window.Write(record);

         int count = 0;
         CallbackLogSink callback([&](const LogRecord&) { count++; });
         callback.Write(record);
         Assert::AreEqual(1, count);
         CallbackLogSink nothing(nullptr);
         nothing.Write(record);

         CaptureLogSink capture;
         capture.Write(record);
         Assert::IsTrue(capture.Contains(LogSeverity::Error, _T("WBFL.Test"), _T("line 2")));
         Assert::IsFalse(capture.Contains(LogSeverity::Error, _T("WBFL.Test"), _T("line 9")));
         capture.Clear();
         Assert::AreEqual((size_t)0, capture.GetRecords().size());
      }
   };
}
