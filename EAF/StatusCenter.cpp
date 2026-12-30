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

   ValidationSeverity GetValidationSeverity(StatusSeverityType severity)
   {
      return severity == StatusSeverityType::Error ? ValidationSeverity::Error : severity == StatusSeverityType::Warning ? ValidationSeverity::Warning : ValidationSeverity::Info;
   }

   /// An item that is only data. It is kept in the same list as the items with callbacks until all owners have changed.
   class EntryStatusItem : public StatusItem
   {
   public:
      EntryStatusItem(StatusGroupIDType groupID, StatusCallbackIDType callbackID, StatusEntry entry) :
         StatusItem(groupID, callbackID, entry.Finding.Message.c_str()), m_Entry(std::move(entry))
      {
      }

      const StatusEntry& GetEntry() const { return m_Entry; }
      bool IsEqual(std::shared_ptr<const StatusItem> pOther) const override { return CompareDescriptions(pOther) == 0 && GetKey() == pOther->GetKey(); }

      std::_tstring GetKey() const override
      {
         auto key = m_Entry.Finding.Rule + _T("\n");
         if (m_Entry.Location)
         {
            key += m_Entry.Location->Part + _T("\n") + m_Entry.Location->Page;
            for (const auto& id : m_Entry.Location->IDs) key += _T("\n") + id.Name + _T("=") + id.Value;
         }
         return key;
      }

   private:
      StatusEntry m_Entry;
   };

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

bool StatusItemCompare::operator()(const std::shared_ptr<StatusItem>& a, const std::shared_ptr<StatusItem>& b) const
{
   // Use a simple string compare with message. Older versions (pre Jan 2019) tried to get tricky
   // and use IsEqual, but this caused unexpected issues with the strict weak ordering
   // requirements of std::set. One issue was duplicate issues in the status center
   int st = a->CompareDescriptions(b);
   if (st == 0) st = a->GetKey().compare(b->GetKey()); // the same problem in two places: two items

#ifdef _DEBUG
   if (st == 0)
   {
      // Different classes should never create identical messages. This is probably an error.
      CString stra = typeid(*a).name();
      CString strb = typeid(*b).name();
      CHECK(stra == strb);
   }
#endif
   
   return st < 0;
}

StatusCenter::StatusCenter()
{
   m_NextID = 1;
   m_NextStatusGroupID = 1;
   m_NextCallbackID = 1;
   m_pCurrentItem = nullptr;
   m_bIsEnabled = true;

   for (auto severity : { StatusSeverityType::Information, StatusSeverityType::Warning, StatusSeverityType::Error })
   {
      m_EntryCallbackIDs[+severity] = RegisterCallbackItem(std::make_shared<StatusItemCallback>(severity));
   }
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

StatusItemIDType StatusCenter::Add(std::shared_ptr<StatusItem> pItem)
{
#if defined _DEBUG
   StatusCallbackIDType callbackID = pItem->GetCallbackID();
   Callbacks::iterator found = m_Callbacks.find(callbackID);

   // If this assert fires, then an associated callback handler
   // has not been registered
   ASSERT( found != m_Callbacks.end() );
#endif // _DEBUG


   auto result = m_Items.emplace(pItem);

   if ( result.second == true )
   {
      pItem->SetID(m_NextID++);
      NotifyAdded(pItem);
      return pItem->GetID();
   }

   // The item that is there stays. The problem was found again, so the item must not go away when a window that shows it closes.
   (*result.first)->RemoveAfterEdit(FALSE);
   return INVALID_ID; // failed
}

StatusItemIDType StatusCenter::Post(StatusGroupIDType statusGroupID, StatusEntry entry)
{
   const auto callbackID = m_EntryCallbackIDs[+GetStatusSeverity(entry.Finding.Severity)];
   auto pItem = std::make_shared<EntryStatusItem>(statusGroupID, callbackID, std::move(entry));
   const auto id = Add(pItem);
   return id == INVALID_ID ? (*m_Items.find(pItem))->GetID() : id;
}

std::vector<StatusItemIDType> StatusCenter::GetItems() const
{
   std::vector<StatusItemIDType> ids;
   for (const auto& pItem : m_Items) ids.push_back(pItem->GetID());
   return ids;
}

StatusEntry StatusCenter::GetEntry(StatusItemIDType id) const
{
   const auto pItem = FindByID(id);
   PRECONDITION_NOT_NULL(pItem);
   if (const auto pEntry = std::dynamic_pointer_cast<const EntryStatusItem>(pItem)) return pEntry->GetEntry();

   StatusEntry entry;
   entry.Finding.Severity = GetValidationSeverity(GetSeverity(pItem->GetCallbackID()));
   entry.Finding.Message = pItem->GetDescription();
   return entry;
}

void StatusCenter::Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const ResolutionValues& values)
{
   if (!FindByID(id)) ThrowCannotResolve(_T("The item is no longer in the Status Center."), resolutionID);

   const auto entry = GetEntry(id); // a copy: the change can remove the item
   const auto found = std::ranges::find(entry.Resolutions, resolutionID, &Resolution::ID);
   if (found == entry.Resolutions.end()) ThrowCannotResolve(_T("This item doesn't have the resolution ") + resolutionID + _T("."), resolutionID);

   found->Apply(CheckValues(*found, values));
}

bool StatusCenter::CanRemove(StatusItemIDType id) const
{
   const auto pItem = FindByID(id);
   return pItem && GetSeverity(pItem->GetCallbackID()) != StatusSeverityType::Error;
}

void StatusCenter::Remove(StatusItemIDType id)
{
   PRECONDITION(CanRemove(id));
   RemoveByID(id);
}

bool StatusCenter::RemoveByID(StatusItemIDType id)
{
   Container::iterator itemIter(m_Items.begin());
   Container::iterator itemIterEnd(m_Items.end());
   for ( ; itemIter != itemIterEnd; itemIter++ )
   {
      auto pItem = *itemIter;
      if ( pItem->GetID() == id && m_pCurrentItem != pItem )
      {
         m_Items.erase(itemIter);
         NotifyRemoved(id);
         return true;
      }
      else if ( pItem->GetID() == id )
      {
         pItem->RemoveAfterEdit(true); // a window shows this item. EditItem removes it when the window closes
         return false;
      }
   }

   return false;
}

bool StatusCenter::RemoveByIndex(IndexType index)
{
   if ( index < 0 || (IndexType)m_Items.size() <= index )
      return false;

   Container::iterator iter = m_Items.begin();
   for ( IndexType i = 0; i < index; i++ )
   {
      iter++;
   }

   auto pItem = *iter;
   if ( m_pCurrentItem != pItem )
   {
      StatusItemIDType id = pItem->GetID();
      m_Items.erase(iter);
      NotifyRemoved(id);
      return true;
   }
   else
   {
      pItem->RemoveAfterEdit(true);
   }

   return false;
}

bool StatusCenter::RemoveByStatusGroupID(StatusGroupIDType id)
{
   bool bItemsRemoved = false;
   Container::iterator iter;

   Container items = m_Items;
   m_Items.clear();

   Container::iterator itemIter(items.begin());
   Container::iterator itemIterEnd(items.end());
   for ( ; itemIter != itemIterEnd; itemIter++ )
   {
      auto pItem = *itemIter;
      if ( pItem->GetStatusGroupID() == id )
      {
         if ( m_pCurrentItem != pItem )
         {
            StatusItemIDType itemID = pItem->GetID();
            NotifyRemoved(itemID);
            bItemsRemoved = true;
         }
         else
         {
            NotifyRemoved(pItem->GetID());
            pItem->RemoveAfterEdit(true);
         }
      }
      else
      {
         m_Items.insert(pItem);
      }
   }

   return bItemsRemoved;
}

std::shared_ptr<StatusItem> StatusCenter::FindByID(StatusItemIDType id)
{
   for (auto pItem : m_Items)
   {
      if (pItem->GetID() == id)
         return pItem;
   }

   return nullptr;
}

std::shared_ptr<const StatusItem> StatusCenter::FindByID(StatusItemIDType id) const
{
   for(const auto pItem : m_Items)
   {
      if (pItem->GetID() == id)
         return pItem;
   }

   return nullptr;
}

std::shared_ptr<StatusItem> StatusCenter::GetByIndex(IndexType index)
{
   if ( m_Items.size() <= index )
      return nullptr;

   auto iter = m_Items.begin();
   for ( IndexType i = 0; i < index; i++ )
   {
      iter++;
   }

   return *iter;
}

std::shared_ptr<const StatusItem> StatusCenter::GetByIndex(IndexType index) const
{
   if (m_Items.size() <= index)
      return nullptr;

   auto iter = m_Items.cbegin();
   for (IndexType i = 0; i < index; i++)
   {
      iter++;
   }

   return *iter;
}

IndexType StatusCenter::Count() const
{
   return m_Items.size();
}

WBFL::EAF::StatusSeverityType StatusCenter::GetSeverity() const
{
   WBFL::EAF::StatusSeverityType severity = WBFL::EAF::StatusSeverityType::Information;

   for(const auto pItem : m_Items)
   {
      severity = Max(severity, GetSeverity(pItem->GetCallbackID()));
      if (severity == WBFL::EAF::StatusSeverityType::Error)
         break; // severity is at it's maximum level, no reason to continue the loop
   }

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

void StatusCenter::NotifyAdded(std::shared_ptr<const StatusItem> pNewItem)
{
   if ( !IsEnabled() )
      return;

   for (auto& [cookie, sink] : m_Sinks)
   {
      sink->OnStatusItemAdded(pNewItem);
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

StatusCallbackIDType StatusCenter::RegisterCallbackItem(std::shared_ptr<StatusCallback> pCallback)
{
   StatusCallbackIDType callbackID = m_NextCallbackID++;
   m_Callbacks.emplace(callbackID,pCallback);
   return callbackID;
}

WBFL::EAF::StatusSeverityType StatusCenter::GetSeverity(StatusCallbackIDType callbackID) const
{
   const auto pCallback = FindCallback(callbackID);
   if ( !pCallback )
      return WBFL::EAF::StatusSeverityType::Information;

   return pCallback->GetSeverity();
}

std::shared_ptr<StatusCallback> StatusCenter::FindCallback(StatusCallbackIDType callbackID)
{
   auto found = m_Callbacks.find(callbackID);
   if (found == m_Callbacks.end())
      return nullptr;

   return (*found).second;
}

const std::shared_ptr<StatusCallback> StatusCenter::FindCallback(StatusCallbackIDType callbackID) const
{
   auto found = m_Callbacks.find(callbackID);
   if (found == m_Callbacks.end())
      return nullptr;

   return (*found).second;
}

void StatusCenter::EditItem(StatusItemIDType id)
{
   if ( !IsEnabled() )
      return;

   auto pItem = FindByID(id);
   ASSERT(pItem != nullptr);

   StatusCallbackIDType callbackID = pItem->GetCallbackID();
   auto pCallback = FindCallback(callbackID);
   ASSERT(pCallback != nullptr);

   if ( pCallback )
   {
      m_pCurrentItem = pItem;

      if (m_ShowEntry && std::dynamic_pointer_cast<EntryStatusItem>(pItem)) m_ShowEntry(id);
      else pCallback->Execute(pItem);

      m_pCurrentItem = nullptr;

      // remove item if required
      if (pItem->RemoveAfterEdit())
      {
         RemoveByID(id);
      }
   }
   else
   {
      AfxMessageBox(_T("An error occurred while attempting to display status item details"),MB_OK | MB_ICONEXCLAMATION);
   }
}
