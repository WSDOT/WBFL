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

#include <GenericBridgeModel/GirderSectionModel.h>
#include <GeomModel/Section.h>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Creates the cross section of the whole bridge, for its stiffness
      class GENERICBRIDGEMODELCLASS BridgeSectionModel
      {
      public:
         enum class Railings
         {
            None,
            StructurallyContinuous, ///< the parts that add stiffness to the bridge
            All
         };

         /// @param bridge the bridge. It must exist as long as this object.
         explicit BridgeSectionModel(const WBFL::GenericBridge::Bridge& bridge);

         /// @brief Creates the section normal to the alignment. It has the girders without their reinforcement, the deck if it is composite, and the railing systems.
         ///
         /// As for beams in a frame, the deck is level. The tops of all girders are at its bottom, at the elevation of the highest girder.
         /// @param Xb location along the bridge
         /// @param bias the side of a location where the section changes, such as a pier or a line between casting regions of the deck
         WBFL::Geometry::Section CreateSection(Float64 Xb, WBFL::GenericBridge::SectionBias bias, StageIndexType stageIdx, Railings railings) const;

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;

         Float64 AddGirders(WBFL::Geometry::Section& section, Float64 Xb, WBFL::GenericBridge::SectionBias bias, StageIndexType stageIdx) const;
         void AddDeck(WBFL::Geometry::Section& section, Float64 Xb, WBFL::GenericBridge::SectionBias bias, StageIndexType stageIdx, Float64 bottomOfDeck) const;
         void AddRailings(WBFL::Geometry::Section& section, Float64 Xb, StageIndexType stageIdx, bool structuralOnly) const;
      };
   }; // GenericBridgeTools
}; // WBFL
