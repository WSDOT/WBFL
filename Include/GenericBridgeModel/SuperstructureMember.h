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
#include <GenericBridgeModel/GirderSegment.h>
#include <GenericBridgeModel/GirderStrands.h>
#include <GenericBridgeModel/RebarLayout.h>
#include <GenericBridgeModel/Tendon.h>
#include <array>
#include <memory>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The strands, tendons and reinforcement in a segment. Locations are measured from its start, and points in a cross section from the top center of the girder.
      struct SegmentReinforcement
      {
         std::shared_ptr<const GirderStrands> Strands; ///< nullptr for none
         std::array<std::shared_ptr<const PrestressingStrand>, 3> StrandMaterials; ///< in the order of StrandType, for the types of strands that there are
         std::vector<std::shared_ptr<const Tendon>> Tendons; ///< that are only in this segment
         RebarLayout Rebar; ///< in the segment, from its start to its end
         RebarLayout ClosureJointRebar; ///< in the closure joint after the segment. Locations are past the end of the segment.
      };

      /// @brief A girder of the bridge: one segment, or several segments with closure joints between them
      class GENERICBRIDGEMODELCLASS SuperstructureMember
      {
      public:
         enum class Position { LeftExterior, Interior, RightExterior };

         /// @brief A location in one of the segments
         struct SegmentLocation
         {
            SegmentIndexType Segment;
            Float64 Xs; ///< from the start of the segment. Less than zero or more than the length of the segment in a closure joint.
         };

         /// @param id identifies the girder in the bridge
         /// @param leftID the girder to the left, or INVALID_ID
         /// @param rightID the girder to the right, or INVALID_ID
         explicit SuperstructureMember(GirderIDType id, GirderIDType leftID = INVALID_ID, GirderIDType rightID = INVALID_ID);
         SuperstructureMember(const SuperstructureMember&) = delete;
         SuperstructureMember& operator=(const SuperstructureMember&) = delete;

         GirderIDType GetID() const;
         GirderIDType GetLeftID() const;
         GirderIDType GetRightID() const;

         /// @brief Where the girder is in the cross section of the bridge. A girder without neighbors is a left exterior girder.
         Position GetPosition() const;

         /// @brief Adds the next segment. The member owns it.
         void AddSegment(std::unique_ptr<GirderSegment> segment);
         SegmentIndexType GetSegmentCount() const;
         const GirderSegment& GetSegment(SegmentIndexType segIdx) const;
         GirderSegment& GetSegment(SegmentIndexType segIdx);

         /// @name Reinforcement
         /// @{

         /// @brief Sets the reinforcement of a segment and of the closure joint after it
         void SetReinforcement(SegmentIndexType segIdx, SegmentReinforcement reinforcement);
         const SegmentReinforcement& GetReinforcement(SegmentIndexType segIdx) const;

         /// @brief The bars at a location that are installed in a stage: those of the segment, or past its ends those of the closure joint there
         RebarSection CreateRebarSection(const SegmentLocation& location, StageIndexType stageIdx) const;
         /// @}

         /// @brief Finds the segment at a location measured from the start of the first segment. It is the first or last segment past the ends of the girder. A location at the support between two segments is in the first of them.
         SegmentLocation FindSegment(Float64 Xg) const;

         /// @brief The location measured from the start of the first segment
         Float64 GetLocation(const SegmentLocation& location) const;

         /// @name The tendons that go through all segments
         /// @{
         void AddTendon(std::shared_ptr<const Tendon> tendon);
         IndexType GetTendonCount() const;
         const Tendon& GetTendon(IndexType tendonIdx) const;
         /// @}

         /// @brief Volume and surface area of a segment without the ducts of the tendons
         GirderSegment::VolumeAndSurfaceArea GetVolumeAndSurfaceArea(SegmentIndexType segIdx) const;

      private:
         GirderIDType m_ID;
         GirderIDType m_LeftID;
         GirderIDType m_RightID;
         std::vector<std::unique_ptr<GirderSegment>> m_Segments;
         std::vector<SegmentReinforcement> m_Reinforcement; // of each segment
         std::vector<std::shared_ptr<const Tendon>> m_Tendons;
      };
   }; // GenericBridge
}; // WBFL
