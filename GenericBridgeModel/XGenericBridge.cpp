///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <GenericBridgeModel/GenericBridgeModelLib.h>
#include <GenericBridgeModel/XGenericBridge.h>

using namespace WBFL::GenericBridge;

std::_tstring XGenericBridge::GetReasonText() const
{
   const auto reason = GetReasonCode();
   if (reason == Reason::ScallopCount)    return _T("The cross beam's scallops don't match the columns");
   if (reason == Reason::CrossBeamArc)    return _T("An arc along the bottom of the cross beam doesn't fit");
   if (reason == Reason::CrossBeamPoints) return _T("The points along the bottom of the cross beam aren't in order between its ends");
   if (reason == Reason::EndBlocks)       return _T("The end blocks are longer than the girder segment");
   if (reason == Reason::DepthVariation)  return _T("The parts of the depth variation are longer than the girder segment");
   if (reason == Reason::GirderDepth)     return _T("The flanges of the girder don't fit in its depth");
   if (reason == Reason::PierLine)        return _T("The bridge doesn't have a pier with this ID");
   if (reason == Reason::GirderLine)      return _T("The bridge doesn't have a girder line with this ID");
   if (reason == Reason::DeckEdge)        return _T("A cut across the bridge doesn't cross the edge of the deck");
   if (reason == Reason::Neighbor)        return _T("A girder isn't beside its neighbor");

   return XBaseT::GetReasonText();
}
