#include "pch.h"
#include "CppUnitTest.h"
#include <System/CheckedRead.h>
#include <System/XmlMutator.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace
{
   // A document with one unit, Root, holding body
   std::string Document(const std::string& body, const std::string& rootVersion = "1")
   {
      return "<?xml version=\"1.0\"?>\n<Root version=\"" + rootVersion + "\">" + body + "</Root>";
   }

   // Opens xml, enters Root, and runs read on the loader
   template <class F>
   void Load(const std::string& xml, F&& read)
   {
      StreamPtr stream = CreateMemoryStream(xml);
      StructuredLoadXml load;
      load.BeginLoad(stream.get());
      BeginRequiredUnit(&load, _T("Root"));
      read(load);
      load.EndUnit();
      load.EndLoad();
   }

   // The value of an exception's context field, or "(none)"
   std::_tstring Field(const XBase& e, LPCTSTR name)
   {
      for (const auto& field : e.GetContext())
      {
         if (field.Name == name)
            return field.Value;
      }
      return _T("(none)");
   }

   XStructuredLoad ExpectLoadError(const std::string& xml, std::function<void(StructuredLoadXml&)> read)
   {
      return ExpectThrow<XStructuredLoad>([&] { Load(xml, read); });
   }

   enum class Shape { Square = 1, Circle = 2, Triangle = 3 };
}

namespace SystemUnitTests
{
   TEST_CLASS(TestCheckedRead)
   {
   public:
      TEST_METHOD(Read_GivesTheValue)
      {
         Load(Document("<A>2.5</A><B>-7</B><C>Text</C><D>1</D>"), [](StructuredLoadXml& load)
            {
               Float64 a = 0;
               Read(&load, _T("A"), &a);
               Assert::AreEqual(2.5, a);
               Assert::AreEqual(-7, Read<Int32>(&load, _T("B")));
               Assert::AreEqual(std::_tstring(_T("Text")), Read<std::_tstring>(&load, _T("C")));
               Assert::IsTrue(Read<bool>(&load, _T("D")));
            });
      }

      TEST_METHOD(RequireFound_GivesTheItemOrSaysItsName)
      {
         int item = 5;
         Assert::IsTrue(RequireFound(&item, _T("W74G")) == &item);

         auto e = ExpectThrow<XStructuredLoad>([] { RequireFound<int>(nullptr, _T("W74G")); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         Assert::AreEqual(std::_tstring(_T("W74G")), Field(e, _T("not found")));
         Assert::IsTrue(e.GetFile().find(_T("TestCheckedRead.cpp")) != std::_tstring::npos);
      }

      TEST_METHOD(ReadCount_RefusesMoreThanMaxCount)
      {
         Load(Document("<Count>10000</Count>"), [](StructuredLoadXml& load) { Assert::AreEqual(MaxCount, ReadCount(&load, _T("Count"), MaxCount)); });
         for (const auto& count : { "10001", "-1" })
         {
            auto e = ExpectLoadError(Document(std::string("<Count>") + count + "</Count>"), [](StructuredLoadXml& load) { (void)ReadCount(&load, _T("Count"), MaxCount); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         }
      }

      TEST_METHOD(Read_MissingProperty_SaysWhichAndWhere)
      {
         auto e = ExpectLoadError(Document("<Span><B>1</B></Span>"), [](StructuredLoadXml& load)
            {
               BeginRequiredUnit(&load, _T("Span"));
               (void)Read<Float64>(&load, _T("A"));
            });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::MissingProperty);
         Assert::AreEqual(std::_tstring(_T("A")), Field(e, _T("property")));
         Assert::AreEqual(std::_tstring(_T("Root > Span")), Field(e, _T("units")));
         Assert::IsTrue(e.GetFile().find(_T("TestCheckedRead.cpp")) != std::_tstring::npos); // the loader's file
      }

      TEST_METHOD(ReadOptional_AbsentIsNullopt)
      {
         Load(Document("<B>3</B>"), [](StructuredLoadXml& load)
            {
               Assert::IsFalse(ReadOptional<Float64>(&load, _T("A")).has_value());
               auto b = ReadOptional<Int32>(&load, _T("B"));
               Assert::IsTrue(b.has_value());
               Assert::AreEqual(3, *b);
            });
      }

      TEST_METHOD(ReadOptional_PresentButBad_Throws)
      {
         auto e = ExpectLoadError(Document("<A>abc</A>"), [](StructuredLoadXml& load) { (void)ReadOptional<Float64>(&load, _T("A")); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
      }

      TEST_METHOD(ReadEnum_Checks)
      {
         Load(Document("<S>2</S><T>3</T>"), [](StructuredLoadXml& load)
            {
               Assert::IsTrue(ReadEnum(&load, _T("S"), { Shape::Square, Shape::Circle }) == Shape::Circle);
               Assert::IsTrue(ReadEnum(&load, _T("T"), Shape::Square, Shape::Triangle) == Shape::Triangle);
            });

         auto e = ExpectLoadError(Document("<S>3</S>"), [](StructuredLoadXml& load) { (void)ReadEnum(&load, _T("S"), { Shape::Square, Shape::Circle }); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         Assert::AreEqual(std::_tstring(_T("3")), Field(e, _T("text")));

         e = ExpectLoadError(Document("<S>99</S>"), [](StructuredLoadXml& load) { (void)ReadEnum(&load, _T("S"), Shape::Square, Shape::Triangle); });
         Assert::AreEqual(std::_tstring(_T("a value from 1 to 3")), Field(e, _T("expected")));
      }

      TEST_METHOD(ReadCount_Checks)
      {
         Load(Document("<N>4</N>"), [](StructuredLoadXml& load) { Assert::IsTrue(ReadCount(&load, _T("N"), 10) == 4); });
         for (const char* bad : { "-1", "11", "1000000000000" })
         {
            auto e = ExpectLoadError(Document(std::string("<N>") + bad + "</N>"), [](StructuredLoadXml& load) { (void)ReadCount(&load, _T("N"), 10); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         }
      }

      TEST_METHOD(ReadIndex_Checks)
      {
         Load(Document("<I>2</I>"), [](StructuredLoadXml& load) { Assert::IsTrue(ReadIndex(&load, _T("I"), 3) == 2); });
         for (const char* bad : { "-1", "3" })
         {
            auto e = ExpectLoadError(Document(std::string("<I>") + bad + "</I>"), [](StructuredLoadXml& load) { (void)ReadIndex(&load, _T("I"), 3); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         }
         auto e = ExpectLoadError(Document("<I>0</I>"), [](StructuredLoadXml& load) { (void)ReadIndex(&load, _T("I"), 0); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
      }

      TEST_METHOD(BeginRequiredUnit_ReturnsVersionOrThrows)
      {
         Load(Document("<Span version=\"2.5\"><A>1</A></Span>"), [](StructuredLoadXml& load)
            {
               Assert::AreEqual(2.5, BeginRequiredUnit(&load, _T("Span")));
               (void)Read<Int32>(&load, _T("A"));
               load.EndUnit();
            });
         auto e = ExpectLoadError(Document("<Pier/>"), [](StructuredLoadXml& load) { BeginRequiredUnit(&load, _T("Span")); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::MissingProperty);
         Assert::AreEqual(std::_tstring(_T("unit Span")), Field(e, _T("property")));
      }
   };

   TEST_CLASS(TestStructuredLoadXmlValues)
   {
   public:
      TEST_METHOD(BadText_IsBadValue_ForEveryType)
      {
         // each of these used to give 0 silently, throw _com_error or (unsigned) write past a stack variable
         auto expectBad = [](const char* text, std::function<void(StructuredLoadXml&)> read)
            {
               auto e = ExpectLoadError(Document(std::string("<A>") + text + "</A>"), read);
               Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
               Assert::AreEqual(std::_tstring(_T("A")), Field(e, _T("property")));
            };
         expectBad("abc", [](StructuredLoadXml& l) { Float64 v; (void)l.Property(_T("A"), &v); });
         expectBad("1.5abc", [](StructuredLoadXml& l) { Float64 v; (void)l.Property(_T("A"), &v); });
         expectBad("1e999", [](StructuredLoadXml& l) { Float64 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { Int16 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { Int32 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { Uint32 v; (void)l.Property(_T("A"), &v); });
         expectBad("-2147483649", [](StructuredLoadXml& l) { Uint32 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { Int64 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { Uint64 v; (void)l.Property(_T("A"), &v); });
         expectBad("18446744073709551616", [](StructuredLoadXml& l) { Uint64 v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { LONG v; (void)l.Property(_T("A"), &v); });
         expectBad("abc", [](StructuredLoadXml& l) { ULONG v; (void)l.Property(_T("A"), &v); });
         expectBad("maybe", [](StructuredLoadXml& l) { bool v; (void)l.Property(_T("A"), &v); });
      }

      // Files with these values were accepted. "1.#INF", which programs built with Visual C++ before 2015 wrote, was even read as 1.
      TEST_METHOD(NumberThatIsNotFinite_IsRefused)
      {
         for (const char* text : { "inf", "-inf", "nan", "-nan(ind)", "INF", "infinity", "1.#INF", "-1.#IND", "1.#QNAN", "1e999" })
         {
            const auto e = ExpectLoadError(Document(std::string("<A>") + text + "</A>"), [](StructuredLoadXml& load) { Float64 a; (void)load.Property(_T("A"), &a); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
            Assert::AreEqual(std::_tstring(_T("A")), Field(e, _T("property")));
         }
      }

      // The error is thrown at the end, because savers that use the COM interfaces don't check the result of each property
      TEST_METHOD(NumberThatIsNotFinite_IsNotSaved)
      {
         for (const auto value : { std::numeric_limits<Float64>::infinity(), -std::numeric_limits<Float64>::infinity(), std::numeric_limits<Float64>::quiet_NaN() })
         {
            const auto stream = CreateMemoryStream("");
            StructuredSaveXml save;
            save.BeginSave(stream.get());
            save.BeginUnit(_T("Root"), 1.0);
            save.BeginUnit(_T("Span"), 1.0);
            save.Property(_T("Good"), 1.0);
            save.Property(_T("Length"), value);
            save.Property(_T("AlsoBad"), value);
            save.EndUnit();
            save.EndUnit();
            const auto e = ExpectThrow<XStructuredSave>([&] { save.EndSave(); });
            Assert::IsTrue(e.GetReasonCode() == XStructuredSave::Reason::BadValue);
            Assert::AreEqual(std::_tstring(_T("Length")), Field(e, _T("property"))); // the first one
            Assert::AreEqual(std::_tstring(_T("Root > Span")), Field(e, _T("units")));
            Assert::IsTrue(ReadAllBytes(stream.get()).empty(), L"nothing is written");
         }
      }

      TEST_METHOD(ValidText_ReadsAsBefore)
      {
         Load(Document("<A> 2.5 </A><D>4294967295</D><E>18446744073709551615</E><F>-32768</F><G>True</G>"), [](StructuredLoadXml& load)
            {
               Float64 a = 0;
               Uint32 d = 0;
               Uint64 e = 0;
               Int16 f = 0;
               bool g = false;
               Assert::IsTrue(load.Property(_T("A"), &a));
               Assert::AreEqual(2.5, a);
               Assert::IsTrue(load.Property(_T("D"), &d));
               Assert::IsTrue(d == Uint32_Max);
               Assert::IsTrue(load.Property(_T("E"), &e));
               Assert::IsTrue(e == Uint64_Max);
               Assert::IsTrue(load.Property(_T("F"), &f));
               Assert::IsTrue(f == -32768);
               Assert::IsTrue(load.Property(_T("G"), &g));
               Assert::IsTrue(g);
            });
      }

      TEST_METHOD(NegativeUnsigned_WrapsAsBefore)
      {
         // older versions write "not used" markers such as INVALID_INDEX as -1
         Load(Document("<A>-1</A><B>-1</B><C>-1</C><D>-1</D><E>-2</E>"), [](StructuredLoadXml& load)
            {
               Uint16 a = 0;
               Uint32 b = 0;
               Uint64 c = 0;
               ULONG d = 0;
               Uint32 e = 0;
               Assert::IsTrue(load.Property(_T("A"), &a) && a == Uint16_Max);
               Assert::IsTrue(load.Property(_T("B"), &b) && b == Uint32_Max);
               Assert::IsTrue(load.Property(_T("C"), &c) && c == Uint64_Max);
               Assert::IsTrue(load.Property(_T("D"), &d) && d == ULONG_MAX);
               Assert::IsTrue(load.Property(_T("E"), &e) && e == Uint32_Max - 1);
            });
      }

      TEST_METHOD(SixteenBitValues_TruncateAsBefore)
      {
         Load(Document("<A>40000</A><B>70000</B><C>-755957760</C>"), [](StructuredLoadXml& load)
            {
               Int16 a = 0, c = 7;
               Uint16 b = 0;
               Assert::IsTrue(load.Property(_T("A"), &a) && a == (Int16)40000);
               Assert::IsTrue(load.Property(_T("B"), &b) && b == (Uint16)70000);
               Assert::IsTrue(load.Property(_T("C"), &c) && c == 0);
            });
      }

      TEST_METHOD(EmptyRealNumber_ReadsAsZero)
      {
         Load(Document("<A></A><B/>"), [](StructuredLoadXml& load)
            {
               Float64 a = 7.0, b = 7.0;
               Assert::IsTrue(load.Property(_T("A"), &a));
               Assert::AreEqual(0.0, a);
               Assert::IsTrue(load.Property(_T("B"), &b));
               Assert::AreEqual(0.0, b);
            });
      }

      TEST_METHOD(Missing_LeavesTheValue)
      {
         Load(Document("<B>1</B>"), [](StructuredLoadXml& load)
            {
               Float64 a = 7.0;
               Assert::IsFalse(load.Property(_T("A"), &a));
               Assert::AreEqual(7.0, a);
               (void)Read<Int32>(&load, _T("B"));
            });
      }

      TEST_METHOD(Version_CommaDecimalAndBadText)
      {
         Load(Document("", "2,5"), [](StructuredLoadXml& load) { Assert::AreEqual(2.5, load.GetVersion()); });
         Load(Document("", "08.08.02.40"), [](StructuredLoadXml& load) { Assert::AreEqual(8.08, load.GetVersion()); }); // in some older files

         StreamPtr stream = CreateMemoryStream(Document("", "abc"));
         StructuredLoadXml load;
         load.BeginLoad(stream.get());
         auto e = ExpectThrow<XStructuredLoad>([&] { (void)load.BeginUnit(_T("Root")); });
         Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
         Assert::AreEqual(std::_tstring(_T("Root version")), Field(e, _T("property")));
      }

      TEST_METHOD(SavedVersion_IsReadBack)
      {
         StreamPtr stream = CreateMemoryStream("");
         StructuredSaveXml save;
         save.BeginSave(stream.get());
         save.BeginUnit(_T("Root"), 2.25);
         save.EndUnit();
         save.EndSave();

         std::string xml = ReadAllBytes(stream.get());
         Assert::IsTrue(xml.find("version=\"2.25\"") != std::string::npos);
         Load(xml, [](StructuredLoadXml& load) { Assert::AreEqual(2.25, load.GetVersion()); });
      }
   };

   TEST_CLASS(TestXmlMutator)
   {
      // A model like a program's: a name, a material, and spans that refer to each other by index
      struct Span
      {
         Float64 Length = 0;
         Shape Section = Shape::Square;
         IndexType Continuous = INVALID_INDEX;
         bool Haunched = false;
      };
      struct Model
      {
         std::_tstring Name;
         Float64 Density = 0;
         std::vector<Span> Spans;
      };

      static std::string Save(const Model& model)
      {
         StreamPtr stream = CreateMemoryStream("");
         StructuredSaveXml save;
         save.BeginSave(stream.get());
         save.BeginUnit(_T("Model"), 2.0);
         save.Property(_T("Name"), model.Name.c_str());
         save.Property(_T("Density"), model.Density);
         save.Property(_T("SpanCount"), (Uint32)model.Spans.size());
         for (const auto& span : model.Spans)
         {
            save.BeginUnit(_T("Span"), 1.0);
            save.Property(_T("Length"), span.Length);
            save.Property(_T("Section"), (Int32)span.Section);
            save.Property(_T("Continuous"), (Uint32)span.Continuous);
            save.Property(_T("Haunched"), span.Haunched);
            save.EndUnit();
         }
         save.EndUnit();
         save.EndSave();
         return ReadAllBytes(stream.get());
      }

      // A loader written with the checked reads
      static Model Load(IStream* pStream)
      {
         StructuredLoadXml load;
         load.BeginLoad(pStream);
         Model model;
         Float64 version = BeginRequiredUnit(&load, _T("Model"));
         if (version < 1.0 || 2.0 < version)
            THROW_LOAD(BadVersion, &load);
         Read(&load, _T("Name"), &model.Name);
         Read(&load, _T("Density"), &model.Density);
         IndexType nSpans = ReadCount(&load, _T("SpanCount"), 100);
         model.Spans.resize(nSpans);
         for (auto& span : model.Spans)
         {
            BeginRequiredUnit(&load, _T("Span"));
            Read(&load, _T("Length"), &span.Length);
            span.Section = ReadEnum(&load, _T("Section"), Shape::Square, Shape::Triangle);
            span.Continuous = ReadIndex(&load, _T("Continuous"), nSpans);
            span.Haunched = ReadOptional<bool>(&load, _T("Haunched")).value_or(false);
            load.EndUnit();
         }
         load.EndUnit();
         load.EndLoad();
         return model;
      }

      static Model Sample()
      {
         Model model;
         model.Name = _T("Bridge & <Sample>");
         model.Density = 150.0;
         for (IndexType i = 0; i < 3; i++)
         {
            Span span;
            span.Length = 100.0 + i;
            span.Section = static_cast<Shape>(1 + i);
            span.Continuous = (i + 1) % 3;
            span.Haunched = i == 1;
            model.Spans.push_back(span);
         }
         return model;
      }

   public:
      TEST_METHOD(SameSeedAndIndex_SameMutation)
      {
         XmlMutator mutator(Save(Sample()));
         Assert::IsTrue(15 < mutator.GetElementCount());
         for (Uint32 i = 0; i < 50; i++)
         {
            auto a = mutator.Mutate(7, i);
            auto b = mutator.Mutate(7, i);
            Assert::IsTrue(a.Xml == b.Xml && a.Description == b.Description);
         }
         Assert::IsTrue(mutator.Mutate(7, 0).Description.find("seed 7 mutation 0") == 0);
      }

      TEST_METHOD(FilesTheScannerDoesntUnderstand)
      {
         auto count = [](const char* xml) { return XmlMutator(xml).GetElementCount(); };
         Assert::AreEqual((size_t)2, count("<!-- <x> --><a><![CDATA[<y>]]><b/></a>"));
         Assert::AreEqual((size_t)0, count("<!-- never closed <a/>"));
         Assert::AreEqual((size_t)0, count("<a><b/><c></a>")); // c is left open: its elements aren't used
         Assert::AreEqual((size_t)0, count("<![CDATA[ never closed <a/>"));

         // few elements, no versions, no XML declaration, no text at all: still a mutation every time
         for (const char* xml : { "", "<a/>", "<a><b>1</b></a>", "<a><b/><c></a>" })
         {
            XmlMutator mutator(xml);
            for (Uint32 i = 0; i < 200; i++)
               Assert::IsFalse(mutator.Mutate(3, i).Description.empty());
         }
      }

      TEST_METHOD(LoaderThatThrowsSomethingElse_IsReported)
      {
         auto result = CheckLoadRobustness("<a><b>1</b></a>", 1, 2, [](IStream*) { throw 5; });
         Assert::AreEqual((size_t)2, result.Failures.size());
         Assert::IsTrue(result.Failures[0].find("unknown exception") != std::string::npos);
      }

      TEST_METHOD(TheValidFileLoads)
      {
         std::string xml = Save(Sample());
         StreamPtr stream = CreateMemoryStream(xml);
         Model model = Load(stream.get());
         Assert::AreEqual(Sample().Name, model.Name);
         Assert::IsTrue(model.Spans.size() == 3);
         Assert::IsTrue(model.Spans[2].Section == Shape::Triangle);
      }

      TEST_METHOD(CheckedLoader_LoadsOrRejectsEveryMutation)
      {
         auto result = CheckLoadRobustness(Save(Sample()), 20261215, 500, [](IStream* pStream) { (void)Load(pStream); });
         std::string failures;
         for (const auto& failure : result.Failures)
            failures += failure + "\n";
         Microsoft::VisualStudio::CppUnitTestFramework::Logger::WriteMessage(failures.c_str());
         Assert::IsTrue(result.Failures.empty(), L"A mutation ended other than by loading or XStructuredLoad; see the test output");
         Assert::IsTrue(50 < result.Rejected); // most damage is found
         Assert::IsTrue(0 < result.Loaded);     // and some is harmless (an unknown element, a duplicate at the end...)
      }

      TEST_METHOD(UncheckedLoader_IsCaught)
      {
         // the negative control: a loader that trusts the file. An index it doesn't check reaches std::vector::at,
         // which CheckLoadRobustness must report (a real loader would index without at() and crash)
         auto result = CheckLoadRobustness(Save(Sample()), 20261215, 500, [](IStream* pStream)
            {
               StructuredLoadXml load;
               load.BeginLoad(pStream);
               std::vector<Span> spans(3);
               (void)load.BeginUnit(_T("Model"));
               std::_tstring name;
               Float64 density;
               Uint32 count = 3;
               (void)load.Property(_T("Name"), &name);
               (void)load.Property(_T("Density"), &density);
               (void)load.Property(_T("SpanCount"), &count);
               for (IndexType i = 0; i < 3; i++)
               {
                  (void)load.BeginUnit(_T("Span"));
                  Float64 length;
                  Int32 section = 1;
                  Uint32 continuous = 0;
                  bool haunched;
                  (void)load.Property(_T("Length"), &length);
                  (void)load.Property(_T("Section"), &section);
                  (void)load.Property(_T("Continuous"), &continuous);
                  (void)load.Property(_T("Haunched"), &haunched);
                  spans.at(continuous).Length = length;
                  spans.at(section - 1).Section = static_cast<Shape>(section);
                  load.EndUnit();
               }
               spans.at(count - 1).Haunched = true;
               load.EndUnit();
               load.EndLoad();
            });
         Assert::IsFalse(result.Failures.empty());
         Assert::IsTrue(result.Failures.front().find("seed 20261215 mutation") == 0);
      }
   };
}
