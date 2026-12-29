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
#include <System\Logger.h>
#include <System\TextConversion.h>

#include <EAF/EAFApp.h>
#include <EAF/ComponentManager.h>

#include <algorithm>
#include <vector>

#include <iostream>
#include <filesystem>

#include <boost/dll/import.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>

using namespace WBFL::EAF;

std::unique_ptr<ComponentManager> ComponentManager::instance;

void WBFL::EAF::LogDuplicateComponent(const ComponentInfo& component)
{
   WBFL_LOG(_T("EAF.Components"), Warning, _T("{} ({}) from {} is ignored, because it is loaded already"), component.name, EAFStringFromCLSID(component.clsid), component.dll);
}

ComponentManager& ComponentManager::GetInstance()
{
   if (instance == nullptr)
   {
      instance = std::make_unique<ComponentManager>();
   }
   return *instance;
}

void ComponentManager::Reset()
{
   GetInstance().m_components.clear();
}

void ComponentManager::Terminate()
{
   Reset();

   // m_factories holds references to all the DLLs. These DLLs don't unload until
   // their reference is cleared.
   GetInstance().m_factories.clear();

   instance = nullptr;
}

void ComponentManager::RegisterComponent(const std::_tstring& name, const CLSID& clsid, const std::_tstring& dll, const CATID& catid)
{
   ComponentInfo ci;
   ci.name = name;
   ci.clsid = clsid;
   ci.dll = dll;
   ci.categories.push_back(catid);
   m_components.push_back(ci);
}

void ComponentManager::RegisterComponent(const std::_tstring& name, const CLSID& clsid, const std::_tstring& dll, const std::vector<CATID>& catids)
{
   ComponentInfo ci;
   ci.name = name;
   ci.clsid = clsid;
   ci.dll = dll;
   ci.categories = catids;
   m_components.push_back(ci);
}

void ComponentManager::RegisterComponent(const ComponentInfo& ci)
{
   m_components.push_back(ci);
}

void ComponentManager::RegisterComponent(const std::_tstring& name, const CLSID& clsid, const std::_tstring& dll)
{
   ComponentInfo ci;
   ci.name = name;
   ci.clsid = clsid;
   ci.dll = dll;
   RegisterComponent(ci);
}

std::vector<ComponentInfo> ComponentManager::GetComponents(CATID catid) const
{
   // there is probably a more efficient way to do this - like have a container with key = catid and value = vector of components
   // that is created on startup
   std::vector<ComponentInfo> records;
   for (const auto& component : m_components)
   {
      for (const auto& category_id : component.categories)
      {
         if (category_id == catid)
            records.push_back(component);
      }
   }
   return records;
}

std::_tstring XComponent::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::ManifestNotFound:    return _T("The component manifest can't be opened");
   case Reason::ManifestInvalid:     return _T("The component manifest can't be read");
   case Reason::ManifestNotWritable: return _T("The component manifest can't be written");
   case Reason::NoFactory:           return _T("The component's DLL has no factory function");
   }
   return XBaseT::GetReasonText();
}

const ComponentInfo* ComponentManager::FindComponent(CLSID clsid) const
{
   auto found = std::find_if(m_components.begin(), m_components.end(), [&clsid](const auto& component) { return component.clsid == clsid; });
   return found == m_components.end() ? nullptr : &(*found);
}

const ComponentInfo& ComponentManager::GetComponent(CLSID clsid) const
{
   const ComponentInfo* component = FindComponent(clsid);
   PRECONDITION_FOUND(component != nullptr, EAFStringFromCLSID(clsid));
   return *component;
}

bool ComponentManager::IsClassOfCategory(CLSID clsid, CATID catid) const
{
   const ComponentInfo* component_info = FindComponent(clsid);
   if (component_info == nullptr)
   {
      return false;
   }

   for (const auto& cid : component_info->categories)
   {
      if (cid == catid)
         return true;
   }
   return false;
}

template <class T>
boost::dll::detail::import_type<T> get_factory_method(const boost::dll::fs::path& lib,
   boost::dll::load_mode::type mode = boost::dll::load_mode::default_mode)
{
   using type = boost::dll::detail::import_type<T>;

   auto p = boost::dll::detail::make_shared<boost::dll::shared_library>(lib, mode);
   auto f = p->get<T*>("create_class_object");
   if (f == nullptr)
   {
      f = boost::addressof(p->get<T>("EAFGetClassObject"));
   }

   if (f == nullptr)
   {
      WBFL_THROW(WBFL::EAF::XComponent, NoFactory, { {_T("dll"), lib._tstring()} });
   }
   return type(p, f);
}

std::shared_ptr<ComponentObject> ComponentManager::CreateComponent(const ComponentInfo& component) const
{
   boost::dll::fs::path lib_path;

   try
   {
      std::filesystem::path p(component.dll);
      if (p.is_relative() && p.has_parent_path())
      {
         // relative path, convert to absolute
         p = std::filesystem::absolute(p);
      }

      if (!p.is_absolute())
      {
         auto search_folders = m_search_folders;
         if (auto* pApp = EAFGetApp())
         {
            search_folders.clear();
            for (const auto& directory : pApp->GetSearchDirectories())
            {
               search_folders.emplace_back((LPCTSTR)directory);
            }
         }
         for (const auto& folder : search_folders)
         {
            auto f = folder / p;
            if (std::filesystem::exists(f))
            {
               p = f;
               break;   
            }
         }
      }

      lib_path = p;

      // need to use our own version of import_alias. it is called get_factory_method<T>. see note above.
      //auto factory = boost::dll::import_alias<factory_t>(lib_path, "create_class_object", boost::dll::load_mode::append_decorations);
      auto factory = get_factory_method<factory_t>(lib_path, boost::dll::load_mode::default_mode);
      m_factories.push_back(factory);

      auto class_object = factory(component.clsid);
      if (class_object == nullptr)
      {
         std::_tostringstream os;
         os << _T("Object creation failed : ") << component.name << _T(", ") << EAFStringFromCLSID(component.clsid);
         WBFL::System::Logger::Error(os.str());
         WBFL_LOG(_T("EAF.Components"), Debug, _T("{}"), os.str());
      }
      return class_object;
   }
   catch (const std::exception& e) // the DLL can't be loaded, or has no factory: a component that can't be created is logged and skipped
   {
      WBFL_LOG(_T("EAF.Components"), Error, _T("{} ({}) can't be created from {}"), component.name, EAFStringFromCLSID(component.clsid), lib_path._tstring());
      WBFL::System::Logger::Exception(_T("EAF.Components"), e);
   }
   return nullptr;
}

std::shared_ptr<ComponentObject> ComponentManager::CreateComponent(const CLSID& clsid) const
{
   for (const auto& component : m_components)
   {
      if (component.clsid == clsid)
         return CreateComponent(component);
   }

   return nullptr;
}

void ComponentManager::AddSearchFolder(const std::filesystem::path& folder)
{
   const auto path = std::filesystem::absolute(folder);
   if (std::find(m_search_folders.begin(), m_search_folders.end(), path) == m_search_folders.end())
   {
      m_search_folders.push_back(path);
   }
}

void ComponentManager::Save(const std::_tstring& filename) const
{
   namespace pt = boost::property_tree;
   pt::ptree tree;
   for (const auto& component : m_components)
   {
      pt::ptree parent;
      // the manifest is UTF-8, so names and paths with non-ASCII characters survive
      parent.put("Name", WBFL::System::ToUtf8(component.name));
      parent.put("CLSID", WBFL::System::ToUtf8(EAFStringFromCLSID(component.clsid)));
      parent.put("dll", WBFL::System::ToUtf8(component.dll));
      if (!component.categories.empty())
      {
         for (const auto& category : component.categories)
         {
            pt::ptree child;
            child.put("", WBFL::System::ToUtf8(EAFStringFromCLSID(category)));
            parent.add_child("Categories.CATID", child);
         }
      }
      tree.add_child("Component", parent);
   }

   std::ofstream ofs{ std::filesystem::path(filename) };
   if (ofs.fail() || ofs.bad())
   {
      WBFL_THROW(XComponent, ManifestNotWritable, { {_T("file"), filename} });
   }
   pt::json_parser::write_json(ofs, tree);
}

void ComponentManager::Load(const std::_tstring& filename)
{

   std::filesystem::path p(filename);
   if (!p.is_absolute())
   {
      // Need a super verbose logging mode that lists all attempts to create objects
      p = std::filesystem::path(std::_tstring(EAFGetApp()->GetAppLocation().GetString()) + filename);
   }

   std::_tostringstream os;
   os << _T("Loading manifest: ") << p;
   WBFL::System::Logger::Debug(os.str());

   namespace pt = boost::property_tree;
   pt::ptree tree;
   std::ifstream ifs(p);
   if (ifs.fail())
   {
      WBFL_THROW(XComponent, ManifestNotFound, { {_T("file"), p._tstring()} });
   }

   try
   {
      pt::json_parser::read_json(ifs, tree);
   }
   catch (const pt::json_parser_error&)
   {
      WBFL_THROW(XComponent, ManifestInvalid, { {_T("file"), p._tstring()} }, std::current_exception());
   }

   for (auto c : tree)
   {
      if (c.first == std::string("Component"))
      {
         ComponentInfo component_info;
         component_info.name = WBFL::System::FromUtf8(c.second.get<std::string>("Name", ""));
         component_info.dll = WBFL::System::FromUtf8(c.second.get<std::string>("dll", ""));
         std::_tstring clsid = WBFL::System::FromUtf8(c.second.get<std::string>("CLSID", ""));
         if (FAILED(::CLSIDFromString(clsid.c_str(), &component_info.clsid)))
         {
            WBFL_THROW(XComponent, ManifestInvalid, { {_T("file"), p._tstring()}, {_T("CLSID"), clsid} });
         }

         // not every component belongs to a component category; then there is no "Categories" node
         if (auto categories = c.second.get_child_optional("Categories"))
         {
            for (const auto& ch : *categories)
            {
               std::_tstring strCatid = WBFL::System::FromUtf8(ch.second.data());
               CATID catid;
               if (FAILED(::CLSIDFromString(strCatid.c_str(), &catid)))
               {
                  WBFL_THROW(XComponent, ManifestInvalid, { {_T("file"), p._tstring()}, {_T("CATID"), strCatid} });
               }
               component_info.categories.push_back(catid);
            }
         }

         RegisterComponent(component_info);
      }
      else
      {
         WBFL_THROW(XComponent, ManifestInvalid, { {_T("file"), p._tstring()}, {_T("entry"), WBFL::System::FromUtf8(c.first)} });
      }
   }
}
