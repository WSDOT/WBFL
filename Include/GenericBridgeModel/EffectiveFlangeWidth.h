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

#include <GenericBridgeModel/Bridge.h>
#include <vector>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Effective flange width of a composite girder by the rules of LRFD 4.6.2.6.1 before the 2008 interim provisions
      ///
      /// It is the least of a quarter of the span, a width that depends on the depth of the slab, and the width of the slab
      /// that belongs to the girder. From the 2008 interim provisions on, the effective width is the tributary width. See BridgePlanGeometry.
      class GENERICBRIDGEMODELCLASS EffectiveFlangeWidth
      {
      public:
         /// @brief A top flange of the girder
         struct Flange
         {
            Float64 WebThickness; ///< for effective flange width calculations
            Float64 Width; ///< of the top flange
            WBFL::GenericBridge::LeftRight SlabWidth; ///< the slab that belongs to the flange, from its centerline
         };

         EffectiveFlangeWidth(Float64 spanLength, Float64 slabDepth, std::vector<Flange> flanges);

         /// @brief Gets the dimensions from the bridge. It must have a composite deck.
         ///
         /// For an exterior girder with one top flange, the slab is as wide on the inside as on the overhang. Its effective width is then
         /// averaged with the one of the next girder.
         EffectiveFlangeWidth(const WBFL::GenericBridge::Bridge& bridge, GirderIDType memberID, const WBFL::GenericBridge::SuperstructureMember::SegmentLocation& location);

         Float64 GetSpanLength() const;
         Float64 GetSlabDepth() const;
         const std::vector<Flange>& GetFlanges() const;

         Float64 GetSpanLimit() const; ///< a quarter of the span
         Float64 GetSlabLimit() const; ///< for each flange, 12 times the depth of the slab plus the greater of the web thickness and half of the flange width
         Float64 GetSlabWidth() const; ///< the slab that belongs to all flanges
         Float64 GetWidth() const; ///< the least of the three

      private:
         Float64 m_SpanLength;
         Float64 m_SlabDepth;
         std::vector<Flange> m_Flanges;
      };
   }; // GenericBridgeTools
}; // WBFL
