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

#include <System\SysLib.h>
#include <System\SessionFiles.h>
#include <algorithm>
#include <ctime>
#include <format>
#include <vector>

using namespace WBFL::System;

namespace
{
   bool AllDigits(std::_tstring_view text) noexcept
   {
      return !text.empty() && std::all_of(text.begin(), text.end(), [](TCHAR c) { return _T('0') <= c && c <= _T('9'); });
   }
}

SessionFiles::SessionFiles(std::filesystem::path folder, std::_tstring prefix) :
   m_Folder(std::move(folder)), m_Prefix(std::move(prefix))
{
   std::filesystem::create_directories(m_Folder);

   // Local time through the C run time, not std::chrono::current_zone, which needs the time zone database
   std::time_t now = std::time(nullptr);
   std::tm local{};
   localtime_s(&local, &now);
   m_Stem = std::format(_T("{}_{:04}{:02}{:02}_{:02}{:02}{:02}_{}"), m_Prefix,
      local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec, ::GetCurrentProcessId());
}

std::filesystem::path SessionFiles::GetFile(std::_tstring_view extension) const
{
   return m_Folder / (m_Stem + std::_tstring(extension));
}

bool SessionFiles::IsSessionFile(std::_tstring_view fileName, std::_tstring_view prefix, std::_tstring_view extension) noexcept
{
   // <prefix>_<8 digits>_<6 digits>_<pid>[_<n>]<extension>, the extension compared without regard to case
   // (_<n> numbers a session's second and later files of a kind, such as crash dumps)
   if (fileName.size() <= prefix.size() + extension.size()) return false;
   if (fileName.substr(0, prefix.size()) != prefix) return false;

   auto ext = fileName.substr(fileName.size() - extension.size());
   if (!std::equal(ext.begin(), ext.end(), extension.begin(), extension.end(), [](TCHAR a, TCHAR b) { return _totlower(a) == _totlower(b); })) return false;

   auto rest = fileName.substr(prefix.size(), fileName.size() - prefix.size() - extension.size()); // _yyyymmdd_hhmmss_pid
   if (rest.size() < 18 || rest[0] != _T('_') || rest[9] != _T('_') || rest[16] != _T('_')) return false;
   if (!AllDigits(rest.substr(1, 8)) || !AllDigits(rest.substr(10, 6))) return false;

   auto pid = rest.substr(17);
   auto separator = pid.find(_T('_'));
   if (separator == pid.npos) return AllDigits(pid);
   return AllDigits(pid.substr(0, separator)) && AllDigits(pid.substr(separator + 1));
}

IndexType SessionFiles::Prune(std::_tstring_view extension, IndexType keep) const noexcept
{
   try
   {
      const auto own = m_Stem + std::_tstring(extension);
      std::vector<std::filesystem::path> others;
      bool bOwnExists = false;

      std::error_code ec;
      for (std::filesystem::directory_iterator it(m_Folder, ec), end; !ec && it != end; it.increment(ec))
      {
         auto name = it->path().filename()._tstring();
         if (!IsSessionFile(name, m_Prefix, extension)) continue;
         if (_tcsicmp(name.c_str(), own.c_str()) == 0)
         {
            bOwnExists = true;
         }
         else
         {
            others.push_back(it->path());
         }
      }

      // The names sort by time; pids break ties. Newest first.
      std::sort(others.begin(), others.end(), [](const auto& a, const auto& b) { return a.filename()._tstring() > b.filename()._tstring(); });

      IndexType keepOthers = keep;
      if (bOwnExists && 0 < keepOthers) keepOthers--;

      IndexType nDeleted = 0;
      for (IndexType i = keepOthers; i < others.size(); i++)
      {
         std::error_code removeError;
         if (std::filesystem::remove(others[i], removeError)) nDeleted++;
      }
      return nDeleted;
   }
   catch (...) // conformance: noexcept; old files that can't be listed are kept
   { // coverage: only if memory runs out
      return 0; // coverage: only if memory runs out
   }
}
