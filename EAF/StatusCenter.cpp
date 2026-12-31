///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

#include "stdafx.h"
#include <EAF\StatusCenter.h>
#include <EAF\EAFExceptions.h>
#include <System\Checks.h>
#include <algorithm>
#include <cmath>
#include <MathEx.h>

using namespace WBFL::EAF;
using WBFL::System::ValidationSeverity;

namespace
{
   StatusSeverityType GetStatusSeverity(ValidationSeverity severity)
   {
      return severity == ValidationSeverity::Error ? StatusSeverityType::Error : severity == ValidationSeverity::Warning ? StatusSeverityType::Warning : StatusSeverityType::Information;
   }

   [[noreturn]] void ThrowCannotResolve(const std::_tstring& message, const std::_tstring& resolutionID)
   {
      XUnwind e(XUnwind::Reason::General, _T(__FILE__), __LINE__, { {_T("resolution"), resolutionID} });
      e.SetUserMessage(message);
      throw e;
   }

   bool IsNumber(const std::_tstring& text)
   {
      LPTSTR end = nullptr;
      const Float64 value = _tcstod(text.c_str(), &end);
      return end != text.c_str() && *end == _T('\0') && std::isfinite(value);
   }

   /// The values with the defaults for those that aren't given. Throws if one is missing, unknown or not possible.
   ResolutionValues CheckValues(const Resolution& resolution, ResolutionValues values)
   {
      for (const auto& [name, value] : values)
      {
         if (std::ranges::none_of(resolution.Inputs, [&](const auto& input) { return input.Name == name; }))
         {
            ThrowCannotResolve(_T("\"") + resolution.Title + _T("\" has no value with the name ") + name + _T("."), resolution.ID);
         }
      }

      for (const auto& input : resolution.Inputs)
      {
         auto found = values.find(input.Name);
         if (found == values.end())
         {
            if (input.Default) values.emplace(input.Name, *input.Default);
            else if (input.IsRequired) ThrowCannotResolve(_T("\"") + resolution.Title + _T("\" needs a value for ") + input.Name + _T("."), resolution.ID);
         }
         else if (input.Choices.empty() ? !IsNumber(found->second) : std::ranges::find(input.Choices, found->second) == input.Choices.end())
         {
            ThrowCannotResolve(found->second + _T(" is not a possible value for ") + input.Name + _T("."), resolution.ID);
         }
      }
      return values;
   }
}

StatusCenter::StatusCenter()
{
   m_NextID = 1;
   m_NextStatusGroupID = 1;
   m_bIsEnabled = true;
}

StatusCenter::~StatusCenter()
{
}

bool StatusCenter::IsEnabled() const
{
   return m_bIsEnabled;
}

void StatusCenter::Enable(bool bEnable)
{
   m_bIsEnabled = bEnable;
}
   
StatusGroupIDType StatusCenter::CreateStatusGroupID()
{
   return m_NextStatusGroupID++;
}

StatusCenter::Key StatusCenter::GetKey(const StatusEntry& entry)
{
   auto place = entry.Finding.Rule + _T("\n");
   if (entry.Location)
   {
      place += entry.Location->Part + _T("\n") + entry.Location->Page;
      for (const auto& id : entry.Location->IDs) place += _T("\n") + id.Name + _T("=") + id.Value;
   }
   return { entry.Finding.Message, place };
}

const StatusCenter::Item* StatusCenter::FindItem(StatusItemIDType id) const
{
   const auto found = std::ranges::find_if(m_Items, [id](const auto& item) { return item.second.ID == id; });
   return found == m_Items.end() ? nullptr : &found->second;
}

StatusItemIDType StatusCenter::Post(StatusGroupIDType statusGroupID, StatusEntry entry)
{
   auto key = GetKey(entry);
   const auto [item, bAdded] = m_Items.try_emplace(std::move(key), Item{ m_NextID, statusGroupID, std::move(entry) });
   const auto id = item->second.ID;
   if (bAdded)
   {
      m_NextID++;
      NotifyAdded(item->second);
   }
   return id;
}

std::vector<StatusItemIDType> StatusCenter::GetItems() const
{
   std::vector<StatusItemIDType> ids;
   for (const auto& [key, item] : m_Items) ids.push_back(item.ID);
   return ids;
}

std::_tstring StatusCenter::GetErrorMessages() const
{
   std::_tstring messages;
   const std::_tstring* pPrevious = nullptr;
   for (const auto& [key, item] : m_Items) // sorted by message, so the same messages follow each other
   {
      const auto& finding = item.Entry.Finding;
      if (finding.Severity != WBFL::System::ValidationSeverity::Error) continue;
      if (pPrevious && *pPrevious == finding.Message) continue;

      if (!messages.empty()) messages += _T("\n\n");
      messages += finding.Message;
      messages.erase(messages.find_last_not_of(_T(" \r\n")) + 1); // many messages end with a new line
      pPrevious = &finding.Message;
   }
   return messages;
}

StatusEntry StatusCenter::GetEntry(StatusItemIDType id) const
{
   const auto* pItem = FindItem(id);
   PRECONDITION_NOT_NULL(pItem);
   return pItem->Entry;
}

void StatusCenter::Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const ResolutionValues& values)
{
   if (!FindItem(id)) ThrowCannotResolve(_T("The item is no longer in the Status Center."), resolutionID);

   const auto entry = GetEntry(id); // a copy: the change can remove the item
   const auto found = std::ranges::find(entry.Resolutions, resolutionID, &Resolution::ID);
   if (found == entry.Resolutions.end()) ThrowCannotResolve(_T("This item doesn't have the resolution ") + resolutionID + _T("."), resolutionID);

   found->Apply(CheckValues(*found, values));
}

bool StatusCenter::CanRemove(StatusItemIDType id) const
{
   const auto* pItem = FindItem(id);
   return pItem && pItem->Entry.Finding.Severity != ValidationSeverity::Error;
}

void StatusCenter::Remove(StatusItemIDType id)
{
   PRECONDITION(CanRemove(id));
   RemoveByID(id);
}

template <class Predicate>
bool StatusCenter::RemoveItems(Predicate shouldRemove)
{
   // The list is complete again before anybody hears of it, because the sinks ask for the severity
   std::vector<StatusItemIDType> removed;
   std::erase_if(m_Items, [&](const auto& item)
   {
      if (!shouldRemove(item.second)) return false;
      removed.push_back(item.second.ID);
      return true;
   });
   for (auto id : removed) NotifyRemoved(id);
   return !removed.empty();
}

bool StatusCenter::RemoveByID(StatusItemIDType id)
{
   return RemoveItems([&](const Item& item) { return item.ID == id; });
}

bool StatusCenter::RemoveByStatusGroupID(StatusGroupIDType id, const std::_tstring& rule)
{
   return RemoveItems([&](const Item& item) { return item.GroupID == id && (rule.empty() || item.Entry.Finding.Rule == rule); });
}

IndexType StatusCenter::Count() const
{
   return m_Items.size();
}

StatusSeverityType StatusCenter::GetSeverity() const
{
   auto severity = StatusSeverityType::Information;
   for (const auto& [key, item] : m_Items) severity = Max(severity, GetStatusSeverity(item.Entry.Finding.Severity));
   return severity;
}

IDType StatusCenter::RegisterEventSink(std::shared_ptr<StatusCenterEventSink> pSink)
{
   auto cookie = m_EventSinkCookie++;
   m_Sinks.insert(std::make_pair(cookie, pSink));
   return cookie;
}

void StatusCenter::UnregisterEventSink(IDType cookie)
{
   auto found = m_Sinks.find(cookie);
   if (found != m_Sinks.end())
      m_Sinks.erase(found);
}

void StatusCenter::NotifyAdded(const Item& item)
{
   if ( !IsEnabled() )
      return;

   for (auto& [cookie, sink] : m_Sinks)
   {
      sink->OnStatusItemAdded(item.ID, item.Entry);
   }
}

void StatusCenter::NotifyRemoved(StatusItemIDType id)
{
   if ( !IsEnabled() )
      return;

   for(auto& [cookie,sink] : m_Sinks)
   {
      sink->OnStatusItemRemoved(id);
   }
}

void StatusCenter::EditItem(StatusItemIDType id)
{
   if (!IsEnabled() || !FindItem(id))
      return;

   if (m_ShowEntry) m_ShowEntry(id);
   else AfxMessageBox(GetEntry(id).Finding.Message.c_str(), MB_ICONINFORMATION);
}
