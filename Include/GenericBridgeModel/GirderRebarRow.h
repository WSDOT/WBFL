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

#include <GenericBridgeModel/GirderSegment.h>
#include <GenericBridgeModel/RebarLayout.h>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A row of bars along the top or bottom of a girder segment, also where the depth of the girder changes
      ///
      /// Its locations are measured from the start of the segment, and its points are in the coordinates of the girder.
      class GENERICBRIDGEMODELCLASS GirderRebarRow : public RebarRow
      {
      public:
         enum class Face { Top, Bottom };

         /// @param segment the segment. It must exist as long as the row.
         /// @param start location where the bars start
         /// @param end location where the bars end, not before the start
         /// @param face the face the bars follow
         /// @param distance from the face to the center of the bars, measured vertically
         /// @param bars the bars. The anchor point is at the center of the girder.
         GirderRebarRow(const GirderSegment& segment, Float64 start, Float64 end, Face face, Float64 distance, const Bars& bars);

         Face GetFace() const;

         /// @brief The elevation of the bars, in the elevation view of the segment
         std::vector<WBFL::Geometry::Point2d> GetProfile() const override;

      private:
         const GirderSegment* m_Segment;
         Face m_Face;
         Float64 m_Distance;

         WBFL::Geometry::Point2d OnGetAnchorPoint(Float64 distFromStart) const override;
      };
   }; // GenericBridge
}; // WBFL
