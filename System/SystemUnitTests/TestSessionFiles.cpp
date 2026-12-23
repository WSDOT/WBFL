#include "pch.h"
#include "CppUnitTest.h"
#include <System/SessionFiles.h>
#include <System/CrashDump.h>
#include <System/Logger.h>
#include <System/LogSinks.h>
#include <System/TextConversion.h>
#include <filesystem>
#include <fstream>
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   namespace
   {
      // A temporary folder, deleted with its contents at the end of the test
      struct TempFolder
      {
         TempFolder()
         {
            Path = std::filesystem::temp_directory_path() / std::format(L"WBFLSessionFiles_{}_{}", ::GetCurrentProcessId(), ++ms_Count);
            std::filesystem::remove_all(Path);
         }
         ~TempFolder()
         {
            std::error_code ec;
            std::filesystem::remove_all(Path, ec);
         }
         std::filesystem::path Path;
         inline static int ms_Count = 0;
      };

      void Touch(const std::filesystem::path& file)
      {
         std::ofstream(file) << "x";
      }

      std::set<std::_tstring> FileNames(const std::filesystem::path& folder)
      {
         std::set<std::_tstring> names;
         for (const auto& entry : std::filesystem::directory_iterator(folder))
         {
            names.insert(entry.path().filename()._tstring());
         }
         return names;
      }
   }

   TEST_CLASS(TestSessionFiles)
   {
   public:
      TEST_METHOD(NamesFilesByTimeAndProcess)
      {
         TempFolder temp;
         SessionFiles files(temp.Path / _T("Logs"), _T("MyApp"));
         Assert::IsTrue(std::filesystem::is_directory(temp.Path / _T("Logs"))); // created

         auto log = files.GetFile(_T(".log"));
         Assert::IsTrue(log.parent_path() == files.GetFolder());
         Assert::IsTrue(SessionFiles::IsSessionFile(log.filename()._tstring(), _T("MyApp"), _T(".log")));
         Assert::IsTrue(files.GetStem().ends_with(std::format(_T("_{}"), ::GetCurrentProcessId())));
         Assert::IsTrue(files.GetFile(_T(".jsonl")).stem() == log.stem());
      }

      TEST_METHOD(RecognizesSessionFiles)
      {
         Assert::IsTrue(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234.log"), _T("MyApp"), _T(".log")));
         Assert::IsTrue(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234.LOG"), _T("MyApp"), _T(".log")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234.log"), _T("MyAp"), _T(".log")));   // another program's
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyAppX_20261216_093000_1234.log"), _T("MyApp"), _T(".log")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234.jsonl"), _T("MyApp"), _T(".log")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp.log"), _T("MyApp"), _T(".log")));                       // the earlier log
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_2026121_093000_1234.log"), _T("MyApp"), _T(".log")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_.log"), _T("MyApp"), _T(".log")));
         Assert::IsTrue(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234_2.dmp"), _T("MyApp"), _T(".dmp")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234_.dmp"), _T("MyApp"), _T(".dmp")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_093000_1234_2_3.dmp"), _T("MyApp"), _T(".dmp")));
         Assert::IsFalse(SessionFiles::IsSessionFile(_T("MyApp_20261216_0930a0_1234.log"), _T("MyApp"), _T(".log")));
      }

      TEST_METHOD(PruneKeepsTheNewest)
      {
         TempFolder temp;
         SessionFiles files(temp.Path, _T("MyApp"));
         for (int day = 1; day <= 5; day++)
         {
            Touch(temp.Path / std::format(_T("MyApp_202612{:02}_120000_100.log"), day));
         }
         Touch(temp.Path / _T("MyApp.log"));                        // not a session file
         Touch(temp.Path / _T("Other_20261201_120000_100.log"));    // another program's
         Touch(temp.Path / _T("MyApp_20261201_120000_100.jsonl"));  // another kind of file

         Assert::AreEqual((IndexType)3, files.Prune(_T(".log"), 2));
         auto names = FileNames(temp.Path);
         Assert::IsTrue(names.contains(_T("MyApp_20261205_120000_100.log")));
         Assert::IsTrue(names.contains(_T("MyApp_20261204_120000_100.log")));
         Assert::IsFalse(names.contains(_T("MyApp_20261203_120000_100.log")));
         Assert::IsTrue(names.contains(_T("MyApp.log")));
         Assert::IsTrue(names.contains(_T("Other_20261201_120000_100.log")));
         Assert::IsTrue(names.contains(_T("MyApp_20261201_120000_100.jsonl")));
      }

      TEST_METHOD(PruneKeepsThisSession)
      {
         TempFolder temp;
         SessionFiles files(temp.Path, _T("MyApp"));
         Touch(temp.Path / _T("MyApp_29991231_120000_100.log")); // sorts after this session's
         Touch(files.GetFile(_T(".log")));

         Assert::AreEqual((IndexType)1, files.Prune(_T(".log"), 1));
         Assert::IsTrue(std::filesystem::exists(files.GetFile(_T(".log"))));

         Assert::AreEqual((IndexType)0, files.Prune(_T(".log"), 0)); // never this session's own
         Assert::IsTrue(std::filesystem::exists(files.GetFile(_T(".log"))));
      }

      TEST_METHOD(PruneOfMissingFolderDoesNothing)
      {
         TempFolder temp;
         SessionFiles files(temp.Path, _T("MyApp"));
         std::filesystem::remove_all(temp.Path);
         Assert::AreEqual((IndexType)0, files.Prune(_T(".log"), 0));
      }
   };

   TEST_CLASS(TestCrashDump)
   {
   public:
      TEST_METHOD(CrashFilter_WritesLogsAndLetsWindowsHandleTheCrash)
      {
         // install the filter, and take it out again to call it
         auto previous = ::SetUnhandledExceptionFilter(nullptr);
         CrashDump::InstallUnhandledExceptionFilter();
         auto filter = ::SetUnhandledExceptionFilter(previous);
         Assert::IsTrue(filter != nullptr);

         TempFolder temp;
         SessionFiles files(temp.Path, _T("MyApp"));
         Assert::AreEqual(_T("MyApp"), files.GetPrefix().c_str());
         WBFL::System::Logger::Reset();
         auto capture = std::make_shared<CaptureLogSink>();
         WBFL::System::Logger::AddSink(capture);
         CrashDump::SetFullMemory(false);
         CrashDump::Configure(files, 3);

         CONTEXT context;
         ::RtlCaptureContext(&context);
         EXCEPTION_RECORD record{};
         record.ExceptionCode = (DWORD)EXCEPTION_ACCESS_VIOLATION;
         EXCEPTION_POINTERS pointers{ &record, &context };
         Assert::AreEqual((LONG)EXCEPTION_CONTINUE_SEARCH, filter(&pointers));
         Assert::IsTrue(std::filesystem::exists(files.GetFile(_T(".dmp"))));
         Assert::IsTrue(capture->Contains(LogSeverity::Critical, _T(""), _T("0xC0000005")));

         CrashDump::Disable();
         filter(nullptr); // no dump and no details: still logged
         Assert::IsTrue(capture->Contains(LogSeverity::Critical, _T(""), _T("(none)")));
         WBFL::System::Logger::Reset();
      }

      TEST_METHOD(OffUntilConfigured)
      {
         CrashDump::Disable();
         Assert::IsFalse(CrashDump::IsEnabled());
         Assert::IsTrue(CrashDump::Write().empty());
      }

      TEST_METHOD(WritesAndKeepsTheNewest)
      {
         TempFolder temp;
         SessionFiles files(temp.Path, _T("MyApp"));
         for (int day = 1; day <= 4; day++)
         {
            Touch(temp.Path / std::format(_T("MyApp_202612{:02}_120000_100.dmp"), day));
         }

         CrashDump::Configure(files, 3);
         Assert::IsTrue(CrashDump::IsEnabled());

         auto first = CrashDump::Write();
         Assert::IsTrue(first == files.GetFile(_T(".dmp")));
         Assert::IsTrue(std::filesystem::exists(first));
         Assert::IsTrue(0 < std::filesystem::file_size(first));
         Assert::IsTrue(CrashDump::GetLastDump() == first);

         auto second = CrashDump::Write(); // a second dump in the same session gets its own name
         Assert::IsTrue(second.filename()._tstring() == files.GetStem() + _T("_2.dmp"));
         Assert::IsTrue(std::filesystem::exists(first));
         Assert::IsTrue(std::filesystem::exists(second));

         CrashDump::Disable();
         Assert::IsTrue(CrashDump::GetLastDump().empty()); // the session ended

         // this session's two dumps and the newest older one
         auto names = FileNames(temp.Path);
         Assert::AreEqual((size_t)3, names.size());
         Assert::IsTrue(names.contains(_T("MyApp_20261204_120000_100.dmp")));
      }

   };

   TEST_CLASS(TestTextConversion)
   {
   public:
      TEST_METHOD(FromUtf8_ReadsOtherTextWithTheAnsiCodePage)
      {
         Assert::AreEqual(L"\u00E9", FromUtf8("\xC3\xA9").c_str());
         Assert::AreEqual((size_t)3, FromUtf8("a\xE9z").size()); // not UTF-8
      }
   };
}
