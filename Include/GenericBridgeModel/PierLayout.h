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
#include <GenericBridgeModel/GirderSection.h>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief Things in a row across the bridge, such as columns or bearings
      ///
      /// One of them, the reference, is located from the alignment. The spacing locates the others.
      class GENERICBRIDGEMODELCLASS TransverseLayout
      {
      public:
         /// @param spacing distances between adjacent items, from left to right, each more than zero. There is one more item than there are spaces.
         /// @param refIdx index of the reference item
         /// @param refOffset offset of the reference item from the alignment, in the plane of the pier. Negative is to the left.
         explicit TransverseLayout(std::vector<Float64> spacing = {}, IndexType refIdx = 0, Float64 refOffset = 0.0);

         IndexType GetCount() const;
         Float64 GetSpacing(SpacingIndexType spaceIdx) const;
         Float64 GetWidth() const; ///< from the first item to the last

         /// @brief Offset of an item from the alignment, in the plane of the pier
         Float64 GetOffset(IndexType idx) const;

      private:
         std::vector<Float64> m_Spacing;
         IndexType m_RefIdx;
         Float64 m_RefOffset;
      };

      /// @brief A column. Its top is at the bottom of the cross beam.
      class GENERICBRIDGEMODELCLASS Column
      {
      public:
         /// @param height vertical distance from the base to the bottom of the cross beam, not negative
         /// @param baseOffset horizontal distance from the top to the base
         static Column FromHeight(Float64 height, Float64 baseOffset = 0.0);

         /// @param baseElevation elevation of the base. The height follows from the elevation of the cross beam.
         /// @param baseOffset horizontal distance from the top to the base
         static Column FromBaseElevation(Float64 baseElevation, Float64 baseOffset = 0.0);

         Float64 GetBaseOffset() const;
         Float64 GetHeight(Float64 topElevation) const;
         Float64 GetBaseElevation(Float64 topElevation) const;
         Float64 GetLength(Float64 topElevation) const; ///< along the column

      private:
         Column(bool bHasHeight, Float64 value, Float64 baseOffset);
         bool m_bHasHeight; // otherwise it has a base elevation
         Float64 m_Value;
         Float64 m_BaseOffset;
      };

      /// @brief The columns of a pier, and how far the cross beam extends past them
      class GENERICBRIDGEMODELCLASS ColumnLayout
      {
      public:
         /// @param columns the columns, at least one
         /// @param layout where they are, one item for each column
         /// @param overhang distances from the outside columns to the ends of the top of the lower cross beam, not negative
         ColumnLayout(std::vector<Column> columns, const TransverseLayout& layout, const LeftRight& overhang);

         ColumnIndexType GetCount() const;
         const Column& GetColumn(ColumnIndexType colIdx) const;
         const TransverseLayout& GetLayout() const;
         const LeftRight& GetOverhang() const;

      private:
         std::vector<Column> m_Columns;
         TransverseLayout m_Layout;
         LeftRight m_Overhang;
      };

      /// @brief A line of bearings along a pier
      struct BearingLine
      {
         Float64 Offset{ 0.0 }; ///< from the centerline of the pier, positive ahead on station
         TransverseLayout Bearings;
      };
   }; // GenericBridge
}; // WBFL
