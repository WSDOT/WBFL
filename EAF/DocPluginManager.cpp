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
#include <EAF\DocPluginManager.h>
#include <EAF\EAFPluginPersist.h>
#include <EAF\EAFDocument.h>
#include <System\XStructuredLoad.h>

using namespace WBFL::EAF;

void DocPluginManager::SetSaveMissingPluginDataFlag(BOOL bSaveDataForMissingPlugins)
{
   m_bSaveMissingPluginData = bSaveDataForMissingPlugins;
}

BOOL DocPluginManager::GetSaveMissingPluginDataFlag()
{
   return m_bSaveMissingPluginData;
}

void DocPluginManager::SavePluginData(WBFL::System::IStructuredSave* pStrSave)
{
   // nothing to save; data kept for missing plug-ins must still be saved when no plug-in is loaded
   if (m_Plugins.empty() && (m_MissingPluginData.empty() || !m_bSaveMissingPluginData))
      return;

   pStrSave->BeginUnit(_T("Plugins"), 1.0);

   for (auto [clsid, plugin] : m_Plugins)
   {
      auto persist = std::dynamic_pointer_cast<IPluginPersist>(plugin);
      if (persist)
      {
         pStrSave->BeginUnit(_T("Plugin"), 1.0);

         pStrSave->Property(_T("CLSID"), EAFStringFromCLSID(clsid).c_str());

         persist->Save(pStrSave); // throws if it can't

         pStrSave->EndUnit();
      }
   }

   if (m_bSaveMissingPluginData)
   {
      std::ranges::for_each(m_MissingPluginData, [&pStrSave](auto& d) {pStrSave->PutUnit(d.c_str()); });
   }

   pStrSave->EndUnit();
}

void DocPluginManager::LoadPluginData(WBFL::System::IStructuredLoad* pStrLoad)
{
   if (!pStrLoad->BeginUnit(_T("Plugins")))
      return; // it is ok if there isn't any plugins data

   // until we run out of "Plugin" units
   while (pStrLoad->BeginUnit(_T("Plugin")))
   {
      // get CLSID of the plugin
      std::_tstring strCLSID;
      if (!pStrLoad->Property(_T("CLSID"), &strCLSID))
         THROW_LOAD(InvalidFileFormat, pStrLoad);

      CLSID clsid;
      if (FAILED(::CLSIDFromString(strCLSID.c_str(), &clsid)))
         THROW_LOAD(InvalidFileFormat, pStrLoad);

      // get the plugin
      Plugins::iterator found = m_Plugins.find(clsid);
      if (found != m_Plugins.end())
      {
         auto plugin = (*found).second;
         auto persist = std::dynamic_pointer_cast<IPluginPersist>(plugin);
         if (persist)
         {
            persist->Load(pStrLoad); // throws if it can't
         }
         else
         {
            // plugin previously saved data, but it isn't capable of loading it ???
         }
      }
      else
      {
         // plugin not found...
         // this could be because it is a 3rd party plugin and it isn't installed
         // keep the entire "Plugin" unit so it can be saved again
         m_MissingPluginData.push_back(pStrLoad->GetUnit());
      }

      pStrLoad->EndUnit(); // end of "Plugin" unit
   };

   pStrLoad->EndUnit(); // Plugins
}
