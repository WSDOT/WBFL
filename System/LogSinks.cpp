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
#include <System\LogSinks.h>
#include <sstream>
#include <stdexcept>

using namespace WBFL::System;

namespace
{
   void AppendJsonString(std::string& out, const std::string& utf8)
   {
      out += '"';
      for (unsigned char c : utf8)
      {
         switch (c)
         {
         case '"': out += "\\\""; break;
         case '\\': out += "\\\\"; break;
         case '\n': out += "\\n"; break;
         case '\r': out += "\\r"; break;
         case '\t': out += "\\t"; break;
         default:
            if (c < 0x20)
            {
               out += std::format("\\u{:04x}", static_cast<unsigned int>(c));
            }
            else
            {
               out += static_cast<char>(c);
            }
         }
      }
      out += '"';
   }

   void AppendJsonField(std::string& out, const char* name, const std::_tstring& value)
   {
      out += ",\"";
      out += name;
      out += "\":";
      AppendJsonString(out, ToUtf8(value));
   }

   std::ofstream OpenLogFile(const std::filesystem::path& path, bool bAppend)
   {
      std::ofstream file(path, std::ios::binary | (bAppend ? std::ios::app : std::ios::trunc));
      if (!file)
      {
         throw std::runtime_error("The log file couldn't be opened: " + ToUtf8(path.native()));
      }
      return file;
   }
}

std::string WBFL::System::ToUtf8(const std::_tstring& text)
{
   if (text.empty()) return {};
#if defined _UNICODE
   const std::wstring& wide = text;
#else
   int n = ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), nullptr, 0);
   std::wstring wide(n, L'\0');
   ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), wide.data(), n);
#endif
   int m = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
   std::string utf8(m, '\0');
   ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), utf8.data(), m, nullptr, nullptr);
   return utf8;
}

std::_tstring WBFL::System::FormatLogRecord(const LogRecord& record, LogTextFormat format)
{
   std::_tostringstream os;
   if (format == LogTextFormat::Legacy)
   {
      // the earlier Logger's format: no milliseconds, no category
      os << _T("[") << GetSeverityName(record.Severity) << _T("] [") << record.GetTimeText().substr(0, 19) << _T("] ") << record.GetMessage();
      return os.str();
   }

   os << record.GetTimeText() << _T(" [") << GetSeverityName(record.Severity) << _T("] [") << record.Category << _T("] ");
   if (record.IsContext) os << _T("| ");
   os << record.GetMessage();

   auto scopes = record.GetScopeText();
   if (!scopes.empty()) os << _T(" (in: ") << scopes << _T(")");

   if (record.Exception.has_value())
   {
      const auto& ex = *record.Exception;
      os << std::endl << _T("   exception: ") << ex.Type;
      if (ex.Reason.has_value()) os << _T(", reason ") << *ex.Reason;
      if (!ex.File.empty()) os << _T(", thrown at ") << ex.File << _T("(") << ex.Line << _T(")");
      for (const auto& [name, value] : ex.Context)
      {
         os << std::endl << _T("   context: ") << name << _T(" = ") << value;
      }
      for (const auto& cause : ex.Causes)
      {
         os << std::endl << _T("   caused by: ") << cause;
      }
   }
   return os.str();
}

std::string WBFL::System::FormatLogRecordAsJson(const LogRecord& record)
{
   std::string out("{\"time\":");
   AppendJsonString(out, ToUtf8(record.GetTimeText()));
   AppendJsonField(out, "severity", GetSeverityName(record.Severity));
   AppendJsonField(out, "category", record.Category);
   AppendJsonField(out, "message", record.GetMessage());
   out += std::format(",\"thread\":{},\"sequence\":{}", record.ThreadId, record.Sequence);
   if (!record.File.empty())
   {
      AppendJsonField(out, "file", record.File);
      out += std::format(",\"line\":{}", record.Line);
   }

   auto scopes = record.GetScopes();
   if (!scopes.empty())
   {
      out += ",\"scope\":[";
      for (IndexType i = 0; i < scopes.size(); i++)
      {
         if (0 < i) out += ',';
         AppendJsonString(out, ToUtf8(scopes[i]));
      }
      out += ']';
   }

   if (record.IsContext) out += ",\"context_before_error\":true";

   if (record.Exception.has_value())
   {
      const auto& ex = *record.Exception;
      out += ",\"exception\":{\"type\":";
      AppendJsonString(out, ToUtf8(ex.Type));
      if (ex.Reason.has_value()) out += std::format(",\"reason\":{}", *ex.Reason);
      if (!ex.File.empty())
      {
         AppendJsonField(out, "file", ex.File);
         out += std::format(",\"line\":{}", ex.Line);
      }
      if (!ex.Context.empty())
      {
         out += ",\"context\":{";
         bool bFirst = true;
         for (const auto& [name, value] : ex.Context)
         {
            if (!bFirst) out += ',';
            bFirst = false;
            AppendJsonString(out, ToUtf8(name));
            out += ':';
            AppendJsonString(out, ToUtf8(value));
         }
         out += '}';
      }
      if (!ex.Causes.empty())
      {
         out += ",\"causes\":[";
         for (IndexType i = 0; i < ex.Causes.size(); i++)
         {
            if (0 < i) out += ',';
            AppendJsonString(out, ToUtf8(ex.Causes[i]));
         }
         out += ']';
      }
      out += '}';
   }

   out += '}';
   return out;
}

//
// StreamLogSink
//
StreamLogSink::StreamLogSink(std::ostream& stream, LogTextFormat format) :
   m_Stream(stream), m_Format(format)
{
}

void StreamLogSink::Write(const LogRecord& record)
{
   m_Stream << ToUtf8(FormatLogRecord(record, m_Format)) << std::endl;
}

void StreamLogSink::Flush()
{
   m_Stream.flush();
}

//
// TextFileLogSink
//
TextFileLogSink::TextFileLogSink(const std::filesystem::path& path, bool bAppend) :
   m_Path(path), m_File(OpenLogFile(path, bAppend))
{
}

void TextFileLogSink::Write(const LogRecord& record)
{
   // \r\n so the file reads well in Notepad
   auto text = ToUtf8(FormatLogRecord(record));
   for (char c : text)
   {
      if (c == '\n') m_File << '\r';
      m_File << c;
   }
   m_File << "\r\n";
}

void TextFileLogSink::Flush()
{
   m_File.flush();
}

//
// JsonLinesFileLogSink
//
JsonLinesFileLogSink::JsonLinesFileLogSink(const std::filesystem::path& path, bool bAppend) :
   m_Path(path), m_File(OpenLogFile(path, bAppend))
{
}

void JsonLinesFileLogSink::Write(const LogRecord& record)
{
   m_File << FormatLogRecordAsJson(record) << '\n';
}

void JsonLinesFileLogSink::Flush()
{
   m_File.flush();
}

//
// DebugWindowLogSink
//
void DebugWindowLogSink::Write(const LogRecord& record)
{
   auto text = FormatLogRecord(record);
   text += _T("\n");
   ::OutputDebugString(text.c_str());
}

//
// CaptureLogSink
//
void CaptureLogSink::Write(const LogRecord& record)
{
   record.GetMessage(); // format now, so the copy holds the text
   std::lock_guard<std::mutex> lock(m_Mutex);
   m_Records.push_back(record);
}

std::vector<LogRecord> CaptureLogSink::GetRecords() const
{
   std::lock_guard<std::mutex> lock(m_Mutex);
   return m_Records;
}

bool CaptureLogSink::Contains(LogSeverity severity, std::_tstring_view category, std::_tstring_view text) const
{
   std::lock_guard<std::mutex> lock(m_Mutex);
   for (const auto& record : m_Records)
   {
      if (record.Severity != severity) continue;
      if (!category.empty() && std::_tstring_view(record.Category).substr(0, category.size()) != category) continue;
      if (!text.empty() && record.GetMessage().find(text) == std::_tstring::npos) continue;
      return true;
   }
   return false;
}

IndexType CaptureLogSink::GetCount() const
{
   std::lock_guard<std::mutex> lock(m_Mutex);
   return m_Records.size();
}

void CaptureLogSink::Clear()
{
   std::lock_guard<std::mutex> lock(m_Mutex);
   m_Records.clear();
}

//
// CallbackLogSink
//
CallbackLogSink::CallbackLogSink(Callback callback) :
   m_Callback(std::move(callback))
{
}

void CallbackLogSink::Write(const LogRecord& record)
{
   if (m_Callback) m_Callback(record);
}
