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

#include <System\ValidationReport.h>

/*****************************************************************************
INTERFACE
   IEAFValidation

   Checks a document

DESCRIPTION
   Checks all of a document's input: its own, and that of the extension agents that
   joined its edits (IEAFTransactions::JoinEdits)
*****************************************************************************/
// {6D1C0F0B-5B0E-4B52-9A53-0E6C8E7F2A41}
DEFINE_GUID(IID_IEAFValidation,
0x6d1c0f0b, 0x5b0e, 0x4b52, 0x9a, 0x53, 0x0e, 0x6c, 0x8e, 0x7f, 0x2a, 0x41);
class IEAFValidation
{
public:
   /// Returns everything that is wrong or unusual in the input. The Status Center lists the same problems; it also has the
   /// ones that are only found by calculating.
   virtual WBFL::System::ValidationReport Validate() const = 0;
};
