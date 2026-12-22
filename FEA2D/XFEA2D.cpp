///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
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

#include <FEA2D\FEA2DLib.h>
#include <FEA2D\XFEA2D.h>

using namespace WBFL::FEA2D;

std::_tstring XFEA2D::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::InvalidModel)            return _T("The structure can't be analyzed");
   if (reason == Reason::MissingJoint)            return _T("A member or load refers to a joint that isn't in the model");
   if (reason == Reason::MissingMember)           return _T("A load or POI refers to a member that isn't in the model");
   if (reason == Reason::ZeroLengthMember)        return _T("A member has zero length");
   if (reason == Reason::OffMember)               return _T("A load or POI is beyond the end of its member");
   if (reason == Reason::DisplacedFreeJoint)      return _T("A joint displacement is applied in a direction that isn't supported");
   if (reason == Reason::UnstableStructure)       return _T("The structure is unstable, or has a member that's very short compared with the others");
   if (reason == Reason::EquilibriumNotSatisfied) return _T("The solution isn't in equilibrium. The structure may be nearly unstable, or have a member that's very short compared with the others");
   if (reason == Reason::LoadFailed)              return _T("The model couldn't be read");
   if (reason == Reason::SaveFailed)              return _T("The model couldn't be written");
   if (reason == Reason::BadVersion)              return _T("The file was saved by a newer version");
   if (reason == Reason::InvalidFormat)           return _T("The file isn't valid");

   return XBaseT::GetReasonText();
}
