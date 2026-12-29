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

#pragma once

#include <algorithm>
#include <map>
#include <System\Logger.h>
#include <set>

#include <memory>

#include <Checks.h>
#include <LibraryFw\ILibrary.h>
#include <LibraryFw\LibraryHints.h>
#include <System\IStructuredSave.h>
#include <System\IStructuredLoad.h>
#include <System\XStructuredLoad.h>
#include <System\XProgrammingError.h>
#include <System\CheckedRead.h>
#include <System\Flags.h>

namespace WBFL
{
   namespace Library
   {
      class LIBRARYFWCLASS LibraryManager;

      /// @brief This class provides a generic interface for storing LibraryEntries
      template<class T,IndexType MIN_COUNT>
      class Library : public ILibrary
      {
      public:
         Library() = delete;
         Library(const Library&) = delete;

         /// @brief Constructor
         /// idName must be a unique name (to other libraries added to a manager) and
         /// must not contain any whitespace.
         /// displayName is a name fit to be displayed by an editor
         Library(LPCTSTR idName, LPCTSTR displayName, bool bIsDepreciated = false):
         m_IdName( idName ),
         m_DisplayName(displayName),
         m_bIsDepreciated(bIsDepreciated)
         {
         }

         virtual ~Library() = default;

         Library& operator=(const Library&) = delete;

         void SetLibraryManager(LibraryManager* pLibraryManager)
         {
            m_pLibraryManager = pLibraryManager;
         }


         LibraryManager* GetLibraryManager() const
         {
            return m_pLibraryManager;
         }

         /// @brief Add a new default entry with the given name. Returns false if 
         /// unsuccessful, which likely means that an entry with the same name
         /// already exists.
         bool NewEntry(LPCTSTR key)
         {
            if (GetLibraryManager() == nullptr)
            {
               WBFL_LOG(_T("WBFL.LibraryFw"), Debug, _T("NewEntry() called before this Library was registered via LibraryManager::AddLibrary() -- this entry's GetLibrary() will return nullptr"));
            }

            if (!IsNameAvailable(key))
            {
               return false;
            }

            Insert(key, std::make_shared<T>());
            return true;
         }

         /// @brief Add an entry based on another. key must be unique. Returns false if failed.
         bool AddEntry( const T& rNewValue, LPCTSTR key, bool bAddRef = false )
         {
            if (GetLibraryManager() == nullptr)
            {
               WBFL_LOG(_T("WBFL.LibraryFw"), Debug, _T("AddEntry() called before this Library was registered via LibraryManager::AddLibrary() -- this entry's GetLibrary() will return nullptr"));
            }

            if (!IsNameAvailable(key))
            {
               return false;
            }

            LibItem item(std::make_shared<T>(rNewValue));
            if (bAddRef)
            {
               item->AddRef();
            }
            Insert(key, item);
            return true;
         }

         /// @brief Create a clone of an existing entry (named key) and create a new entry
         /// named newkey. key must be in the library and newkey must not. 
         /// Returns false if unsuccessful.
         bool CloneEntry(LPCTSTR key, LPCTSTR newkey)
         {
            if (GetLibraryManager() == nullptr)
            {
               WBFL_LOG(_T("WBFL.LibraryFw"), Debug, _T("CloneEntry() called before this Library was registered via LibraryManager::AddLibrary() -- the new entry's GetLibrary() will return nullptr"));
            }

            const T* pentry = FindEntryPrv(key);
            if (pentry == nullptr || !IsNameAvailable(newkey))
            {
               return false;
            }

            Insert(newkey, std::make_shared<T>(*pentry));
            return true;
         }


         /// @brief Open the editing interface for the given entry. 
         ILibrary::EntryEditOutcome EditEntry( LPCTSTR key,UINT nPage=0 )
         {
            T* pentry = FindEntryPrv(key);
            if (!pentry)
            {
               // Attempting to edit an unknown entry - not good form.
               return ILibrary::EntryEditOutcome::NotFound;
            }

            const std::_tstring oldName(key); // key can be the entry's own name, which changes when the entry is edited
            if (!pentry->Edit(pentry->IsEditingEnabled(),nPage))
            {
               return ILibrary::EntryEditOutcome::Cancelled;
            }

            auto hint = Hint_EntryEdited;
            std::_tstring name = pentry->GetName();
            if (name != oldName)
            {
               // must delete old location and move it to a new one
               if (!this->RenameEntry(oldName.c_str(), name.c_str()))
               {
                  // The user gave the entry a name that already exists or is reserved - too bad.
                  // The entry keeps its name, because it must match its key, and the other edits.
                  pentry->SetName(oldName.c_str());
                  pentry->Notify(Hint_EntryEdited);
                  return ILibrary::EntryEditOutcome::RenameFailed;
               }

               WBFL::System::SetFlags(hint, Hint_EntryRenamed);
            }

            pentry->Notify(hint);
            return ILibrary::EntryEditOutcome::Ok;
         }

         /// @brief Return a pointer to an entry based on its key. Returns zero if failed.
         /// NOTE: this call causes a call to AddRef() for the given entry. You must
         ///       call Release() on the entry when you are done with it.
         const T*  LookupEntry( LPCTSTR key) const
         {
            auto found = m_EntryList.find(key);
            if (found == m_EntryList.end())
            {
               return nullptr;
            }

            found->second->AddRef();     // increment reference count
            return found->second.get();
         }

         /// @brief get the key of an existing entry in the library
         bool GetEntryKey( const T& rValue, std::_tstring& rkey ) const
         {
            // linear search to compare pointers
            for (const auto& [name, item] : m_EntryList)
            {
               if (&rValue == item.get())
               {
                  rkey = name;
                  return true;
               }
            }
            return false;      
         }

         /// @brief Update an existing entry by copying another to it.
         bool UpdateEntry( const T& rNewValue, LPCTSTR key )
         {
            T* pentry = FindEntryPrv(key);
            if (!pentry || pentry==&rNewValue)
            {
               // Attempting to edit an unknown entry - not good form.
               return false;
            }

            // copy new entry over top of existing - keep existing name and library though
            const std::_tstring name(key); // key can be the entry's own name, which the assignment changes
            *pentry = rNewValue;
            pentry->SetName(name.c_str());
            pentry->SetLibrary(this);

            pentry->Notify(Hint_EntryEdited);
            return true;
         }

         /// @brief Rename an entry
         bool RenameEntry( LPCTSTR oldKey, LPCTSTR newKey)
         {
            auto found = m_EntryList.find(oldKey);
            if (found == m_EntryList.end() || !IsNameAvailable(newKey))
            {
               return false;
            }

            // must continue to use same pointer
            LibItem item = found->second;
            m_EntryList.erase(found);
            item->SetName(newKey);
            m_EntryList.insert(typename EntryList::value_type(newKey, item));

            item->Notify(Hint_EntryRenamed);
            return true;
         }

         /// @brief Remove an entry. 
         ILibrary::EntryRemoveOutcome RemoveEntry( LPCTSTR key )
         {
            auto found = m_EntryList.find(key);
            if (found == m_EntryList.end())
            {
               return ILibrary::EntryRemoveOutcome::NotFound;
            }

            if (0 < found->second->GetRefCount())
            {
               return ILibrary::EntryRemoveOutcome::Referenced;
            }

            m_EntryList.erase(found);
            return ILibrary::EntryRemoveOutcome::Ok;
         }

         /// @brief Remove all entries. This unconditionally clears every entry, even
         /// those with outstanding references -- unlike RemoveEntry(), this does not
         /// refuse to remove a referenced entry. If any cleared entry still has
         /// outstanding references, a Debug record is logged (category WBFL.LibraryFw);
         /// this does not stop or alter the clear.
         void RemoveAll()
         {
            bool bAnyReferenced = std::any_of(m_EntryList.begin(), m_EntryList.end(), [](const auto& entry) {return 0 < entry.second->GetRefCount(); });
            if (bAnyReferenced)
            {
               WBFL_LOG(_T("WBFL.LibraryFw"), Debug, _T("RemoveAll() is clearing one or more entries that still have outstanding references"));
            }

            m_EntryList.clear();
         }

         /// @brief Save to structured storage
         bool SaveMe(WBFL::System::IStructuredSave* pSave)
         {
            // not much data for a library
            pSave->BeginUnit(_T("LIBRARY"), 1.0);
            pSave->Property(_T("LIBRARY_ID_NAME"), m_IdName.c_str());
            pSave->Property(_T("LIBRARY_DISPLAY_NAME"), m_DisplayName.c_str());
            for (const auto& [name, item] : m_EntryList)
            {
               pSave->BeginUnit(_T("LIBRARY_ENTRY"),1.0);
               pSave->Property(_T("ENTRY_KEY"), name.c_str());

               item->SaveMe(pSave);

               pSave->EndUnit();
            }
            pSave->EndUnit();
            return true;
         }

         /// @brief Load from structured storage
         bool LoadMe(WBFL::System::IStructuredLoad* pLoad)
         {
            // load library and its entries
            if (!pLoad->BeginUnit(_T("LIBRARY")))
            {
               return false;
            }

            if (pLoad->GetVersion() != 1.0)
            {
               THROW_LOAD(BadVersion,pLoad);
            }

            WBFL::System::Read(pLoad, _T("LIBRARY_ID_NAME"), &m_IdName);
            WBFL::System::Read(pLoad, _T("LIBRARY_DISPLAY_NAME"), &m_DisplayName);

            while (pLoad->BeginUnit(_T("LIBRARY_ENTRY")))
            {
               auto key = WBFL::System::Read<std::_tstring>(pLoad, _T("ENTRY_KEY"));

               LibItem itm(std::make_shared<T>());
               itm->SetLibrary(this);
               try
               {
                  if (!itm->LoadMe(pLoad))
                  {
                     THROW_LOAD(BadRead,pLoad);
                  }
               }
               catch (const WBFL::System::XProgrammingError& e)
               {
                  // The entry's data refused a value from the file, such as a negative dimension. A file with such a value is a
                  // damaged file, not a mistake in the program. The log says which entry and value it was.
                  WBFL::System::XStructuredLoad load(WBFL::System::XStructuredLoad::Reason::BadValue, _T(__FILE__), __LINE__,
                     WBFL::System::XStructuredLoad::LocationOf(pLoad), std::current_exception());
                  load.AddContext(_T("library"), m_IdName);
                  load.AddContext(_T("entry"), key);
                  load.AddContext(_T("value"), e.GetValues());
                  throw load;
               }

               // the key must match the entry's name, and there can't be two entries with the same key
               if (itm->GetName() != key || !m_EntryList.insert(EntryList::value_type(key,itm)).second)
               {
                  THROW_LOAD(InvalidFileFormat,pLoad);
               }

               if (!pLoad->EndUnit())
               {
                  THROW_LOAD(InvalidFileFormat,pLoad); // coverage: StructuredLoadXml::EndUnit throws, it never returns false
               }
            }

            if(!pLoad->EndUnit())
            {
               THROW_LOAD(InvalidFileFormat,pLoad); // coverage: StructuredLoadXml::EndUnit throws, it never returns false
            }

            return true;
         }


         /// @brief Change the display name of the library.
         void SetDisplayName(LPCTSTR name)
         {
            m_DisplayName = name;
         }

         /// @brief Get the name of the library
         std::_tstring GetDisplayName() const
         {
            return m_DisplayName;
         }

         /// @brief Get the identification name of the library
         std::_tstring GetIdName() const
         {
            return m_IdName;
         }

         /// @brief return a list of the names of all entries in the library.
         void KeyList(KeyListType& rList) const
         {
            rList.clear();
            for( const auto& [name,item] : m_EntryList)
            {
               rList.emplace_back(name);
            }
         }

         /// @brief Get the number of entries in the library
         IndexType GetCount( ) const
         {
            return m_EntryList.size();
         }

         IndexType GetMinCount() const
         {
            return MIN_COUNT;
         }

         /// @brief Returns true when the library is empty
         bool IsEmpty( ) const
         {
            return m_EntryList.size() == 0;
         }

         bool IsDepreciated() const
         {
            return m_bIsDepreciated;
         }

         /// @brief Finds an entry by its key
         /// Returns nullptr if there is no entry with this key.
         /// DOES NOT INCREASE REFERENCE COUNT!
         const LibraryEntry* FindEntry(LPCTSTR key) const
         {
            auto found = m_EntryList.find(key);
            return found == m_EntryList.end() ? nullptr : found->second.get();
         }

         /// @brief See if an entry exists in the library
         bool IsEntry(LPCTSTR key) const 
         {
            return m_EntryList.find(key) != m_EntryList.end();
         }

         /// @brief Get the number of references to this entry
         Uint32 GetEntryRefCount(LPCTSTR key) const
         {
            return GetEntry(key).GetRefCount();
         }

         virtual void EnableCopy(LPCTSTR key,bool enable)
         {
            GetEntry(key).EnableCopying(enable);
         }

         virtual bool IsCopyingEnabled(LPCTSTR key) const
         {
            return GetEntry(key).IsCopyingEnabled();
         }

         /// @brief Returns true if entry can be edited
         virtual bool IsEditingEnabled(LPCTSTR key) const
         {
            return GetEntry(key).IsEditingEnabled();
         }

         /// @brief set flag which enables entry to be edited
         virtual void EnableEditing(LPCTSTR key, bool enable) 
         {
            GetEntry(key).EnableEditing(enable);
         }

         /// @brief set flag which enables all entries in the library to be edited
         virtual void EnableEditingForAll(bool enable)
         {
            for(auto& entry : m_EntryList)
            {
               entry.second->EnableEditing(enable);
            }
         }

         /// @brief Generate a name that's guaranteed not to be in the library
         std::_tstring GetUniqueEntryName(LPCTSTR lpszBaseName=_T("New Entry-")) const 
         {
            // name will be in the form on lpszBaseNamenn where nn is some number.
            for (int i = 0; true; i++)
            {
               std::_tostringstream sstr;
               sstr << lpszBaseName << i;
               std::_tstring name(sstr.str());
               if (IsNameAvailable(name.c_str()))
               {
                  return name;
               }
            }
         }

         /// @brief Create a polymorphic clone of a library entry into this library. 
         /// newentry must have the type of the library's entries (precondition).
         /// Returns false if newkey is not a unique name
         virtual bool AddEntry(const LibraryEntry& newentry, LPCTSTR newkey)
         {
            const T* pent = dynamic_cast<const T*>(&newentry);
            PRECONDITIONX(pent != nullptr, _T("The entry must have the type of the library's entries"));
            return AddEntry(*pent, newkey, false);
         }

         /// @brief Factory function to create an external polymorphic clone of a library entry. 
         /// You are responsible for deleting it.
         virtual std::unique_ptr<LibraryEntry> CreateEntryClone(LPCTSTR key) const
         {
            auto found = m_EntryList.find(key);
            if (found == m_EntryList.end())
            {
               return nullptr;
            }

            std::unique_ptr<LibraryEntry> newEntry(std::make_unique<T>(*found->second));
            newEntry->SetLibrary(this);
            return newEntry;
         }

         std::set<std::_tstring> GetReservedNamesList() const
         {
            return m_ReservedNamesList;
         }

         void AddReservedName(LPCTSTR strName)
         {
            m_ReservedNamesList.insert( strName );
         }

         bool IsReservedName(LPCTSTR strName) const
         {
            std::set<std::_tstring>::const_iterator found = m_ReservedNamesList.find(strName);
            return (found == m_ReservedNamesList.end() ? false : true);
         }

      protected:
         std::_tstring m_IdName;
         std::_tstring m_DisplayName;
         bool m_bIsDepreciated;
         LibraryManager* m_pLibraryManager = nullptr;

         using LibItem = std::shared_ptr<T>;
         using EntryList = typename std::map<std::_tstring, LibItem>;

         EntryList m_EntryList;

         std::set<std::_tstring> m_ReservedNamesList;

         /// @brief Returns true if a new entry can have this name: it isn't taken or reserved
         bool IsNameAvailable(LPCTSTR name) const
         {
            return !IsReservedName(name) && !IsEntry(name);
         }

         /// @brief Adds an entry of this library with a name that is available
         void Insert(LPCTSTR key, LibItem item)
         {
            item->SetName(key);
            item->SetLibrary(this);
            m_EntryList.insert(typename EntryList::value_type(key, item));
         }

         /// @brief Returns the entry with this key. The entry must exist (precondition).
         T& GetEntry(LPCTSTR key) const
         {
            auto found = m_EntryList.find(key);
            PRECONDITION_FOUND(found != m_EntryList.end(), std::_tstring(key));
            return *found->second;
         }

         /// @brief Return a non-const pointer to an entry based on its key. Returns zero if failed
         T*  FindEntryPrv( LPCTSTR key)
         {
            // if the name is on the reserved list, get outta here
            if ( IsReservedName(key) )
            {
               return nullptr;
            }

            auto found = m_EntryList.find(key);
            return found == m_EntryList.end() ? nullptr : found->second.get();
         }
      };
   };
};
