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

#pragma once

#include <System\SysExp.h>
#include <atomic>
#include <chrono>
#include <exception>
#include <format>
#include <functional>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

/// \file Logger.h
/// The WBFL logging facade: Logger, its records and sinks, and the WBFL_LOG macros.
/// The standard is in the developer documentation (\ref WBFL_Logging).

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace System
   {
      /// Severity of a log record, from the most detailed to the most severe.
      enum class LogSeverity
      {
         Trace,    ///< High-volume detail (iterations, per-load-case analysis). Off unless its category asks for it; the flight recorder keeps it only if asked
         Debug,    ///< Detail that helps a developer follow what happened; kept in the flight recorder
         Info,     ///< Things worth knowing in a normal session
         Warning,  ///< Something was refused or rolled back
         Error,    ///< A request failed, or a precondition failed
         Critical  ///< The program can't go on safely, or an unknown exception reached a boundary
      };

      /// Returns the name of a severity ("Trace", "Debug", ...).
      SYSFUNC LPCTSTR GetSeverityName(LogSeverity severity) noexcept;

      /// One level of the scope stack (WBFL_LOG_SCOPE): a description and the scope it's inside.
      struct LogScopeNode
      {
         std::_tstring Description;
         std::shared_ptr<const LogScopeNode> Parent;
         Uint64 StartSequence = 0; ///< sequence number of the first record logged inside the scope
      };

      /// What a record says about an exception (Logger::Exception).
      struct LogExceptionInfo
      {
         std::_tstring Type;            ///< the exception's type name
         std::optional<Int32> Reason;  ///< the reason code, for WBFL exceptions
         std::_tstring File;            ///< where a WBFL exception was thrown
         Uint32 Line = 0;
         std::vector<std::pair<std::_tstring, std::_tstring>> Context; ///< a WBFL exception's context fields
         std::vector<std::_tstring> Causes; ///< the messages of the cause chain, nearest cause first
      };

      /// A log record. Sinks receive records; the flight recorder keeps them.
      ///
      /// A record's message can be formatted lazily: the text is built the first time GetMessage() is called,
      /// so a record that's only kept by the flight recorder costs little unless it's written out.
      class SYSCLASS LogRecord
      {
      public:
         using Formatter = std::function<std::_tstring()>;

         LogRecord(LogSeverity severity, std::_tstring category, std::_tstring message, LPCTSTR file, Uint32 line);
         LogRecord(LogSeverity severity, std::_tstring category, Formatter formatter, LPCTSTR file, Uint32 line);

         std::chrono::system_clock::time_point Time;
         LogSeverity Severity;
         std::_tstring Category;
         std::_tstring File;
         Uint32 Line = 0;
         unsigned long ThreadId = 0;
         Uint64 Sequence = 0;
         std::shared_ptr<const LogScopeNode> Scope; ///< the innermost scope when the record was logged, or nullptr
         std::optional<LogExceptionInfo> Exception;
         bool IsContext = false; ///< true for flight-recorder records written out as "context before the error"
         bool WasWritten = false; ///< true once a sink has received the record

         /// Returns the message, formatting it the first time it's needed.
         const std::_tstring& GetMessage() const;

         /// Returns the scope descriptions, outermost first.
         std::vector<std::_tstring> GetScopes() const;

         /// Returns the scopes as one line ("Edit Girder > Flexure design (segment 3)"), or an empty string.
         std::_tstring GetScopeText() const;

         /// Returns the local time as "yyyy-mm-dd hh:mm:ss.mmm".
         std::_tstring GetTimeText() const;

      private:
         mutable std::optional<std::_tstring> m_Message;
         Formatter m_Formatter;
      };

      /// A destination for log records. The host decides which sinks are on (\ref WBFL_Logging, "Sinks").
      ///
      /// A sink receives a record when the record's severity is at least the record's category level, if the
      /// category has one (Logger::SetCategoryLevel), or else the sink's level. A sink with no level of its own
      /// follows the Logger's default level (Logger::Verbosity). Flight-recorder context records are written
      /// whatever the level. Sinks are called with the Logger's lock held, so Write needn't lock.
      class SYSCLASS LogSink
      {
      public:
         virtual ~LogSink() = default;

         /// Gives the sink a level of its own.
         void SetLevel(LogSeverity level) noexcept { m_Level = level; }
         /// Makes the sink follow the Logger's default level again.
         void ClearLevel() noexcept { m_Level.reset(); }
         const std::optional<LogSeverity>& GetLevel() const noexcept { return m_Level; }

         /// Limits the sink to one category and its sub-categories ("PGS.Designer" takes "PGS.Designer.Flexure").
         /// An empty filter takes every category.
         void SetCategoryFilter(std::_tstring category) { m_CategoryFilter = std::move(category); }
         const std::_tstring& GetCategoryFilter() const noexcept { return m_CategoryFilter; }

         /// Writes one record.
         virtual void Write(const LogRecord& record) = 0;

         /// Writes out anything buffered.
         virtual void Flush() {}

      private:
         std::optional<LogSeverity> m_Level;
         std::_tstring m_CategoryFilter;
      };

      /// The WBFL logging facade (\ref WBFL_Logging). All members are static and thread-safe.
      ///
      /// Libraries log at Debug and Trace only and report failures by throwing; hosts configure the sinks.
      /// Log through the macros (WBFL_LOG, WBFL_LOG_SCOPE, WBFL_LOG_TIMED), which test the level before
      /// anything is formatted. Boundaries log exceptions with Logger::Exception.
      class SYSCLASS Logger
      {
      public:
         using Severity = LogSeverity;

         // --- Logging ---

         /// Returns true if a record of this severity could be kept by a sink or the flight recorder.
         /// A quick test for the macros; logging does the exact test, by category.
         static bool IsEnabled(Severity severity) noexcept
         {
            return static_cast<int>(severity) >= ms_MinLevel.load(std::memory_order_relaxed);
         }

         /// How Log keeps an argument until the message is formatted: text that points into other storage
         /// (character pointers, string views) is copied, because the message may be formatted after the
         /// caller's temporaries are gone. Other arguments are kept by value.
         template <class T>
         static auto CaptureLogArgument(T&& value)
         {
            using Plain = std::decay_t<T>;
            if constexpr (std::is_same_v<Plain, const TCHAR*> || std::is_same_v<Plain, TCHAR*>)
            {
               return value == nullptr ? std::_tstring(_T("(null)")) : std::_tstring(value);
            }
            else if constexpr (std::is_same_v<Plain, std::_tstring_view>)
            {
               return std::_tstring(value);
            }
            else
            {
               return Plain(std::forward<T>(value));
            }
         }

         /// Logs a record whose message is formatted (std::format) only if a sink or the flight recorder keeps it.
         /// Use WBFL_LOG rather than calling this directly.
         template <class... Args>
         static void Log(std::_tstring_view category, Severity severity, LPCTSTR file, Uint32 line, std::_tformat_string<Args...> format, Args&&... args)
         {
            if (!IsEnabled(severity)) return;
            if constexpr (sizeof...(Args) == 0)
            {
               LogText(category, severity, file, line, std::_tstring(format.get()));
            }
            else
            {
               LogFormatted(category, severity, file, line,
                  [fmt = format.get(), ... values = CaptureLogArgument(std::forward<Args>(args))]() -> std::_tstring
                  {
                     return std::vformat(fmt, std::make_tformat_args(values...));
                  });
            }
         }

         /// Logs a record with an already formatted message.
         static void LogText(std::_tstring_view category, Severity severity, LPCTSTR file, Uint32 line, std::_tstring message);

         /// Logs a record whose message is built by the formatter only if it's needed.
         static void LogFormatted(std::_tstring_view category, Severity severity, LPCTSTR file, Uint32 line, LogRecord::Formatter formatter);

         /// For boundaries: logs an exception once, with its type, reason, context and cause chain.
         /// At Error and Critical, the flight recorder's unwritten records for the failing operation are written
         /// first, under "context before the error". Never throws.
         static void Exception(std::_tstring_view category, const std::exception& ex, Severity severity = Severity::Error, LPCTSTR file = nullptr, Uint32 line = 0) noexcept;

         /// Logs any exception, including one that isn't a std::exception. Never throws.
         static void Exception(std::_tstring_view category, const std::exception_ptr& ex, Severity severity = Severity::Error, LPCTSTR file = nullptr, Uint32 line = 0) noexcept;

         // --- Sinks ---

         static void AddSink(std::shared_ptr<LogSink> sink);
         static void RemoveSink(const std::shared_ptr<LogSink>& sink);
         static void RemoveAllSinks();
         /// Flushes every sink.
         static void Flush();

         // --- Levels ---

         /// Sets the default level, used by sinks with no level of their own (Info at start-up).
         static void Verbosity(Severity level);
         static Severity Verbosity();

         /// Gives a category, and its sub-categories, a level of its own ("PGS.Designer" also covers "PGS.Designer.Flexure").
         static void SetCategoryLevel(std::_tstring_view category, Severity level);
         static void ClearCategoryLevel(std::_tstring_view category);
         /// Returns the category's level, its own or its nearest parent's, if one is set.
         static std::optional<Severity> GetCategoryLevel(std::_tstring_view category);

         /// Applies settings such as "Debug;PGS.Designer=Trace;WBFL.Math=Trace+": a bare severity sets the default level,
         /// "category=severity" a category level, and a trailing + keeps that category's Trace records in the flight recorder.
         /// Entries are separated by ';' or ','. Throws std::invalid_argument for an entry it can't read, before applying any.
         static void Configure(std::_tstring_view settings);
         /// Applies the WBFL_LOG environment variable, if it's set. Settings that can't be read are logged as a Warning.
         static void ConfigureFromEnvironment();

         /// Returns the most severe level written to a sink so far (Info at start-up).
         static Severity MaxVerbosity();

         // --- Flight recorder ---

         /// Sets how many records the flight recorder keeps (2,000 at start-up; 0 turns it off).
         static void SetFlightRecorderSize(IndexType size);
         static IndexType GetFlightRecorderSize();
         /// Keeps, or stops keeping, a category's Trace records in the flight recorder.
         static void SetRecordTrace(std::_tstring_view category, bool bRecord);
         /// Returns the records the flight recorder holds, oldest first.
         static std::vector<std::shared_ptr<const LogRecord>> GetFlightRecorderRecords();

         /// Restores the start-up state: no sinks or category levels, default level Info, and an empty
         /// flight recorder of 2,000 records. For tests and hosts that reconfigure.
         static void Reset();

         /// Frees the flight recorder's records and the category settings, keeping the sinks (and the sink list's storage, if there are none).
         /// For shutdown: the leak report calls it so that the recorder isn't reported as leaked.
         /// Logging afterwards still works and starts the recorder again.
         static void ReleaseMemory() noexcept;

         // --- The earlier interface ---
         // These log in the "General" category. New code uses WBFL_LOG with a category of its own.

         /// Sends records to a stream in the earlier one-line format ("[Info] [2026-12-14 09:30:00] message"),
         /// replacing the stream set before, which is returned. nullptr stops it. The stream follows the default level.
         static std::ostream* SetOutput(std::ostream* stream);

         static void Message(Severity severity, const std::wstring& message);
         static void Info(const std::wstring& message) { Message(Severity::Info, message); }
         static void Debug(const std::wstring& message) { Message(Severity::Debug, message); }
         static void Warning(const std::wstring& message) { Message(Severity::Warning, message); }
         static void Error(const std::wstring& message) { Message(Severity::Error, message); }

         /// The std::string overloads read the text as UTF-8 (what() is UTF-8 for WBFL exceptions).
         static void Message(Severity severity, const std::string& message);
         static void Info(const std::string& message) { Message(Severity::Info, message); }
         static void Debug(const std::string& message) { Message(Severity::Debug, message); }
         static void Warning(const std::string& message) { Message(Severity::Warning, message); }
         static void Error(const std::string& message) { Message(Severity::Error, message); }

      private:
         static std::atomic<int> ms_MinLevel;
      };

      /// Adds a scope to every record logged inside it on this thread (WBFL_LOG_SCOPE).
      class SYSCLASS LogScope
      {
      public:
         explicit LogScope(std::_tstring description);

         template <class... Args>
         LogScope(std::_tstring_view name, std::_tformat_string<Args...> format, Args&&... args) :
            LogScope(std::_tstring(name) + _T(" (") + std::vformat(format.get(), std::make_tformat_args(args...)) + _T(")"))
         {
         }

         ~LogScope();

         LogScope(const LogScope&) = delete;
         LogScope& operator=(const LogScope&) = delete;

         /// Returns the innermost scope on this thread, or nullptr.
         static std::shared_ptr<const LogScopeNode> GetCurrent();

      private:
         std::shared_ptr<const LogScopeNode> m_Previous;
      };

      /// Logs, at Debug, how long a block took (WBFL_LOG_TIMED).
      class SYSCLASS LogTimer
      {
      public:
         LogTimer(std::_tstring_view category, std::_tstring_view name, LPCTSTR file, Uint32 line);
         ~LogTimer();

         LogTimer(const LogTimer&) = delete;
         LogTimer& operator=(const LogTimer&) = delete;

      private:
         std::_tstring m_Category;
         std::_tstring m_Name;
         LPCTSTR m_File;
         Uint32 m_Line;
         std::chrono::steady_clock::time_point m_Start;
      };
   };
};

#pragma warning(pop)

#define WBFL_LOG_CONCAT_INNER(a, b) a##b
#define WBFL_LOG_CONCAT(a, b) WBFL_LOG_CONCAT_INNER(a, b)

/// Logs a record: WBFL_LOG(_T("WBFL.Math"), Trace, _T("bracket complete, n = {}"), n).
/// severity is a LogSeverity name (Trace, Debug, Info, Warning, Error, Critical). The message is a
/// std::format string, formatted only if a sink or the flight recorder keeps the record.
#define WBFL_LOG(category, severity, ...) \
   do { \
      if (::WBFL::System::Logger::IsEnabled(::WBFL::System::LogSeverity::severity)) \
         ::WBFL::System::Logger::Log(category, ::WBFL::System::LogSeverity::severity, _T(__FILE__), __LINE__, __VA_ARGS__); \
   } while (0)

/// Adds a scope to every record logged until the end of the enclosing block:
/// WBFL_LOG_SCOPE(_T("Flexure design")) or WBFL_LOG_SCOPE(_T("Flexure design"), _T("segment {}"), segmentIdx).
#define WBFL_LOG_SCOPE(...) ::WBFL::System::LogScope WBFL_LOG_CONCAT(wbflLogScope_, __LINE__)(__VA_ARGS__)

/// Logs, at Debug, how long the rest of the enclosing block took: WBFL_LOG_TIMED(_T("PGS.Designer"), _T("DesignForFlexure")).
#define WBFL_LOG_TIMED(category, name) ::WBFL::System::LogTimer WBFL_LOG_CONCAT(wbflLogTimer_, __LINE__)(category, name, _T(__FILE__), __LINE__)
