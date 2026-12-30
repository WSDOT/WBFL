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

#include <functional>
#include <vector>
#include <memory>
#include <LibraryFw\LibraryFwExp.h>
#include <LibraryFw\ILibrary.h>
#include <chrono>

namespace WBFL
{
   namespace Library
   {
      struct LIBRARYFWCLASS EntryUsageRecord
      {
         std::_tstring LibName;   // name of the library the contains the entry
         std::_tstring EntryName; // name of the library entry
         bool bEditable;        // true if the entry can be edited

         // Intentionally compares LibName only (groups records by library). Do NOT
         // change to = default -- a defaulted operator< does a full lexicographic
         // compare of all 3 fields, which is not the same ordering.
         bool operator<(const EntryUsageRecord& other) const
         {
            return LibName < other.LibName;
         }

         // Not defaulted: not every project that transitively includes this header
         // builds at /std:c++20 (defaulting comparison operators requires it -- MSVC
         // C7589), e.g. BEToolbox.vcxproj and PGSuper\KDOTExport\KDOTExport.vcxproj.
         bool operator==(const EntryUsageRecord& other) const
         {
            return (LibName == other.LibName)
               && (EntryName == other.EntryName)
               && (bEditable == other.bEditable);
         }
      };

      /// @brief keeps a list of all current libraries
      /// This class provides a container for all defined system libraries
      class LIBRARYFWCLASS LibraryManager
      {
      public:
         LibraryManager() = default;
         LibraryManager(const LibraryManager&) = delete;
         virtual ~LibraryManager() = default;

         LibraryManager& operator=(const LibraryManager&) = delete;

         /// @brief Add a new library to the list. The library manager takes ownership of
         /// the pointer and will delete it. Hence, you must create the library on
         /// the heap. The library's id name must be unique in the manager (precondition).
         ///
         /// Call this BEFORE adding any entries to pLibrary. An entry's back-pointer
         /// to its owning library (LibraryEntry::GetLibrary()) is captured from
         /// pLibrary at the moment the entry is added; if an entry is added before
         /// pLibrary is registered here, that entry's GetLibrary() will return
         /// nullptr permanently, even after this call.
         IndexType AddLibrary(ILibrary* pLibrary);

         /// @brief Get manager's name
         std::_tstring GetName() const;

         /// @brief Set manager's name
         void SetName(LPCTSTR name);

         /// @brief Get the identifier name of a library based on its index. The index must be less than the library count (precondition).
         std::_tstring GetLibraryIdName(IndexType index) const;

         /// @brief Get the display name of a library based on its index. The index must be less than the library count (precondition).
         std::_tstring GetLibraryDisplayName(IndexType index) const;

         /// @brief Get a pointer to a library based on its index. The index must be less than the library count (precondition).
         ILibrary* GetLibrary(IndexType index);
         const ILibrary* GetLibrary(IndexType index) const;

         /// @brief Finds a library by its display name; nullptr if there is no such library
         ILibrary* FindLibrary(LPCTSTR displayName);
         const ILibrary* FindLibrary(LPCTSTR displayName) const;

         /// @brief Finds the index of a library by its display name
         /// Returns INVALID_INDEX if there is no such library.
         IndexType FindIndex(LPCTSTR displayName) const;

         /// @brief Clears all entries from all contained libraries. This function can
         /// be dangerous because it will try to delete entries regardless if
         /// they have outstanding references (see ILibrary::RemoveAll(), which this
         /// calls for every library -- a Debug record is logged per library if any
         /// cleared entry still has outstanding references).
         virtual void ClearAllEntries();

         /// @brief Clears libraries from collection. Calls ClearAllEntries() first,
         /// so the same outstanding-reference Debug record applies here too.
         virtual void ClearLibraries();

         /// @brief set flags to enable (or disable) editing for all entries in all libraries
         virtual void EnableEditingForAllEntries(bool enable);

         /// @brief Save to structured storage
         virtual bool SaveMe(WBFL::System::IStructuredSave* pSave);

         /// @brief Load from structured storage. This function will load the library. It
         /// should only be called once during the lifetime of this class.
         virtual bool LoadMe(WBFL::System::IStructuredLoad* pLoad);

         /// @brief Get number of libraries in manager
         IndexType GetLibraryCount() const;

         bool IsDepreciated(IndexType idx) const;

         std::chrono::system_clock::time_point GetTimeStamp() const;

         std::vector<EntryUsageRecord> GetInUseLibraryEntries() const;

         /// @brief Makes a change to the library entries. name is the name of the change in the Undo list.
         using ChangeHandler = std::function<void(const std::_tstring& name, const std::function<void()>& change)>;

         /// @brief Sets what makes the changes, so an application with an Undo list can record them. The handler must call the change
         /// it is given, once. It can throw, when the change isn't accepted, after it has put back the contents.
         ///
         /// The functions of the libraries that change entries go through it. Loading, RemoveAll and enabling the editing of entries don't.
         /// Without a handler, a change is just made.
         void SetChangeHandler(ChangeHandler handler);

         /// @brief Makes several changes to library entries one change, with one name.
         void Change(const std::_tstring& name, const std::function<void()>& change);

         /// @brief What is in each library, in the order of their indices
         using Contents = std::vector<std::shared_ptr<const LibraryContents>>;

         /// @brief Returns what is in the libraries now, for Undo
         Contents GetContents() const;

         /// @brief Puts back earlier contents, and returns the entries that have other values or another name than before (see ILibrary::SetContents).
         std::vector<const LibraryEntry*> SetContents(const Contents& contents);

      protected:
         using LibraryEntryType = std::shared_ptr<ILibrary>;
         using LibraryContainerType = std::vector<LibraryEntryType>;
         LibraryContainerType m_Libraries;

         std::chrono::system_clock::time_point m_LastSavedTime = std::chrono::system_clock::now();

      private:
         std::_tstring m_Name = _T("");
         ChangeHandler m_ChangeHandler;
      };
   };
};
