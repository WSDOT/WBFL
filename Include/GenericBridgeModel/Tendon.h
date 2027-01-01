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
#include <GenericBridgeModel/ReinforcingSteel.h>
#include <GeomModel/Primitives3d.h>
#include <GeomModel/Vector3d.h>
#include <memory>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A part of the path of a tendon
      ///
      /// Points are in the coordinates of the girder: X across it, Y up, and Z along it from its start.
      class GENERICBRIDGEMODELCLASS TendonSegment
      {
      public:
         virtual ~TendonSegment() = default;

         const WBFL::Geometry::Point3d& GetStart() const;
         const WBFL::Geometry::Point3d& GetEnd() const;

         /// @brief Returns true if the segment is at this location along the girder, including right at its ends
         bool ContainsLocation(Float64 z) const;

         /// @param z location along the girder. The segment must contain it.
         WBFL::Geometry::Point3d GetPosition(Float64 z) const;

         /// @brief Slope of the path: X is dx/dz, Y is dy/dz and Z is 1
         /// @param z location along the girder. The segment must contain it.
         WBFL::Geometry::Vector3d GetSlope(Float64 z) const;

         /// @brief Points along the path from its start to its end, close enough together to be joined by straight lines
         virtual std::vector<WBFL::Geometry::Point3d> GetCenterline() const = 0;

         /// @brief Length along the centerline
         Float64 GetLength() const;

         /// @brief Smallest radius of the path, in the plane it curves in. It is Float64_Max if the segment is straight.
         virtual Float64 GetMinimumRadiusOfCurvature() const = 0;

      protected:
         /// @param start the start of the segment
         /// @param end the end, farther along the girder than the start
         TendonSegment(const WBFL::Geometry::Point3d& start, const WBFL::Geometry::Point3d& end);

         TendonSegment(const TendonSegment&) = default;
         TendonSegment& operator=(const TendonSegment&) = default;

         virtual WBFL::Geometry::Point3d OnGetPosition(Float64 z) const = 0;
         virtual WBFL::Geometry::Vector3d OnGetSlope(Float64 z) const = 0;

      private:
         WBFL::Geometry::Point3d m_Start;
         WBFL::Geometry::Point3d m_End;
      };

      /// @brief A straight part of a tendon
      class GENERICBRIDGEMODELCLASS LinearTendonSegment : public TendonSegment
      {
      public:
         LinearTendonSegment(const WBFL::Geometry::Point3d& start, const WBFL::Geometry::Point3d& end);

         std::vector<WBFL::Geometry::Point3d> GetCenterline() const override;
         Float64 GetMinimumRadiusOfCurvature() const override;

      private:
         WBFL::Geometry::Point3d OnGetPosition(Float64 z) const override;
         WBFL::Geometry::Vector3d OnGetSlope(Float64 z) const override;
      };

      /// @brief A part of a tendon that is a parabola, both in elevation and in plan
      class GENERICBRIDGEMODELCLASS ParabolicTendonSegment : public TendonSegment
      {
      public:
         /// @brief The end where the parabola is level and parallel to the girder
         enum class FlatEnd { Start, End };

         ParabolicTendonSegment(const WBFL::Geometry::Point3d& start, const WBFL::Geometry::Point3d& end, FlatEnd flatEnd);

         std::vector<WBFL::Geometry::Point3d> GetCenterline() const override;
         Float64 GetMinimumRadiusOfCurvature() const override;

      private:
         FlatEnd m_FlatEnd;

         const WBFL::Geometry::Point3d& GetFlatPoint() const;
         const WBFL::Geometry::Point3d& GetOtherPoint() const;
         WBFL::Geometry::Point3d OnGetPosition(Float64 z) const override;
         WBFL::Geometry::Vector3d OnGetSlope(Float64 z) const override;
      };

      /// @brief A post-tensioning tendon in its duct
      class GENERICBRIDGEMODELCLASS Tendon
      {
      public:
         /// @brief The end, or ends, a tendon is stressed from
         enum class JackingEnd { Left, Right, Both };

         /// @brief The diameters of a duct, none of them negative
         struct Duct
         {
            Float64 OutsideDiameter;
            Float64 InsideDiameter;
            Float64 NominalDiameter;
         };

         /// @param duct the duct
         /// @param strand the type of strand in the tendon
         /// @param nStrands number of strands
         /// @param jackingEnd where the tendon is stressed
         Tendon(const Duct& duct, std::shared_ptr<const PrestressingStrand> strand, StrandIndexType nStrands, JackingEnd jackingEnd);

         const Duct& GetDuct() const;
         Float64 GetOutsideDuctArea() const;
         Float64 GetInsideDuctArea() const;
         Float64 GetNominalDuctArea() const;

         const std::shared_ptr<const PrestressingStrand>& GetStrand() const;
         StrandIndexType GetStrandCount() const;
         Float64 GetArea() const; ///< of all strands
         JackingEnd GetJackingEnd() const;

         /// @brief Adds the next part of the path
         /// @param segment a segment that starts where the last one ends
         void AddSegment(std::shared_ptr<const TendonSegment> segment);

         const std::vector<std::shared_ptr<const TendonSegment>>& GetSegments() const;

         // The questions below need at least one segment

         const WBFL::Geometry::Point3d& GetStart() const;
         const WBFL::Geometry::Point3d& GetEnd() const;

         /// @brief Returns true if the tendon is at this location along the girder, including right at its ends
         bool ContainsLocation(Float64 z) const;

         /// @param z location along the girder. The tendon must contain it. This is the center of the duct.
         WBFL::Geometry::Point3d GetPosition(Float64 z) const;

         /// @brief Slope of the tendon in plan and elevation, for the change of its direction from one location to another
         /// @param z location along the girder. The tendon must contain it. Where two segments meet, it is the slope of the first one.
         /// @param planAngle angle in plan between the first segment of the girder and its segment at this location, in radians, positive to the right.
         /// It is zero if the girder is straight in plan.
         /// @return X is the slope in plan, positive to the right, Y is the slope in elevation, positive up, and Z is 1
         WBFL::Geometry::Vector3d GetSlope(Float64 z, Float64 planAngle = 0.0) const;

         Float64 GetLength() const; ///< along the path
         std::vector<WBFL::Geometry::Point3d> GetCenterline() const; ///< points along the path

         /// @brief Smallest radius of the path, in the plane it curves in, also where the slope changes from one straight segment to the next.
         /// It is Float64_Max if the tendon is straight.
         Float64 GetMinimumRadiusOfCurvature() const;

      private:
         Duct m_Duct;
         std::shared_ptr<const PrestressingStrand> m_Strand;
         StrandIndexType m_StrandCount;
         JackingEnd m_JackingEnd;
         std::vector<std::shared_ptr<const TendonSegment>> m_Segments;

         const TendonSegment& GetSegmentAt(Float64 z) const;
      };
   }; // GenericBridge
}; // WBFL
