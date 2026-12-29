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

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief Creates the shapes of the longitudinal joints between decked girders
      ///
      /// A joint fills the space between the edges of two top flanges. Each girder gets the half beside it.
      class GENERICBRIDGEMODELCLASS LongitudinalJointModel
      {
      public:
         using Location = WBFL::GenericBridge::SuperstructureMember::SegmentLocation;

         /// @param bridge the bridge. It must exist as long as this object.
         explicit LongitudinalJointModel(const WBFL::GenericBridge::Bridge& bridge);

         /// @brief True if there are joints along a segment
         bool HasJoints(GirderIDType memberID, SegmentIndexType segIdx) const;

         /// @brief Adds the joints on both sides of a girder to its section
         ///
         /// There isn't a joint at the edge of the bridge, beside a girder without a decked section, and between girders that touch, unless it fills their keyways.
         /// @param girder the section of the girder in its place in the bridge
         void AddJoints(GirderIDType memberID, const Location& location, WBFL::GenericBridge::GirderSection& girder) const;

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;
         std::shared_ptr<const WBFL::Geometry::Polygon> CreateJoint(WBFL::GenericBridge::BridgeSide side, GirderIDType memberID, const Location& location, const WBFL::GenericBridge::GirderSection& girder) const;
      };
   }; // GenericBridgeTools
}; // WBFL
