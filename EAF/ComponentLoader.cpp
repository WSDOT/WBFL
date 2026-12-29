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
#include <EAF\ComponentLoader.h>
#include <EAF\ComponentObject.h>
#include <EAF\EAFStrings.h>
#include <MfcTools\VersionInfo.h>
#include <System\Logger.h>
#include <algorithm>
#include <sstream>

namespace
{
   constexpr const TCHAR* LogCategory = _T("EAF.ComponentLoader");
}

std::vector<std::filesystem::path> WBFL::EAF::GetComponentFolders(const std::wstring& program)
{
   wchar_t module[MAX_PATH];
   ::GetModuleFileNameW(nullptr, module, MAX_PATH);
   std::vector<std::filesystem::path> folders{ std::filesystem::path(module).parent_path() };

   const auto variable = program + L"_PATH"; // the names of environment variables aren't case sensitive
   if (const DWORD size = ::GetEnvironmentVariableW(variable.c_str(), nullptr, 0))
   {
      std::wstring value(size, L'\0');
      value.resize(::GetEnvironmentVariableW(variable.c_str(), value.data(), size));
      std::wistringstream stream(value);
      for (std::wstring folder; std::getline(stream, folder, L';');)
      {
         if (!folder.empty())
            folders.emplace_back(folder);
      }
   }
   return folders;
}

void WBFL::EAF::LoadComponentManifests(const std::vector<std::filesystem::path>& folders, const std::wstring& suffix)
{
   for (const auto& folder : folders)
   {
      ComponentManager::GetInstance().AddSearchFolder(folder);

      std::error_code error; // a folder that can't be read has no plug-ins
      for (const auto& entry : std::filesystem::directory_iterator(folder, error))
      {
         if (!entry.path().filename().wstring().ends_with(suffix))
            continue;

         try
         {
            ComponentManager::GetInstance().Load(std::filesystem::absolute(entry.path()).wstring());
         }
         catch (const XComponent& e)
         {
            WBFL::System::Logger::Exception(LogCategory, e, WBFL::System::LogSeverity::Warning);
         }
      }
   }
}

std::vector<WBFL::EAF::ComponentInfo> WBFL::EAF::FindComponents(const CATID& catid, const std::vector<std::filesystem::path>& folders)
{
   std::vector<ComponentInfo> found;
   for (auto component : ComponentManager::GetInstance().GetComponents(catid))
   {
      if (std::any_of(found.begin(), found.end(), [&](const auto& other) { return ::IsEqualCLSID(other.clsid, component.clsid); }))
         continue;

      // the component manager asks the EAF application where a DLL is, and there isn't one. It needs the full path.
      const auto folder = std::find_if(folders.begin(), folders.end(), [&](const auto& f) { return std::filesystem::exists(f / component.dll); });
      if (folder == folders.end())
      {
         WBFL_LOG(LogCategory, Warning, _T("{} isn't in a folder with plug-ins: {}"), component.name, component.dll);
         continue;
      }
      component.dll = std::filesystem::absolute(*folder / component.dll).wstring();
      found.push_back(component);
   }
   return found;
}

std::vector<std::shared_ptr<WBFL::EAF::Agent>> WBFL::EAF::LoadAgents(const CATID& catid, const std::vector<std::filesystem::path>& folders)
{
   std::vector<ComponentInfo> required;
   for (const auto& component : ComponentManager::GetInstance().GetComponents(catid))
   {
      if (std::none_of(required.begin(), required.end(), [&](const auto& other) { return ::IsEqualCLSID(other.clsid, component.clsid); }))
         required.push_back(component);
   }
   if (required.empty())
      WBFL_THROW(XComponent, ManifestNotFound, { { _T("category"), EAFStringFromCATID(catid) } });

   const auto found = FindComponents(catid, folders);
   std::vector<std::shared_ptr<Agent>> agents;
   for (const auto& component : required)
   {
      const auto info = std::find_if(found.begin(), found.end(), [&](const auto& other) { return ::IsEqualCLSID(other.clsid, component.clsid); });
      auto pAgent = info == found.end() ? nullptr : ComponentManager::GetInstance().CreateComponent<Agent>(*info);
      if (!pAgent)
         WBFL_THROW(XComponent, NoFactory, { { _T("dll"), component.dll } });
      agents.push_back(std::move(pAgent));
   }
   return agents;
}

std::wstring WBFL::EAF::GetComponentVersion(const ComponentInfo& component)
{
   CVersionInfo version;
   return version.Load(component.dll.c_str()) ? version.GetFileVersionAsString().GetString() : std::wstring();
}
