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
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief How the depth of a spliced girder segment changes along its length
      ///
      /// ~~~
      ///  support                                               support
      ///   |  left     |  left    |  (straight)  |  right   |  right    |
      ///   | constant  | tapered  |              | tapered  | constant  |
      /// ~~~
      ///
      /// Lengths are measured from the centerline of the support, except at the ends of the girder, where they start at the end of the girder.
      struct DepthVariation
      {
         enum class Type
         {
            None, ///< LeftConstant is the depth of the whole segment
            Linear, ///< a straight line between the constant parts. There are no tapered parts.
            Parabolic, ///< a parabola between the constant parts. There are no tapered parts.
            DoubleLinear, ///< straight lines in the tapered parts
            DoubleParabolic ///< parabolas in the tapered parts
         };

         struct Zone
         {
            Float64 Length{ 0.0 };
            Float64 Height{ 0.0 }; ///< height of the girder. For a tapered part, it is the height at the end that is away from the support.
            Float64 BottomFlangeDepth{ 0.0 }; ///< depth of the bottom flange there
         };

         Type Variation{ Type::None };
         Zone LeftConstant;
         Zone LeftTapered;
         Zone RightTapered;
         Zone RightConstant;
      };

      /// @brief The height and bottom flange depth along a spliced girder, from its first to its last segment
      ///
      /// A parabola can start in one segment and end in another. That is why the depth belongs to the girder, and not to each segment.
      ///
      /// The bottom of a parabola is where the girder is the least deep. There it is level, or it continues the straight line beside it.
      class GENERICBRIDGEMODELCLASS SplicedGirderProfile
      {
      public:
         struct Segment
         {
            SegmentLayout Layout;
            DepthVariation Depth;
         };

         /// @param segments the segments, from the start to the end of the girder
         /// @throws XGenericBridge if the parts of a segment are longer than the segment
         explicit SplicedGirderProfile(std::vector<Segment> segments);

         SegmentIndexType GetSegmentCount() const;
         const Segment& GetSegment(SegmentIndexType segIdx) const;

         /// @brief Location of the start of a segment, measured from the centerline of the first support
         Float64 GetSegmentLocation(SegmentIndexType segIdx) const;

         /// @name Depths at a location measured from the centerline of the first support. They continue past the ends of the girder.
         /// @{
         Float64 GetHeight(Float64 Xgp) const;
         Float64 GetBottomFlangeDepth(Float64 Xgp) const;
         /// @}

         /// @brief Locations in a segment where its depth starts or stops changing, and points along its parabolas. They are measured from the start of the segment.
         std::vector<Float64> GetChangePoints(SegmentIndexType segIdx) const;

      private:
         struct Part; // of the girder, with a constant depth, a line, or a parabola

         /// y = Y + Slope(x - X) + Curvature(x - X)^2 until the location End
         struct Curve
         {
            Float64 End;
            Float64 X, Y, Slope, Curvature;
         };

         std::vector<Segment> m_Segments;
         std::vector<Curve> m_Heights;
         std::vector<Curve> m_BottomFlangeDepths;
         Float64 m_Start; // locations of the ends of the girder
         Float64 m_End;

         std::vector<Part> CreateParts() const;
         static std::vector<Curve> CreateCurves(const std::vector<Part>& parts, Float64 DepthVariation::Zone::* depth);
         Float64 Evaluate(const std::vector<Curve>& curves, Float64 Xgp) const;
      };
   }; // GenericBridge
}; // WBFL
