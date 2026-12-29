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
#include <System\Exception.h>

namespace WBFL
{
   namespace System
   {
      /// Reasons for XStructuredSave
      enum class XStructuredSaveReason
      {
         BadWrite,                ///< The data couldn't be written
         CantInitializeTheParser, ///< The writer couldn't be started
         Unspecified,             ///< The reason isn't known
         BadValue                 ///< A real number is infinite or not a number. The context fields "units" and "property" say which
      };

      /// Exception class for classes implementing the IStructuredSave interface.
      /// Use this class when throwing out of classes derived from IStructuredSave
      class SYSCLASS XStructuredSave : public XBaseT<XStructuredSave, XStructuredSaveReason>
      {
      public:
         using Reason = XStructuredSaveReason;
         using XBaseT::XBaseT;

         XStructuredSave() = default;
         XStructuredSave(const XStructuredSave&) = default;
         virtual ~XStructuredSave() = default;
         XStructuredSave& operator=(const XStructuredSave&) = default;

         std::_tstring GetReasonText() const override;
      };
   };
};
