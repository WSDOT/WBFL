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

#include <EAF\EAFExp.h>
#include <filesystem>
#include <string>
#include <vector>

namespace WBFL
{
   namespace EAF
   {
      /// What became of a message that OpenMailMessage opened
      enum class MailResult
      {
         Opened,          ///< The user had the message, with the file attached. Whether they sent it isn't known
         Cancelled,       ///< The user closed the message without sending it
         WithoutFile,     ///< The mail program can't be given a file: a message without it was opened
         NotAvailable     ///< No message could be opened
      };

      /// Splits a list of addresses that are separated by semicolons or commas. Blanks and empty entries are dropped.
      EAFFUNC std::vector<std::_tstring> SplitMailAddresses(const std::_tstring& addresses);

      /// Makes a mailto: address, which opens a message without an attachment. A long text is cut off, because Windows
      /// limits the length of the address.
      EAFFUNC std::_tstring MakeMailToAddress(const std::_tstring& to, const std::_tstring& subject, const std::_tstring& text);

      /// Opens a message in the user's mail program. It never sends it: the user does. The list of addresses can be empty.
      ///
      /// The file is attached with Simple MAPI. Not every mail program supports it, and it also fails if the mail program
      /// runs as administrator and this program doesn't, or the other way around. Then a mailto: address is used, which can't have an
      /// attachment, and the caller must ask the user to attach the file.
      EAFFUNC MailResult OpenMailMessage(HWND hWndParent, const std::_tstring& to, const std::_tstring& subject, const std::_tstring& text, const std::filesystem::path& file);
   };
};
