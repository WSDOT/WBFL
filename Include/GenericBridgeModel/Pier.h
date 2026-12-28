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
#include <GenericBridgeModel/CrossBeam.h>
#include <GenericBridgeModel/PierLayout.h>
#include <GenericBridgeModel/RebarLayout.h>
#include <GeomModel/Shape.h>
#include <Math/PiecewiseFunction.h>
#include <memory>
#include <optional>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      class Pier;

      /// @brief How the superstructure is connected to a pier
      enum class PierType
      {
         Continuous, ///< the superstructure is continuous over the pier, but not connected to it
         Integral, ///< the upper cross beam is connected to the lower one, and they work together
         Expansion ///< there is an expansion joint at the pier. Each side has its own upper cross beam.
      };

      /// @brief The parts of a cross beam that a question is about
      enum class CrossBeamParts
      {
         Lower, ///< only the lower cross beam
         All ///< the lower and the upper cross beam
      };

      /// @brief A surface of a cross beam that rebar is placed from
      enum class CrossBeamSurface
      {
         Top, ///< top of the upper cross beam
         LowerTop, ///< top of the lower cross beam
         Bottom ///< bottom of the lower cross beam
      };

      /// @brief The cross beam of a pier as it is in the bridge, with the deck above it and the columns below it
      ///
      /// The points of a profile are measured from the alignment in the plane of the pier (X) and have elevations (Y).
      /// The locations Xxb are measured from the bottom left corner of the lower cross beam.
      class GENERICBRIDGEMODELCLASS CrossBeamGeometry
      {
      public:
         /// @throw XGenericBridge if the cross beam doesn't fit the pier
         explicit CrossBeamGeometry(const Pier& pier);

         CrossBeamGeometry(const CrossBeamGeometry&) = delete;
         CrossBeamGeometry& operator=(const CrossBeamGeometry&) = delete;

         /// @brief Horizontal length of a surface, from end to end
         Float64 GetLength(CrossBeamSurface surface) const;

         /// @brief A surface, from left to right
         const std::vector<WBFL::Geometry::Point2d>& GetSurface(CrossBeamSurface surface) const;

         /// @brief A line parallel to a surface, cut off at the ends of the cross beam
         /// @param surface the surface
         /// @param offset vertical distance from the surface, positive up
         std::vector<WBFL::Geometry::Point2d> CreateOffsetSurface(CrossBeamSurface surface, Float64 offset) const;

         /// @brief The cross beam seen from the front
         std::unique_ptr<WBFL::Geometry::Shape> CreateProfile(CrossBeamParts parts) const;

         Float64 GetDepth(Float64 Xxb, CrossBeamParts parts) const;

         /// @brief The cross section of the cross beam. It is centered on the pier (X) and has elevations (Y).
         std::unique_ptr<WBFL::Geometry::Shape> CreateSection(Float64 Xxb, CrossBeamParts parts) const;

      private:
         Float64 m_Origin; // location of the bottom left corner from the alignment
         Float64 m_UpperHeight;
         Float64 m_UpperWidth;
         Float64 m_LowerWidth;
         std::vector<Float64> m_UpperHalves; // for an expansion pier, where the two halves of the upper cross beam are centered
         CrossBeam::SlopedEnds m_SlopedEnds;
         std::vector<WBFL::Geometry::Point2d> m_Top;
         std::vector<WBFL::Geometry::Point2d> m_LowerTop;
         CrossBeam::Bottom m_Bottom;
         WBFL::Math::PiecewiseFunction m_LowerTopElevation;
         WBFL::Math::PiecewiseFunction m_BottomElevation;
      };

      /// @brief A pier: a cross beam on columns, with bearings for the girders, under a deck
      ///
      /// Coordinate system | Origin
      /// ------------------|-------
      /// Pier | the alignment
      /// Curb line | the left curb line
      /// Cross beam | the bottom left corner of the lower cross beam
      ///
      /// All are measured in the plane of the pier, positive to the right.
      ///
      /// Set the parts in any order. Questions can be asked when the parts they are about are set. Replacing a part is noticed by all others.
      class GENERICBRIDGEMODELCLASS Pier
      {
      public:
         void SetType(PierType type);
         PierType GetType() const;

         /// @brief Sets the skew angle of the pier, in radians. It is zero when the pier is normal to the alignment.
         void SetSkewAngle(Float64 skewAngle);
         Float64 GetSkewAngle() const;

         /// @brief Sets the offsets of the curb lines from the alignment, measured normal to it. Negative is to the left.
         void SetCurbLineOffset(const LeftRight& offset);
         LeftRight GetCurbLineOffset() const; ///< normal to the alignment
         LeftRight GetSkewedCurbLineOffset() const; ///< in the plane of the pier

         /// @brief Sets the top of the deck along the pier
         /// @param profile points in pier coordinates with elevations, from left to right, at least one. The deck is level past the ends.
         /// @param thickness thickness of the deck, not negative
         void SetDeck(std::vector<WBFL::Geometry::Point2d> profile, Float64 thickness);
         const std::vector<WBFL::Geometry::Point2d>& GetDeckProfile() const;
         Float64 GetDeckThickness() const;
         Float64 GetDeckElevation(Float64 Xp) const; ///< Xp is in pier coordinates

         void SetColumnLayout(const ColumnLayout& columns);
         const ColumnLayout& GetColumnLayout() const;

         void SetCrossBeam(std::shared_ptr<const CrossBeam> crossBeam);
         const CrossBeam& GetCrossBeam() const;

         void SetBearingLines(std::vector<BearingLine> bearingLines);
         const std::vector<BearingLine>& GetBearingLines() const;

         Float64 ConvertPierToCurbLine(Float64 Xp) const;
         Float64 ConvertCurbLineToPier(Float64 Xcl) const;
         Float64 ConvertPierToCrossBeam(Float64 Xp) const;
         Float64 ConvertCrossBeamToPier(Float64 Xxb) const;

         /// @brief The cross beam between the deck and the columns
         ///
         /// It is calculated the first time after a part of the pier was set, and is valid until the next part is set.
         /// @throw XGenericBridge if the cross beam doesn't fit the pier
         const CrossBeamGeometry& GetCrossBeamGeometry() const;

         /// @brief The parts of the cross beam that carry load
         /// @param stageIdx zero before the upper cross beam is cast. After that, the upper cross beam of an integral pier works together with the lower one.
         CrossBeamParts GetStructuralParts(StageIndexType stageIdx) const;

         Float64 GetColumnLocation(ColumnIndexType colIdx) const; ///< in cross beam coordinates
         Float64 GetTopOfColumnElevation(ColumnIndexType colIdx) const;
         Float64 GetBaseOfColumnElevation(ColumnIndexType colIdx) const;
         Float64 GetColumnHeight(ColumnIndexType colIdx) const;
         Float64 GetColumnLength(ColumnIndexType colIdx) const;

         Float64 GetBearingLocation(IndexType lineIdx, IndexType brgIdx) const; ///< in cross beam coordinates
         Float64 GetBearingElevation(IndexType lineIdx, IndexType brgIdx) const; ///< top of the lower cross beam at the bearing

         /// @brief Sets the reinforcement of the cross beam. The rows are in cross beam coordinates.
         ///
         /// Changing any other part of the pier removes it, because its rows were made for the cross beam as it was.
         void SetRebarLayout(std::shared_ptr<const RebarLayout> rebarLayout);
         const std::shared_ptr<const RebarLayout>& GetRebarLayout() const; ///< nullptr if there isn't any

      private:
         PierType m_Type{ PierType::Continuous };
         Float64 m_SkewAngle{ 0.0 };
         LeftRight m_CurbLineOffset{ 0.0, 0.0 };
         std::vector<WBFL::Geometry::Point2d> m_DeckProfile;
         Float64 m_DeckThickness{ 0.0 };
         std::optional<ColumnLayout> m_ColumnLayout;
         std::shared_ptr<const CrossBeam> m_CrossBeam;
         std::vector<BearingLine> m_BearingLines;
         std::shared_ptr<const RebarLayout> m_RebarLayout;
         mutable std::shared_ptr<const CrossBeamGeometry> m_CrossBeamGeometry; // nullptr when a part changed

         void OnChanged();
         const TransverseLayout& GetBearings(IndexType lineIdx) const;
      };

      /// @brief A row of bars along a surface of a cross beam
      ///
      /// The row follows the surface of the cross beam as it is when the row is made.
      class GENERICBRIDGEMODELCLASS CrossBeamRebarRow : public RebarRow
      {
      public:
         /// @param pier the pier with the cross beam
         /// @param start location where the bars start, in cross beam coordinates
         /// @param end location where the bars end, not before the start
         /// @param surface the surface the bars follow
         /// @param cover from the surface to the outside of the bars, measured vertically
         /// @param bars the bars. The anchor point is at the center of the cross beam.
         CrossBeamRebarRow(const Pier& pier, Float64 start, Float64 end, CrossBeamSurface surface, Float64 cover, const Bars& bars);

         std::vector<WBFL::Geometry::Point2d> GetProfile() const override;

         /// @brief The profile with the hooks added to it, for drawing
         ///
         /// The hooks are turned into the cross beam, 15 degrees off from their real angle so that they can be told apart from other bars.
         /// @param extension length of the hooks past the ends of the bars. It isn't used where there is no hook.
         std::vector<WBFL::Geometry::Point2d> GetHookedProfile(const LeftRight& extension) const;

      private:
         CrossBeamSurface m_Surface;
         std::vector<WBFL::Geometry::Point2d> m_Line; // centerline of the bars from end to end of the cross beam, in cross beam coordinates

         WBFL::Geometry::Point2d OnGetAnchorPoint(Float64 distFromStart) const override;
      };
   }; // GenericBridge
}; // WBFL
