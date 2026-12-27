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

/// \file ComponentLoader.h
/// Finds plug-ins for a program that isn't an EAF application, such as a command line program or a unit test

#include <EAF\EAFExp.h>
#include <EAF\Agent.h>
#include <EAF\ComponentManager.h>
#include <filesystem>
#include <string>
#include <vector>

namespace WBFL::EAF
{
   /// Returns the folders that can have plug-ins, as an EAF application does: the program's folder and those in the environment
   /// variable <program name>_PATH, such as BRIDGELINK_PATH
   /// \param program The name of the EAF application that uses the plug-ins, such as BridgeLink
   EAFFUNC std::vector<std::filesystem::path> GetComponentFolders(const std::wstring& program);

   /// Loads every manifest in the folders with a name that ends with suffix, such as .Manifest.BEToolbox. One that can't be read is
   /// logged and skipped.
   EAFFUNC void LoadComponentManifests(const std::vector<std::filesystem::path>& folders, const std::wstring& suffix);

   /// Returns the components of a category that the loaded manifests have, with the full path of their DLL. A component without a DLL in
   /// the folders is logged and left out, and so is one that is in more than one manifest after the first.
   EAFFUNC std::vector<ComponentInfo> FindComponents(const CATID& catid, const std::vector<std::filesystem::path>& folders);

   /// Creates the agents of a category that the loaded manifests have, for a HeadlessDocument.
   /// \throws XComponent if there are none, or if one can't be created: an application doesn't work without all of its agents
   EAFFUNC std::vector<std::shared_ptr<Agent>> LoadAgents(const CATID& catid, const std::vector<std::filesystem::path>& folders);

   /// Returns the version of a DLL, such as 9.0.0.0. Empty if it has none.
   EAFFUNC std::wstring GetComponentVersion(const ComponentInfo& component);
}
