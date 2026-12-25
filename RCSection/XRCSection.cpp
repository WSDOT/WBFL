///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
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

#include <RCSection\RCSectionLib.h>
#include <RCSection\XRCSection.h>

using namespace WBFL::RCSection;

std::_tstring XRCSection::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::NoPrimaryShape)            return _T("The section has no primary shape");
   if (reason == Reason::NoDepth)                   return _T("The section has no depth");
   if (reason == Reason::NoCompressionCapacity)     return _T("The section has no compression capacity");
   if (reason == Reason::AxialForceExceedsCapacity) return _T("The axial force is more than the section can carry");
   if (reason == Reason::NeutralAxisNotBounded)     return _T("There's no position of the neutral axis that balances the axial force");
   if (reason == Reason::NotConverged)              return _T("The solution didn't converge in the maximum number of iterations");
   if (reason == Reason::StrainLimitNotReached)     return _T("The moment curvature analysis never reached a strain limit");

   return XBaseT::GetReasonText();
}
