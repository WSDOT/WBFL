#include "pch.h"
#include "CppUnitTest.h"
#include <System/ProblemReport.h>
#include <System/XProblemReport.h>
#include <System/XProgrammingError.h>
#include <System/SessionFiles.h>
#include <System/ExpectThrow.h>
#include <System/unzip.h>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   namespace
   {
      struct TempFolder
      {
         TempFolder()
         {
            Path = std::filesystem::temp_directory_path() / std::format(L"WBFLProblemReport_{}_{}", ::GetCurrentProcessId(), ++ms_Count);
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path);
         }
         ~TempFolder()
         {
            std::error_code ec;
            std::filesystem::remove_all(Path, ec);
         }
         std::filesystem::path Path;
         inline static int ms_Count = 0;
      };

      void Write(const std::filesystem::path& file, const std::string& content)
      {
         std::ofstream(file, std::ios::binary) << content;
      }

      std::map<std::wstring, std::string> Unzip(const std::filesystem::path& file)
      {
         std::map<std::wstring, std::string> files;
         HZIP hz = OpenZip(file.c_str(), nullptr);
         Assert::IsNotNull((void*)hz);
         ZIPENTRY entry;
         GetZipItem(hz, -1, &entry);
         int count = entry.index;
         for (int i = 0; i < count; i++)
         {
            GetZipItem(hz, i, &entry);
            std::string content(entry.unc_size, '\0');
            if (!content.empty()) Assert::AreEqual((DWORD)ZR_OK, UnzipItem(hz, i, content.data(), (unsigned int)content.size()));
            files.emplace(entry.name, content);
         }
         CloseZipU(hz);
         return files;
      }

      bool Has(const std::string& text, const std::string& what) { return text.find(what) != text.npos; }
   }

   TEST_CLASS(TestProblemReport)
   {
   public:
      TEST_METHOD(Save_WritesFilesTextsAndDescription)
      {
         TempFolder temp;
         Write(temp.Path / L"a.pgs", std::string(100000, 'x') + "end");
         Write(temp.Path / L"empty.log", "");

         ProblemReport report;
         report.AddFile(L"Project/Bridge.pgs", L"Bridge.pgs", temp.Path / L"a.pgs");
         report.AddFile(L"Logs/empty.log", L"Log", temp.Path / L"empty.log");
         report.AddText(L"Versions.txt", L"Versions", L"1.0 \x00E9");
         report.SetDescription(L"The report is empty \x00E9");
         report.Save(temp.Path / L"Report.zip");

         auto files = Unzip(temp.Path / L"Report.zip");
         Assert::AreEqual((size_t)4, files.size());
         Assert::IsTrue(std::string(100000, 'x') + "end" == files[L"Project/Bridge.pgs"]);
         Assert::IsTrue(files.contains(L"Logs/empty.log") && files[L"Logs/empty.log"].empty());
         Assert::AreEqual(std::string("1.0 \xC3\xA9"), files[L"Versions.txt"]);
         Assert::IsTrue(Has(files[L"Report.txt"], "The report is empty \xC3\xA9"));
         Assert::IsTrue(Has(files[L"Report.txt"], "- Project/Bridge.pgs: Bridge.pgs"));
         Assert::IsFalse(Has(files[L"Report.txt"], "Left out"));
         Assert::IsFalse(Has(files[L"Report.txt"], "Notes"));
         Assert::AreEqual((size_t)3, (size_t)std::distance(std::filesystem::directory_iterator(temp.Path), std::filesystem::directory_iterator())); // no temporary file
      }

      TEST_METHOD(Save_LeavesOutWhatTheUserDoesNotWant)
      {
         TempFolder temp;
         ProblemReport report;
         report.AddText(L"A.txt", L"First", L"a");
         report.AddText(L"B.txt", L"Second", L"b");
         report.Include(0, false);
         Assert::IsFalse(report.GetItems()[0].IsIncluded);
         report.Save(temp.Path / L"Report.zip");

         auto files = Unzip(temp.Path / L"Report.zip");
         Assert::IsFalse(files.contains(L"A.txt"));
         Assert::IsTrue(files.contains(L"B.txt"));
         Assert::IsTrue(Has(files[L"Report.txt"], "Left out by the user\r\n- A.txt: First"));
         Assert::IsTrue(Has(files[L"Report.txt"], "Description\r\n(none)"));

         ExpectThrow<XProgrammingError>([&] { report.Include(2, true); });
      }

      TEST_METHOD(Save_AMissingFileIsNoted)
      {
         TempFolder temp;
         ProblemReport report;
         report.AddFile(L"Logs/gone.log", L"Log", temp.Path / L"gone.log");
         report.AddText(L"A.txt", L"First", L"a");
         report.Save(temp.Path / L"Report.zip");

         auto files = Unzip(temp.Path / L"Report.zip");
         Assert::IsTrue(files.contains(L"A.txt"));
         Assert::IsFalse(files.contains(L"Logs/gone.log"));
         Assert::IsTrue(Has(files[L"Report.txt"], "- Logs/gone.log couldn't be read: error 2"));
      }

      TEST_METHOD(Save_AFileThatIsOpenForWriting)
      {
         TempFolder temp;
         std::ofstream log(temp.Path / L"open.log"); // as the session's log is
         log << "line" << std::flush;
         ProblemReport report;
         report.AddFile(L"Logs/open.log", L"Log", temp.Path / L"open.log");
         report.Save(temp.Path / L"Report.zip");
         Assert::AreEqual(std::string("line"), Unzip(temp.Path / L"Report.zip")[L"Logs/open.log"]);
      }

      TEST_METHOD(Save_NamesOutsideOfAsciiAreMarkedAsUtf8)
      {
         TempFolder temp;
         for (const std::wstring& name : { std::wstring(L"Pont \x00E9.pgs"), std::wstring(L"Bridge.pgs") })
         {
            ProblemReport report;
            report.AddText(name, L"Project", L"a");
            report.Save(temp.Path / L"Report.zip");
            Assert::IsTrue(Unzip(temp.Path / L"Report.zip").contains(name));

            // Explorer reads the name right only with bit 11 of the flags, in the entry and in the directory
            std::ifstream file(temp.Path / L"Report.zip", std::ios::binary);
            std::string bytes((std::istreambuf_iterator<char>(file)), {});
            bool bUtf8 = name != L"Bridge.pgs";
            auto entry = bytes.find("PK\x03\x04"), directory = bytes.find("PK\x01\x02");
            Assert::AreEqual(bUtf8, (bytes[entry + 7] & 0x08) != 0);
            Assert::AreEqual(bUtf8, (bytes[directory + 9] & 0x08) != 0);
         }
      }

      TEST_METHOD(Save_CantWrite)
      {
         TempFolder temp;
         ProblemReport report;
         report.AddText(L"A.txt", L"First", L"a");
         auto e = ExpectThrow<XProblemReport>([&] { report.Save(temp.Path / L"NoSuchFolder" / L"Report.zip"); });
         Assert::IsTrue(e.GetReasonCode() == XProblemReport::Reason::CantWriteFile);
         Assert::IsTrue(e.GetErrorMessage().find(L"can't be written") != std::wstring::npos);

         // The file is in use: it stays as it is, and no unfinished file is left behind
         Write(temp.Path / L"Report.zip", "old");
         {
            HANDLE h = ::CreateFileW((temp.Path / L"Report.zip").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            ExpectThrow<XProblemReport>([&] { report.Save(temp.Path / L"Report.zip"); });
            ::CloseHandle(h);
         }
         Assert::AreEqual((uintmax_t)3, std::filesystem::file_size(temp.Path / L"Report.zip"));
         Assert::AreEqual((size_t)1, (size_t)std::distance(std::filesystem::directory_iterator(temp.Path), std::filesystem::directory_iterator()));

         report.Save(temp.Path / L"Report.zip"); // replaced now
         Assert::IsTrue(Unzip(temp.Path / L"Report.zip").contains(L"A.txt"));
      }

      TEST_METHOD(Add_ATakenNameGetsANumber)
      {
         ProblemReport report;
         report.AddText(L"Project/Bridge.pgs", L"", L"1");
         report.AddText(L"Project/bridge.pgs", L"", L"2");
         report.AddText(L"Project/Bridge.pgs", L"", L"3");
         report.AddText(L"Report.txt", L"", L"4");
         Assert::AreEqual(L"Project/bridge (2).pgs", report.GetItems()[1].Name.c_str());
         Assert::AreEqual(L"Project/Bridge (3).pgs", report.GetItems()[2].Name.c_str());
         Assert::AreEqual(L"Report (2).txt", report.GetItems()[3].Name.c_str());

         ExpectThrow<XProgrammingError>([&] { report.AddText(L"", L"", L""); });
         ExpectThrow<XProgrammingError>([&] { report.AddFile(L"A", L"", {}); });
      }

      TEST_METHOD(Collect_AFailureIsNoted_AndTheRestGoesOn)
      {
         TempFolder temp;
         ProblemReport report;
         report.Collect(L"Project", [](ProblemReport& r)
            {
               r.AddText(L"A.txt", L"First", L"a");
               throw std::runtime_error("no project"); // conformance: any exception, not only ours, must be noted
            });
         report.Collect(L"Other", [](ProblemReport& r) { r.AddText(L"B.txt", L"Second", L"b"); });
         Assert::AreEqual((size_t)2, report.GetItems().size());
         Assert::AreEqual((size_t)1, report.GetNotes().size());
         report.Save(temp.Path / L"Report.zip");
         auto text = Unzip(temp.Path / L"Report.zip")[L"Report.txt"];
         Assert::IsTrue(Has(text, "- Project couldn't be added: "));
         Assert::IsTrue(Has(text, "no project"));
      }

      TEST_METHOD(SessionFiles_ThisSessionAndTheOneBefore)
      {
         TempFolder temp;
         SessionFiles session(temp.Path, L"MyApp");
         Assert::IsTrue(GetPreviousSession(session).empty());

         Write(session.GetFile(L".log"), "now");
         for (auto name : { L"MyApp_20200101_090000_1.log", L"MyApp_20200101_090000_1.dmp", L"MyApp_20200102_090000_22.log", L"MyApp_20200102_090000_22.jsonl",
                            L"MyApp_20200102_090000_22.dmp", L"MyApp_20200102_090000_22_2.dmp", L"MyApp_20990101_090000_3.log", L"Other_20200103_090000_4.log" })
         {
            Write(temp.Path / name, "x");
         }
         Assert::AreEqual(L"MyApp_20200102_090000_22", GetPreviousSession(session).c_str());
         Assert::AreEqual((size_t)2, GetCrashDumps(session, L"MyApp_20200102_090000_22").size());

         ProblemReport report;
         AddSessionFiles(report, session);
         std::vector<std::wstring> names;
         for (const auto& item : report.GetItems()) names.push_back(item.Name);
         Assert::IsTrue(names == std::vector<std::wstring>{ L"Logs/" + session.GetStem() + L".log", L"Logs/MyApp_20200102_090000_22.log", L"Logs/MyApp_20200102_090000_22.jsonl",
            L"Logs/MyApp_20200102_090000_22.dmp", L"Logs/MyApp_20200102_090000_22_2.dmp" });
      }

      TEST_METHOD(SessionFiles_OnlyADumpIsLeft)
      {
         TempFolder temp;
         SessionFiles session(temp.Path, L"MyApp");
         Write(temp.Path / L"MyApp_20200102_090000_22_2.dmp", "x");
         Assert::AreEqual(L"MyApp_20200102_090000_22", GetPreviousSession(session).c_str());
      }

      TEST_METHOD(TemporaryFolder_IsDeletedWithTheReport)
      {
         TempFolder temp;
         std::filesystem::path folder;
         {
            ProblemReport report;
            folder = report.GetTemporaryFolder();
            Assert::IsTrue(folder == report.GetTemporaryFolder());
            Write(folder / L"a.pgs", "a");
            report.AddFile(L"Project/a.pgs", L"", folder / L"a.pgs");
            ProblemReport other;
            Assert::IsFalse(folder == other.GetTemporaryFolder());
            report.Save(temp.Path / L"Report.zip");
         }
         Assert::IsFalse(std::filesystem::exists(folder));
         Assert::AreEqual(std::string("a"), Unzip(temp.Path / L"Report.zip")[L"Project/a.pgs"]);
      }

      TEST_METHOD(Versions_HaveWindowsAndOurDlls)
      {
         ProblemReport report;
         AddVersions(report);
         const auto& text = report.GetItems().front().Text;
         Assert::IsTrue(text.starts_with(L"Windows "));
         Assert::IsTrue(text.find(L"WBFLSystem.dll  ") != text.npos);
         Assert::IsTrue(text.find(L"kernel32.dll") == text.npos && text.find(L"KERNEL32.DLL") == text.npos);
      }
   };
}
