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
#include <functional>
#include <memory>
#include <string>
#include <vector>

/// \file ProblemReport.h
/// Everything support needs to look into a problem, in one zip file (\ref WBFL_Logging, "Problem reports").

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace System
   {
      class SessionFiles;

      /// Collects files and texts, lets the user leave items out, and writes the rest in a zip file.
      /// It has no windows and sends nothing anywhere, so that any host can use it.
      ///
      ///    ProblemReport report;
      ///    AddSessionFiles(report, sessionFiles);
      ///    AddVersions(report);
      ///    report.Collect(_T("Project"), [&](ProblemReport& r) { r.AddFile(_T("Project/Bridge.pgs"), _T("Bridge.pgs"), copy); });
      ///    report.SetDescription(_T("The report is empty"));
      ///    report.Save(zipFile);
      ///
      /// The zip file also has a "Report.txt" with the description, the items, the items that were left out and what failed.
      class SYSCLASS ProblemReport
      {
      public:
         struct Item
         {
            std::_tstring Name;         ///< in the zip file, such as "Project/Bridge.pgs"
            std::_tstring Description;  ///< for the user
            std::filesystem::path File; ///< what goes in the zip file; if it's empty, Text does
            std::_tstring Text;
            bool IsIncluded = true;
         };

         /// What the user wrote about the problem
         void SetDescription(const std::_tstring& description);

         /// Adds a file. It is read by Save, and may be open in this program for writing, as the log is.
         /// If the name is taken already, a number is added.
         void AddFile(const std::_tstring& name, const std::_tstring& description, const std::filesystem::path& file);

         /// Adds a text, which is written as UTF-8
         void AddText(const std::_tstring& name, const std::_tstring& description, const std::_tstring& text);

         /// Notes something the reader of the report must know, such as that a project is the last saved one
         void AddNote(const std::_tstring& note);

         /// Runs something that adds items. If it throws, the reason is noted in the report, and the report goes on
         /// without it: a program with a problem must still be able to report it.
         void Collect(const std::_tstring& what, const std::function<void(ProblemReport&)>& provider);

         const std::vector<Item>& GetItems() const noexcept { return m_Items; }
         const std::vector<std::_tstring>& GetNotes() const noexcept { return m_Notes; }

         /// Includes an item or leaves it out
         void Include(IndexType idx, bool bInclude);

         /// Returns a folder for files that are made only for the report, such as a copy of a project. It is deleted with
         /// the report (and its copies). Throws std::filesystem::filesystem_error if it can't be created.
         const std::filesystem::path& GetTemporaryFolder();

         /// Writes the zip file. An item that can't be read is noted in Report.txt. Throws XProblemReport if the zip
         /// file can't be written; a file with that name is replaced only when the new one is complete.
         void Save(const std::filesystem::path& zipFile) const;

      private:
         std::_tstring m_Description;
         std::vector<Item> m_Items;
         std::vector<std::_tstring> m_Notes;

         struct TemporaryFolder;
         std::shared_ptr<TemporaryFolder> m_pTemporaryFolder; // created when it's needed

         void Add(Item&& item);
      };

      /// Returns the name of the session before this one ("PGSuper_20261216_093000_1234"), from its log or crash dump
      /// in the session's folder, or an empty string if there is none
      SYSFUNC std::_tstring GetPreviousSession(const SessionFiles& session);

      /// Returns the crash dumps of a session, oldest first
      SYSFUNC std::vector<std::filesystem::path> GetCrashDumps(const SessionFiles& session, const std::_tstring& sessionName);

      /// Adds the logs and crash dumps of this session and the one before
      SYSFUNC void AddSessionFiles(ProblemReport& report, const SessionFiles& session);

      /// Adds the versions of Windows, the program and its DLLs, except the DLLs of Windows
      SYSFUNC void AddVersions(ProblemReport& report);
   };
};

#pragma warning(pop)
