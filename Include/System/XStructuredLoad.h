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
#include <System\Exception.h>
#include <type_traits>

/// Throws XStructuredLoad with the given reason. If pload is a WBFL::System::IStructuredLoad, the exception
/// records where in the file the loader was (the open units and the version) as context fields.
#undef THROW_LOAD
#define THROW_LOAD(code,pload) throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::Reason::code, _T(__FILE__), __LINE__, WBFL::System::XStructuredLoad::LocationOf(pload))

namespace WBFL
{
   namespace System
   {
      class IStructuredLoad;

      /// Reasons for XStructuredLoad
      enum class XStructuredLoadReason
      {
         InvalidFileFormat,       ///< The file isn't in the expected format
         EndOfFile,               ///< Unexpected end of file
         BadRead,                 ///< The data couldn't be read
         BadVersion,              ///< A unit's version isn't one the loader knows
         MemoryError,             ///< Memory allocation failed while loading
         CantInitializeTheParser, ///< The parser couldn't be started
         UserDefined,             ///< The loader has already told the user what went wrong
         Unspecified,             ///< The reason isn't known
         MissingProperty,         ///< A required property isn't in the file
         BadValue                 ///< A property's value can't be read or isn't allowed
      };

      /// Exception class for classes implementing the IStructuredLoad interface, and for loaders that use it.
      ///
      /// A file is input from outside: a load error is a rejected file, never a programming error.
      /// The exception carries where in the file the error was found as context fields:
      /// "units" (the open units, e.g. "Bridge > Span[2] > Girder"), "version" (the innermost unit's version),
      /// and, when known, "property", "text" (the text found), "line" and "column".
      class SYSCLASS XStructuredLoad : public XBaseT<XStructuredLoad, XStructuredLoadReason>
      {
      public:
         using Reason = XStructuredLoadReason;
         using XBaseT::XBaseT;

         XStructuredLoad() = default;
         XStructuredLoad(const XStructuredLoad&) = default;
         virtual ~XStructuredLoad() = default;
         XStructuredLoad& operator=(const XStructuredLoad&) = default;

         std::_tstring GetReasonText() const override;

         /// Adds a description of the loader's state to the context (a "detail" field)
         void SetExtendedMessage(LPCTSTR msg);

         /// Returns context fields that say where the loader is in the file. Never throws:
         /// returns as much as it can find out.
         static ContextFields GetLocation(const IStructuredLoad* pLoad) noexcept;

         /// Used by THROW_LOAD: the location for a WBFL::System::IStructuredLoad, nothing for any other loader
         /// (a COM loader, for example)
         template <class T>
         static ContextFields LocationOf(const T& pLoad) noexcept
         {
            if constexpr (std::is_convertible_v<const T&, const IStructuredLoad*>)
               return GetLocation(pLoad);
            else
               return ContextFields();
         }
      };
   };
};
