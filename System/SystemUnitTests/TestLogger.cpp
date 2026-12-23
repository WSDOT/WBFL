#include "pch.h"
#include "CppUnitTest.h"
#include <System/Logger.h>
#include <System/LogSinks.h>
#include <System/XLogger.h>
#include <System/ExpectThrow.h>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   using WBFL::System::Logger; // the test framework also has a Logger

   // An argument that counts how many times it's formatted
   struct CountedArgument
   {
      static inline int Count = 0;
   };
}

template <>
struct std::formatter<SystemUnitTests::CountedArgument, TCHAR> : std::formatter<std::_tstring_view, TCHAR>
{
   auto format(const SystemUnitTests::CountedArgument&, auto& context) const
   {
      SystemUnitTests::CountedArgument::Count++;
      return std::formatter<std::_tstring_view, TCHAR>::format(_T("counted"), context);
   }
};

namespace SystemUnitTests
{
   // Each test starts and ends with the logger in its start-up state
   class LoggerReset
   {
   public:
      LoggerReset() { Logger::Reset(); }
      ~LoggerReset() { Logger::Reset(); }
   };

   TEST_CLASS(TestLogger)
   {
   public:
      TEST_METHOD(EarlierInterface_WritesTheOneLineFormatAtTheDefaultLevel)
      {
         LoggerReset reset;
         std::ostringstream os;
         Assert::IsNull(Logger::SetOutput(&os));

         Logger::Info(_T("info message"));
         Logger::Debug(_T("debug message")); // below the default level (Info)
         Logger::Warning(std::string("narrow \xC3\xA9")); // UTF-8 e-acute

         auto text = os.str();
         Assert::IsTrue(text.find("[Info] [") == 0);
         Assert::IsTrue(text.find("] info message\n") != std::string::npos);
         Assert::IsTrue(text.find("debug message") == std::string::npos);
         Assert::IsTrue(text.find("[Warning] [") != std::string::npos);
         Assert::IsTrue(text.find("narrow \xC3\xA9") != std::string::npos); // written as UTF-8
         Assert::IsTrue(Logger::MaxVerbosity() == LogSeverity::Warning);

         Logger::Verbosity(LogSeverity::Debug);
         Logger::Debug(_T("debug message"));
         Assert::IsTrue(os.str().find("[Debug] [") != std::string::npos);

         Assert::IsTrue(Logger::SetOutput(nullptr) == &os);
      }

      TEST_METHOD(Macro_FormatsWithStdFormat)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         capture->SetLevel(LogSeverity::Debug);
         Logger::AddSink(capture);

         WBFL_LOG(_T("WBFL.Test"), Debug, _T("n = {}, x = {:.2f}, s = {}"), 3, 1.2345, std::_tstring(_T("abc")));
         WBFL_LOG(_T("WBFL.Test"), Info, _T("no arguments"));

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)2, records.size());
         Assert::AreEqual(std::_tstring(_T("n = 3, x = 1.23, s = abc")), records[0].GetMessage());
         Assert::AreEqual(std::_tstring(_T("WBFL.Test")), records[0].Category);
         Assert::IsTrue(records[0].Line != 0);
         Assert::AreEqual(std::_tstring(_T("no arguments")), records[1].GetMessage());
      }

      TEST_METHOD(Macro_FormatsOnlyRecordsThatAreKept_WhenTheyAreLogged)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         Logger::SetCategoryLevel(_T("WBFL.Traced"), LogSeverity::Trace); // Trace now passes the quick test, for every category
         CountedArgument::Count = 0;

         WBFL_LOG(_T("WBFL.Untraced"), Trace, _T("{}"), CountedArgument{}); // nobody keeps it
         Assert::AreEqual(0, CountedArgument::Count);

         WBFL_LOG(_T("WBFL.Traced"), Trace, _T("{}"), CountedArgument{}); // the sink takes it
         Assert::AreEqual(1, CountedArgument::Count);

         // a record that only the flight recorder keeps holds its text, not code from the module that logged it
         WBFL_LOG(_T("WBFL.Untraced"), Debug, _T("{}"), CountedArgument{});
         Assert::AreEqual(2, CountedArgument::Count);
         Assert::AreEqual(std::_tstring(_T("counted")), Logger::GetFlightRecorderRecords().back()->GetMessage());
         Assert::AreEqual(2, CountedArgument::Count);
      }

      TEST_METHOD(Macro_NullTextPointer_IsWrittenAsNull)
      {
         LoggerReset reset;
         const TCHAR* text = nullptr;
         WBFL_LOG(_T("WBFL.Test"), Debug, _T("text = {}"), text);
         Assert::AreEqual(std::_tstring(_T("text = (null)")), Logger::GetFlightRecorderRecords().back()->GetMessage());
      }

      TEST_METHOD(Macro_ArgumentThatCantBeFormatted_IsLoggedWithTheReason)
      {
         LoggerReset reset;
         WBFL_LOG(_T("WBFL.Test"), Debug, _T("{:{}}"), 1, -1); // a negative width is only found when formatting
         auto message = Logger::GetFlightRecorderRecords().back()->GetMessage();
         Assert::IsTrue(message.find(_T("(the message couldn't be formatted: ")) == 0);
      }

      TEST_METHOD(Macro_CopiesTextArgumentsBeforeTheyAreGone)
      {
         LoggerReset reset;
         // only the flight recorder keeps this record; it holds the text, so the temporary string can go
         WBFL_LOG(_T("WBFL.Test"), Debug, _T("text = {}"), std::_tstring(_T("temporary text")).c_str());
         auto records = Logger::GetFlightRecorderRecords();
         Assert::AreEqual(std::_tstring(_T("text = temporary text")), records.back()->GetMessage());
      }

      TEST_METHOD(Trace_IsOffUnlessItsCategoryAsks)
      {
         LoggerReset reset;
         Assert::IsFalse(Logger::IsEnabled(LogSeverity::Trace));
         Assert::IsTrue(Logger::IsEnabled(LogSeverity::Debug)); // the flight recorder keeps Debug

         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         WBFL_LOG(_T("WBFL.Math"), Trace, _T("iteration {}"), 1);
         Assert::AreEqual((IndexType)0, capture->GetCount());

         Logger::SetCategoryLevel(_T("WBFL.Math"), LogSeverity::Trace);
         Assert::IsTrue(Logger::IsEnabled(LogSeverity::Trace));
         WBFL_LOG(_T("WBFL.Math"), Trace, _T("iteration {}"), 2);
         WBFL_LOG(_T("WBFL.Math.RootFinder"), Trace, _T("sub-category")); // covered by WBFL.Math
         WBFL_LOG(_T("WBFL.Mathematics"), Trace, _T("not a sub-category"));
         WBFL_LOG(_T("WBFL.LRFD"), Trace, _T("other category"));

         Assert::AreEqual((IndexType)2, capture->GetCount());
         Assert::IsTrue(capture->Contains(LogSeverity::Trace, _T("WBFL.Math"), _T("iteration 2")));
         Assert::IsTrue(capture->Contains(LogSeverity::Trace, _T("WBFL.Math.RootFinder"), _T("sub-category")));
      }

      TEST_METHOD(Sink_LevelAndCategoryFilter)
      {
         LoggerReset reset;
         auto designer = std::make_shared<CaptureLogSink>();
         designer->SetLevel(LogSeverity::Debug);
         designer->SetCategoryFilter(_T("PGS.Designer"));
         auto session = std::make_shared<CaptureLogSink>(); // follows the default level
         Logger::AddSink(designer);
         Logger::AddSink(session);

         WBFL_LOG(_T("PGS.Designer"), Debug, _T("designer detail"));
         WBFL_LOG(_T("PGS.Designer"), Info, _T("designer info"));
         WBFL_LOG(_T("EAF.Broker"), Info, _T("broker info"));

         Assert::AreEqual((IndexType)2, designer->GetCount());
         Assert::AreEqual((IndexType)2, session->GetCount());
         Assert::IsFalse(session->Contains(LogSeverity::Debug, _T(""), _T("designer detail")));

         Logger::RemoveSink(designer);
         WBFL_LOG(_T("PGS.Designer"), Info, _T("after removal"));
         Assert::AreEqual((IndexType)2, designer->GetCount());
      }

      TEST_METHOD(Configure_ReadsLevelsAndRejectsBadEntries)
      {
         LoggerReset reset;
         Logger::Configure(_T(" debug ; PGS.Designer=Trace+, WBFL.LRFD = Warning "));
         Assert::IsTrue(Logger::Verbosity() == LogSeverity::Debug);
         Assert::IsTrue(Logger::GetCategoryLevel(_T("PGS.Designer.Flexure")) == LogSeverity::Trace);
         Assert::IsTrue(Logger::GetCategoryLevel(_T("WBFL.LRFD")) == LogSeverity::Warning);
         Assert::IsFalse(Logger::GetCategoryLevel(_T("WBFL.Math")).has_value());

         // the + keeps the category's Trace records in the flight recorder
         WBFL_LOG(_T("PGS.Designer"), Trace, _T("recorded trace"));
         auto records = Logger::GetFlightRecorderRecords();
         Assert::IsTrue(!records.empty() && records.back()->GetMessage() == _T("recorded trace"));

         auto unknown = ExpectThrow<XLogger>([] { Logger::Configure(_T("Loud")); });
         Assert::IsTrue(unknown.GetReasonCode() == XLogger::Reason::InvalidSetting);
         Assert::IsTrue(std::string(unknown.what()).find("Loud") != std::string::npos);
         auto noCategory = ExpectThrow<XLogger>([] { Logger::Configure(_T("=Debug")); });
         Assert::IsTrue(std::string(noCategory.what()).find("=Debug") != std::string::npos);
         auto badLevel = ExpectThrow<XLogger>([] { Logger::Configure(_T("Info;PGS=Verbose")); });
         Assert::IsTrue(std::string(badLevel.what()).find("Verbose") != std::string::npos);
         Assert::IsTrue(Logger::Verbosity() == LogSeverity::Debug); // nothing applied from a bad setting
      }

      TEST_METHOD(FlightRecorder_KeepsDebugWhateverTheLevelAndHasALimit)
      {
         LoggerReset reset;
         Logger::SetFlightRecorderSize(3);
         for (int i = 0; i < 5; i++)
         {
            WBFL_LOG(_T("WBFL.Test"), Debug, _T("record {}"), i);
         }
         auto records = Logger::GetFlightRecorderRecords();
         Assert::AreEqual((size_t)3, records.size());
         Assert::AreEqual(std::_tstring(_T("record 2")), records.front()->GetMessage());
         Assert::AreEqual(std::_tstring(_T("record 4")), records.back()->GetMessage());

         Logger::SetFlightRecorderSize(0);
         Assert::IsFalse(Logger::IsEnabled(LogSeverity::Debug)); // nothing would keep a Debug record
         Assert::IsTrue(Logger::GetFlightRecorderRecords().empty());
      }

      TEST_METHOD(Exception_WritesContextBeforeTheErrorAndTheExceptionDetails)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture); // Info and above

         WBFL_LOG(_T("WBFL.Test"), Debug, _T("before the operation")); // outside the scope: not context
         {
            WBFL_LOG_SCOPE(_T("Edit Girder"));
            WBFL_LOG(_T("WBFL.Test"), Debug, _T("step {}"), 1);
            WBFL_LOG(_T("WBFL.Test"), Info, _T("already written"));
            WBFL_LOG_SCOPE(_T("Flexure design"), _T("segment {}"), 3);
            WBFL_LOG(_T("WBFL.Test"), Debug, _T("step {}"), 2);

            auto e = ExpectThrow<XProgrammingError>([] { PRECONDITION(1 == 2); });
            Logger::Exception(_T("EAF.Edits"), e);
         }

         auto records = capture->GetRecords();
         // already written, the context header, step 1, step 2, the exception
         Assert::AreEqual((size_t)5, records.size());
         Assert::IsFalse(records[0].IsContext);
         Assert::IsTrue(records[1].IsContext && records[1].GetMessage().find(_T("Context before the error (2 records)")) == 0);
         Assert::IsTrue(records[2].IsContext && records[2].GetMessage() == _T("step 1"));
         Assert::IsTrue(records[3].IsContext && records[3].GetMessage() == _T("step 2"));
         Assert::AreEqual(std::_tstring(_T("Edit Girder > Flexure design (segment 3)")), records[3].GetScopeText());

         const auto& error = records[4];
         Assert::IsTrue(error.Severity == LogSeverity::Error);
         Assert::IsTrue(error.Exception.has_value());
         Assert::IsTrue(error.Exception->Type.find(_T("XProgrammingError")) != std::_tstring::npos);
         Assert::IsTrue(error.Exception->Reason.has_value());
         Assert::IsFalse(error.Exception->File.empty());
         Assert::IsTrue(error.GetMessage().find(_T("1 == 2")) != std::_tstring::npos);

         // outside every scope, the context is every record of this thread that no sink has written:
         // here only the record logged before the scope began, because steps 1 and 2 are written once only
         try { throw std::runtime_error("second"); }
         catch (const std::exception& e2) { Logger::Exception(_T("EAF.Edits"), e2); }
         records = capture->GetRecords();
         Assert::AreEqual((size_t)8, records.size());
         Assert::IsTrue(records[5].IsContext && records[5].GetMessage().find(_T("Context before the error (1 record)")) == 0);
         Assert::IsTrue(records[6].IsContext && records[6].GetMessage() == _T("before the operation"));
         Assert::IsTrue(records[7].Exception.has_value());

         // with nothing left unwritten, an error writes no context
         try { throw std::runtime_error("third"); }
         catch (const std::exception& e3) { Logger::Exception(_T("EAF.Edits"), e3); }
         Assert::AreEqual((size_t)9, capture->GetRecords().size());
      }

      TEST_METHOD(Exception_DescribesTheCauseChainAndUnknownExceptions)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);

         auto inner = std::make_exception_ptr(std::runtime_error("the file is damaged"));
         XProgrammingError outer(XProgrammingError::Reason::General, _T("condition"), _T(""), _T("Test"), _T("file.cpp"), 10);
         outer.SetCause(inner);
         Logger::Exception(_T("WBFL.Test"), outer, LogSeverity::Warning);

         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)1, records.size());
         Assert::AreEqual((size_t)1, records[0].Exception->Causes.size());
         Assert::IsTrue(records[0].Exception->Causes[0].find(_T("the file is damaged")) != std::_tstring::npos);

         Logger::Exception(_T("WBFL.Test"), std::make_exception_ptr(42), LogSeverity::Critical);
         records = capture->GetRecords();
         Assert::AreEqual((size_t)2, records.size());
         Assert::IsTrue(records[1].Severity == LogSeverity::Critical);
         Assert::IsTrue(records[1].Exception.has_value());
      }

      TEST_METHOD(Formats_TextAndJson)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         {
            WBFL_LOG_SCOPE(_T("Report"));
            WBFL_LOG(_T("EAF.Reports"), Info, _T("quote \" backslash \\ tab \t done"));
         }
         auto record = capture->GetRecords().front();

         auto text = FormatLogRecord(record);
         Assert::IsTrue(text.find(_T(" [Info] [EAF.Reports] quote")) != std::_tstring::npos);
         Assert::IsTrue(text.find(_T("(in: Report)")) != std::_tstring::npos);

         auto legacy = FormatLogRecord(record, LogTextFormat::Legacy);
         Assert::IsTrue(legacy.find(_T("[Info] [")) == 0);

         auto json = FormatLogRecordAsJson(record);
         Assert::IsTrue(json.front() == '{' && json.back() == '}');
         Assert::IsTrue(json.find("\"severity\":\"Info\"") != std::string::npos);
         Assert::IsTrue(json.find("\"category\":\"EAF.Reports\"") != std::string::npos);
         Assert::IsTrue(json.find("quote \\\" backslash \\\\ tab \\t done") != std::string::npos);
         Assert::IsTrue(json.find("\"scope\":[\"Report\"]") != std::string::npos);
      }

      TEST_METHOD(Timer_LogsTheTimeAtDebug)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         capture->SetLevel(LogSeverity::Debug);
         Logger::AddSink(capture);
         {
            WBFL_LOG_TIMED(_T("PGS.Designer"), _T("DesignForFlexure"));
         }
         Assert::IsTrue(capture->Contains(LogSeverity::Debug, _T("PGS.Designer"), _T("DesignForFlexure took ")));
      }

      TEST_METHOD(ASinkThatThrows_DoesNotStopTheOthers)
      {
         class ThrowingSink : public LogSink
         {
         public:
            void Write(const LogRecord&) override { throw std::runtime_error("disk full"); }
         };

         LoggerReset reset;
         Logger::AddSink(std::make_shared<ThrowingSink>());
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         WBFL_LOG(_T("WBFL.Test"), Info, _T("still logged"));
         Assert::AreEqual((IndexType)1, capture->GetCount());
      }

      TEST_METHOD(ASinkThatLogs_DoesNotReenterTheLogger)
      {
         class LoggingSink : public LogSink
         {
         public:
            IndexType Count = 0;
            void Write(const LogRecord&) override
            {
               Count++;
               WBFL_LOG(_T("WBFL.Test"), Info, _T("from inside a sink")); // dropped
            }
         };

         LoggerReset reset;
         auto sink = std::make_shared<LoggingSink>();
         Logger::AddSink(sink);
         WBFL_LOG(_T("WBFL.Test"), Info, _T("outer"));
         Assert::AreEqual((IndexType)1, sink->Count);
      }

      TEST_METHOD(EarlierInterface_AllLevels)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         capture->SetLevel(LogSeverity::Trace);
         Logger::AddSink(capture);
         Logger::Info(std::wstring(L"a")); Logger::Debug(std::wstring(L"b")); Logger::Warning(std::wstring(L"c")); Logger::Error(std::wstring(L"d"));
         Logger::Info(std::string("a")); Logger::Debug(std::string("b")); Logger::Warning(std::string("c")); Logger::Error(std::string("d"));
         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)8, records.size());
         LogSeverity expected[]{ LogSeverity::Info, LogSeverity::Debug, LogSeverity::Warning, LogSeverity::Error };
         for (size_t i = 0; i < 8; i++)
         {
            Assert::IsTrue(expected[i % 4] == records[i].Severity);
            Assert::AreEqual(std::_tstring(1, (TCHAR)(_T('a') + i % 4)), records[i].GetMessage());
         }
         capture->ClearLevel(); // back to the logger's level
         Logger::Debug(std::string("e"));
         Assert::AreEqual((size_t)8, capture->GetRecords().size());
         Assert::AreEqual(_T("Unknown"), GetSeverityName((LogSeverity)99));
      }

      TEST_METHOD(SinksAndFlush)
      {
         class FlushSink : public LogSink
         {
         public:
            explicit FlushSink(bool bThrow) : m_bThrow(bThrow) {}
            void Write(const LogRecord&) override {}
            void Flush() override { Count++; if (m_bThrow) throw 1; }
            int Count = 0;
         private:
            bool m_bThrow;
         };
         LoggerReset reset;
         auto bad = std::make_shared<FlushSink>(true), good = std::make_shared<FlushSink>(false);
         auto capture = std::make_shared<CaptureLogSink>(); // nothing to flush
         Logger::AddSink(bad); Logger::AddSink(capture); Logger::AddSink(good);
         Logger::Flush();
         Assert::AreEqual(1, bad->Count);
         Assert::AreEqual(1, good->Count); // the failing sink didn't stop this one
         Logger::RemoveAllSinks();
         Logger::Flush();
         Logger::Info(std::string("nobody listens"));
         Assert::AreEqual(1, good->Count);
         Assert::AreEqual((size_t)0, capture->GetRecords().size());
         ExpectThrow<XProgrammingError>([] { Logger::AddSink(nullptr); });
      }

      TEST_METHOD(CategorySettingsCanBeTakenBack)
      {
         LoggerReset reset;
         Logger::SetCategoryLevel(_T("PGS"), LogSeverity::Trace);
         Assert::IsTrue(Logger::GetCategoryLevel(_T("PGS.Designer")) == LogSeverity::Trace);
         Logger::ClearCategoryLevel(_T("PGS"));
         Logger::ClearCategoryLevel(_T("PGS"));
         Assert::IsFalse(Logger::GetCategoryLevel(_T("PGS.Designer")).has_value());

         Logger::SetRecordTrace(_T("PGS"), true);
         Assert::IsTrue(Logger::WouldKeep(_T("PGS"), LogSeverity::Trace));
         Logger::SetRecordTrace(_T("PGS"), false);
         Logger::SetRecordTrace(_T("PGS"), false);
         Assert::IsFalse(Logger::WouldKeep(_T("PGS"), LogSeverity::Trace));

         Logger::SetFlightRecorderSize(5);
         Assert::AreEqual((IndexType)5, Logger::GetFlightRecorderSize());
      }

      TEST_METHOD(ConfigureFromEnvironment)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         ::SetEnvironmentVariable(_T("WBFL_LOG"), nullptr);
         Logger::ConfigureFromEnvironment();
         Assert::IsTrue(Logger::Verbosity() == LogSeverity::Info);
         ::SetEnvironmentVariable(_T("WBFL_LOG"), _T("Loud"));
         Logger::ConfigureFromEnvironment();
         Assert::IsTrue(capture->Contains(LogSeverity::Warning, _T("WBFL.System"), _T("Loud")));
         ::SetEnvironmentVariable(_T("WBFL_LOG"), _T("Error"));
         Logger::ConfigureFromEnvironment();
         ::SetEnvironmentVariable(_T("WBFL_LOG"), nullptr);
         Assert::IsTrue(Logger::Verbosity() == LogSeverity::Error);
      }

      TEST_METHOD(Exception_ContextCausesAndScope)
      {
         LoggerReset reset;
         auto capture = std::make_shared<CaptureLogSink>();
         Logger::AddSink(capture);
         Assert::IsTrue(LogScope::GetCurrent() == nullptr);
         {
            LogScope scope(_T("Edit"), _T("girder {}"), _T("A"));
            Assert::AreEqual(_T("Edit (girder A)"), LogScope::GetCurrent()->Description.c_str());
         }

         XLogger inner(XLogger::Reason::CantOpenFile, _T("a.cpp"), 1, {}, std::make_exception_ptr(5));
         XLogger outer(XLogger::Reason::InvalidSetting, _T("b.cpp"), 2, { { _T("setting"), std::_tstring(_T("x")) } }, std::make_exception_ptr(inner));
         Logger::Exception(_T("Test"), outer);
         Logger::Exception(_T("Test"), std::make_exception_ptr(outer)); // the same through a pointer
         auto records = capture->GetRecords();
         Assert::AreEqual((size_t)2, records.size());
         for (const auto& record : records)
         {
            Assert::AreEqual(_T("setting"), record.Exception->Context[0].first.c_str());
            Assert::AreEqual((size_t)2, record.Exception->Causes.size()); // the inner exception and the 5
         }
      }
   };
}
