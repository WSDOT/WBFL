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
#include <EAF\MailMessage.h>
#include <System\Checks.h>
#include <System\Logger.h>
#include <MAPI.h>
#include <format>

using namespace WBFL::EAF;

namespace
{
   constexpr LPCTSTR LogCategory = _T("EAF.App");

   std::_tstring Encode(const std::_tstring& text)
   {
      // Everything except letters, digits and -._~ as the bytes of its UTF-8 form
      std::string bytes((size_t)::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr), '\0');
      ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), bytes.data(), (int)bytes.size(), nullptr, nullptr);

      std::_tstring result;
      for (unsigned char c : bytes)
      {
         if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || ('0' <= c && c <= '9') || strchr("-._~", c))
         {
            result += (TCHAR)c;
         }
         else
         {
            result += std::format(_T("%{:02X}"), (unsigned int)c);
         }
      }
      return result;
   }

   // Opens the message with Simple MAPI. Returns MAPI's result, or MAPI_E_NOT_SUPPORTED if Windows doesn't have it
   ULONG SendWithMapi(HWND hWndParent, const std::_tstring& to, const std::_tstring& subject, const std::_tstring& text, const std::filesystem::path& file)
   {
      HMODULE hMapi = ::LoadLibraryEx(_T("mapi32.dll"), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
      auto pSendMail = hMapi ? reinterpret_cast<LPMAPISENDMAILW>(::GetProcAddress(hMapi, "MAPISendMailW")) : nullptr;
      ULONG result = MAPI_E_NOT_SUPPORTED;
      if (pSendMail)
      {
         auto addresses = SplitMailAddresses(to);
         std::vector<std::_tstring> smtp;
         for (const auto& address : addresses) smtp.push_back(_T("SMTP:") + address);

         std::vector<MapiRecipDescW> recipients;
         for (size_t i = 0; i < addresses.size(); i++)
         {
            MapiRecipDescW recipient{};
            recipient.ulRecipClass = MAPI_TO;
            recipient.lpszName = addresses[i].data();
            recipient.lpszAddress = smtp[i].data();
            recipients.push_back(recipient);
         }

         auto path = file._tstring();
         auto name = file.filename()._tstring();
         MapiFileDescW attachment{};
         attachment.nPosition = (ULONG)-1; // not in the text
         attachment.lpszPathName = path.data();
         attachment.lpszFileName = name.data();

         auto subjectText = subject, body = text;
         MapiMessageW message{};
         message.lpszSubject = subjectText.data();
         message.lpszNoteText = body.data();
         message.nRecipCount = (ULONG)recipients.size();
         message.lpRecips = recipients.empty() ? nullptr : recipients.data();
         message.nFileCount = 1;
         message.lpFiles = &attachment;

         // MAPI_DIALOG shows the message, so that the user looks at it and sends it
         result = pSendMail(0, (ULONG_PTR)hWndParent, &message, MAPI_LOGON_UI | MAPI_DIALOG, 0);
      }
      if (hMapi) ::FreeLibrary(hMapi);
      return result;
   }
}

std::vector<std::_tstring> WBFL::EAF::SplitMailAddresses(const std::_tstring& addresses)
{
   std::vector<std::_tstring> result;
   CString strAddresses(addresses.c_str());
   int position = 0;
   for (CString strAddress = strAddresses.Tokenize(_T(";,"), position); position != -1; strAddress = strAddresses.Tokenize(_T(";,"), position))
   {
      strAddress.Trim();
      if (!strAddress.IsEmpty()) result.emplace_back(strAddress.GetString());
   }
   return result;
}

std::_tstring WBFL::EAF::MakeMailToAddress(const std::_tstring& to, const std::_tstring& subject, const std::_tstring& text)
{
   std::_tstring result(_T("mailto:"));
   for (const auto& address : SplitMailAddresses(to))
   {
      if (result.back() != _T(':')) result += _T(',');
      auto at = address.find(_T('@')); // stays as it is; anything else that isn't a plain letter is encoded
      result += at == address.npos ? Encode(address) : Encode(address.substr(0, at)) + _T('@') + Encode(address.substr(at + 1));
   }

   constexpr size_t MaxLength = 1900; // Windows and some mail programs take about 2,000 characters
   result += _T("?subject=") + Encode(subject) + _T("&body=");
   for (size_t length = text.size(); ; length = length * 3 / 4)
   {
      auto body = Encode(text.substr(0, length));
      if (length == 0 || result.size() + body.size() <= MaxLength) return result + body;
   }
}

MailResult WBFL::EAF::OpenMailMessage(HWND hWndParent, const std::_tstring& to, const std::_tstring& subject, const std::_tstring& text, const std::filesystem::path& file)
{
   PRECONDITION(!file.empty());

   auto result = SendWithMapi(hWndParent, to, subject, text, file);
   if (result == SUCCESS_SUCCESS) return MailResult::Opened;
   if (result == MAPI_E_USER_ABORT) return MailResult::Cancelled;

   WBFL_LOG(LogCategory, Warning, _T("The mail program couldn't attach a file (MAPI error {}). Trying a message without it"), result);
   if (32 < (INT_PTR)::ShellExecute(hWndParent, _T("open"), MakeMailToAddress(to, subject, text).c_str(), nullptr, nullptr, SW_SHOWNORMAL))
   {
      return MailResult::WithoutFile;
   }

   WBFL_LOG(LogCategory, Warning, _T("A message without the file couldn't be opened either"));
   return MailResult::NotAvailable;
}
