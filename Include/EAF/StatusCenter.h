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

#pragma once

#include <EAF\StatusEntry.h>
#include <EAF\EAFExp.h>
#include <map>

namespace WBFL
{
   namespace EAF
   {
      class StatusCenterEventSink
      {
      public:
         virtual void OnStatusItemAdded(StatusItemIDType id, const StatusEntry& entry) = 0;
         virtual void OnStatusItemRemoved(StatusItemIDType id) = 0;
      };

      class EAFCLASS StatusCenter
      {
      public:
         StatusCenter();
         ~StatusCenter();

         bool IsEnabled() const;
         void Enable(bool bEnable);

         StatusGroupIDType CreateStatusGroupID();
         bool RemoveByID(StatusItemIDType id);
         bool RemoveByStatusGroupID(StatusGroupIDType id, const std::_tstring& rule = {});
         IndexType Count() const;
         StatusSeverityType GetSeverity() const;

         /// The messages of the errors, with an empty line between them. Empty if there are no errors. A message that is listed for
         /// several places is given once.
         std::_tstring GetErrorMessages() const;

         /// The user opens an item, see SetEntryWindow
         void EditItem(StatusItemIDType id);

         // See IEAFStatusCenter
         StatusItemIDType Post(StatusGroupIDType statusGroupID, StatusEntry entry);
         std::vector<StatusItemIDType> GetItems() const;
         StatusEntry GetEntry(StatusItemIDType id) const;
         void Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const ResolutionValues& values = {});
         bool CanRemove(StatusItemIDType id) const;
         void Remove(StatusItemIDType id);

         /// How a program with windows shows an item. Without this, EditItem shows its message only.
         void SetEntryWindow(std::function<void(StatusItemIDType)> show) { m_ShowEntry = std::move(show); }

         /// @brief Registers an event sink that is notified of status center events
         /// @param pSink 
         IDType RegisterEventSink(std::shared_ptr<StatusCenterEventSink> pSink);
         void UnregisterEventSink(IDType cookie);

      private:
         bool m_bIsEnabled;
         StatusGroupIDType m_NextStatusGroupID;
         StatusItemIDType m_NextID;

         struct Item
         {
            StatusItemIDType ID;
            StatusGroupIDType GroupID;
            StatusEntry Entry;
         };

         // By message, and then by rule and location: the same problem in two places is two items, and otherwise it is listed once
         using Key = std::pair<std::_tstring, std::_tstring>;
         std::map<Key, Item> m_Items;
         static Key GetKey(const StatusEntry& entry);
         const Item* FindItem(StatusItemIDType id) const;
         template <class Predicate> bool RemoveItems(Predicate shouldRemove);

         IDType m_EventSinkCookie = 0;
         using Sinks = std::map<IDType,std::shared_ptr<StatusCenterEventSink>>;
         Sinks m_Sinks;

         std::function<void(StatusItemIDType)> m_ShowEntry;

         void NotifyAdded(const Item& item);
         void NotifyRemoved(StatusItemIDType id);
      };
   };
};
