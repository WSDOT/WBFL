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
#include <System\ValidationReport.h>
#include <algorithm>

using namespace WBFL::System;

LPCTSTR WBFL::System::GetValidationSeverityName(ValidationSeverity severity) noexcept
{
   switch (severity)
   {
   case ValidationSeverity::Info: return _T("Info");
   case ValidationSeverity::Warning: return _T("Warning");
   case ValidationSeverity::Error: return _T("Error");
   } // coverage: not reached: every path above returns or throws
   return _T("Unknown");
}

void ValidationReport::Add(ValidationEntry entry)
{
   m_Entries.push_back(std::move(entry));
}

void ValidationReport::Add(ValidationSeverity severity, std::_tstring rule, std::_tstring message, ContextFields context)
{
   m_Entries.push_back(ValidationEntry{ severity, std::move(rule), std::nullopt, std::move(message), std::move(context) });
}

void ValidationReport::AddError(std::_tstring rule, std::_tstring message, ContextFields context)
{
   Add(ValidationSeverity::Error, std::move(rule), std::move(message), std::move(context));
}

void ValidationReport::AddWarning(std::_tstring rule, std::_tstring message, ContextFields context)
{
   Add(ValidationSeverity::Warning, std::move(rule), std::move(message), std::move(context));
}

void ValidationReport::AddInfo(std::_tstring rule, std::_tstring message, ContextFields context)
{
   Add(ValidationSeverity::Info, std::move(rule), std::move(message), std::move(context));
}

void ValidationReport::Append(const ValidationReport& other)
{
   if (&other == this)
   {
      auto copy = other.m_Entries;
      m_Entries.insert(m_Entries.end(), copy.begin(), copy.end());
   }
   else
   {
      m_Entries.insert(m_Entries.end(), other.m_Entries.begin(), other.m_Entries.end());
   }
}

void ValidationReport::AppendPart(const ValidationReport& part, const std::_tstring& location, const ContextFields& context)
{
   for (auto entry : ValidationReport(part).m_Entries) // a copy, because part can be this report
   {
      entry.Message = location + _T(": ") + entry.Message;
      entry.Context.insert(entry.Context.begin(), context.begin(), context.end());
      Add(std::move(entry));
   }
}

const std::vector<ValidationEntry>& ValidationReport::GetEntries() const& noexcept
{
   return m_Entries;
}

std::vector<ValidationEntry> ValidationReport::GetEntries() && noexcept
{
   return std::move(m_Entries);
}

bool ValidationReport::IsEmpty() const noexcept
{
   return m_Entries.empty();
}

bool ValidationReport::HasErrors() const noexcept
{
   return 0 < GetCount(ValidationSeverity::Error);
}

bool ValidationReport::HasWarnings() const noexcept
{
   return 0 < GetCount(ValidationSeverity::Warning);
}

IndexType ValidationReport::GetCount() const noexcept
{
   return m_Entries.size();
}

IndexType ValidationReport::GetCount(ValidationSeverity severity) const noexcept
{
   return std::count_if(m_Entries.begin(), m_Entries.end(), [severity](const auto& entry) { return entry.Severity == severity; });
}

std::vector<ValidationEntry> ValidationReport::FindEntries(const std::_tstring& rule) const
{
   std::vector<ValidationEntry> entries;
   std::copy_if(m_Entries.begin(), m_Entries.end(), std::back_inserter(entries), [&rule](const auto& entry) { return entry.Rule == rule; });
   return entries;
}

bool ValidationReport::Contains(const std::_tstring& rule) const noexcept
{
   return std::any_of(m_Entries.begin(), m_Entries.end(), [&rule](const auto& entry) { return entry.Rule == rule; });
}

ValidationReport ValidationReport::GetAddedErrors(const ValidationReport& before) const
{
   auto others = before.m_Entries;
   ValidationReport added;
   for (const auto& entry : m_Entries)
   {
      if (entry.Severity != ValidationSeverity::Error) continue;

      auto found = std::find_if(others.begin(), others.end(), [&entry](const auto& other)
         { return other.Severity == entry.Severity && other.Rule == entry.Rule && other.Message == entry.Message; });
      if (found == others.end())
         added.Add(entry);
      else
         others.erase(found);
   }
   return added;
}

void ValidationReport::Clear() noexcept
{
   m_Entries.clear();
}

std::_tstring ValidationReport::GetText() const
{
   std::_tstring text;
   for (const auto& entry : m_Entries)
   {
      text += std::format(_T("{} [{}] {}"), GetValidationSeverityName(entry.Severity), entry.Rule, entry.Message);
      if (!entry.Context.empty())
      {
         text += _T(" (");
         for (auto iter = entry.Context.begin(); iter != entry.Context.end(); iter++)
         {
            if (iter != entry.Context.begin()) text += _T(", ");
            text += iter->Name + _T(" = ") + iter->Value;
         }
         text += _T(")");
      }
      text += _T("\n");
   }
   return text;
}

ContextFields WBFL::System::GetValidationErrorContext(const ValidationReport& report)
{
   ContextFields context;
   context.emplace_back(_T("errors"), report.GetCount(ValidationSeverity::Error));
   auto first = std::find_if(report.GetEntries().begin(), report.GetEntries().end(), [](const auto& entry) { return entry.Severity == ValidationSeverity::Error; });
   if (first != report.GetEntries().end())
   {
      context.emplace_back(_T("rule"), first->Rule);
      context.emplace_back(_T("message"), first->Message);
   }
   return context;
}

XValidation::XValidation(const ValidationReport& report, const std::_tstring& file, Uint32 line) :
   XBaseT(Reason::HasErrors, file, line, GetValidationErrorContext(report)),
   m_Report(report)
{
}

std::_tstring XValidation::GetReasonText() const
{
   std::_tstring text = std::format(_T("Validation found {} error(s):"), m_Report.GetCount(ValidationSeverity::Error));
   for (const auto& entry : m_Report.GetEntries())
   {
      if (entry.Severity == ValidationSeverity::Error)
      {
         text += std::format(_T("\n[{}] {}"), entry.Rule, entry.Message);
      }
   }
   return text;
}

const ValidationReport& XValidation::GetReport() const noexcept
{
   return m_Report;
}

void WBFL::System::Impl::ThrowValidation(const ValidationReport& report, LPCTSTR file, Uint32 line)
{
   throw XValidation(report, file == nullptr ? _T("") : file, line);
} // coverage: not reached: every path above returns or throws
