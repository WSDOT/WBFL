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

/// \file NotificationService.h
/// Telling the user something, or asking them, from code that may run without a UI. No MFC.

#include <EAF\EAFExp.h>
#include <System\Logger.h>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      /// How serious a notification is.
      enum class NotificationSeverity
      {
         Information,
         Warning,
         Error
      };

      /// Tells the user something, or asks them, in the host's way (devdocs "Error Handling", "Telling the user something
      /// outside a dialog"). The UI host shows message boxes; other hosts log the message and take the default answer,
      /// or return the question to their caller.
      ///
      /// Code that can run outside a dialog (an agent loading a file, the Status Center, document open and save) uses
      /// it instead of AfxMessageBox. Messages are the application's text for users (rule zero).
      class EAFCLASS INotificationService
      {
      public:
         virtual ~INotificationService() = default;

         /// Tells the user something.
         virtual void Notify(NotificationSeverity severity, const std::_tstring& message) = 0;

         /// Asks the user a question and returns the index of the chosen answer.
         /// A host that can't ask returns defaultChoice.
         /// @param question the question
         /// @param choices the answers, as the user would see them ("Yes", "No")
         /// @param defaultChoice the index of the answer taken when nobody can be asked
         virtual IndexType Ask(const std::_tstring& question, const std::vector<std::_tstring>& choices, IndexType defaultChoice) = 0;
      };

      /// The notification service for hosts with no user to ask (command-line runs, headless hosts, tests):
      /// messages are logged, and questions are logged and answered with the default.
      class EAFCLASS LoggingNotificationService : public INotificationService
      {
      public:
         /// @param category the category messages are logged in
         explicit LoggingNotificationService(std::_tstring category = _T("EAF.Notifications"));

         /// Logs the message: Information at Info, Warning at Warning, Error at Error.
         void Notify(NotificationSeverity severity, const std::_tstring& message) override;

         /// Logs the question and the default answer (Info) and returns defaultChoice.
         /// defaultChoice must be the index of one of the choices.
         IndexType Ask(const std::_tstring& question, const std::vector<std::_tstring>& choices, IndexType defaultChoice) override;

      private:
         std::_tstring m_Category;
      };
   };
};

#pragma warning(pop)
