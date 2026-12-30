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

#include <memory>
#include <set>

#include <LibraryFw\LibraryFwExp.h>
#include <LibraryFw\LibraryEntry.h>
#include <System\IStructuredSave.h>
#include <System\IStructuredLoad.h>

namespace WBFL
{
   namespace Library
   {
      class LIBRARYFWCLASS LibraryManager;

      using KeyListType = std::vector<std::_tstring>;
      using KeyListIterator = KeyListType::iterator;


      /// @brief The entries of a library, and their values, at one moment. It doesn't change when the library does.
      class LibraryContents
      {
      public:
         virtual ~LibraryContents() = default;

         /// @brief Returns true if the library had the same entries with the same values. An entry that was changed and changed
         /// back isn't the same.
         virtual bool IsSame(const LibraryContents& other) const = 0;
      };

      /// @brief A abstract generic library interface for storing LibraryEntries.
      ///
      /// USAGE NOTES:
      /// If you want to reference an entry in the library at run time, you should 
      /// reference it by its pointer, NOT by entry name/key. This is because the 
      /// name of an entry can be changed arbitrarily, but its memory address can not.
      ///
      /// Conversely, at Storage time you may reference entries by their name/key.
      ///
      /// All entries use counted pointer schemes. You must make calls to AddRef/Release
      /// on the entries every time you reference the entry. LookupEntry automatically
      /// makes a call to AddRef() when it is called.
      class LIBRARYFWCLASS ILibrary : public std::enable_shared_from_this<ILibrary>
      {
      public:
         virtual ~ILibrary() = default;

         /// @brief tell library who its manager is
         virtual void SetLibraryManager(LibraryManager* pLibraryManager) = 0;

         virtual LibraryManager* GetLibraryManager() const = 0;

         /// @brief See if an entry exists in the library. Return false if not.
         virtual bool IsEntry(LPCTSTR key) const = 0;

         /// @brief Get the number of references to this entry. The entry must exist (precondition).
         virtual Uint32 GetEntryRefCount(LPCTSTR key) const = 0;

         /// @brief Returns true if entry can be edited. The entry must exist (precondition).
         virtual bool IsEditingEnabled(LPCTSTR key) const = 0;

         /// @brief set flag which enables entry to be edited. The entry must exist (precondition).
         virtual void EnableEditing(LPCTSTR key, bool enable) = 0;

         /// @brief set flag which enables all entries in the library to be edited
         virtual void EnableEditingForAll(bool enable) = 0;

         /// @brief Sets and gets the flag that enables an entry to be copied. The entry must exist (precondition).
         virtual void EnableCopy(LPCTSTR key,bool enable) = 0;
         virtual bool IsCopyingEnabled(LPCTSTR key) const = 0;

         /// @brief Add a new default entry with the given name. Returns false if unsuccessful.
         virtual bool NewEntry(LPCTSTR key) = 0;

         /// @brief Create a clone of an existing entry (named key) and create a new entry
         /// named newkey. key must be in the library and newkey must not. 
         /// Returns false if unsuccessful.
         virtual bool CloneEntry(LPCTSTR key, LPCTSTR newkey) = 0;

         /// @brief Create a polymorphic clone of a library entry into this library.
         /// newentry must have the type of the library's entries (precondition).
         /// Returns false if newkey is not a unique name
         virtual bool  AddEntry(const LibraryEntry& rnewentry, LPCTSTR newkey) = 0;

         /// @brief Factory function to create an external polymorphic clone of a library entry. 
         /// You are responsible for deleting it.
         virtual std::unique_ptr<LibraryEntry> CreateEntryClone(LPCTSTR key) const = 0;

         /// @brief Open the editing interface for the given entry. Returns the following
         /// possible values:
         enum class EntryEditOutcome { Ok,            // Successful edit
                                 NotFound,      // Entry not found
                                 Cancelled,     // User cancelled edit
                                 RenameFailed}; // Rename failed because user tried to rename
                                                // the entry to a name that already is
                                                // in the library or is reserved. Name rejected but other
                                                // edits retained.
                           
         virtual EntryEditOutcome EditEntry( LPCTSTR key,UINT nPage=0) = 0;

         /// @brief Rename an entry
         virtual bool RenameEntry( LPCTSTR oldKey, LPCTSTR newKey) = 0;

         /// @brief Remove an entry. Returns the following possible values:
         enum class EntryRemoveOutcome {Ok,            // Successful edit
                                   NotFound,      // Entry not found
                                   Referenced};   // Entry has outstanding references and cannot be removed

         virtual EntryRemoveOutcome RemoveEntry( LPCTSTR key ) = 0;

         /// @brief Remove all entries. This unconditionally clears every entry, even
         /// those with outstanding references (see AddRef/Release/GetRefCount) --
         /// unlike RemoveEntry(), this does not refuse to remove a referenced entry.
         /// If any cleared entry still has outstanding references, a Debug record is
         /// logged (category WBFL.LibraryFw); this does not stop or alter the clear.
         virtual void RemoveAll() = 0;

         /// @brief Save to structured storage
         virtual bool SaveMe(WBFL::System::IStructuredSave* pSave) = 0;

         /// @brief Load from structured storage
         virtual bool LoadMe(WBFL::System::IStructuredLoad* pLoad) = 0;

         /// @brief Change the display name of the library.
         virtual void SetDisplayName(LPCTSTR name) = 0;

         /// @brief Get the display name of the library
         virtual std::_tstring GetDisplayName() const = 0;

         /// @brief Get the identification name of the library
         virtual std::_tstring GetIdName() const = 0;

         /// @brief Generate a name that's guaranteed not to be in the library
         virtual std::_tstring GetUniqueEntryName(LPCTSTR lpszBaseName=_T("New Entry-")) const = 0; 

         /// @brief return a list of the names of all entries in the library.
         virtual void KeyList(KeyListType& rList) const = 0;

         /// @brief Get the number of entries in the library
         virtual IndexType GetCount( ) const = 0;

         /// @brief Returns the minimum number of required library entires
         virtual IndexType GetMinCount() const = 0;

         /// @brief Finds an entry by its key
         /// Returns nullptr if there is no entry with this key.
         /// DOES NOT INCREASE REFERENCE COUNT!
         virtual const LibraryEntry* FindEntry(LPCTSTR key) const  = 0;


         /// @brief Is the library empty?
         virtual bool IsEmpty( ) const = 0;

         /// @brief Returns true if this is an old library that is no longer used
         virtual bool IsDepreciated() const = 0;

         virtual std::set<std::_tstring> GetReservedNamesList() const = 0;
         virtual void AddReservedName(LPCTSTR strName) = 0;
         virtual bool IsReservedName(LPCTSTR strName) const = 0;

         /// @brief Returns what is in the library now, for Undo. Only the entries that changed since the last time are copied.
         virtual std::shared_ptr<const LibraryContents> GetContents() const = 0;

         /// @brief Puts back earlier contents of this library (precondition). Entries keep their address, their observers and the
         /// count of their uses, also those that were deleted in between. The observers aren't notified: the application has to
         /// put back its own data that goes with the entries, such as their names.
         /// Returns the entries that have other values or another name than before.
         virtual std::vector<const LibraryEntry*> SetContents(const LibraryContents& contents) = 0;
      };
   };
};
