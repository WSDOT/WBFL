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

/// \file EAFUINotificationService.h
/// The UI host's notification service (devdocs "Error Handling", "Telling the user something outside a dialog").

#include <EAF\EAFExp.h>
#include <EAF\NotificationService.h>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      namespace UI
      {
         /// The notification service of an EAF application (CEAFApp::GetNotificationService). Every message is logged
         /// (category EAF.Notifications). Then:
         /// - in an interactive session, a message is shown in a message box and a question in a task dialog with
         ///   the choices as its buttons;
         /// - during a command-line run (CommandLine::IsActive), nobody can answer: an Error is written to the run's
         ///   .err file and fails the run (CommandLine::ReportError), Information and Warning are only logged, and a
         ///   question takes its default answer.
         class EAFCLASS NotificationService : public INotificationService
         {
         public:
            /// The category messages are logged in.
            static constexpr LPCTSTR LogCategory = _T("EAF.Notifications");

            NotificationService();

            bool CanAsk() const override;
            void Notify(NotificationSeverity severity, const std::_tstring& message) override;
            IndexType Ask(const std::_tstring& question, const std::vector<std::_tstring>& choices, IndexType defaultChoice) override;

         private:
            LoggingNotificationService m_Log;
         };
      };
   };
};

#pragma warning(pop)
