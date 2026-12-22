///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdLib.h>
#include <Lrfd\XPsLosses.h>

using namespace WBFL::LRFD;

std::_tstring XPsLosses::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::fpjOutOfRange) return _T("The jacking stress does not exceed 0.5fpu");
   if (reason == Reason::fcOutOfRange) return _T("The concrete strength is out of range");
   if (reason == Reason::Specification) return _T("The method isn't in the current edition of the specification");
   if (reason == Reason::StrandType) return _T("The method doesn't support this type of strand");

   return XBaseT::GetReasonText();
}
