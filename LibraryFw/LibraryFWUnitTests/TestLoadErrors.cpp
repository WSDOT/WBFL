#include "pch.h"
#include "CppUnitTest.h"
#include "TestEntry.h"
#include <System/System.h>
#include <System/ExpectThrow.h>
#include <fstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Library;
using WBFL::System::ExpectThrow;
using WBFL::System::XStructuredLoad;

namespace
{
   using LibType = Library<TestEntry, 0>;
   using Reason = XStructuredLoad::Reason;
   const wchar_t* FILENAME = L"LibraryFWUnitTests_LoadErrors.xml";

   // A manager with libraries 1, 2 (depreciated) and 3
   struct Libraries
   {
      LibraryManager manager;
      LibType* p1 = new LibType(_T("LIB1"), _T("Library 1"));
      LibType* p2 = new LibType(_T("LIB2"), _T("Library 2"), true);
      LibType* p3 = new LibType(_T("LIB3"), _T("Library 3"));
      Libraries()
      {
         manager.AddLibrary(p1);
         manager.AddLibrary(p2);
         manager.AddLibrary(p3);
      }

      void Load(const std::string& text)
      {
         std::ofstream(FILENAME, std::ios::binary) << text;
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(FILENAME, true));
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(&file);
         manager.LoadMe(&load);
         load.EndLoad();
      }

      void Fails(Reason reason, const std::string& text)
      {
         auto e = ExpectThrow<XStructuredLoad>([&] { Load(text); });
         Assert::IsTrue(reason == e.GetReasonCode(), e.GetErrorMessage().c_str());
      }
   };

   // The text of a file with libraries 1 (entries A and B) and 3 (entry C)
   std::string MakeFile()
   {
      Libraries libs;
      libs.p1->NewEntry(_T("A"));
      libs.p1->NewEntry(_T("B"));
      libs.p3->NewEntry(_T("C"));
      {
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(FILENAME, false));
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(&file);
         libs.manager.SaveMe(&save);
         save.EndSave();
      }
      std::ostringstream text;
      text << std::ifstream(FILENAME, std::ios::binary).rdbuf();
      return text.str();
   }

   // Changes text that must be in the file. It's the first occurrence after "after".
   std::string Replace(std::string text, const std::string& from, const std::string& to, const std::string& after = "")
   {
      const auto pos = text.find(from, text.find(after));
      Assert::IsTrue(pos != std::string::npos, L"the text isn't in the file");
      return text.replace(pos, from.size(), to);
   }

   // Removes the first element with this name
   std::string Remove(std::string text, const std::string& name)
   {
      const auto start = text.find("<" + name);
      const std::string end = "</" + name + ">";
      const auto stop = text.find(end, start);
      Assert::IsTrue(start != std::string::npos && stop != std::string::npos, L"the element isn't in the file");
      return text.erase(start, stop + end.size() - start);
   }

   // Removes the first LIBRARY unit
   std::string RemoveLibrary(std::string text)
   {
      const auto start = text.find("<LIBRARY ");
      Assert::IsTrue(start != std::string::npos);
      return text.erase(start, text.find("</LIBRARY>") + 10 - start);
   }

   // Changes the time the file was saved
   std::string SetTimeStamp(std::string text, const std::string& seconds)
   {
      const auto start = text.find("<TimeStamp>");
      Assert::IsTrue(start != std::string::npos, L"the time stamp isn't in the file");
      return text.replace(start + 11, text.find('<', start + 11) - start - 11, seconds);
   }

   // Changes the version of the first unit with this name
   std::string SetVersion(std::string text, const std::string& unit, const std::string& version)
   {
      auto pos = text.find("version=\"", text.find("<" + unit + " "));
      Assert::IsTrue(pos != std::string::npos, L"the unit isn't in the file");
      pos += 9;
      return text.replace(pos, text.find('"', pos) - pos, version);
   }
}

namespace LibraryFWUnitTests
{
   TEST_CLASS(TestLoadErrors)
   {
   public:
      TEST_METHOD(Load_SkipsDepreciatedLibrary)
      {
         Libraries libs;
         libs.Load(MakeFile());
         Assert::AreEqual((IndexType)2, libs.p1->GetCount());
         Assert::AreEqual((IndexType)0, libs.p2->GetCount());
         Assert::AreEqual((IndexType)1, libs.p3->GetCount());
         Assert::IsTrue(libs.p3->FindEntry(_T("C"))->GetLibrary() == libs.p3);
         Assert::IsTrue(std::chrono::system_clock::time_point{} < libs.manager.GetTimeStamp());
      }

      TEST_METHOD(Load_FewerLibrariesThanTheManager)
      {
         auto text = MakeFile();
         const auto start = text.rfind("<LIBRARY_MANAGER_ENTRY");
         text.erase(start, text.find("</LIBRARY_MANAGER>") - start);
         Libraries libs;
         libs.Load(text);
         Assert::AreEqual((IndexType)2, libs.p1->GetCount());
         Assert::IsTrue(libs.p3->IsEmpty());
      }

      TEST_METHOD(Load_Version1_HasNoTimeStamp)
      {
         Libraries libs;
         libs.Load(SetVersion(Remove(MakeFile(), "TimeStamp"), "LIBRARY_MANAGER", "1.0"));
         Assert::AreEqual((IndexType)2, libs.p1->GetCount());
      }

      TEST_METHOD(Load_TimeStamp)
      {
         // a file from 2023, files saved just before and after 32 bits run out on February 6, 2037, and one saved in 2126
         for (const char* seconds : { "3865188236", "4294967295", "4294967296", "7117405200" })
         {
            Libraries libs;
            libs.Load(SetTimeStamp(MakeFile(), seconds));
            Assert::AreEqual((IndexType)2, libs.p1->GetCount());
            Assert::AreEqual(std::stoll(seconds), WBFL::System::ToSecondsSince1901(libs.manager.GetTimeStamp()));
         }

         // damaged
         for (const char* seconds : { "-1", "9223372036854775807", "99999999999999999999", "text" })
            Libraries().Fails(Reason::BadValue, SetTimeStamp(MakeFile(), seconds));
      }

      TEST_METHOD(Load_ValueThatTheEntryRefuses_IsADamagedFile_AndNamesTheEntry)
      {
         auto text = MakeFile();
         const auto start = text.find("<Value>");
         text.replace(start, text.find("</Value>") - start, "<Value>-5000");

         auto e = ExpectThrow<XStructuredLoad>([&] { Libraries().Load(text); });
         Assert::IsTrue(Reason::BadValue == e.GetReasonCode());
         Assert::AreEqual(_T("LIB1"), e.FindContextValue(_T("library"))->c_str());
         Assert::AreEqual(_T("A"), e.FindContextValue(_T("entry"))->c_str());
         Assert::IsTrue(e.FindContextValue(_T("value"))->find(_T("-5000")) != std::_tstring::npos);
         Assert::IsTrue(e.GetCause() != nullptr);
      }

      TEST_METHOD(Load_BadVersion)
      {
         const auto text = MakeFile();
         Libraries().Fails(Reason::BadVersion, SetVersion(text, "LIBRARY_MANAGER", "3.0"));
         Libraries().Fails(Reason::BadVersion, SetVersion(text, "LIBRARY_MANAGER", "0.5"));
         Libraries().Fails(Reason::BadVersion, SetVersion(text, "LIBRARY", "2.0"));
      }

      TEST_METHOD(Load_MissingProperty)
      {
         const auto text = MakeFile();
         for (const char* name : { "LIBRARY_NAME", "LIBRARY_ID_NAME", "LIBRARY_DISPLAY_NAME", "ENTRY_KEY" })
            Libraries().Fails(Reason::MissingProperty, Remove(text, name));
      }

      TEST_METHOD(Load_NotALibraryManager)
      {
         auto text = MakeFile();
         text = Replace(text, "<LIBRARY_MANAGER ", "<OTHER ");
         Libraries().Fails(Reason::InvalidFileFormat, Replace(text, "</LIBRARY_MANAGER>", "</OTHER>"));
      }

      TEST_METHOD(Load_UnknownLibrary)
      {
         const auto text = MakeFile();
         Libraries().Fails(Reason::InvalidFileFormat, Replace(text, ">LIB1<", ">Unknown<"));

         // only depreciated libraries are left
         LibraryManager manager;
         manager.AddLibrary(new LibType(_T("LIB2"), _T("Library 2"), true));
         std::ofstream(FILENAME, std::ios::binary) << text;
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(FILENAME, true));
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(&file);
         auto e = ExpectThrow<XStructuredLoad>([&] { manager.LoadMe(&load); });
         Assert::IsTrue(Reason::InvalidFileFormat == e.GetReasonCode());
      }

      TEST_METHOD(Load_LibraryOrEntryMissing)
      {
         const auto text = MakeFile();
         Libraries().Fails(Reason::BadRead, RemoveLibrary(text));
         Libraries().Fails(Reason::BadRead, Remove(text, "TestEntry"));
      }

      TEST_METHOD(Load_KeyDoesNotMatchName)
      {
         Libraries().Fails(Reason::InvalidFileFormat, Replace(MakeFile(), ">A<", ">Z<", "<ENTRY_KEY"));
      }

      TEST_METHOD(Load_DuplicateEntry)
      {
         auto text = MakeFile();
         text = Replace(text, ">B<", ">A<"); // the key
         Libraries().Fails(Reason::InvalidFileFormat, Replace(text, ">B<", ">A<")); // the name
      }

      TEST_METHOD(Load_UnknownDataAtTheEndOfAUnit_Ignored)
      {
         for (const char* end : { "</LIBRARY_ENTRY>", "</LIBRARY>", "</LIBRARY_MANAGER_ENTRY>", "</LIBRARY_MANAGER>" })
         {
            Libraries libs;
            libs.Load(Replace(MakeFile(), end, std::string("<Extra>1</Extra>") + end));
            Assert::AreEqual((IndexType)2, libs.p1->GetCount());
            Assert::AreEqual((IndexType)1, libs.p3->GetCount());
         }
      }
   };
}
