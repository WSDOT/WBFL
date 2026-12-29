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

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\SafeSave.h>
#include <System\XProgrammingError.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;

namespace
{
   // A folder of its own for each test, removed afterwards
   struct SafeSaveTest
   {
      std::filesystem::path Folder;

      SafeSaveTest()
      {
         Folder = std::filesystem::temp_directory_path() / (_T("EAFUnitTests_SafeSave_") + std::to_wstring(::GetCurrentProcessId()) + _T("_") + std::to_wstring(++s_Count));
         std::filesystem::remove_all(Folder);
         std::filesystem::create_directories(Folder);
      }

      ~SafeSaveTest()
      {
         std::error_code ec;
         for (const auto& entry : std::filesystem::directory_iterator(Folder, ec))
         {
            ::SetFileAttributes(entry.path().c_str(), FILE_ATTRIBUTE_NORMAL); // so a read-only file can be removed
         }
         std::filesystem::remove_all(Folder, ec);
      }

      std::filesystem::path Path(LPCTSTR name) const { return Folder / name; }

      static void Write(const std::filesystem::path& path, const std::string& text)
      {
         std::ofstream os(path, std::ios::binary);
         os << text;
      }

      static std::string Read(const std::filesystem::path& path)
      {
         std::ifstream is(path, std::ios::binary);
         for (int i = 0; i < 100 && !is.is_open() && ::GetLastError() == ERROR_SHARING_VIOLATION; i++)
         {
            // another program, such as a virus scanner, has the new file open for a moment
            ::Sleep(50);
            is.open(path, std::ios::binary);
         }
         std::stringstream ss;
         ss << is.rdbuf();
         return ss.str();
      }

      // the number of files in the folder (a temporary file left behind shows up here)
      size_t FileCount() const
      {
         return (size_t)std::distance(std::filesystem::directory_iterator(Folder), std::filesystem::directory_iterator());
      }

      static inline int s_Count = 0;
   };
}

namespace EAFUnitTests
{
   TEST_CLASS(TestSafeSave)
   {
   public:
      TEST_METHOD(SafeSave_ReplacesTheFile_WhenTheWriterSucceeds)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");

         auto result = SafeSave(file, [](const std::filesystem::path& temporaryFile) { SafeSaveTest::Write(temporaryFile, "new"); return true; });

         Assert::IsTrue(result == SafeSaveResult::Saved);
         Assert::AreEqual(std::string("new"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount()); // no temporary file and no backup left behind
      }

      TEST_METHOD(SafeSave_CreatesTheFile_WhenThereIsNoOriginal)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("new.pgs"));

         auto result = SafeSave(file, [](const std::filesystem::path& temporaryFile) { SafeSaveTest::Write(temporaryFile, "new"); return true; });

         Assert::IsTrue(result == SafeSaveResult::Saved);
         Assert::AreEqual(std::string("new"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount());
      }

      TEST_METHOD(SafeSave_WritesToATemporaryFileInTheSameFolder)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");
         std::filesystem::path written;

         SafeSave(file, [&](const std::filesystem::path& temporaryFile)
            {
               written = temporaryFile;
               Assert::AreEqual(std::string("old"), SafeSaveTest::Read(file)); // the original isn't touched while writing
               SafeSaveTest::Write(temporaryFile, "new");
               return true;
            });

         Assert::IsTrue(std::filesystem::equivalent(test.Folder, written.parent_path()));
         Assert::IsTrue(written.filename() != file.filename());
      }

      TEST_METHOD(SafeSave_LeavesTheFileUnchanged_WhenTheWriterFails)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");

         auto result = SafeSave(file, [](const std::filesystem::path& temporaryFile) { SafeSaveTest::Write(temporaryFile, "half"); return false; });

         Assert::IsTrue(result == SafeSaveResult::WriteFailed);
         Assert::AreEqual(std::string("old"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount()); // the temporary file is deleted
      }

      TEST_METHOD(SafeSave_LeavesTheFileUnchanged_AndPassesTheException_WhenTheWriterThrows)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");

         bool bThrown = false;
         try
         {
            SafeSave(file, [](const std::filesystem::path& temporaryFile) -> bool
               {
                  SafeSaveTest::Write(temporaryFile, "half");
                  throw std::runtime_error("disk full"); // conformance: any exception a writer throws must pass through unchanged
               });
         }
         catch (const std::runtime_error& e)
         {
            bThrown = true;
            Assert::AreEqual(std::string("disk full"), std::string(e.what()));
         }

         Assert::IsTrue(bThrown);
         Assert::AreEqual(std::string("old"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount()); // the temporary file is deleted
      }

      TEST_METHOD(SafeSave_DoesNotWrite_WhenTheFileIsReadOnly)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");
         ::SetFileAttributes(file.c_str(), FILE_ATTRIBUTE_READONLY);
         bool bCalled = false;

         auto result = SafeSave(file, [&](const std::filesystem::path&) { bCalled = true; return true; });

         Assert::IsTrue(result == SafeSaveResult::ReadOnly);
         Assert::IsFalse(bCalled);
         Assert::AreEqual(std::string("old"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount());
      }

      TEST_METHOD(SafeSave_DoesNotWrite_WhenTheFolderDoesNotExist)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("missing")) / _T("bridge.pgs");
         bool bCalled = false;

         auto result = SafeSave(file, [&](const std::filesystem::path&) { bCalled = true; return true; });

         Assert::IsTrue(result == SafeSaveResult::CantCreateTemporaryFile);
         Assert::IsFalse(bCalled);
         Assert::IsFalse(std::filesystem::exists(file));
      }

      TEST_METHOD(SafeSave_LeavesTheFileUnchanged_WhenItCantBeReplaced)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");

         // another program has the file open and shares nothing, so it can't be replaced
         HANDLE hFile = ::CreateFile(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
         Assert::IsTrue(hFile != INVALID_HANDLE_VALUE);
         auto result = SafeSave(file, [](const std::filesystem::path& temporaryFile) { SafeSaveTest::Write(temporaryFile, "new"); return true; });
         ::CloseHandle(hFile);

         Assert::IsTrue(result == SafeSaveResult::CantReplace);
         Assert::AreEqual(std::string("old"), SafeSaveTest::Read(file));
         Assert::AreEqual((size_t)1, test.FileCount()); // the temporary file is deleted
      }

      TEST_METHOD(SafeSave_KeepsTheFilesAttributes)
      {
         SafeSaveTest test;
         auto file = test.Path(_T("bridge.pgs"));
         SafeSaveTest::Write(file, "old");
         ::SetFileAttributes(file.c_str(), FILE_ATTRIBUTE_HIDDEN);

         auto result = SafeSave(file, [](const std::filesystem::path& temporaryFile) { SafeSaveTest::Write(temporaryFile, "new"); return true; });

         Assert::IsTrue(result == SafeSaveResult::Saved);
         Assert::IsTrue((::GetFileAttributes(file.c_str()) & FILE_ATTRIBUTE_HIDDEN) != 0);
         Assert::AreEqual(std::string("new"), SafeSaveTest::Read(file));
      }

      TEST_METHOD(SafeSave_EmptyPath_IsAProgrammingError)
      {
         Assert::ExpectException<WBFL::System::XProgrammingError>([] { SafeSave(std::filesystem::path(), [](const std::filesystem::path&) { return true; }); });
      }

      TEST_METHOD(SafeSave_NoWriter_IsAProgrammingError)
      {
         SafeSaveTest test;
         Assert::ExpectException<WBFL::System::XProgrammingError>([&] { SafeSave(test.Path(_T("bridge.pgs")), nullptr); });
      }

      TEST_METHOD(GetRecoveryFileName_IsNextToTheFile_AndNeverAFileThatExists)
      {
         SafeSaveTest test;
         Assert::AreEqual(test.Path(_T("SR 520.Pier 3 (recovered).pgs")).c_str(), GetRecoveryFileName(test.Path(_T("SR 520.Pier 3.pgs"))).c_str());

         SafeSaveTest::Write(test.Path(_T("Bridge (recovered).pgs")), "first");
         SafeSaveTest::Write(test.Path(_T("Bridge (recovered 2).pgs")), "second");
         Assert::AreEqual(test.Path(_T("Bridge (recovered 3).pgs")).c_str(), GetRecoveryFileName(test.Path(_T("Bridge.pgs"))).c_str());
      }

      TEST_METHOD(GetRecoveryFileName_NoFileName_IsAProgrammingError)
      {
         Assert::ExpectException<WBFL::System::XProgrammingError>([] { GetRecoveryFileName(std::filesystem::path()); });
      }
   };
}
