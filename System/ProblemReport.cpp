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
#include <System\ProblemReport.h>
#include <System\XProblemReport.h>
#include <System\SessionFiles.h>
#include <System\Checks.h>
#include <System\zip.h>
#include <Psapi.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <format>
#include <optional>
#include <set>

#pragma comment(lib, "version.lib")

using namespace WBFL::System;

namespace
{
   std::string ToUtf8(const std::_tstring& text)
   {
      if (text.empty()) return {};
      int size = ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
      std::string result(size, '\0');
      ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), result.data(), size, nullptr, nullptr);
      return result;
   }

   // Reads a whole file, or returns why it can't. The file may be open for writing: the session's log is. Its content
   // is read at once because the zip code fails if a file grows while it is compressed.
   std::optional<std::string> ReadFileContent(const std::filesystem::path& file, std::_tstring& cause)
   {
      HANDLE hFile = ::CreateFile(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (hFile == INVALID_HANDLE_VALUE)
      {
         cause = std::format(_T("error {}"), ::GetLastError());
         return std::nullopt;
      }

      std::optional<std::string> result;
      LARGE_INTEGER size{};
      constexpr LONGLONG MaxSize = 0x7FFFFFFF; // the zip code has 32 bit sizes. Only a full memory dump is larger
      if (!::GetFileSizeEx(hFile, &size) || MaxSize < size.QuadPart)
      {
         cause = _T("the file is too large"); // coverage: needs a file of 2 GB
      }
      else
      {
         std::string content((size_t)size.QuadPart, '\0');
         DWORD nRead = 0;
         if (content.empty() || ::ReadFile(hFile, content.data(), (DWORD)content.size(), &nRead, nullptr))
         {
            content.resize(nRead);
            result = std::move(content);
         }
         else
         {
            cause = std::format(_T("error {}"), ::GetLastError()); // coverage: only if the disk fails
         }
      }
      ::CloseHandle(hFile);
      return result;
   }

   // Closes and deletes an unfinished zip file
   struct ZipFile
   {
      std::filesystem::path File;
      HZIP hZip = nullptr;

      ~ZipFile()
      {
         if (hZip) CloseZipZ(hZip);
         std::error_code ec;
         if (!File.empty()) std::filesystem::remove(File, ec);
      }
   };

   std::_tstring GetVersion(const std::filesystem::path& file)
   {
      DWORD ignored = 0;
      DWORD size = ::GetFileVersionInfoSize(file.c_str(), &ignored);
      std::vector<BYTE> data(size);
      VS_FIXEDFILEINFO* pInfo = nullptr;
      UINT length = 0;
      if (size == 0 || !::GetFileVersionInfo(file.c_str(), 0, size, data.data()) || !::VerQueryValue(data.data(), _T("\\"), (LPVOID*)&pInfo, &length) || pInfo == nullptr)
      {
         return _T("(no version)");
      }
      return std::format(_T("{}.{}.{}.{}"), HIWORD(pInfo->dwFileVersionMS), LOWORD(pInfo->dwFileVersionMS), HIWORD(pInfo->dwFileVersionLS), LOWORD(pInfo->dwFileVersionLS));
   }

   std::_tstring GetWindowsVersion()
   {
      // GetVersionEx tells a program without a manifest for this version of Windows that it runs on an older one
      auto read = [](LPCTSTR name)
      {
         std::array<TCHAR, 128> value{};
         DWORD size = (DWORD)(value.size() * sizeof(TCHAR));
         ::RegGetValue(HKEY_LOCAL_MACHINE, _T("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"), name, RRF_RT_REG_SZ, nullptr, value.data(), &size);
         return std::_tstring(value.data());
      };
      return std::format(_T("Windows {} (build {})"), read(_T("DisplayVersion")), read(_T("CurrentBuildNumber")));
   }

   // Returns the session a file belongs to: its name without the extension and without the number of a second dump
   std::_tstring GetSessionName(const std::filesystem::path& file, const std::_tstring& prefix)
   {
      auto stem = file.stem()._tstring();
      auto pid = stem.find(_T('_'), prefix.size() + 1 + 8 + 1 + 6 + 1); // <prefix>_<8 digits>_<6 digits>_<pid>
      return stem.substr(0, pid);
   }

   std::vector<std::filesystem::path> GetFiles(const SessionFiles& session, std::_tstring_view extension)
   {
      std::vector<std::filesystem::path> files;
      std::error_code ec;
      for (std::filesystem::directory_iterator iter(session.GetFolder(), ec), end; !ec && iter != end; iter.increment(ec))
      {
         if (SessionFiles::IsSessionFile(iter->path().filename()._tstring(), session.GetPrefix(), extension))
         {
            files.push_back(iter->path());
         }
      }
      std::sort(files.begin(), files.end());
      return files;
   }
}

void ProblemReport::SetDescription(const std::_tstring& description)
{
   m_Description = description;
}

void ProblemReport::Add(Item&& item)
{
   auto isTaken = [this](const std::_tstring& name)
   {
      return _tcsicmp(name.c_str(), _T("Report.txt")) == 0 ||
         std::any_of(m_Items.begin(), m_Items.end(), [&](const auto& other) { return _tcsicmp(other.Name.c_str(), name.c_str()) == 0; });
   };

   const std::filesystem::path name(item.Name);
   for (int i = 2; isTaken(item.Name); i++)
   {
      auto numbered = name.parent_path() / std::format(_T("{} ({}){}"), name.stem()._tstring(), i, name.extension()._tstring());
      item.Name = numbered.generic_wstring();
   }
   m_Items.push_back(std::move(item));
}

void ProblemReport::AddFile(const std::_tstring& name, const std::_tstring& description, const std::filesystem::path& file)
{
   PRECONDITION(!name.empty());
   PRECONDITION(!file.empty());
   Add({ name, description, file, {}, true });
}

void ProblemReport::AddText(const std::_tstring& name, const std::_tstring& description, const std::_tstring& text)
{
   PRECONDITION(!name.empty());
   Add({ name, description, {}, text, true });
}

void ProblemReport::AddNote(const std::_tstring& note)
{
   m_Notes.push_back(note);
}

struct ProblemReport::TemporaryFolder
{
   std::filesystem::path Path;

   TemporaryFolder()
   {
      static std::atomic<int> count = 0;
      Path = std::filesystem::temp_directory_path() / std::format(_T("ProblemReport_{}_{}"), ::GetCurrentProcessId(), ++count);
      std::filesystem::create_directories(Path);
   }

   ~TemporaryFolder()
   {
      std::error_code ec;
      std::filesystem::remove_all(Path, ec);
   }
};

const std::filesystem::path& ProblemReport::GetTemporaryFolder()
{
   if (m_pTemporaryFolder == nullptr)
   {
      m_pTemporaryFolder = std::make_shared<TemporaryFolder>();
   }
   return m_pTemporaryFolder->Path;
}

void ProblemReport::Collect(const std::_tstring& what, const std::function<void(ProblemReport&)>& provider)
{
   try
   {
      provider(*this);
   }
   catch (...) // conformance: the reason goes in the report, which must be made whatever is wrong with the program
   {
      AddNote(std::format(_T("{} couldn't be added: {}"), what, XBase::DescribeException(std::current_exception())));
   }
}

void ProblemReport::Include(IndexType idx, bool bInclude)
{
   PRECONDITION_INDEX(idx, m_Items.size());
   m_Items[idx].IsIncluded = bInclude;
}

void ProblemReport::Save(const std::filesystem::path& zipFile) const
{
   PRECONDITION(!zipFile.empty());

   auto fail = [&zipFile](const std::_tstring& cause)
   {
      WBFL_THROW(XProblemReport, CantWriteFile, { { _T("file"), zipFile.native() }, { _T("cause"), cause } });
   };

   // Written next to the final file, which is replaced in one step when everything is in it
   ZipFile zip;
   auto temporary = zipFile;
   temporary += std::format(_T(".{}.tmp"), ::GetCurrentProcessId());
   zip.hZip = CreateZip(temporary.c_str(), nullptr);
   if (zip.hZip == nullptr)
   {
      fail(_T("the file can't be created"));
   }
   zip.File = temporary;

   auto add = [&](const std::_tstring& name, std::string content)
   {
      auto result = ZipAdd(zip.hZip, name.c_str(), content.data(), (unsigned int)content.size());
      if (result != ZR_OK)
      {
         fail(std::format(_T("error 0x{:08X} at {}"), result, name)); // coverage: only if the disk is full or fails
      }
   };

   std::_tstring contents, leftOut, notes;
   for (const auto& item : m_Items)
   {
      auto line = std::format(_T("- {}: {}\r\n"), item.Name, item.Description);
      if (!item.IsIncluded)
      {
         leftOut += line;
         continue;
      }

      std::_tstring cause;
      auto content = item.File.empty() ? std::optional<std::string>(ToUtf8(item.Text)) : ReadFileContent(item.File, cause);
      if (content)
      {
         add(item.Name, std::move(*content));
         contents += line;
      }
      else
      {
         notes += std::format(_T("- {} couldn't be read: {}\r\n"), item.Name, cause);
      }
   }
   for (const auto& note : m_Notes)
   {
      notes += std::format(_T("- {}\r\n"), note);
   }

   auto text = std::format(_T("Description\r\n{}\r\n\r\nIn this report\r\n{}"), m_Description.empty() ? std::_tstring(_T("(none)")) : m_Description, contents);
   if (!leftOut.empty()) text += _T("\r\nLeft out by the user\r\n") + leftOut;
   if (!notes.empty()) text += _T("\r\nNotes\r\n") + notes;
   add(_T("Report.txt"), ToUtf8(text));

   auto result = CloseZipZ(zip.hZip);
   zip.hZip = nullptr;
   if (result != ZR_OK)
   {
      fail(std::format(_T("error 0x{:08X}"), result)); // coverage: only if the disk is full or fails
   }

   if (!::MoveFileEx(temporary.c_str(), zipFile.c_str(), MOVEFILE_REPLACE_EXISTING))
   {
      fail(std::format(_T("error {}"), ::GetLastError()));
   }
   zip.File.clear();
}

std::_tstring WBFL::System::GetPreviousSession(const SessionFiles& session)
{
   // The names start with the time, so the greatest name before this session's is the previous session
   std::_tstring previous;
   for (auto extension : { _T(".log"), _T(".jsonl"), _T(".dmp") })
   {
      for (const auto& file : GetFiles(session, extension))
      {
         auto name = GetSessionName(file, session.GetPrefix());
         if (name < session.GetStem() && previous < name) previous = name;
      }
   }
   return previous;
}

std::vector<std::filesystem::path> WBFL::System::GetCrashDumps(const SessionFiles& session, const std::_tstring& sessionName)
{
   auto files = GetFiles(session, _T(".dmp"));
   std::erase_if(files, [&](const auto& file) { return GetSessionName(file, session.GetPrefix()) != sessionName; });
   return files;
}

void WBFL::System::AddSessionFiles(ProblemReport& report, const SessionFiles& session)
{
   const auto previous = GetPreviousSession(session);
   for (const auto& name : { session.GetStem(), previous })
   {
      if (name.empty()) continue;

      const std::_tstring when(name == previous ? _T("the session before") : _T("this session"));
      for (auto extension : { _T(".log"), _T(".jsonl") })
      {
         auto file = session.GetFolder() / (name + extension);
         std::error_code ec;
         if (std::filesystem::exists(file, ec))
         {
            report.AddFile(_T("Logs/") + file.filename()._tstring(), std::format(_T("Log of {}"), when), file);
         }
      }
      for (const auto& file : GetCrashDumps(session, name))
      {
         report.AddFile(_T("Logs/") + file.filename()._tstring(), std::format(_T("Diagnostic file of {}"), when), file);
      }
   }
}

void WBFL::System::AddVersions(ProblemReport& report)
{
   auto text = GetWindowsVersion() + _T("\r\n\r\n");

   std::vector<HMODULE> modules(1024);
   DWORD needed = 0;
   if (::EnumProcessModules(::GetCurrentProcess(), modules.data(), (DWORD)(modules.size() * sizeof(HMODULE)), &needed))
   {
      modules.resize((std::min)(modules.size(), needed / sizeof(HMODULE)));

      std::array<TCHAR, MAX_PATH> windows{};
      ::GetWindowsDirectory(windows.data(), (UINT)windows.size());

      std::set<std::_tstring> lines;
      std::_tstring program; // the first module is the program
      for (auto hModule : modules)
      {
         std::array<TCHAR, 1024> path{};
         ::GetModuleFileName(hModule, path.data(), (DWORD)path.size());
         if (_tcsnicmp(path.data(), windows.data(), _tcslen(windows.data())) == 0) continue;

         const std::filesystem::path file(path.data());
         auto line = std::format(_T("{}  {}  {}\r\n"), file.filename()._tstring(), GetVersion(file), file.parent_path()._tstring());
         if (program.empty()) program = line; else lines.insert(line);
      }
      text += program;
      for (const auto& line : lines) text += line;
   }

   report.AddText(_T("Versions.txt"), _T("Versions of Windows, the program and its extensions"), text);
}
