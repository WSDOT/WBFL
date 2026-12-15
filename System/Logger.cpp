///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysLib.h>
#include <System\Logger.h>
#include <System\LeakReport.h>
#include <System\LogSinks.h>
#include <System\Exception.h>
#include <System\Checks.h>

#include <algorithm>
#include <cwctype>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <typeinfo>

using namespace WBFL::System;

namespace
{
   constexpr IndexType DefaultFlightRecorderSize = 2000;
   const std::_tstring LegacyCategory(_T("General"));

   // The logger's state. It's created on first use and never destroyed, so code that logs
   // while the program shuts down (static destructors) is safe.
   struct LoggerState
   {
      std::recursive_mutex Mutex;
      std::vector<std::shared_ptr<LogSink>> Sinks;
      std::shared_ptr<StreamLogSink> LegacySink; // the stream set with Logger::SetOutput
      LogSeverity DefaultLevel = LogSeverity::Info;
      std::map<std::_tstring, LogSeverity, std::less<>> CategoryLevels;
      std::set<std::_tstring, std::less<>> RecordTraceCategories;
      std::deque<std::shared_ptr<LogRecord>> Recorder;
      IndexType RecorderSize = DefaultFlightRecorderSize;
      LogSeverity MaxWritten = LogSeverity::Info;
      std::atomic<Uint64> NextSequence{ 1 };
   };

   LoggerState& GetState()
   {
      static LoggerState* pState = [] {
         WBFL::Debug::UntrackedAllocations untracked; // deliberately never freed: not a leak
         return new LoggerState;
      }();
      return *pState;
   }

   // When this DLL unloads, frees what the logger's state holds that it doesn't need any more (see Logger::ReleaseMemory)
   struct LoggerStateTrimmer
   {
      ~LoggerStateTrimmer() { Logger::ReleaseMemory(); }
   } g_LoggerStateTrimmer;

   thread_local bool tl_InLogger = false; // a sink or formatter that logs doesn't re-enter the logger
   thread_local std::shared_ptr<const LogScopeNode> tl_Scope;

   class InLoggerGuard
   {
   public:
      InLoggerGuard() { tl_InLogger = true; }
      ~InLoggerGuard() { tl_InLogger = false; }
   };

   // true if category is prefix or one of its sub-categories ("PGS.Designer" covers "PGS.Designer.Flexure")
   bool IsInCategory(std::_tstring_view category, std::_tstring_view prefix)
   {
      if (prefix.empty()) return true;
      if (category.size() < prefix.size() || category.substr(0, prefix.size()) != prefix) return false;
      return category.size() == prefix.size() || category[prefix.size()] == _T('.');
   }

   template <class Map>
   auto FindCategory(const Map& map, std::_tstring_view category)
   {
      // the longest matching category wins
      auto best = map.end();
      IndexType bestLength = 0;
      for (auto it = map.begin(); it != map.end(); ++it)
      {
         const std::_tstring& key = [&]() -> const std::_tstring& { if constexpr (requires { it->first; }) return it->first; else return *it; }();
         if (IsInCategory(category, key) && (best == map.end() || bestLength < key.size()))
         {
            best = it;
            bestLength = key.size();
         }
      }
      return best;
   }

   std::optional<LogSeverity> CategoryLevel(const LoggerState& state, std::_tstring_view category)
   {
      auto found = FindCategory(state.CategoryLevels, category);
      return found == state.CategoryLevels.end() ? std::nullopt : std::optional<LogSeverity>(found->second);
   }

   bool RecordsTrace(const LoggerState& state, std::_tstring_view category)
   {
      return FindCategory(state.RecordTraceCategories, category) != state.RecordTraceCategories.end();
   }

   // The level a sink applies to a category
   LogSeverity SinkLevel(const LoggerState& state, const LogSink& sink, std::_tstring_view category)
   {
      if (auto level = CategoryLevel(state, category)) return *level;
      return sink.GetLevel().value_or(state.DefaultLevel);
   }

   bool SinkTakes(const LoggerState& state, const LogSink& sink, const LogRecord& record)
   {
      if (!IsInCategory(record.Category, sink.GetCategoryFilter())) return false;
      return record.IsContext || SinkLevel(state, sink, record.Category) <= record.Severity;
   }

   // Must be called with the lock held, after any change to sinks, levels or the flight recorder
   int ComputeMinLevel(const LoggerState& state)
   {
      int minLevel = static_cast<int>(LogSeverity::Critical) + 1; // nothing is kept
      if (0 < state.RecorderSize)
      {
         minLevel = static_cast<int>(state.RecordTraceCategories.empty() ? LogSeverity::Debug : LogSeverity::Trace);
      }
      if (!state.Sinks.empty())
      {
         for (const auto& sink : state.Sinks)
         {
            minLevel = (std::min)(minLevel, static_cast<int>(sink->GetLevel().value_or(state.DefaultLevel)));
         }
         for (const auto& [category, level] : state.CategoryLevels)
         {
            minLevel = (std::min)(minLevel, static_cast<int>(level));
         }
      }
      return minLevel;
   }

   void WriteToSinks(LoggerState& state, LogRecord& record)
   {
      for (const auto& sink : state.Sinks)
      {
         if (SinkTakes(state, *sink, record))
         {
            try
            {
               sink->Write(record);
               record.WasWritten = true;
            }
            catch (...) // conformance: a failing sink must not stop logging or the caller
            {
            }
         }
      }
   }

   void Submit(std::shared_ptr<LogRecord> record)
   {
      if (tl_InLogger) return;
      auto& state = GetState();
      std::lock_guard<std::recursive_mutex> lock(state.Mutex);
      InLoggerGuard guard;

      record->Sequence = state.NextSequence++;

      // the most severe level logged, as seen by sinks that follow the default level
      auto level = CategoryLevel(state, record->Category).value_or(state.DefaultLevel);
      if (level <= record->Severity && state.MaxWritten < record->Severity)
      {
         state.MaxWritten = record->Severity;
      }

      WriteToSinks(state, *record);

      bool bKeep = 0 < state.RecorderSize && (LogSeverity::Debug <= record->Severity || RecordsTrace(state, record->Category));
      if (bKeep)
      {
         state.Recorder.push_back(std::move(record));
         while (state.RecorderSize < state.Recorder.size())
         {
            state.Recorder.pop_front();
         }
      }
   }

   // Writes the flight recorder's unwritten records for the failing operation on this thread,
   // under "context before the error". Must be called with the lock held.
   void WriteContextBeforeError(LoggerState& state, std::_tstring_view category)
   {
      Uint64 startSequence = 0;
      for (auto scope = tl_Scope; scope; scope = scope->Parent)
      {
         startSequence = scope->StartSequence; // the outermost scope's start
      }

      auto threadId = ::GetCurrentThreadId();
      std::vector<std::shared_ptr<LogRecord>> context;
      for (auto& record : state.Recorder)
      {
         if (!record->WasWritten && record->ThreadId == threadId && startSequence <= record->Sequence)
         {
            context.push_back(record);
         }
      }
      if (context.empty()) return;

      LogRecord header(LogSeverity::Info, std::_tstring(category), std::format(_T("Context before the error ({} {}):"), context.size(), context.size() == 1 ? _T("record") : _T("records")), nullptr, 0);
      header.IsContext = true;
      WriteToSinks(state, header);
      for (auto& record : context)
      {
         LogRecord copy(*record);
         copy.IsContext = true;
         WriteToSinks(state, copy);
         record->WasWritten = true; // written once only
      }
   }

   std::_tstring FromUtf8(const std::string& text)
   {
      if (text.empty()) return {};
      int n = ::MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
      UINT codePage = CP_UTF8;
      if (n == 0)
      {
         codePage = CP_ACP; // not UTF-8: read it with the ANSI code page
         n = ::MultiByteToWideChar(codePage, 0, text.data(), (int)text.size(), nullptr, 0);
      }
      std::wstring wide(n, L'\0');
      ::MultiByteToWideChar(codePage, 0, text.data(), (int)text.size(), wide.data(), n);
#if defined _UNICODE
      return wide;
#else
      int m = ::WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
      std::string ansi(m, '\0');
      ::WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), ansi.data(), m, nullptr, nullptr);
      return ansi;
#endif
   }

   std::_tstring TrimText(std::_tstring_view text)
   {
      auto begin = text.find_first_not_of(_T(" \t"));
      if (begin == std::_tstring_view::npos) return {};
      auto end = text.find_last_not_of(_T(" \t"));
      return std::_tstring(text.substr(begin, end - begin + 1));
   }

   std::optional<LogSeverity> ParseSeverity(std::_tstring_view text)
   {
      for (int i = static_cast<int>(LogSeverity::Trace); i <= static_cast<int>(LogSeverity::Critical); i++)
      {
         std::_tstring_view name(GetSeverityName(static_cast<LogSeverity>(i)));
         if (name.size() == text.size() && std::equal(name.begin(), name.end(), text.begin(), [](TCHAR a, TCHAR b) { return _totlower(a) == _totlower(b); }))
         {
            return static_cast<LogSeverity>(i);
         }
      }
      return std::nullopt;
   }
}

std::atomic<int> Logger::ms_MinLevel{ static_cast<int>(LogSeverity::Debug) };

LPCTSTR WBFL::System::GetSeverityName(LogSeverity severity) noexcept
{
   switch (severity)
   {
   case LogSeverity::Trace: return _T("Trace");
   case LogSeverity::Debug: return _T("Debug");
   case LogSeverity::Info: return _T("Info");
   case LogSeverity::Warning: return _T("Warning");
   case LogSeverity::Error: return _T("Error");
   case LogSeverity::Critical: return _T("Critical");
   }
   return _T("Unknown");
}

//
// LogRecord
//
LogRecord::LogRecord(LogSeverity severity, std::_tstring category, std::_tstring message, LPCTSTR file, Uint32 line) :
   Time(std::chrono::system_clock::now()), Severity(severity), Category(std::move(category)), File(file ? file : _T("")), Line(line),
   ThreadId(::GetCurrentThreadId()), Scope(tl_Scope), m_Message(std::move(message))
{
}

LogRecord::LogRecord(LogSeverity severity, std::_tstring category, Formatter formatter, LPCTSTR file, Uint32 line) :
   Time(std::chrono::system_clock::now()), Severity(severity), Category(std::move(category)), File(file ? file : _T("")), Line(line),
   ThreadId(::GetCurrentThreadId()), Scope(tl_Scope), m_Formatter(std::move(formatter))
{
}

const std::_tstring& LogRecord::GetMessage() const
{
   if (!m_Message.has_value())
   {
      try
      {
         m_Message = m_Formatter ? m_Formatter() : std::_tstring();
      }
      catch (const std::exception& e) // a bad argument for its format string
      {
         m_Message = _T("(the message couldn't be formatted: ") + FromUtf8(e.what()) + _T(")");
      }
   }
   return *m_Message;
}

std::vector<std::_tstring> LogRecord::GetScopes() const
{
   std::vector<std::_tstring> scopes;
   for (auto scope = Scope; scope; scope = scope->Parent)
   {
      scopes.push_back(scope->Description);
   }
   std::reverse(scopes.begin(), scopes.end());
   return scopes;
}

std::_tstring LogRecord::GetScopeText() const
{
   std::_tstring text;
   for (const auto& scope : GetScopes())
   {
      if (!text.empty()) text += _T(" > ");
      text += scope;
   }
   return text;
}

std::_tstring LogRecord::GetTimeText() const
{
   auto seconds = std::chrono::system_clock::to_time_t(Time);
   auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(Time.time_since_epoch()).count() % 1000;
   std::tm tm{};
   localtime_s(&tm, &seconds);
   return std::format(_T("{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03}"), tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, milliseconds);
}

//
// Logger
//
void Logger::LogText(std::_tstring_view category, Severity severity, LPCTSTR file, Uint32 line, std::_tstring message)
{
   if (!IsEnabled(severity) || tl_InLogger) return;
   Submit(std::make_shared<LogRecord>(severity, std::_tstring(category), std::move(message), file, line));
}

void Logger::LogFormatted(std::_tstring_view category, Severity severity, LPCTSTR file, Uint32 line, LogRecord::Formatter formatter)
{
   if (!IsEnabled(severity) || tl_InLogger) return;
   Submit(std::make_shared<LogRecord>(severity, std::_tstring(category), std::move(formatter), file, line));
}

void Logger::Exception(std::_tstring_view category, const std::exception& ex, Severity severity, LPCTSTR file, Uint32 line) noexcept
{
   if (tl_InLogger) return;
   try
   {
      LogExceptionInfo info;
      info.Type = FromUtf8(typeid(ex).name());

      std::_tstring message;
      std::exception_ptr cause;
      if (const auto* pXBase = dynamic_cast<const XBase*>(&ex))
      {
         info.Reason = pXBase->GetReason();
         info.File = pXBase->GetFile();
         info.Line = pXBase->GetLine();
         for (const auto& field : pXBase->GetContext())
         {
            info.Context.emplace_back(field.Name, field.Value);
         }
         message = pXBase->GetErrorMessage();
         cause = pXBase->GetCause();
      }
      else
      {
         message = FromUtf8(ex.what());
      }

      // the cause chain, nearest first
      for (int depth = 0; cause && depth < 20; depth++)
      {
         info.Causes.push_back(XBase::DescribeException(cause));
         std::exception_ptr next;
         try
         {
            std::rethrow_exception(cause);
         }
         catch (const XBase& inner)
         {
            next = inner.GetCause();
         }
         catch (...)
         {
         }
         cause = next;
      }

      auto record = std::make_shared<LogRecord>(severity, std::_tstring(category), std::move(message), file, line);
      record->Exception = std::move(info);

      auto& state = GetState();
      std::lock_guard<std::recursive_mutex> lock(state.Mutex);
      if (LogSeverity::Error <= severity)
      {
         InLoggerGuard guard;
         WriteContextBeforeError(state, category);
      }
      Submit(record); // the recursive lock is already held; Submit takes it again
   }
   catch (...) // conformance: logging an exception must not throw
   {
   }
}

void Logger::Exception(std::_tstring_view category, const std::exception_ptr& ex, Severity severity, LPCTSTR file, Uint32 line) noexcept
{
   try
   {
      std::rethrow_exception(ex);
   }
   catch (const std::exception& e)
   {
      Exception(category, e, severity, file, line);
   }
   catch (...)
   {
      try
      {
         auto record = std::make_shared<LogRecord>(severity, std::_tstring(category), XBase::DescribeException(ex), file, line);
         record->Exception = LogExceptionInfo{ _T("(not a std::exception)") };
         Submit(record);
      }
      catch (...) // conformance: logging an exception must not throw
      {
      }
   }
}

void Logger::AddSink(std::shared_ptr<LogSink> sink)
{
   PRECONDITION(sink != nullptr);
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.Sinks.push_back(std::move(sink));
   ms_MinLevel = ComputeMinLevel(state);
}

void Logger::RemoveSink(const std::shared_ptr<LogSink>& sink)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   std::erase(state.Sinks, sink);
   if (state.LegacySink == sink) state.LegacySink.reset();
   ms_MinLevel = ComputeMinLevel(state);
}

void Logger::RemoveAllSinks()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.Sinks.clear();
   state.LegacySink.reset();
   ms_MinLevel = ComputeMinLevel(state);
}

void Logger::Flush()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   for (const auto& sink : state.Sinks)
   {
      try
      {
         sink->Flush();
      }
      catch (...) // conformance: a failing sink must not stop the others
      {
      }
   }
}

void Logger::Verbosity(Severity level)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.DefaultLevel = level;
   ms_MinLevel = ComputeMinLevel(state);
}

Logger::Severity Logger::Verbosity()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   return state.DefaultLevel;
}

void Logger::SetCategoryLevel(std::_tstring_view category, Severity level)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.CategoryLevels.insert_or_assign(std::_tstring(category), level);
   ms_MinLevel = ComputeMinLevel(state);
}

void Logger::ClearCategoryLevel(std::_tstring_view category)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   auto found = state.CategoryLevels.find(category);
   if (found != state.CategoryLevels.end()) state.CategoryLevels.erase(found);
   ms_MinLevel = ComputeMinLevel(state);
}

std::optional<Logger::Severity> Logger::GetCategoryLevel(std::_tstring_view category)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   return CategoryLevel(state, category);
}

void Logger::Configure(std::_tstring_view settings)
{
   struct Entry
   {
      std::_tstring Category; // empty for the default level
      LogSeverity Level;
      bool bRecordTrace;
   };
   std::vector<Entry> entries;

   std::_tstring text(settings);
   std::replace(text.begin(), text.end(), _T(','), _T(';'));
   std::_tstringstream stream(text);
   std::_tstring item;
   while (std::getline(stream, item, _T(';')))
   {
      item = TrimText(item);
      if (item.empty()) continue;

      Entry entry{ _T(""), LogSeverity::Info, false };
      std::_tstring levelText = item;
      auto equals = item.find(_T('='));
      if (equals != std::_tstring::npos)
      {
         entry.Category = TrimText(std::_tstring_view(item).substr(0, equals));
         levelText = TrimText(std::_tstring_view(item).substr(equals + 1));
         if (!levelText.empty() && levelText.back() == _T('+'))
         {
            entry.bRecordTrace = true;
            levelText = TrimText(std::_tstring_view(levelText).substr(0, levelText.size() - 1));
         }
         if (entry.Category.empty()) throw std::invalid_argument("A logging setting has no category before '='");
      }

      auto level = ParseSeverity(levelText);
      if (!level.has_value()) throw std::invalid_argument("A logging setting names an unknown severity: " + ToUtf8(item));
      entry.Level = *level;
      entries.push_back(entry);
   }

   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   for (const auto& entry : entries)
   {
      if (entry.Category.empty())
      {
         state.DefaultLevel = entry.Level;
      }
      else
      {
         state.CategoryLevels.insert_or_assign(entry.Category, entry.Level);
         if (entry.bRecordTrace) state.RecordTraceCategories.insert(entry.Category);
      }
   }
   ms_MinLevel = ComputeMinLevel(state);
}

void Logger::ConfigureFromEnvironment()
{
   TCHAR buffer[1024];
   DWORD length = ::GetEnvironmentVariable(_T("WBFL_LOG"), buffer, _countof(buffer));
   if (length == 0 || _countof(buffer) <= length) return; // not set, or too long to be a setting

   try
   {
      Configure(std::_tstring_view(buffer, length));
   }
   catch (const std::invalid_argument& e)
   {
      WBFL_LOG(_T("WBFL.System"), Warning, _T("The WBFL_LOG environment variable was ignored: {}"), FromUtf8(e.what()));
   }
}

Logger::Severity Logger::MaxVerbosity()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   return state.MaxWritten;
}

void Logger::SetFlightRecorderSize(IndexType size)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.RecorderSize = size;
   while (state.RecorderSize < state.Recorder.size())
   {
      state.Recorder.pop_front();
   }
   ms_MinLevel = ComputeMinLevel(state);
}

IndexType Logger::GetFlightRecorderSize()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   return state.RecorderSize;
}

void Logger::SetRecordTrace(std::_tstring_view category, bool bRecord)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   if (bRecord)
   {
      state.RecordTraceCategories.insert(std::_tstring(category));
   }
   else
   {
      auto found = state.RecordTraceCategories.find(category);
      if (found != state.RecordTraceCategories.end()) state.RecordTraceCategories.erase(found);
   }
   ms_MinLevel = ComputeMinLevel(state);
}

std::vector<std::shared_ptr<const LogRecord>> Logger::GetFlightRecorderRecords()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   return std::vector<std::shared_ptr<const LogRecord>>(state.Recorder.begin(), state.Recorder.end());
}

void Logger::ReleaseMemory() noexcept
{
   try
   {
      auto& state = GetState();
      std::lock_guard<std::recursive_mutex> lock(state.Mutex);
      state.Recorder.clear();
      state.Recorder.shrink_to_fit();
      state.CategoryLevels.clear();
      state.RecordTraceCategories.clear();
      if (state.Sinks.empty())
      {
         state.Sinks.shrink_to_fit(); // the list keeps its storage after the last sink is removed
      }
   }
   catch (...) // conformance: shutdown cleanup; nothing to report to
   {
   }
}

void Logger::Reset()
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   state.Sinks.clear();
   state.LegacySink.reset();
   state.DefaultLevel = LogSeverity::Info;
   state.CategoryLevels.clear();
   state.RecordTraceCategories.clear();
   state.Recorder.clear();
   state.RecorderSize = DefaultFlightRecorderSize;
   state.MaxWritten = LogSeverity::Info;
   ms_MinLevel = ComputeMinLevel(state);
}

std::ostream* Logger::SetOutput(std::ostream* stream)
{
   auto& state = GetState();
   std::lock_guard<std::recursive_mutex> lock(state.Mutex);
   std::ostream* pOld = nullptr;
   if (state.LegacySink)
   {
      pOld = &state.LegacySink->GetStream();
      std::erase(state.Sinks, std::static_pointer_cast<LogSink>(state.LegacySink));
      state.LegacySink.reset();
   }
   if (stream != nullptr)
   {
      state.LegacySink = std::make_shared<StreamLogSink>(*stream, LogTextFormat::Legacy);
      state.Sinks.push_back(state.LegacySink);
   }
   ms_MinLevel = ComputeMinLevel(state);
   return pOld;
}

void Logger::Message(Severity severity, const std::wstring& message)
{
#if defined _UNICODE
   LogText(LegacyCategory, severity, nullptr, 0, message);
#else
   int n = ::WideCharToMultiByte(CP_ACP, 0, message.data(), (int)message.size(), nullptr, 0, nullptr, nullptr);
   std::string ansi(n, '\0');
   ::WideCharToMultiByte(CP_ACP, 0, message.data(), (int)message.size(), ansi.data(), n, nullptr, nullptr);
   LogText(LegacyCategory, severity, nullptr, 0, ansi);
#endif
}

void Logger::Message(Severity severity, const std::string& message)
{
   LogText(LegacyCategory, severity, nullptr, 0, FromUtf8(message));
}

//
// LogScope
//
LogScope::LogScope(std::_tstring description) :
   m_Previous(tl_Scope)
{
   auto node = std::make_shared<LogScopeNode>();
   node->Description = std::move(description);
   node->Parent = tl_Scope;
   node->StartSequence = GetState().NextSequence.load();
   tl_Scope = std::move(node);
}

LogScope::~LogScope()
{
   tl_Scope = m_Previous;
}

std::shared_ptr<const LogScopeNode> LogScope::GetCurrent()
{
   return tl_Scope;
}

//
// LogTimer
//
LogTimer::LogTimer(std::_tstring_view category, std::_tstring_view name, LPCTSTR file, Uint32 line) :
   m_Category(category), m_Name(name), m_File(file), m_Line(line), m_Start(std::chrono::steady_clock::now())
{
}

LogTimer::~LogTimer()
{
   try
   {
      if (Logger::IsEnabled(LogSeverity::Debug))
      {
         auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_Start).count();
         Logger::LogText(m_Category, LogSeverity::Debug, m_File, m_Line, std::format(_T("{} took {:.1f} ms"), m_Name, elapsed));
      }
   }
   catch (...) // conformance: a destructor must not throw
   {
   }
}
