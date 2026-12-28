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
#include <CoordGeom/Profile.h>
#include <CoordGeom/Station.h>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief The surface of the roadway over a bridge, and what hangs below it
      ///
      /// The alignment of the bridge must have the profile and the surface with the IDs of the framing geometry.
      class GENERICBRIDGEMODELCLASS DeckSurface
      {
      public:
         /// @param bridge the bridge. It must exist as long as this object.
         explicit DeckSurface(const WBFL::GenericBridge::Bridge& bridge);

         /// @brief Elevation of the roadway
         /// @param offset from the alignment, normal to it. Negative is to the left.
         Float64 GetElevation(const WBFL::COGO::Station& station, Float64 offset) const;
         Float64 GetElevation(const WBFL::Geometry::Point2d& point) const; ///< at a point in the plan view

         Float64 GetCrossSlope(const WBFL::COGO::Station& station, Float64 offset) const;
         Float64 GetCrossSlope(const WBFL::Geometry::Point2d& point) const;

         /// @brief The top of a girder in the cross section of the bridge: X is the offset from the alignment and Y is the elevation.
         /// It is below the roadway by the depth of the overlay, the deck and the haunch.
         WBFL::Geometry::Point2d LocateTopOfGirder(GirderIDType memberID, const WBFL::GenericBridge::SuperstructureMember::SegmentLocation& location) const;

         const WBFL::COGO::Profile& GetProfile() const;
         IDType GetSurfaceID() const;

      private:
         const WBFL::GenericBridge::Bridge* m_Bridge;
         std::shared_ptr<const WBFL::COGO::Alignment> m_Alignment;
         std::shared_ptr<const WBFL::COGO::Profile> m_Profile;
         IDType m_SurfaceID;
      };
   }; // GenericBridgeTools
}; // WBFL
