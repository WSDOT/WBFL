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

#include <System\SysExportMacros.h> // not SysExp.h: WbflAll.h reaches this header (see SysExportMacros.h)
#include <WBFLTypes.h>
#include <string>
#include <tchar.h>
#include <System\Exception.h>

namespace WBFL
{
   namespace System
   {
      /// The kinds of programming error (XProgrammingError::Reason).
      /// Each typed precondition macro throws one kind; a Python caller gets the matching Python exception.
      enum class XProgrammingErrorReason
      {
         General,         ///< PRECONDITION(cond): a contract that has no more specific kind (Python ProgrammingError)
         IndexOutOfRange, ///< PRECONDITION_INDEX(i, count) (Python IndexError)
         OutOfRange,      ///< PRECONDITION_RANGE(v, lo, hi) (Python ValueError)
         NullArgument,    ///< PRECONDITION_NOT_NULL(p) (Python ValueError)
         NotFound         ///< PRECONDITION_FOUND(found, key): a Get...() lookup of an item that must exist (Python KeyError)
      };

      /// Thrown when a caller breaks an API contract (a failed PRECONDITION).
      ///
      /// The reason is the kind of contract that failed. The exception keeps the failed condition's text,
      /// a description of the values involved ("7 < 5"), the function name, and context fields
      /// (for example "index" and "count" for PRECONDITION_INDEX).
      class SYSCLASS XProgrammingError : public XBaseT<XProgrammingError, XProgrammingErrorReason>
      {
      public:
         using Reason = XProgrammingErrorReason;

         XProgrammingError() = default;

         /// @param kind the kind of contract that failed
         /// @param condition the text of the condition that failed
         /// @param values the values involved, e.g. "7 < 5" (may be empty)
         /// @param function the name of the function whose contract failed
         XProgrammingError(Reason kind, const std::_tstring& condition, const std::_tstring& values, const std::_tstring& function,
            const std::_tstring& file, Uint32 line, ContextFields context = {});

         XProgrammingError(const XProgrammingError&) = default;
         XProgrammingError& operator=(const XProgrammingError&) = default;
         virtual ~XProgrammingError() = default;

         /// The text of the condition that failed
         const std::_tstring& GetCondition() const noexcept;

         /// The values involved, e.g. "7 < 5" (empty if none were captured)
         const std::_tstring& GetValues() const noexcept;

         /// The name of the function whose contract failed
         const std::_tstring& GetFunction() const noexcept;

         std::_tstring GetReasonText() const override;

      private:
#pragma warning(push)
#pragma warning(disable:4251)
         std::_tstring m_Condition;
         std::_tstring m_Values;
         std::_tstring m_Function;
#pragma warning(pop)
      };
   };
};
