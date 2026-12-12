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
#include <System\Exception.h>
#include <mutex>

using namespace WBFL::System;

namespace
{
   std::mutex g_WhatMutex; // what() builds its text on first call; exceptions can be read from several threads through std::exception_ptr

   std::string ToUtf8(const std::_tstring& text)
   {
#if defined _UNICODE
      if (text.empty())
         return std::string();

      int length = ::WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr);
      if (length <= 0)
         return std::string(); // what() then returns its fixed text

      std::string result(length, '\0');
      ::WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), result.data(), length, nullptr, nullptr);
      return result;
#else
      // Narrow builds: convert from the ANSI code page through UTF-16
      int wlength = ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), nullptr, 0);
      std::wstring wide(wlength, L'\0');
      ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), wide.data(), wlength);
      int length = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
      std::string result(length, '\0');
      ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), result.data(), length, nullptr, nullptr);
      return result;
#endif
   }

   // Reads the what() text of a standard exception: UTF-8 if it is valid UTF-8, otherwise the ANSI code page
   std::_tstring FromStandardWhat(const char* what)
   {
      if (what == nullptr)
         return std::_tstring(_T("(no message)"));

      std::string narrow(what);
#if defined _UNICODE
      int length = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, narrow.data(), (int)narrow.size(), nullptr, 0);
      UINT codePage = CP_UTF8;
      DWORD flags = MB_ERR_INVALID_CHARS;
      if (length <= 0)
      {
         codePage = CP_ACP;
         flags = 0;
         length = ::MultiByteToWideChar(CP_ACP, 0, narrow.data(), (int)narrow.size(), nullptr, 0);
      }
      std::wstring result(length, L'\0');
      ::MultiByteToWideChar(codePage, flags, narrow.data(), (int)narrow.size(), result.data(), length);
      return result;
#else
      return narrow;
#endif
   }

   std::_tstring ShortTypeName(const std::type_info& ti)
   {
      // type_info::name() gives "class WBFL::System::XProgrammingError"; drop the "class " or "struct "
      std::string name(ti.name());
      for (const char* prefix : { "class ", "struct " })
      {
         if (name.starts_with(prefix))
         {
            name.erase(0, strlen(prefix));
            break;
         }
      }
      return std::_tstring(name.begin(), name.end()); // type names are ASCII
   }
}

XBase::XBase(const std::_tstring& file, Uint32 line) :
   m_File(file),
   m_Line(line)
{
}

std::_tstring XBase::GetErrorMessage() const
{
   const type_info& ti = typeid(*this);
   std::_tostringstream os;
   os << _T("A ") << ti.name() << _T(" error, number ") << GetReason()
      << _T(", has occurred in ") << GetFile() << _T(" at line ") << GetLine() << std::endl;

   for (const auto& field : m_Context)
   {
      os << _T("   ") << field.Name << _T(" = ") << field.Value << std::endl;
   }

   if (m_Cause)
   {
      os << _T("Caused by: ") << DescribeException(m_Cause) << std::endl;
   }

   return os.str();
}

const char* XBase::what() const noexcept
{
   try
   {
      std::lock_guard<std::mutex> lock(g_WhatMutex);
      if (m_What.empty())
      {
         m_What = ToUtf8(GetErrorMessage());
         if (m_What.empty())
            m_What = "WBFL exception";
      }
      return m_What.c_str();
   }
   catch (...) // conformance: what() must not throw; any failure gives the fixed text
   {
      return "WBFL exception (the message could not be built)";
   }
}

const std::_tstring& XBase::GetFile() const noexcept
{
   return m_File;
}

Uint32 XBase::GetLine() const noexcept
{
   return m_Line;
}

const ContextFields& XBase::GetContext() const noexcept
{
   return m_Context;
}

void XBase::AddContextField(ContextField field)
{
   m_Context.emplace_back(std::move(field));
   m_What.clear();
}

void XBase::SetContext(ContextFields context)
{
   m_Context = std::move(context);
   m_What.clear();
}

const std::_tstring* XBase::FindContextValue(const std::_tstring& name) const noexcept
{
   for (const auto& field : m_Context)
   {
      if (field.Name == name)
         return &field.Value;
   }
   return nullptr;
}

const std::exception_ptr& XBase::GetCause() const noexcept
{
   return m_Cause;
}

void XBase::SetCause(std::exception_ptr cause) noexcept
{
   m_Cause = std::move(cause);
   m_What.clear();
}

std::_tstring XBase::DescribeException(const std::exception_ptr& ex) noexcept
{
   try
   {
      if (!ex)
         return std::_tstring(_T("(no exception)"));

      std::rethrow_exception(ex);
   }
   catch (const XBase& e) // conformance: inspecting an exception_ptr; nothing escapes
   {
      try { return e.GetErrorMessage(); }
      catch (...) { return std::_tstring(_T("WBFL exception (the message could not be built)")); }
   }
   catch (const std::exception& e) // conformance: inspecting an exception_ptr
   {
      try { return ShortTypeName(typeid(e)) + _T(": ") + FromStandardWhat(e.what()); }
      catch (...) { return std::_tstring(_T("standard exception (the message could not be built)")); }
   }
   catch (...) // conformance: inspecting an exception_ptr
   {
   }

   try { return std::_tstring(_T("unknown exception")); }
   catch (...) { return std::_tstring(); }
}

std::_tstring XBase::BuildMessage(const std::_tstring& reasonText) const
{
   std::_tostringstream os;
   os << ShortTypeName(typeid(*this)) << _T(": ") << reasonText;

   for (const auto& field : m_Context)
   {
      os << std::endl << _T("   ") << field.Name << _T(" = ") << field.Value;
   }

   os << std::endl << _T("   at ") << m_File << _T("(") << m_Line << _T(")");

   if (m_Cause)
   {
      os << std::endl << _T("Caused by: ") << DescribeException(m_Cause);
   }

   return os.str();
}
