///////////////////////////////////////////////////////////////////////
// LibraryFW - Framework for implementing library features in programs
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

#include <LibraryFw\LibraryFwLib.h>

#include <LibraryFw\LibraryManager.h>

#include <System\IStructuredSave.h>
#include <System\IStructuredLoad.h>
#include <System\XStructuredLoad.h>
#include <System\CheckedRead.h>
#include <System\DateTime.h>

#include <algorithm>

using namespace WBFL::Library;

void LibraryManager::SetName(LPCTSTR name) 
{
   m_Name =name;
}

std::_tstring LibraryManager::GetName() const
{
   return m_Name;
}

IndexType LibraryManager::AddLibrary(ILibrary* pLibrary)
{
   PRECONDITION_NOT_NULL(pLibrary);
   PRECONDITIONX(std::none_of(m_Libraries.begin(), m_Libraries.end(), [&](const auto& library) {return library->GetIdName() == pLibrary->GetIdName(); }), _T("Libraries must have unique id names"));
   pLibrary->SetLibraryManager(this);

   m_Libraries.emplace_back(pLibrary);
   return m_Libraries.size()-1;
}

IndexType LibraryManager::GetLibraryCount() const
{
   return m_Libraries.size();
}

bool LibraryManager::IsDepreciated(IndexType idx) const
{
   const ILibrary* pLib = GetLibrary(idx);
   return pLib->IsDepreciated();
}

std::chrono::system_clock::time_point LibraryManager::GetTimeStamp() const
{
   return m_LastSavedTime;
}

std::_tstring LibraryManager::GetLibraryIdName(IndexType index) const
{
   return GetLibrary(index)->GetIdName();
}

std::_tstring LibraryManager::GetLibraryDisplayName(IndexType index) const
{
   return GetLibrary(index)->GetDisplayName();
}

ILibrary* LibraryManager::GetLibrary(IndexType index)
{
   PRECONDITION_INDEX(index, m_Libraries.size());
   return m_Libraries[index].get();
}

const ILibrary* LibraryManager::GetLibrary(IndexType index) const
{
   PRECONDITION_INDEX(index, m_Libraries.size());
   return m_Libraries[index].get();
}

ILibrary* LibraryManager::FindLibrary(LPCTSTR displayName)
{
   std::_tstring name(displayName);
   for(auto& library : m_Libraries)
   {
      if (library->GetDisplayName() == name)
      {
         return library.get();
      }
   }
   return nullptr;
}


const ILibrary* LibraryManager::FindLibrary(LPCTSTR displayName) const
{
   std::_tstring name(displayName);
   for (const auto& library : m_Libraries)
   {
      if (library->GetDisplayName() == name)
      {
         return library.get();
      }
   }
   return nullptr;
}

IndexType LibraryManager::FindIndex(LPCTSTR displayName) const
{
   IndexType idx = 0;
   std::_tstring name(displayName);
   for(const auto& library : m_Libraries)
   {
      if (library->GetDisplayName() == name)
      {
         return idx;
      }
      idx++;
   }
   return INVALID_INDEX;
}

void LibraryManager::ClearAllEntries()
{
   std::for_each(m_Libraries.begin(), m_Libraries.end(), [](auto& library) {library->RemoveAll(); });
}

void LibraryManager::ClearLibraries()
{
   ClearAllEntries();
   m_Libraries.clear();
}


void LibraryManager::EnableEditingForAllEntries(bool enable)
{
   std::for_each(m_Libraries.begin(), m_Libraries.end(), [&enable](auto& library) {library->EnableEditingForAll(enable); });
}

void LibraryManager::SetChangeHandler(ChangeHandler handler)
{
   m_ChangeHandler = std::move(handler);
}

void LibraryManager::Change(const std::_tstring& name, const std::function<void()>& change)
{
   if (m_ChangeHandler)
   {
      m_ChangeHandler(name, change);
   }
   else
   {
      change();
   }
}

LibraryManager::Contents LibraryManager::GetContents() const
{
   Contents contents;
   for (const auto& library : m_Libraries)
   {
      contents.push_back(library->GetContents());
   }
   return contents;
}

std::vector<const LibraryEntry*> LibraryManager::SetContents(const Contents& contents)
{
   PRECONDITION(contents.size() == m_Libraries.size());
   std::vector<const LibraryEntry*> changed;
   for (IndexType i = 0; i < contents.size(); i++)
   {
      if (!m_Libraries[i]->GetContents()->IsSame(*contents[i]))
      {
         const auto entries = m_Libraries[i]->SetContents(*contents[i]);
         changed.insert(changed.end(), entries.begin(), entries.end());
      }
   }
   return changed;
}

std::vector<EntryUsageRecord> LibraryManager::GetInUseLibraryEntries() const
{
   std::vector<EntryUsageRecord> records;

   for(const auto& library : m_Libraries)
   {
      std::_tstring strLibName = library->GetDisplayName();

      KeyListType key_list;
      library->KeyList(key_list);
      for(auto& key : key_list)
      {
         const LibraryEntry* pEntry = library->FindEntry(key.c_str());
         if ( 0 < pEntry->GetRefCount() )
         {
            EntryUsageRecord record;
            record.LibName = strLibName;
            record.EntryName = pEntry->GetName();
            record.bEditable = pEntry->IsEditingEnabled();

            records.push_back(record);
         }
      }
   }

   return records;
}

bool LibraryManager::SaveMe(WBFL::System::IStructuredSave* pSave)
{
   // not much data for a library manager 
   pSave->BeginUnit(_T("LIBRARY_MANAGER"), 2.0);

   pSave->Property(_T("TimeStamp"),WBFL::System::ToSecondsSince1901(std::chrono::system_clock::now()));
   for(auto& library : m_Libraries)
   {
      if ( !library->IsDepreciated() )
      {
         // only save the library if it is not depreciated
         pSave->BeginUnit(_T("LIBRARY_MANAGER_ENTRY"),1.0);
         pSave->Property(_T("LIBRARY_NAME"), library->GetIdName().c_str());

         library->SaveMe(pSave);

         pSave->EndUnit();
      }
   }
   pSave->EndUnit();
   return true;
}

bool LibraryManager::LoadMe(WBFL::System::IStructuredLoad* pLoad)
{
   // load library and its entries
   if (!pLoad->BeginUnit(_T("LIBRARY_MANAGER")))
   {
      THROW_LOAD(InvalidFileFormat,pLoad);
   }

   Float64 version = pLoad->GetVersion();
   if ( version < 1.0 || 2.0 < version )
   {
      THROW_LOAD(BadVersion,pLoad);
   }

   m_LastSavedTime = std::chrono::system_clock::now();
   if ( 2.0 <= version )
   {
      // beginning with version 2, a time stamp was added
      auto time = WBFL::System::ReadOptional<Int64>(pLoad,_T("TimeStamp")); // 64 bits: more than 32 bits hold from February 6, 2037
      if ( time.has_value() )
      {
         if ( time.value() < 0 || WBFL::System::MaxSecondsSince1901 < time.value() )
         {
            const std::_tstring text = std::to_tstring(time.value());
            WBFL::System::ThrowLoadError(WBFL::System::XStructuredLoadReason::BadValue,pLoad,_T("TimeStamp"),&text,_T("seconds since 1901"),std::source_location::current());
         }
         m_LastSavedTime = WBFL::System::FromSecondsSince1901(time.value());
      }
   }

   for (auto it = m_Libraries.begin(); it != m_Libraries.end(); it++)
   {
      if ( !pLoad->BeginUnit(_T("LIBRARY_MANAGER_ENTRY")) )
      {
         break; // the file has fewer libraries than the library manager (it was saved before the others were added)
      }

      auto key = WBFL::System::Read<std::_tstring>(pLoad,_T("LIBRARY_NAME"));

      // The current library in the library manager and the library data in the file don't match up
      // if a library has been depreciated, because its data isn't in the file.
      // Skip depreciated libraries until there is a match between the data and the library manager.
      while ( key != (*it)->GetIdName() )
      {
         if ( !(*it)->IsDepreciated() )
         {
            // the names don't match and the library isn't depreciated... 
            // something is wrong with the data
            THROW_LOAD(InvalidFileFormat,pLoad);
         }

         it++; // next library
         if ( it == m_Libraries.end() )
         {
            // we ran out of libraries so the data can't be read (so the data is unknown)
            THROW_LOAD(InvalidFileFormat,pLoad);
         }
      }

      if ( !(*it)->LoadMe(pLoad) )
      {
         THROW_LOAD(BadRead,pLoad);
      }

      if ( !pLoad->EndUnit() )
      {
         THROW_LOAD(InvalidFileFormat,pLoad); // coverage: StructuredLoadXml::EndUnit throws, it never returns false
      }
   }

   if ( !pLoad->EndUnit() )
   {
      THROW_LOAD(InvalidFileFormat,pLoad); // coverage: StructuredLoadXml::EndUnit throws, it never returns false
   }

   return true;
}
