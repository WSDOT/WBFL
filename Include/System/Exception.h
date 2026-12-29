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
#include <exception>
#include <format>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// THROW and THROW_EX are for exception classes whose Reason is a plain enum.
// Classes built on XBaseT throw with their library's THROW_<LIB> macro (see WBFL_THROW below).
#undef THROW
#define THROW(ex,code)          {throw ex(ex::code, _T(__FILE__), __LINE__ );}

#undef THROW_EX
#define THROW_EX(ex,code,extra) {throw ex(ex::code,extra,_T(__FILE__),__LINE__);}

/// Throws an exception class built on XBaseT, recording the file and line.
/// The optional last argument is a list of context fields, e.g.
/// WBFL_THROW(WBFL::FEA2D::XFEA2D, MissingJoint, {{_T("member"), memberID}, {_T("joint"), jointID}});
/// Libraries define their own THROW_<LIB>(reason, ...) in terms of this macro:
/// #define THROW_FEA2D(reason, ...) WBFL_THROW(WBFL::FEA2D::XFEA2D, reason, __VA_ARGS__)
#if defined(_MSVC_TRADITIONAL) && _MSVC_TRADITIONAL
// the traditional MSVC preprocessor drops the comma before an empty __VA_ARGS__
#define WBFL_THROW(ex, reason, ...) throw ex(ex::Reason::reason, _T(__FILE__), __LINE__, __VA_ARGS__)
#else
#define WBFL_THROW(ex, reason, ...) throw ex(ex::Reason::reason, _T(__FILE__), __LINE__ __VA_OPT__(,) __VA_ARGS__)
#endif

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes are private
#pragma warning(disable:4275) // std::exception is not exported from this DLL; it's part of the C++ run time

namespace WBFL
{
   namespace System
   {
      /// Formats a value as text for a context field or a failed check's description.
      /// Numbers use the shortest text that reads back as the same value, enumerations their underlying value,
      /// pointers their address. A value that can't be written to a stream gives "{?}".
      template <class T>
      std::_tstring ToContextString(const T& value)
      {
         using U = std::remove_cvref_t<T>;
         if constexpr (std::is_same_v<U, bool>)
         {
            return value ? _T("true") : _T("false");
         }
         else if constexpr (std::is_same_v<U, std::nullptr_t>)
         {
            return _T("nullptr");
         }
         else if constexpr (std::is_enum_v<U>)
         {
            return std::format(_T("{}"), static_cast<std::underlying_type_t<U>>(value));
         }
         else if constexpr (std::is_same_v<U, TCHAR>)
         {
            return std::_tstring(1, value);
         }
         else if constexpr (std::is_arithmetic_v<U>)
         {
            return std::format(_T("{}"), value);
         }
         else if constexpr (std::is_same_v<std::decay_t<U>, const TCHAR*> || std::is_same_v<std::decay_t<U>, TCHAR*>)
         {
            return value == nullptr ? std::_tstring(_T("nullptr")) : std::_tstring(value);
         }
         else if constexpr (std::is_pointer_v<U> || std::is_member_pointer_v<U>)
         {
            if constexpr (std::is_pointer_v<U>)
               return value == nullptr ? std::_tstring(_T("nullptr")) : std::format(_T("{}"), static_cast<const void*>(value));
            else
               return value == nullptr ? std::_tstring(_T("nullptr")) : std::_tstring(_T("(member pointer)"));
         }
         else if constexpr (requires(const U & v) { { v.GetString() } -> std::convertible_to<const TCHAR*>; })
         {
            return std::_tstring(value.GetString()); // CString: streaming it would write its address
         }
         else if constexpr (requires(std::_tostream & os, const U & v) { os << v; })
         {
            std::_tostringstream os;
            os << value;
            return os.str();
         }
         else
         {
            return _T("{?}");
         }
      }

      /// A name and value that an exception carries for the log (an ID, a location, the value that was wrong...).
      /// The value is formatted as text when the field is made.
      struct ContextField
      {
         std::_tstring Name;
         std::_tstring Value;

         ContextField() = default;

         template <class T>
         ContextField(std::_tstring name, const T& value) :
            Name(std::move(name)), Value(ToContextString(value))
         {
         }
      };

      using ContextFields = std::vector<ContextField>;

      /// Base class for all WBFL exceptions.
      ///
      /// XBase derives from std::exception, so one catch of std::exception at a boundary covers WBFL and
      /// standard-library exceptions. Because of that, catch WBFL exceptions before std::exception.
      ///
      /// A WBFL exception carries structured data (a reason, context fields and, when it translates another
      /// exception, its cause). Its message text is for developers and the log, never for users: the
      /// application writes what users read. See devdocs "Error Handling".
      ///
      /// New exception classes are built on XBaseT, which supplies GetReason, GetReasonCode and the message.
      class SYSCLASS XBase : public std::exception
      {
      public:
         XBase() noexcept;
         explicit XBase(const std::_tstring& file, Uint32 line);
         XBase(const XBase&) = default;
         virtual ~XBase() = default;

         XBase& operator=(const XBase&) = default;

         /// Returns the reason code for the exception as an integer.
         /// Classes built on XBaseT also have a typed GetReasonCode().
         virtual Int32 GetReason() const noexcept = 0;

         /// Returns the error message, for developers and the log (never shown to users).
         ///
         /// The default implementation for classes not yet built on XBaseT has the form
         /// "A *exception_type* error, number *reason*, has occurred in *filename* at line *line*."
         virtual std::_tstring GetErrorMessage() const;

         /// Returns the message as UTF-8 (std::exception::what()).
         ///
         /// The text is GetErrorMessage(), built the first time what() is called and kept.
         /// It never throws; if the message can't be built, a fixed ASCII text is returned.
         /// For wide text use GetErrorMessage(). Never convert what() with the ANSI code page
         /// (CString(e.what()), A2T(e.what())): characters are lost.
         const char* what() const noexcept override;

         /// Returns the name of the file where the exception was originally thrown.
         const std::_tstring& GetFile() const noexcept;

         /// Returns the line number from where the exception was originally thrown.
         Uint32 GetLine() const noexcept;

         /// Returns the context fields (name/value pairs that logging writes out).
         const ContextFields& GetContext() const noexcept;

         /// Adds a context field.
         template <class T>
         void AddContext(std::_tstring name, const T& value)
         {
            AddContextField(ContextField(std::move(name), value));
         }

         /// Adds a context field.
         void AddContextField(ContextField field);

         /// Returns the value of the first context field with the given name, or nullptr if there isn't one.
         const std::_tstring* FindContextValue(const std::_tstring& name) const noexcept;

         /// Returns the exception this exception translated, if any.
         const std::exception_ptr& GetCause() const noexcept;

         /// Records the exception this exception translates.
         /// Inside a catch block, pass std::current_exception().
         void SetCause(std::exception_ptr cause) noexcept;

         /// Returns the exception's number. Exceptions are numbered from 1 in the order they're made, on all threads; a copy
         /// keeps the number. So the number tells whether an exception was made before, during or after something
         /// else: EAF's EditScope uses it to tell whether an error happened inside an edit that was put back.
         Uint64 GetSequence() const noexcept;

         /// Returns the ID of the thread that made the exception.
         Uint32 GetThreadId() const noexcept;

         /// Returns the number of the exception that was made last, on any thread. It's 0 if there was none.
         static Uint64 GetLastSequence() noexcept;

         /// Returns the message of any exception: GetErrorMessage() for WBFL exceptions,
         /// what() for other standard exceptions (read as UTF-8, or the ANSI code page if it isn't UTF-8),
         /// and a fixed text for anything else. Never throws.
         static std::_tstring DescribeException(const std::exception_ptr& ex) noexcept;

      protected:
         /// Builds a message from a reason text, the context fields, the location and the cause.
         /// Used by XBaseT and by classes that override GetErrorMessage.
         std::_tstring BuildMessage(const std::_tstring& reasonText) const;

         /// Replaces all the context fields.
         void SetContext(ContextFields context);

      private:
         std::_tstring m_File{ _T("Unspecified") };
         Uint32 m_Line{ 0 };
         Uint64 m_Sequence;
         Uint32 m_ThreadId;
         ContextFields m_Context;
         std::exception_ptr m_Cause;
         mutable std::string m_What; // UTF-8 message, built by the first call to what()
      };

      /// The template that every WBFL exception class is built on.
      ///
      /// Derived is the exception class itself; ReasonT its enum class of reasons; Base the class it derives from:
      /// XBase for a library's exception, or another class built on XBaseT (EAF's XUnwind, for example).
      ///
      /// The reason enum is declared before the class (C++ can't name a nested type in the base-class list)
      /// and made the class's nested Reason with a type alias:
      ///
      ///    enum class XFEA2DReason { EmptyModel, MissingJoint, ... };
      ///    class FEA2DCLASS XFEA2D : public WBFL::System::XBaseT<XFEA2D, XFEA2DReason>
      ///    {
      ///    public:
      ///       using Reason = XFEA2DReason;
      ///       using XBaseT::XBaseT;
      ///       std::_tstring GetReasonText() const override; // the message table (optional)
      ///    };
      ///    #define THROW_FEA2D(reason, ...) WBFL_THROW(WBFL::FEA2D::XFEA2D, reason, __VA_ARGS__)
      ///
      ///    THROW_FEA2D(MissingJoint, {{_T("member"), memberID}, {_T("joint"), jointID}});
      ///
      /// To translate a caught exception, keep it as the cause:
      ///    catch (const WBFL::FEA2D::XFEA2D&) { throw MyError(MyError::Reason::AnalysisFailed, _T(__FILE__), __LINE__, {}, std::current_exception()); }
      template <class Derived, class ReasonT, class Base = XBase>
      class XBaseT : public Base
      {
         static_assert(std::is_enum_v<ReasonT> && !std::is_convertible_v<ReasonT, int>, "ReasonT must be an enum class");

      public:
         using ReasonType = ReasonT;

         XBaseT() = default;

         XBaseT(ReasonT reason, const std::_tstring& file, Uint32 line, ContextFields context = {}, std::exception_ptr cause = nullptr) :
            Base(file, line), m_Reason(reason)
         {
            this->SetContext(std::move(context));
            this->SetCause(std::move(cause));
         }

         XBaseT(const XBaseT&) = default;
         XBaseT& operator=(const XBaseT&) = default;
         virtual ~XBaseT() = default;

         Int32 GetReason() const noexcept override
         {
            return static_cast<Int32>(m_Reason);
         }

         /// Returns the reason
         ReasonT GetReasonCode() const noexcept
         {
            return m_Reason;
         }

         /// Returns the developer text for the reason (the message table).
         /// The default is "reason N"; derived classes override it.
         virtual std::_tstring GetReasonText() const
         {
            return std::format(_T("reason {}"), static_cast<Int32>(m_Reason));
         }

         std::_tstring GetErrorMessage() const override
         {
            return this->BuildMessage(GetReasonText());
         }

      protected:
         /// For a class built on XBaseT that is itself used as a Base: the most-derived class holds the reason.
         XBaseT(const std::_tstring& file, Uint32 line) : Base(file, line)
         {
         }

      private:
         ReasonT m_Reason{};
      };
   };
};

#pragma warning(pop)
