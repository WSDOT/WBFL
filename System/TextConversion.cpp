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
#include <System\TextConversion.h>

std::string WBFL::System::ToUtf8(const std::_tstring& text)
{
   if (text.empty()) return {};
#if defined _UNICODE
   const std::wstring& wide = text;
#else
   int n = ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), nullptr, 0);
   std::wstring wide(n, L'\0');
   ::MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), wide.data(), n);
#endif
   int m = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
   std::string utf8(m, '\0');
   ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), utf8.data(), m, nullptr, nullptr);
   return utf8;
}

std::_tstring WBFL::System::FromUtf8(const std::string& text)
{
   if (text.empty()) return {};
   UINT codePage = CP_UTF8;
   DWORD flags = MB_ERR_INVALID_CHARS;
   int n = ::MultiByteToWideChar(codePage, flags, text.data(), (int)text.size(), nullptr, 0);
   if (n <= 0)
   {
      codePage = CP_ACP; // not UTF-8: read it with the ANSI code page
      flags = 0;
      n = ::MultiByteToWideChar(codePage, flags, text.data(), (int)text.size(), nullptr, 0);
   }
   std::wstring wide(n, L'\0');
   ::MultiByteToWideChar(codePage, flags, text.data(), (int)text.size(), wide.data(), n);
#if defined _UNICODE
   return wide;
#else
   int m = ::WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
   std::string ansi(m, '\0');
   ::WideCharToMultiByte(CP_ACP, 0, wide.data(), (int)wide.size(), ansi.data(), m, nullptr, nullptr);
   return ansi;
#endif
}
