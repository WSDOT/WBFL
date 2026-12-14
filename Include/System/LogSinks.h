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

#include <System\Logger.h>
#include <filesystem>
#include <fstream>
#include <mutex>

/// \file LogSinks.h
/// The log sinks WBFL provides (\ref WBFL_Logging, "Sinks"). A host adds the ones it wants with Logger::AddSink.

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace System
   {
      /// Text formats for a record.
      enum class LogTextFormat
      {
         Full,   ///< "2026-12-14 09:30:00.123 [Info] [EAF.Broker] message (in: scope > scope)", then any exception details
         Legacy  ///< "[Info] [2026-12-14 09:30:00] message", the format of the earlier Logger
      };

      /// Formats a record as text: one line, followed by indented lines for an exception's context and causes.
      SYSFUNC std::_tstring FormatLogRecord(const LogRecord& record, LogTextFormat format = LogTextFormat::Full);

      /// Formats a record as one JSON object, UTF-8, with no line break.
      SYSFUNC std::string FormatLogRecordAsJson(const LogRecord& record);

      /// Converts text to UTF-8.
      SYSFUNC std::string ToUtf8(const std::_tstring& text);

      /// Writes records to a stream, UTF-8 encoded.
      class SYSCLASS StreamLogSink : public LogSink
      {
      public:
         StreamLogSink(std::ostream& stream, LogTextFormat format = LogTextFormat::Full);
         void Write(const LogRecord& record) override;
         void Flush() override;
         std::ostream& GetStream() noexcept { return m_Stream; }

      private:
         std::ostream& m_Stream;
         LogTextFormat m_Format;
      };

      /// Writes records to a text file, UTF-8, one line per record. The file is created, or added to.
      class SYSCLASS TextFileLogSink : public LogSink
      {
      public:
         /// Throws std::runtime_error if the file can't be opened.
         explicit TextFileLogSink(const std::filesystem::path& path, bool bAppend = false);
         void Write(const LogRecord& record) override;
         void Flush() override;
         const std::filesystem::path& GetPath() const noexcept { return m_Path; }

      private:
         std::filesystem::path m_Path;
         std::ofstream m_File;
      };

      /// Writes records to a JSON Lines file: one JSON object per line, UTF-8.
      class SYSCLASS JsonLinesFileLogSink : public LogSink
      {
      public:
         /// Throws std::runtime_error if the file can't be opened.
         explicit JsonLinesFileLogSink(const std::filesystem::path& path, bool bAppend = false);
         void Write(const LogRecord& record) override;
         void Flush() override;
         const std::filesystem::path& GetPath() const noexcept { return m_Path; }

      private:
         std::filesystem::path m_Path;
         std::ofstream m_File;
      };

      /// Writes records to the debugger's output window (OutputDebugString).
      class SYSCLASS DebugWindowLogSink : public LogSink
      {
      public:
         void Write(const LogRecord& record) override;
      };

      /// Keeps records in memory, so a unit test can check what was logged (\ref WBFL_Testing).
      class SYSCLASS CaptureLogSink : public LogSink
      {
      public:
         void Write(const LogRecord& record) override;

         /// Returns copies of the captured records, oldest first.
         std::vector<LogRecord> GetRecords() const;
         /// Returns true if a captured record has this severity, its category starts with category,
         /// and its message contains text. An empty category or text matches anything.
         bool Contains(LogSeverity severity, std::_tstring_view category, std::_tstring_view text) const;
         /// Returns the number of captured records.
         IndexType GetCount() const;
         void Clear();

      private:
         mutable std::mutex m_Mutex;
         std::vector<LogRecord> m_Records;
      };

      /// Passes records to a function, for hosts with their own logging (Python's logging module, an MCP server).
      class SYSCLASS CallbackLogSink : public LogSink
      {
      public:
         using Callback = std::function<void(const LogRecord&)>;
         explicit CallbackLogSink(Callback callback);
         void Write(const LogRecord& record) override;

      private:
         Callback m_Callback;
      };
   };
};

#pragma warning(pop)
