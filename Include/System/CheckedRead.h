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
#include <System\IStructuredLoad.h>
#include <System\XStructuredLoad.h>
#include <System\Checks.h>
#include <algorithm>
#include <initializer_list>
#include <optional>
#include <source_location>
#include <string>
#include <type_traits>

/// Checked reads for file loaders.
///
/// A file is input from outside: a property that is missing, or a value that is out of range, must be a
/// load error with its location (XStructuredLoad), never an unset value or an unchecked index, size or cast.
/// These functions wrap IStructuredLoad's reads so the right thing is also the short thing:
///
///     Read(pLoad, _T("Fc"), &m_Fc);                                   // required
///     auto nSpans = ReadCount(pLoad, _T("SpanCount"), MaxSpans);       // checked before anything is allocated
///     auto type = ReadEnum(pLoad, _T("Type"), Type::First, Type::Last);
///     if (auto value = ReadOptional<Float64>(pLoad, _T("Added"))) ...  // added in a later version
///
/// Each throws XStructuredLoad with the reason MissingProperty or BadValue and context fields that say where:
/// the open units, the property, the text found, and what was expected. The file and line are the loader's.
/// See devdocs "Error Handling.md", "Loading files".
namespace WBFL
{
   namespace System
   {
      /// Throws XStructuredLoad for a checked read. property names the property; text is the text found
      /// (nullptr if none) and expected says what was wanted (nullptr if not needed).
      [[noreturn]] SYSFUNC void ThrowLoadError(XStructuredLoadReason reason, const IStructuredLoad* pLoad, LPCTSTR property,
         const std::_tstring* text, LPCTSTR expected, const std::source_location& where);

      /// Reads a required property. Throws XStructuredLoad (MissingProperty) if it isn't the next item,
      /// or (BadValue) if its text isn't a value of type T.
      template <class T>
      void Read(IStructuredLoad* pLoad, LPCTSTR name, T* pValue, const std::source_location& where = std::source_location::current())
      {
         PRECONDITION_NOT_NULL(pLoad);
         PRECONDITION_NOT_NULL(pValue);
         if (!pLoad->Property(name, pValue))
            ThrowLoadError(XStructuredLoadReason::MissingProperty, pLoad, name, nullptr, nullptr, where);
      }

      /// Reads a required property and returns it. Throws as Read(pLoad, name, pValue) does.
      template <class T>
      [[nodiscard]] T Read(IStructuredLoad* pLoad, LPCTSTR name, const std::source_location& where = std::source_location::current())
      {
         T value{};
         Read(pLoad, name, &value, where);
         return value;
      }

      /// Reads a property that may be absent, such as one added in a later version of the format.
      /// Returns std::nullopt if it isn't the next item. Throws XStructuredLoad (BadValue) if it is there
      /// but its text isn't a value of type T.
      template <class T>
      [[nodiscard]] std::optional<T> ReadOptional(IStructuredLoad* pLoad, LPCTSTR name)
      {
         PRECONDITION_NOT_NULL(pLoad);
         T value{};
         if (pLoad->Property(name, &value))
            return value;
         return std::nullopt;
      }

      /// Reads a required enumerator saved as its integer value, and checks it is one of allowed.
      /// Throws XStructuredLoad (MissingProperty, BadValue).
      template <class E>
      [[nodiscard]] E ReadEnum(IStructuredLoad* pLoad, LPCTSTR name, std::initializer_list<E> allowed,
         const std::source_location& where = std::source_location::current())
      {
         static_assert(std::is_enum_v<E>, "ReadEnum reads enumerations");
         Int64 value = Read<Int64>(pLoad, name, where);
         auto found = std::find_if(allowed.begin(), allowed.end(),
            [value](E e) { return static_cast<Int64>(static_cast<std::underlying_type_t<E>>(e)) == value; });
         if (found == allowed.end())
         {
            std::_tstring text = std::to_tstring(value);
            ThrowLoadError(XStructuredLoadReason::BadValue, pLoad, name, &text, _T("one of the allowed values"), where);
         } // coverage: not reached: every path above returns or throws
         return *found;
      }

      /// Reads a required enumerator saved as its integer value, and checks it is in [first, last]
      /// (for enumerations whose values are consecutive). Throws XStructuredLoad (MissingProperty, BadValue).
      template <class E>
      [[nodiscard]] E ReadEnum(IStructuredLoad* pLoad, LPCTSTR name, E first, E last,
         const std::source_location& where = std::source_location::current())
      {
         static_assert(std::is_enum_v<E>, "ReadEnum reads enumerations");
         using U = std::underlying_type_t<E>;
         Int64 value = Read<Int64>(pLoad, name, where);
         if (value < static_cast<Int64>(static_cast<U>(first)) || static_cast<Int64>(static_cast<U>(last)) < value)
         {
            std::_tstring text = std::to_tstring(value);
            std::_tstring expected = _T("a value from ") + std::to_tstring(static_cast<Int64>(static_cast<U>(first))) + _T(" to ") + std::to_tstring(static_cast<Int64>(static_cast<U>(last)));
            ThrowLoadError(XStructuredLoadReason::BadValue, pLoad, name, &text, expected.c_str(), where);
         } // coverage: not reached: every path above returns or throws
         return static_cast<E>(static_cast<U>(value));
      }

      /// Reads a required count and checks 0 <= count <= max, before anything is sized by it.
      /// Throws XStructuredLoad (MissingProperty, BadValue).
      [[nodiscard]] SYSFUNC IndexType ReadCount(IStructuredLoad* pLoad, LPCTSTR name, IndexType max,
         const std::source_location& where = std::source_location::current());

      /// The largest count that loaders of projects accept (see ReadCount). Projects have far fewer of anything. It is only there to
      /// refuse a damaged file before the memory of the computer is used up: -1 girders, for example, is a very large number of girders.
      constexpr IndexType MaxCount = 10000;

      /// Reads a required index and checks 0 <= index < count, the size of what it indexes.
      /// Throws XStructuredLoad (MissingProperty, BadValue).
      [[nodiscard]] SYSFUNC IndexType ReadIndex(IStructuredLoad* pLoad, LPCTSTR name, IndexType count,
         const std::source_location& where = std::source_location::current());

      /// Begins a required unit and returns its version. Throws XStructuredLoad (MissingProperty) if the
      /// unit isn't the next item.
      SYSFUNC Float64 BeginRequiredUnit(IStructuredLoad* pLoad, LPCTSTR name,
         const std::source_location& where = std::source_location::current());

      /// Returns pItem, something that the file refers to by name (a library entry, for example).
      /// Throws XStructuredLoad (BadValue, with the name) if it wasn't found (nullptr).
      template <class T>
      T* RequireFound(T* pItem, LPCTSTR name, const std::source_location& where = std::source_location::current())
      {
         if (pItem == nullptr)
         {
            const std::string file(where.file_name());
            XStructuredLoad e(XStructuredLoadReason::BadValue, std::_tstring(file.begin(), file.end()).c_str(), where.line());
            e.AddContext(_T("not found"), name);
            throw e;
         }
         return pItem;
      }
   };
};
