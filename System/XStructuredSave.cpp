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
#include <System\XStructuredSave.h>

using namespace WBFL::System;

std::_tstring XStructuredSave::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::BadWrite:                return _T("An unknown error occurred writing to the file");
   case Reason::CantInitializeTheParser: return _T("Could not initialize the parser. Perhaps the parser component is not installed");
   case Reason::BadValue:                return _T("A value that must be saved isn't a finite number");
   case Reason::Unspecified:             return _T("Unspecified error writing structured data");
   default:                              return _T("Unknown error writing structured data");
   } // coverage: not reached: every path above returns or throws
}
