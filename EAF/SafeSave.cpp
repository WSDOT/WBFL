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
#include <EAF\SafeSave.h>
#include <System\Logger.h>
#include <format>

using namespace WBFL::EAF;

namespace
{
   // Deletes the temporary file when the save ends, however it ends, unless it has been moved into place
   class TemporaryFile
   {
   public:
      explicit TemporaryFile(std::filesystem::path path) : m_Path(std::move(path)) {}
      ~TemporaryFile()
      {
         if (!m_Path.empty())
         {
            ::DeleteFile(m_Path.c_str()); // nothing more can be done if it fails; it's only a stray temporary file
         }
      }
      TemporaryFile(const TemporaryFile&) = delete;
      TemporaryFile& operator=(const TemporaryFile&) = delete;

      const std::filesystem::path& GetPath() const { return m_Path; }
      void Release() { m_Path.clear(); }

   private:
      std::filesystem::path m_Path;
   };

   void LogFailure(LPCTSTR what, const std::filesystem::path& file, DWORD error)
   {
      WBFL_LOG(SafeSaveLogCategory, Warning, _T("{} {} (system error {})"), what, file.native(), error);
   }
}

SafeSaveResult WBFL::EAF::SafeSave(const std::filesystem::path& file, const std::function<bool(const std::filesystem::path& temporaryFile)>& write)
{
   PRECONDITION(!file.empty());
   PRECONDITION(static_cast<bool>(write));

   const std::filesystem::path target = std::filesystem::absolute(file);

   DWORD attributes = ::GetFileAttributes(target.c_str());
   bool bExists = (attributes != INVALID_FILE_ATTRIBUTES);
   if (bExists && (attributes & FILE_ATTRIBUTE_READONLY))
   {
      WBFL_LOG(SafeSaveLogCategory, Warning, _T("Can't save {}: the file is read-only"), target.native());
      return SafeSaveResult::ReadOnly;
   }

   // The temporary file goes in the same folder: ReplaceFile and MoveFileEx are only atomic on one volume, and
   // writers that store paths relative to the file (collaboration files, mapping tables) see the right folder
   std::filesystem::path folder = target.parent_path();
   TCHAR szTemporaryFile[MAX_PATH];
   if (::GetTempFileName(folder.c_str(), _T("~"), 0, szTemporaryFile) == 0)
   {
      LogFailure(_T("Can't make a temporary file to save"), target, ::GetLastError());
      return SafeSaveResult::CantCreateTemporaryFile;
   }
   TemporaryFile temporaryFile(szTemporaryFile);

   if (!write(temporaryFile.GetPath()))
   {
      WBFL_LOG(SafeSaveLogCategory, Warning, _T("Saving {} failed; the file is unchanged"), target.native());
      return SafeSaveResult::WriteFailed;
   }

   BOOL bReplaced = bExists ?
      ::ReplaceFile(target.c_str(), temporaryFile.GetPath().c_str(), nullptr, REPLACEFILE_IGNORE_MERGE_ERRORS | REPLACEFILE_IGNORE_ACL_ERRORS, nullptr, nullptr) :
      ::MoveFileEx(temporaryFile.GetPath().c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH);
   if (!bReplaced)
   {
      // Without a backup file, ReplaceFile either replaces the file or leaves it as it was
      LogFailure(_T("Can't replace"), target, ::GetLastError());
      return SafeSaveResult::CantReplace;
   }

   temporaryFile.Release(); // it is the file now
   return SafeSaveResult::Saved;
}

std::filesystem::path WBFL::EAF::GetRecoveryFileName(const std::filesystem::path& file)
{
   PRECONDITION(file.has_filename());

   for (IndexType i = 1; ; i++)
   {
      const std::_tstring suffix = i == 1 ? _T(" (recovered)") : std::format(_T(" (recovered {})"), i);
      auto recoveryFile = file.parent_path() / (file.stem()._tstring() + suffix + file.extension()._tstring());
      std::error_code ec; // a folder that can't be read has no such file, as far as is known; saving there then fails
      if (!std::filesystem::exists(recoveryFile, ec))
      {
         return recoveryFile;
      }
   }
}
