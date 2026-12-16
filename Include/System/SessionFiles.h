///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysExp.h>
#include <filesystem>
#include <string>
#include <string_view>

/// \file SessionFiles.h
/// Names a host's session files (the log, the JSON Lines file, crash dumps) and keeps only the newest
/// (\ref WBFL_Logging, "Files").

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace System
   {
      /// The files of one session in a folder: "<prefix>_<yyyymmdd_hhmmss>_<pid>" with an extension per kind
      /// of file, so that two copies of a program running at once never share a file.
      ///
      ///    SessionFiles files(logFolder, _T("PGSuper"));
      ///    auto log = files.GetFile(_T(".log"));   // ...\PGSuper_20261216_093000_1234.log
      ///    files.Prune(_T(".log"), 10);             // keeps the 10 newest, this session's included
      class SYSCLASS SessionFiles
      {
      public:
         /// Names this session's files in folder, creating the folder if needed. The time is the local time now.
         /// Throws std::filesystem::filesystem_error if the folder can't be created.
         SessionFiles(std::filesystem::path folder, std::_tstring prefix);

         /// Returns the folder.
         const std::filesystem::path& GetFolder() const noexcept { return m_Folder; }

         /// Returns the prefix ("PGSuper").
         const std::_tstring& GetPrefix() const noexcept { return m_Prefix; }

         /// Returns this session's name without an extension ("PGSuper_20261216_093000_1234").
         const std::_tstring& GetStem() const noexcept { return m_Stem; }

         /// Returns this session's file with an extension that includes its dot (".log").
         std::filesystem::path GetFile(std::_tstring_view extension) const;

         /// Deletes the oldest session files with this prefix and extension, so that at most keep remain.
         /// This session's own file is never deleted and counts toward keep when it exists. Files of other
         /// programs, and files that don't follow the naming, are left alone; a file that can't be deleted
         /// (another running copy has it open) is skipped. Returns the number deleted. Never throws.
         IndexType Prune(std::_tstring_view extension, IndexType keep) const noexcept;

         /// Returns true if fileName ("PGSuper_20261216_093000_1234.log", or "..._1234_2.dmp" for a session's
         /// second file of a kind) is a session file with this prefix and extension.
         static bool IsSessionFile(std::_tstring_view fileName, std::_tstring_view prefix, std::_tstring_view extension) noexcept;

      private:
         std::filesystem::path m_Folder;
         std::_tstring m_Prefix;
         std::_tstring m_Stem;
      };
   };
};

#pragma warning(pop)
