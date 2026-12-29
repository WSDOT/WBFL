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

/// \file SafeSave.h
/// Saving a file so that a failed save can't leave a broken file (devdocs "Error Handling", "Loading and saving
/// files", F8). No MFC.

#include <EAF\EAFExp.h>
#include <filesystem>
#include <functional>

namespace WBFL
{
   namespace EAF
   {
      /// What SafeSave did.
      enum class SafeSaveResult
      {
         Saved,                   ///< the file was written and is in place
         ReadOnly,                ///< the file exists and is read-only; nothing was written
         CantCreateTemporaryFile, ///< no temporary file could be made in the file's folder (the folder can't be written); nothing changed
         WriteFailed,             ///< the writer returned false (and has told the user why); the file is unchanged
         CantReplace              ///< the temporary file was written but couldn't replace the file; the file is unchanged
      };

      /// Saves file without ever leaving it half-written. write is called with the path of a new temporary file in
      /// the same folder and writes the whole file there; only when it returns true does the temporary file replace
      /// file, in one step (ReplaceFile, which keeps the original's attributes and permissions, or a move when there
      /// is no original). So a writer that fails, throws, or a program that stops part-way, leaves the original as
      /// it was. The temporary file is deleted whatever happens (unless the program itself stops).
      ///
      /// No backup copy is kept after a successful save (COM Migration Plan, F8, decided 2026-12-15).
      ///
      /// Anything write throws is passed on, after the temporary file is deleted. Failures are logged (Warning, category
      /// LogCategory) with the system's error code; the caller tells the user.
      ///
      ///    auto result = SafeSave(path, [&](const std::filesystem::path& temporaryFile) { return WriteMyFile(temporaryFile); });
      EAFFUNC SafeSaveResult SafeSave(const std::filesystem::path& file, const std::function<bool(const std::filesystem::path& temporaryFile)>& write);

      /// Returns the path of the recovery file for a file: "Bridge (recovered).pgs" in the same folder, or "Bridge (recovered 2).pgs"
      /// if that exists, and so on. The project goes there when the program closes after an error, because the project may be
      /// damaged and must not replace a good file.
      EAFFUNC std::filesystem::path GetRecoveryFileName(const std::filesystem::path& file);

      /// The category SafeSave logs in.
      constexpr LPCTSTR SafeSaveLogCategory = _T("EAF.Document");
   };
};
