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

#pragma once

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <System/Exception.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// Reasons for XGenericBridge
      enum class XGenericBridgeReason
      {
         ScallopCount, ///< a scalloped cross beam doesn't have a depth for every column and an arc for every space and overhang
         CrossBeamArc, ///< an arc along the bottom of a cross beam doesn't fit between its ends, or isn't below the top; context: the index of the arc, from the left
         CrossBeamPoints, ///< the points along the bottom of a cross beam aren't in order from left to right, or are past its ends; context: the index of the point
         EndBlocks, ///< the end blocks of a girder segment, with their transitions, are longer than the segment
         DepthVariation, ///< the parts of a spliced girder segment with a constant or changing depth are longer than the segment; context: the index of the segment
         GirderDepth, ///< the flanges of a girder don't fit in its depth
         PierLine, ///< a part of the bridge is located from a pier that the framing geometry doesn't have; context: the ID of the pier
         GirderLine, ///< a girder segment is on a girder line that the framing geometry doesn't have; context: the IDs of the girder and the girder line
         DeckEdge, ///< a cut across the bridge doesn't cross the edge of the deck
         Neighbor ///< a girder isn't beside its neighbor; context: the IDs of both
      };

      /// @brief The parts of a bridge can't be put together
      ///
      /// Each part is right on its own, but they don't fit. The data describing the bridge has to be corrected.
      /// A part that is wrong on its own is refused with an XProgrammingError when it is created.
      class GENERICBRIDGEMODELCLASS XGenericBridge : public WBFL::System::XBaseT<XGenericBridge, XGenericBridgeReason>
      {
      public:
         using Reason = XGenericBridgeReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   }; // GenericBridge
}; // WBFL

/// Throws XGenericBridge, e.g. THROW_GENERICBRIDGE(CrossBeamArc, {{_T("arc"), arcIdx}});
#define THROW_GENERICBRIDGE(reason, ...) WBFL_THROW(WBFL::GenericBridge::XGenericBridge, reason, __VA_ARGS__)
