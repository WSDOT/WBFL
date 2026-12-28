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

/// \file ValidationStatus.h
/// Lists the problems in a document's input in its Status Center

#include <EAF\EAFExp.h>
#include <EAF\EAFTypes.h>
#include <string>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class StatusCenter;
      class TxnManager;

      /// Lists the problems in the input of a document's input owners in the Status Center (EditTarget::GetProblemsToList), so an
      /// extension that joined the edits needs no code for that. CEAFDocument and HeadlessDocument each have one, and update it
      /// when the document is opened and after every edit, Undo and Redo.
      class EAFCLASS ValidationStatus
      {
      public:
         /// Both must outlive this object
         ValidationStatus(StatusCenter& statusCenter, const TxnManager& txnManager);
         ValidationStatus(const ValidationStatus&) = delete;
         ValidationStatus& operator=(const ValidationStatus&) = delete;

         /// Checks the input and lists what is wrong. If the problems are the same as before, the list isn't touched.
         /// A check that fails is logged and the list stays as it was: the edit before it is done, and must not fail because of it.
         void Update() noexcept;

      private:
         StatusCenter& m_StatusCenter;
         const TxnManager& m_TxnManager;
         StatusGroupIDType m_GroupID;
         StatusCallbackIDType m_InfoID, m_WarningID, m_ErrorID;
         std::_tstring m_Listed; // the text of the problems that are listed
      };
   };
};

#pragma warning(pop)
