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

#include <GenericBridgeModel/ReinforcingSteel.h>
#include <GeomModel/Primitives.h>
#include <memory>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The hook at the end of a reinforcing bar
      enum class HookType { None, Hook90, Hook135, Hook180 };

      /// @brief How the bars of a row are placed relative to the row's anchor point
      enum class RowArrangement
      {
         AnchorAtLeft,         ///< the first bar is at the anchor point, the others to the right of it
         HorizontallyCentered, ///< a horizontal row, centered on the anchor point
         AnchorAtRight,        ///< the first bar is at the anchor point, the others to the left of it
         AnchorAtTop,          ///< the first bar is at the anchor point, the others below it
         VerticallyCentered,   ///< a vertical row, centered on the anchor point
         AnchorAtBottom        ///< the first bar is at the anchor point, the others above it
      };

      /// @brief A row of equally spaced, identical bars along a part of a member
      ///
      /// The anchor point of the row can move along the member. Derived classes define where it is.
      /// Locations along the member are measured from its start.
      class GENERICBRIDGEMODELCLASS RebarRow
      {
      public:
         /// @brief The bars of a row
         struct Bars
         {
            std::shared_ptr<const Rebar> Rebar; ///< required
            IndexType Count{ 1 };
            Float64 Spacing{ 0.0 }; ///< between the centers of adjacent bars
            RowArrangement Arrangement{ RowArrangement::HorizontallyCentered };
            HookType LeftHook{ HookType::None }; ///< at the start of the bars
            HookType RightHook{ HookType::None }; ///< at the end of the bars
         };

         virtual ~RebarRow() = default;

         /// @brief Location along the member where the bars start
         Float64 GetStart() const;

         /// @brief Location along the member where the bars end
         Float64 GetEnd() const;

         Float64 GetLength() const;

         /// @brief Returns true if the bars are at this location, including right at their start and end
         bool ContainsLocation(Float64 location) const;

         const Bars& GetBars() const;

         /// @brief Returns the center of a bar in the cross section of the member
         /// @param location location along the member. The row must contain it.
         /// @param barIdx index of the bar in the row
         WBFL::Geometry::Point2d GetBarLocation(Float64 location, IndexType barIdx) const;

         /// @brief Returns the anchor point of the row in the cross section of the member
         /// @param location location along the member. The row must contain it.
         WBFL::Geometry::Point2d GetAnchorPoint(Float64 location) const;

         /// @brief Returns the elevation of the row along the member, for drawing it from the side
         /// @return Points with the location along the member (X) and the elevation of the anchor point (Y)
         virtual std::vector<WBFL::Geometry::Point2d> GetProfile() const = 0;

      protected:
         /// @param start location along the member where the bars start
         /// @param end location along the member where the bars end, not before the start
         /// @param bars the bars
         RebarRow(Float64 start, Float64 end, const Bars& bars);

         RebarRow(const RebarRow&) = default;
         RebarRow& operator=(const RebarRow&) = default;

         /// @brief Returns the anchor point at a distance from the start of the bars
         virtual WBFL::Geometry::Point2d OnGetAnchorPoint(Float64 distFromStart) const = 0;

      private:
         Float64 m_Start;
         Float64 m_End;
         Bars m_Bars;
      };

      /// @brief A row that runs in a straight line between an anchor point at its start and one at its end
      class GENERICBRIDGEMODELCLASS StraightRebarRow : public RebarRow
      {
      public:
         /// @param start location along the member where the bars start
         /// @param end location along the member where the bars end, not before the start
         /// @param startAnchor anchor point of the row at its start
         /// @param endAnchor anchor point of the row at its end
         /// @param bars the bars
         StraightRebarRow(Float64 start, Float64 end, const WBFL::Geometry::Point2d& startAnchor, const WBFL::Geometry::Point2d& endAnchor, const Bars& bars);

         std::vector<WBFL::Geometry::Point2d> GetProfile() const override;

      private:
         WBFL::Geometry::Point2d m_StartAnchor;
         WBFL::Geometry::Point2d m_EndAnchor;

         WBFL::Geometry::Point2d OnGetAnchorPoint(Float64 distFromStart) const override;
      };

      /// @brief A bar in a cross section
      struct RebarInSection
      {
         WBFL::Geometry::Point2d Location; ///< center of the bar
         Float64 LeftExtension; ///< length of the bar before the section
         Float64 RightExtension; ///< length of the bar after the section
         HookType LeftHook;
         HookType RightHook;
         std::shared_ptr<const Rebar> Rebar;
         std::shared_ptr<const RebarRow> Row; ///< the row of the bar
      };

      /// @brief The bars in a cross section
      using RebarSection = std::vector<RebarInSection>;

      /// @brief The longitudinal reinforcement of a member
      class GENERICBRIDGEMODELCLASS RebarLayout
      {
      public:
         void AddRow(std::shared_ptr<const RebarRow> row);

         const std::vector<std::shared_ptr<const RebarRow>>& GetRows() const;

         /// @brief Cuts the member and returns the bars that are installed in a stage, row by row
         /// @param location location along the member
         /// @param stageIdx the stage
         RebarSection CreateSection(Float64 location, StageIndexType stageIdx) const;

         /// @brief Cuts the member and returns all bars, whatever stage they are installed in
         /// @param location location along the member
         RebarSection CreateSection(Float64 location) const;

      private:
         std::vector<std::shared_ptr<const RebarRow>> m_Rows;
      };
   }; // GenericBridge
}; // WBFL
