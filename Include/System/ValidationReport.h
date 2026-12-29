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
#include <functional>
#include <optional>
#include <type_traits>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace System
   {
      /// How serious a validation finding is.
      enum class ValidationSeverity
      {
         Info,    ///< Worth knowing; nothing is wrong
         Warning, ///< Unusual, but the model can be analyzed
         Error    ///< The model can't be analyzed until this is fixed
      };

      /// The text name of a validation severity ("Info", "Warning" or "Error").
      SYSFUNC LPCTSTR GetValidationSeverityName(ValidationSeverity severity) noexcept;

      /// One finding of a validator.
      struct ValidationEntry
      {
         ValidationSeverity Severity = ValidationSeverity::Error;
         std::_tstring Rule;          ///< A stable rule identifier, e.g. "PGS.Bridge.PierOrder": tools, tests and the Status Center key on it
         std::optional<Int32> Reason; ///< The validator's reason code, if it has one
         std::_tstring Message;       ///< What's wrong, for people
         ContextFields Context;       ///< The IDs and values involved
      };

      /// The findings of a validation: what a model's validators found, with a severity, a rule, a message and the data involved.
      ///
      /// Validation only reads. Checks are grouped in tiers, and a tier runs only if the tiers before it found no errors,
      /// so later checks can rely on what earlier ones checked:
      /// ~~~
      /// WBFL::System::ValidationReport report;
      /// report.Tier([&](auto& r) { CheckSpans(r); }, [&](auto& r) { CheckPiers(r); }) // independent checks
      ///    && report.Tier([&](auto& r) { CheckGirders(r); });                        // only if spans and piers are valid
      /// ~~~
      /// \ref WBFL_Error_Handling, "Validation".
      class SYSCLASS ValidationReport
      {
      public:
         ValidationReport() = default;
         ValidationReport(const ValidationReport&) = default;
         ValidationReport(ValidationReport&&) noexcept = default;
         ValidationReport& operator=(const ValidationReport&) = default;
         ValidationReport& operator=(ValidationReport&&) noexcept = default;

         /// Adds a finding.
         void Add(ValidationEntry entry);

         /// Adds a finding with a severity, a rule identifier, a message and the data involved.
         void Add(ValidationSeverity severity, std::_tstring rule, std::_tstring message, ContextFields context = {});

         /// Adds a finding with the validator's reason code.
         template <class ReasonT>
         void Add(ValidationSeverity severity, ReasonT reason, std::_tstring rule, std::_tstring message, ContextFields context = {})
         {
            static_assert(std::is_enum_v<ReasonT>, "reason must be an enumeration");
            ValidationEntry entry{ severity, std::move(rule), static_cast<Int32>(reason), std::move(message), std::move(context) };
            Add(std::move(entry));
         }

         void AddError(std::_tstring rule, std::_tstring message, ContextFields context = {});
         void AddWarning(std::_tstring rule, std::_tstring message, ContextFields context = {});
         void AddInfo(std::_tstring rule, std::_tstring message, ContextFields context = {});

         /// Adds every finding of another report.
         void Append(const ValidationReport& other);

         /// Adds every finding for a part of the model, with where that part is.
         ///
         /// The rules of a part don't know which part they check: "Fc must be greater than zero." With "Span 1, Girder B" as the
         /// location the message is "Span 1, Girder B: Fc must be greater than zero.". The location also keeps the same
         /// error in two parts apart, so GetAddedErrors finds an error that moved from one part to another.
         /// @param part the findings for the part
         /// @param location where the part is, for people
         /// @param context IDs of the part. They come before the values of each finding.
         void AppendPart(const ValidationReport& part, const std::_tstring& location, const ContextFields& context = {});

         /// Runs the checks of a tier, each given this report, if the report has no errors yet.
         /// Returns true if the report still has no errors afterwards, so tiers can be chained with &&.
         template <class... Checks>
         bool Tier(Checks&&... checks)
         {
            if (HasErrors()) return false;
            (std::invoke(std::forward<Checks>(checks), *this), ...);
            return !HasErrors();
         }

         const std::vector<ValidationEntry>& GetEntries() const& noexcept;
         /// Of a temporary report, so a loop over Validate().GetEntries() has the findings until it is done
         std::vector<ValidationEntry> GetEntries() && noexcept;
         bool IsEmpty() const noexcept;
         bool HasErrors() const noexcept;
         bool HasWarnings() const noexcept;
         IndexType GetCount() const noexcept;
         IndexType GetCount(ValidationSeverity severity) const noexcept;

         /// The findings for a rule; empty if it found nothing.
         std::vector<ValidationEntry> FindEntries(const std::_tstring& rule) const;
         /// True if the rule found something.
         bool Contains(const std::_tstring& rule) const noexcept;

         /// The errors that aren't in before: what a change made worse. An input that already had errors can be corrected one
         /// error at a time, because only the errors a change adds count against it.
         ValidationReport GetAddedErrors(const ValidationReport& before) const;

         void Clear() noexcept;

         /// The findings as text, one per line: "Error [rule] message (name = value, ...)".
         std::_tstring GetText() const;

      private:
         std::vector<ValidationEntry> m_Entries;
      };

      enum class XValidationReason
      {
         HasErrors ///< Validation found errors
      };

      /// Thrown by ThrowIfErrors: the model failed validation. Carries the whole report.
      class SYSCLASS XValidation : public XBaseT<XValidation, XValidationReason>
      {
      public:
         using Reason = XValidationReason;

         XValidation() = default;
         XValidation(const ValidationReport& report, const std::_tstring& file, Uint32 line);
         XValidation(const XValidation&) = default;
         virtual ~XValidation() = default;
         XValidation& operator=(const XValidation&) = default;

         /// "Validation found N error(s):" and each error's rule and message.
         std::_tstring GetReasonText() const override;

         const ValidationReport& GetReport() const noexcept;

      private:
         ValidationReport m_Report;
      };

      /// The context fields that ThrowIfErrors records for a report's errors:
      /// the number of errors, and the rule and message of the first.
      SYSFUNC ContextFields GetValidationErrorContext(const ValidationReport& report);

      namespace Impl
      {
         [[noreturn]] SYSFUNC void ThrowValidation(const ValidationReport& report, LPCTSTR file, Uint32 line);
      }

      /// Turns a report into a rejection: throws XValidation, carrying the report, if the report has errors.
      /// Warnings and Info findings don't throw.
      inline void ThrowIfErrors(const ValidationReport& report, LPCTSTR file = _T(""), Uint32 line = 0)
      {
         if (report.HasErrors()) Impl::ThrowValidation(report, file, line);
      }

      /// Turns a report into a rejection with a library's or an application's own exception:
      /// if the report has errors, throws X with the given reason, the errors' context fields,
      /// and an XValidation carrying the whole report as its cause.
      /// ~~~
      /// ThrowIfErrors<XFEA2D>(report, XFEA2D::Reason::InvalidModel, _T(__FILE__), __LINE__);
      /// ~~~
      template <class X>
      void ThrowIfErrors(const ValidationReport& report, typename X::Reason reason, LPCTSTR file = _T(""), Uint32 line = 0)
      {
         if (!report.HasErrors()) return;
         auto cause = std::make_exception_ptr(XValidation(report, file, line));
         throw X(reason, file, line, GetValidationErrorContext(report), cause);
      } // coverage: not reached: every path above returns or throws
   };
};

#pragma warning(pop)
