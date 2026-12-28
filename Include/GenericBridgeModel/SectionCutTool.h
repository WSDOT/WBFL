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

#include <GenericBridgeModel/BridgeSectionModel.h>
#include <GenericBridgeModel/DeckShapeModel.h>
#include <GenericBridgeModel/DeckSurface.h>
#include <GenericBridgeModel/GirderSectionModel.h>
#include <memory>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief The one place to get everything that is cut from a bridge
      ///
      /// Each part can also be created and used alone. The parts see every change of the bridge, they don't remember results.
      class GENERICBRIDGEMODELCLASS SectionCutTool
      {
      public:
         /// @param bridge the bridge. It must exist as long as this object, and its alignment must have its profile.
         /// @param rule for the width of the deck that works together with a girder
         explicit SectionCutTool(const WBFL::GenericBridge::Bridge& bridge, std::shared_ptr<const FlangeWidthRule> rule = std::make_shared<LimitedFlangeWidthRule>());

         const DeckSurface& GetDeckSurface() const; ///< elevations and slopes of the roadway
         const GirderSectionModel& GetGirderSections() const; ///< a girder with its part of the deck, for calculations
         const BridgeSectionModel& GetBridgeSections() const; ///< the whole bridge, for calculations
         const DeckShapeModel& GetDeckShapes() const; ///< true shapes of the slab, the haunches and the barriers, for drawings and quantities

      private:
         DeckSurface m_DeckSurface;
         GirderSectionModel m_GirderSections;
         BridgeSectionModel m_BridgeSections;
         DeckShapeModel m_DeckShapes;
      };
   }; // GenericBridgeTools
}; // WBFL
