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

/// \file EAFExceptions.h
/// The application exceptions: XUnwind (the request failed, nothing changed) and XShutDown (the program
/// can't go on safely). Native and thrown by value; no MFC. See devdocs "Error Handling".

#include <EAF\EAFExp.h>
#include <System\Exception.h>
#include <System\Logger.h>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      /// Reasons for XUnwind.
      enum class XUnwindReason
      {
         General,        ///< The request failed; the user message says why
         ModelHasErrors  ///< The model failed validation, so nothing is computed from it; the findings are in the context or the cause
      };

      /// Recoverable: the request failed and nothing changed (UNWIND).
      ///
      /// The boundary logs it once, shows or returns the user message and the program carries on.
      /// Applications build their own classes on it (PGS::XUnwind, PGS::XInput), with XBaseT's Base parameter:
      ///
      ///    enum class PGSUnwindReason { AnalysisFailed, ... };
      ///    class XUnwind : public WBFL::System::XBaseT<XUnwind, PGSUnwindReason, WBFL::EAF::XUnwind>
      ///    {
      ///    public:
      ///       using Reason = PGSUnwindReason;
      ///       using XBaseT::XBaseT;
      ///       std::_tstring GetUserMessage() const override; // the application's message table
      ///    };
      ///
      /// A handler for WBFL::EAF::XUnwind catches the application's classes too.
      class EAFCLASS XUnwind : public WBFL::System::XBaseT<XUnwind, XUnwindReason>
      {
      public:
         using Reason = XUnwindReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;

         /// Returns the message for the user, written by the application (rule zero: never WBFL's text).
         /// The default is the text given to SetUserMessage. When it's empty, the host uses its generic message.
         virtual std::_tstring GetUserMessage() const;

         /// Sets the message for the user.
         void SetUserMessage(std::_tstring message);

         /// Returns the severity the boundary logs the failure at: Error for a failed request.
         /// An application's rejection of input (PGS::XInput) overrides it to return Warning.
         virtual WBFL::System::LogSeverity GetLogSeverity() const noexcept;

      private:
         std::_tstring m_UserMessage;
      };

      /// Reasons for XShutDown.
      enum class XShutDownReason
      {
         General,                 ///< The program can't go on safely; the user message says why
         ComponentCreationFailed, ///< A component the program needs couldn't be created
         CorruptState             ///< The program's data may be inconsistent (a change was committed but couldn't be completed)
      };

      /// Unrecoverable: the program can't go on safely (SHUTDOWN).
      ///
      /// The boundary logs it once at Critical. In the UI the user is told, offered a chance to save (unless
      /// AttemptSave() is false) and the program closes; in other hosts the failed document is discarded (S2).
      /// Applications build their own classes on it, as for XUnwind.
      class EAFCLASS XShutDown : public WBFL::System::XBaseT<XShutDown, XShutDownReason>
      {
      public:
         using Reason = XShutDownReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;

         /// Returns the message for the user, written by the application (rule zero: never WBFL's text).
         /// The default is the text given to SetUserMessage. When it's empty, the host uses its generic message.
         virtual std::_tstring GetUserMessage() const;

         /// Sets the message for the user.
         void SetUserMessage(std::_tstring message);

         /// Returns true if the host should offer to save before closing (the default).
         bool AttemptSave() const noexcept;

         /// Sets whether the host should offer to save before closing. Use false when the data itself may be damaged.
         void SetAttemptSave(bool bAttemptSave) noexcept;

      private:
         std::_tstring m_UserMessage;
         bool m_bAttemptSave{ true };
      };
   };
};

#pragma warning(pop)
