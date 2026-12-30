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
#include <EAF\StatusSource.h>
#include <EAF\EAFStatusCenter.h>

using namespace WBFL::EAF;

StatusSource::StatusSource(IEAFStatusCenter& statusCenter) :
   m_StatusCenter(statusCenter), m_GroupID(statusCenter.CreateStatusGroupID())
{
}

StatusSource::~StatusSource()
{
   Clear();
}

StatusItemIDType StatusSource::Post(StatusEntry entry)
{
   auto rule = entry.Finding.Rule;
   const auto id = m_StatusCenter.Post(m_GroupID, std::move(entry));
   m_Posted.emplace_back(std::move(rule), id);
   return id;
}

void StatusSource::Clear()
{
   m_StatusCenter.RemoveByStatusGroupID(m_GroupID);
   m_Posted.clear();
}

void StatusSource::Clear(const std::_tstring& rule)
{
   std::erase_if(m_Posted, [&](const auto& posted)
   {
      if (posted.first != rule) return false;

      // If another owner posted the same item first, it is that owner's item, and it stays
      const auto pItem = m_StatusCenter.FindByID(posted.second);
      if (pItem && pItem->GetStatusGroupID() == m_GroupID) m_StatusCenter.RemoveByID(posted.second);
      return true;
   });
}
