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
#include <GenericBridgeModel/PierLayout.h>
#include <GeomModel/Primitives.h>
#include <PointDefinedArc.h>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The cross beam of a pier
      ///
      /// The lower cross beam carries the girders. The upper cross beam is cast between and around the girders and reaches to the bottom of the deck.
      /// The top follows the deck. Derived classes supply the bottom.
      ///
      /// A cross beam only knows its dimensions. The Pier puts it together with the deck and the columns; see CrossBeamGeometry for the result.
      class GENERICBRIDGEMODELCLASS CrossBeam
      {
      public:
         /// @brief The dimensions every cross beam has. None of them is negative.
         struct Dimensions
         {
            Float64 UpperHeight; ///< HU, height of the upper cross beam
            Float64 UpperWidth; ///< W2, width of the upper cross beam along the bridge
            Float64 LowerWidth; ///< W1, width of the lower cross beam along the bridge
            LeftRight EndHeight; ///< H1, height of the lower cross beam at its ends
            LeftRight EndTaper; ///< X1, horizontal distance from the top corner of the lower cross beam in to its bottom corner
         };

         /// @brief The bottom of a cross beam
         struct Bottom
         {
            /// @brief A part that is an arc. The arc gives exact elevations, the points along it are close together.
            struct ArcPart
            {
               Float64 Start; ///< location of its left end
               Float64 End; ///< location of its right end
               WBFL::Geometry::PointDefinedArc Arc;
            };

            std::vector<WBFL::Geometry::Point2d> Points; ///< from left to right
            std::vector<ArcPart> Arcs; ///< parts that need exact elevations, may be empty
         };

         /// @brief Tells for each end of the bottom if it slopes up toward the end
         struct SlopedEnds
         {
            bool Left;
            bool Right;
         };

         virtual ~CrossBeam() = default;

         const Dimensions& GetDimensions() const;

         /// @brief Lays out the bottom of the cross beam
         ///
         /// Locations are measured from the alignment in the plane of the pier.
         /// @param top the top of the lower cross beam, from left to right, at least two points
         /// @param columns the columns under the cross beam
         /// @throw XGenericBridge if the bottom can't be made
         virtual Bottom CreateBottom(const std::vector<WBFL::Geometry::Point2d>& top, const ColumnLayout& columns) const = 0;

         /// @brief Tells if the first and last part of the bottom are slopes that rebar has to stay inside of
         virtual SlopedEnds GetSlopedEnds() const;

      protected:
         explicit CrossBeam(const Dimensions& dimensions);
         CrossBeam(const CrossBeam&) = default;
         CrossBeam& operator=(const CrossBeam&) = default;

         /// @brief Bottom corners of the lower cross beam
         WBFL::Geometry::Point2d GetLeftCorner(const std::vector<WBFL::Geometry::Point2d>& top) const;
         WBFL::Geometry::Point2d GetRightCorner(const std::vector<WBFL::Geometry::Point2d>& top) const;

      private:
         Dimensions m_Dimensions;
      };

      /// @brief A cross beam with a bottom that follows its top, and that may slope up toward the ends
      class GENERICBRIDGEMODELCLASS BasicCrossBeam : public CrossBeam
      {
      public:
         /// @param dimensions the dimensions
         /// @param slopeHeight H2, how much deeper the cross beam is after the sloped bottom, not negative
         /// @param slopeEnd X2, horizontal distance from the top corner of the lower cross beam to the end of the sloped bottom, not negative.
         /// It includes the taper of the end (X1).
         BasicCrossBeam(const Dimensions& dimensions, const LeftRight& slopeHeight = { 0.0, 0.0 }, const LeftRight& slopeEnd = { 0.0, 0.0 });

         Bottom CreateBottom(const std::vector<WBFL::Geometry::Point2d>& top, const ColumnLayout& columns) const override;
         SlopedEnds GetSlopedEnds() const override;

      private:
         LeftRight m_SlopeHeight;
         LeftRight m_SlopeEnd;
      };

      /// @brief A cross beam with a bottom of arcs, which rise between the columns
      class GENERICBRIDGEMODELCLASS ScallopedCrossBeam : public CrossBeam
      {
      public:
         /// @param dimensions the dimensions
         /// @param columnDepths depth of the lower cross beam at each column, more than zero
         /// @param radii radius of each arc from left to right: the left overhang, the spaces between columns, and the right overhang. More than zero.
         ScallopedCrossBeam(const Dimensions& dimensions, std::vector<Float64> columnDepths, std::vector<Float64> radii);

         Bottom CreateBottom(const std::vector<WBFL::Geometry::Point2d>& top, const ColumnLayout& columns) const override;

      private:
         std::vector<Float64> m_ColumnDepths;
         std::vector<Float64> m_Radii;
      };

      /// @brief A cross beam with a bottom that goes through given points, along straight lines or arcs
      class GENERICBRIDGEMODELCLASS PointDefinedCrossBeam : public CrossBeam
      {
      public:
         /// @brief A point between the bottom corners
         struct BottomPoint
         {
            Float64 X; ///< distance from the bottom left corner
            Float64 Depth; ///< depth of the lower cross beam
         };

         enum class LineType { Straight, ArcUpward, ArcDownward };

         /// @brief The line between two points
         struct Line
         {
            LineType Type{ LineType::Straight };
            Float64 Radius{ 0.0 }; ///< of an arc
         };

         /// @param dimensions the dimensions
         /// @param points the points between the bottom corners, from left to right
         /// @param lines the lines between the corners and points, from left to right. There is one more line than there are points.
         PointDefinedCrossBeam(const Dimensions& dimensions, std::vector<BottomPoint> points, std::vector<Line> lines);

         /// @brief All points are joined by straight lines
         PointDefinedCrossBeam(const Dimensions& dimensions, std::vector<BottomPoint> points);

         Bottom CreateBottom(const std::vector<WBFL::Geometry::Point2d>& top, const ColumnLayout& columns) const override;

      private:
         std::vector<BottomPoint> m_Points;
         std::vector<Line> m_Lines;
      };
   }; // GenericBridge
}; // WBFL
