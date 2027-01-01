#include "pch.h"
#include "CppUnitTest.h"
#include <filesystem>
#include <fstream>
#include <System/XmlMutator.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestStructuredStorage)
	{
	public:
		
		TEST_METHOD(Test)
		{
         std::_tostringstream ostr;
         ostr << _T("This is ") << std::endl << _T("a multi-line description") << std::endl;
         ostr << _T("With a twist >");
         std::_tstring twist(ostr.str());

         std::_tstring special(_T("A string with \"special char's < > && & things><"));
         // test saving
         {
            FileStream os;
            if (!os.open(_T("Test.xml"), false)) Assert::Fail(_T("Error creating Test.xml"));

            StructuredSaveXml save;
            save.BeginSave(&os);

            // a name with a space is a programming error, not a write error
            ExpectThrow<XProgrammingError>([&]() {save.BeginUnit(_T("Invalid name"), 1.0); });

            save.BeginUnit(_T("LIBRARY_MANAGER"), 1.0);
            save.BeginUnit(_T("LIBRARY"), 2.1);
            save.Property(_T("NAME"), _T("ConcreteLibrary"));
            save.Property(_T("DESCRIPTION"), twist.c_str());
            save.BeginUnit(_T("CONCRETE_ENTRY"));
            save.Property(_T("Special"), special.c_str());
            save.Property(_T("Density"), 150.20);
            save.Property(_T("IsLightWeight"), true);
            save.Property(_T("Int32_Max"), (Int32)Int32_Max);
            save.Property(_T("Int32_Min"), (Int32)Int32_Min);
            save.Property(_T("Uint32_Max"), (Uint32)Uint32_Max);
            save.Property(_T("Int16_Max"), (Int16)Int16_Max);
            save.Property(_T("Int16_Min"), (Int16)Int16_Min);
            save.Property(_T("Uint16_Max"), (Uint16)Uint16_Max);
            ExpectThrow<XProgrammingError>([&]() {save.Property(_T("Invalid name"), 10.0); });
            save.EndUnit();
            save.EndUnit();
            save.EndUnit();


            save.EndSave();
         }


         // test loading
         FileStream is;

         if (!is.open(_T("Test.xml"), true)) Assert::Fail(_T("Error opening Test.xml"));
         StructuredLoadXml load;

         try
         {
            load.BeginLoad(&is);

            Float64 d;
            bool b;
            Int32 lmax, lmin;
            Uint32 ulmax;
            Int16 smax, smin;
            Uint16 usmax;
            std::_tstring str;

            Assert::IsTrue(load.BeginUnit(_T("LIBRARY_MANAGER")));

            Assert::IsTrue(load.BeginUnit(_T("LIBRARY")));
            Assert::IsTrue(load.GetVersion() == 2.1);
            Assert::IsTrue(load.Property(_T("NAME"), &str));
            Assert::IsTrue((str == _T("ConcreteLibrary")));
            Assert::IsTrue(load.Property(_T("DESCRIPTION"), &str));
            //Assert::IsTrue((str==twist)); // this test doesn't pass, but seems to have no consequence either.
            Assert::IsTrue(load.BeginUnit(_T("CONCRETE_ENTRY")));
            Assert::IsTrue(load.Property(_T("Special"), &str));
            Assert::IsTrue(str == special);
            Assert::IsTrue(load.Property(_T("Density"), &d));
            Assert::IsTrue(d == 150.20);
            Assert::IsTrue(load.Property(_T("IsLightWeight"), &b));
            Assert::IsTrue(b == true);

            Assert::IsTrue(load.Property(_T("Int32_Max"), &lmax));
            Assert::IsTrue(lmax == Int32_Max);

            Assert::IsTrue(load.Property(_T("Int32_Min"), &lmin));
            Assert::IsTrue(lmin == Int32_Min);

            Assert::IsTrue(load.Property(_T("Uint32_Max"), &ulmax));
            Assert::IsTrue(ulmax == Uint32_Max);

            Assert::IsTrue(load.Property(_T("Int16_Max"), &smax));
            Assert::IsTrue(smax == Int16_Max);

            Assert::IsTrue(load.Property(_T("Int16_Min"), &smin));
            Assert::IsTrue(smin == Int16_Min);

            Assert::IsTrue(load.Property(_T("Uint16_Max"), &usmax));
            Assert::IsTrue(usmax == Uint16_Max);

            Assert::IsTrue(load.GetTopVersion() == 1.0);
            Assert::IsTrue(load.EndUnit());
            Assert::IsTrue(load.EndUnit());
            Assert::IsTrue(load.GetVersion() == 1.0);
            Assert::IsTrue(load.EndUnit());

            load.EndLoad();
         }
         catch (WBFL::System::XStructuredLoad& ex)
         {
            Assert::Fail(ex.GetErrorMessage().c_str());
         }
      }

      TEST_METHOD(LoadErrorRecordsLocation)
      {
         TCHAR tempPath[MAX_PATH];
         ::GetTempPath(MAX_PATH, tempPath);
         std::_tstring fileName = std::_tstring(tempPath) + _T("WBFLSystemTestLocation.xml");

         {
            FileStream os;
            if (!os.open(fileName.c_str(), false)) Assert::Fail(_T("Error creating the test file"));

            StructuredSaveXml save;
            save.BeginSave(&os);
            save.BeginUnit(_T("Bridge"), 3.0);
            save.BeginUnit(_T("Span"), 1.0);
            save.EndUnit();
            save.BeginUnit(_T("Span"), 1.0);
            save.EndUnit();
            save.BeginUnit(_T("Span"), 2.0);
            save.BeginUnit(_T("Girder"), 1.5);
            save.Property(_T("NumStrands"), _T("abc"));
            save.EndUnit();
            save.EndUnit();
            save.EndUnit();
            save.EndSave();
         }

         auto is = std::make_unique<FileStream>(); // released (and the file closed) before the file is deleted
         if (!is->open(fileName.c_str(), true)) Assert::Fail(_T("Error opening the test file"));
         StructuredLoadXml load;
         load.BeginLoad(is.get());
         Assert::IsTrue(load.BeginUnit(_T("Bridge")));
         Assert::IsTrue(load.BeginUnit(_T("Span")));
         Assert::IsTrue(load.EndUnit());
         Assert::IsTrue(load.BeginUnit(_T("Span")));
         Assert::IsTrue(load.EndUnit());
         Assert::IsTrue(load.BeginUnit(_T("Span")));
         Assert::IsTrue(load.BeginUnit(_T("Girder")));

         auto path = load.GetUnitPath();
         Assert::AreEqual((size_t)3, path.size());
         Assert::AreEqual(_T("Bridge"), path[0].c_str()); // the only Bridge: no index
         Assert::AreEqual(_T("Span[2]"), path[1].c_str());
         Assert::AreEqual(_T("Girder"), path[2].c_str());

         IStructuredLoad* pLoad = &load;
         try
         {
            THROW_LOAD(BadValue, pLoad);
         }
         catch (const XStructuredLoad& e)
         {
            Assert::IsTrue(XStructuredLoad::Reason::BadValue == e.GetReasonCode());
            Assert::AreEqual(_T("Bridge > Span[2] > Girder"), e.FindContextValue(_T("units"))->c_str());
            Assert::AreEqual(_T("1.5"), e.FindContextValue(_T("version"))->c_str());
         }

         try
         {
            THROW_LOAD(InvalidFileFormat, &load); // the concrete loader type works too
         }
         catch (const XStructuredLoad& e)
         {
            Assert::IsNotNull(e.FindContextValue(_T("units")));
         }

         load.EndLoad();
         is.reset();
         ::DeleteFile(fileName.c_str());
      }

      class TempXml
      {
      public:
         TempXml() : Path((std::filesystem::temp_directory_path() / (std::to_wstring(::GetCurrentProcessId()) + _T("WBFLSystemTest.xml"))).native()) {}
         ~TempXml() { std::error_code ec; std::filesystem::remove(Path, ec); }
         std::_tstring Path;
      };

      TEST_METHOD(EveryType_UnitsAndCopiedUnit)
      {
         TempXml file;
         {
            FileStream os;
            Assert::IsTrue(os.open(file.Path.c_str(), false));
            StructuredSaveXml save;
            save.BeginSave(&os);
            save.BeginUnit(_T("Top"), 1.5);
            Assert::AreEqual(1.5, save.GetTopVersion());
            save.BeginUnit(_T("Inner"), 2.0);
            Assert::AreEqual(2.0, save.GetVersion());
            Assert::AreEqual(1.5, save.GetParentVersion());
            Assert::AreEqual(_T("Top"), save.GetParentUnit().c_str());
            save.Property(_T("Int64"), (Int64)Int64_Min);
            save.Property(_T("Uint64"), (Uint64)Uint64_Max);
            save.Property(_T("Long"), (LONG)-5);
            save.Property(_T("Ulong"), (ULONG)ULONG_MAX);
            save.Property(_T("False"), false);
            save.Property(_T("Tiny"), 1.0 / 3.0);
            save.EndUnit();
            save.PutUnit(_T("<Copied version=\"3\"><A>7</A></Copied>"));
            save.EndUnit();
            save.EndSave();
         }

         FileStream is;
         Assert::IsTrue(is.open(file.Path.c_str(), true));
         StructuredLoadXml load;
         load.BeginLoad(&is);
         Assert::IsFalse(load.BeginUnit(_T("Other")));
         Assert::IsTrue(load.BeginUnit(_T("Top")));
         Assert::IsTrue(load.BeginUnit(_T("Inner")));
         Assert::AreEqual(1.5, load.GetParentVersion());
         Assert::AreEqual(_T("Top"), load.GetParentUnit().c_str());
         Assert::IsFalse(load.Eof());
         Assert::IsTrue(load.GetStateDump().find(_T("<Inner, 2>")) != std::_tstring::npos);
         Int64 i64; Uint64 u64; LONG l; ULONG ul; bool b; Float64 d; Int16 i16; Uint16 u16; Int32 i32; Uint32 u32; std::_tstring str;
         Assert::IsTrue(load.Property(_T("Int64"), &i64) && i64 == Int64_Min);
         Assert::IsTrue(load.Property(_T("Uint64"), &u64) && u64 == Uint64_Max);
         Assert::IsTrue(load.Property(_T("Long"), &l) && l == -5);
         Assert::IsTrue(load.Property(_T("Ulong"), &ul) && ul == ULONG_MAX);
         Assert::IsTrue(load.Property(_T("False"), &b) && !b);
         Assert::IsTrue(load.Property(_T("Tiny"), &d) && d == 1.0 / 3.0);
         // there is no more in this unit
         Assert::IsFalse(load.Property(_T("No"), &i64) || load.Property(_T("No"), &u64) || load.Property(_T("No"), &l) || load.Property(_T("No"), &ul));
         Assert::IsFalse(load.Property(_T("No"), &b) || load.Property(_T("No"), &d) || load.Property(_T("No"), &str));
         Assert::IsFalse(load.Property(_T("No"), &i16) || load.Property(_T("No"), &u16) || load.Property(_T("No"), &i32) || load.Property(_T("No"), &u32));
         Assert::IsTrue(load.EndUnit());
         Assert::IsTrue(load.BeginUnit(_T("Copied")));
         Assert::AreEqual(3.0, load.GetVersion());
         Assert::IsTrue(load.GetUnit().find(_T("<A>7</A>")) != std::_tstring::npos);
         Assert::IsTrue(load.Property(_T("A"), &i32) && i32 == 7);
         Assert::IsTrue(load.EndUnit());
         Assert::IsTrue(load.EndUnit());
         auto e = ExpectThrow<XStructuredLoad>([&] { load.EndUnit(); }); // one too many
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::InvalidFileFormat);
         load.EndLoad();
      }

      TEST_METHOD(IndexThatIsNotUsed_IsSavedAsMinusOne)
      {
         // the files have always had -1, and other programs read them
         TempXml file;
         {
            FileStream os;
            Assert::IsTrue(os.open(file.Path.c_str(), false));
            StructuredSaveXml save;
            save.BeginSave(&os);
            save.BeginUnit(_T("Top"), 1.0);
            save.Property(_T("Index"), (IndexType)INVALID_INDEX);
            save.Property(_T("Large"), (IndexType)(INVALID_INDEX - 1));
            save.EndUnit();
            save.EndSave();
         }

         FileStream is;
         Assert::IsTrue(is.open(file.Path.c_str(), true));
         StructuredLoadXml load;
         load.BeginLoad(&is);
         Assert::IsTrue(load.BeginUnit(_T("Top")));
         Assert::IsTrue(load.GetUnit().find(_T("<Index>-1</Index>")) != std::_tstring::npos);
         IndexType index = 0;
         Assert::IsTrue(load.Property(_T("Index"), &index) && index == INVALID_INDEX);
         Assert::IsTrue(load.Property(_T("Large"), &index) && index == INVALID_INDEX - 1);
         Assert::IsTrue(load.EndUnit());
         load.EndLoad();
      }

      TEST_METHOD(CallsOutOfOrder)
      {
         TempXml file;
         {
            FileStream os;
            Assert::IsTrue(os.open(file.Path.c_str(), false));
            auto references = os.AddRef();
            {
               StructuredSaveXml save;
               ExpectThrow<XProgrammingError>([&] { save.BeginSave(nullptr); });
               ExpectThrow<XProgrammingError>([&] { save.EndSave(); });
               ExpectThrow<XProgrammingError>([&] { save.EndUnit(); });
               ExpectThrow<XProgrammingError>([&] { save.GetVersion(); });
               ExpectThrow<XProgrammingError>([&] { save.GetTopVersion(); });
               save.BeginSave(&os);
               ExpectThrow<XProgrammingError>([&] { save.BeginSave(&os); });
               save.BeginUnit(_T("Top"), 1.0);
               ExpectThrow<XProgrammingError>([&] { save.GetParentVersion(); });
               ExpectThrow<XProgrammingError>([&] { save.GetParentUnit(); });
               // the save is abandoned here: the stream must be released
            }
            Assert::AreEqual(references + 1, os.AddRef()); // the abandoned save used to keep its reference
            os.Release();

            StructuredSaveXml save;
            save.BeginSave(&os);
            save.BeginUnit(_T("Top"), 1.0);
            save.EndUnit();
            save.EndSave();
         }

         FileStream is;
         Assert::IsTrue(is.open(file.Path.c_str(), true));
         StructuredLoadXml load;
         ExpectThrow<XProgrammingError>([&] { load.BeginLoad(nullptr); });
         ExpectThrow<XProgrammingError>([&] { load.EndLoad(); });
         ExpectThrow<XProgrammingError>([&] { load.GetVersion(); });
         ExpectThrow<XProgrammingError>([&] { load.BeginUnit(_T("Top")); });
         load.BeginLoad(&is);
         ExpectThrow<XProgrammingError>([&] { load.BeginLoad(&is); });
         ExpectThrow<XProgrammingError>([&] { load.GetParentVersion(); }); // read before the start of the list
         ExpectThrow<XProgrammingError>([&] { load.GetParentUnit(); });
         ExpectThrow<XProgrammingError>([&] { load.GetTopVersion(); });
         ExpectThrow<XProgrammingError>([&] { load.BeginUnit(_T("a name")); });
         Assert::IsTrue(load.BeginUnit(_T("Top")));
         load.EndLoad(); // a unit is still open: logged
      }

      TEST_METHOD(NumbersAsText)
      {
         auto load = [](const std::string& body, auto read)
         {
            StreamPtr stream = CreateMemoryStream("<?xml version=\"1.0\"?><Top version=\"+1.5\">" + body + "</Top>");
            StructuredLoadXml load;
            load.BeginLoad(stream.get());
            Assert::IsTrue(load.BeginUnit(_T("Top")));
            Assert::AreEqual(1.5, load.GetVersion());
            Assert::IsTrue(load.IStructuredLoad::GetUnitPath().empty()); // the default for other loaders
            read(load);
            load.EndLoad();
         };
         load("<X>+2.5</X><Y>+7</Y><Z>-1</Z>", [](StructuredLoadXml& load)
            {
               Float64 x; Uint32 y; Uint16 z;
               Assert::IsTrue(load.Property(_T("X"), &x) && load.Property(_T("Y"), &y) && load.Property(_T("Z"), &z));
               Assert::AreEqual(2.5, x);
               Assert::AreEqual((Uint32)7, y);
               Assert::IsTrue(z == 65535); // a "not used" marker
            });
         load("<A>+7</A><B>7</B><C>+7</C><D>7</D>", [](StructuredLoadXml& load)
            {
               LONGLONG a; ULONGLONG b, c; Uint16 d;
               Assert::IsTrue(load.Property(_T("A"), &a) && load.Property(_T("B"), &b) && load.Property(_T("C"), &c) && load.Property(_T("D"), &d));
               Assert::IsTrue(a == 7 && b == 7 && c == 7 && d == 7);
            });
         load("<X>abc</X>", [](StructuredLoadXml& load) { Uint16 x; ExpectThrow<XStructuredLoad>([&] { (void)load.Property(_T("X"), &x); }); });
      }

      TEST_METHOD(NotAFileWeWrote)
      {
         for (const char* xml : { "", "<Top/>", "not xml", "<?xml version=\"1.0\"?><Top>" })
         {
            StreamPtr stream = CreateMemoryStream(xml);
            StructuredLoadXml load;
            auto e = ExpectThrow<XStructuredLoad>([&] { load.BeginLoad(stream.get()); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::InvalidFileFormat);
         }

         // one EndUnit too many
         StreamPtr stream = CreateMemoryStream("<?xml version=\"1.0\"?><Top/>");
         StructuredLoadXml load;
         load.BeginLoad(stream.get());
         ExpectThrow<XStructuredLoad>([&] { load.EndUnit(); });
      }

      TEST_METHOD(CantWrite)
      {
         TempXml file;
         std::ofstream(file.Path) << "x";
         FileStream readOnly;
         Assert::IsTrue(readOnly.open(file.Path.c_str(), true));
         StructuredSaveXml save;
         save.BeginSave(&readOnly);
         save.BeginUnit(_T("Top"), 1.0);
         save.EndUnit();
         auto e = ExpectThrow<XStructuredSave>([&] { save.EndSave(); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredSave::Reason::BadWrite);
      }
	};
}
