///////////////////////////////////////////////////////////////////////
// BEToolbox
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#pragma once

#include <EngTools\EngToolsExp.h>
#include <array>
#include <vector>
#include <memory>

namespace WBFL
{
   namespace EngTools
   {
      /// An element in a UniformFDMesh
      class ENGTOOLSCLASS FDMeshElement
      {
      public:
         // access array with Corner enum
         enum class Corner { BottomLeft, BottomRight, TopRight, TopLeft }; // the order of this must match the order of the poly points in a rectangle object

         /// Indices of the nodes of the mesh element. Use the Corner enum to access the array. 
         /// Indices are INVALID_INDEX when the node attached to a boundary or the index of
         /// and internal node
         std::array<IndexType, 4> Node{ INVALID_INDEX,INVALID_INDEX,INVALID_INDEX,INVALID_INDEX };
      };
      inline constexpr auto operator+(FDMeshElement::Corner c) noexcept { return std::underlying_type<FDMeshElement::Corner>::type(c); }

      /// Elements that are next to each other in a row of a UniformFDMesh
      struct FDMeshRun
      {
         IndexType gridRowStartIdx; ///< index within the grid row where the first element is located
         IndexType nElements; ///< number of elements

         bool operator==(const FDMeshRun& other) const = default;
      };

      /// A finite difference mesh of uniformly sized mesh elements
      ///
      /// A row of elements can have gaps, for example between the legs of a double tee. The elements between two gaps are a run.
      /// The elements are numbered row by row from left to right, without a number for the gaps.
      class ENGTOOLSCLASS UniformFDMesh
      {
      public:
         UniformFDMesh() = default; ///< Default constructor. Call SetElementSize() before using this mesh
         UniformFDMesh(Float64 dx, Float64 dy); ///< Creates a mesh with dx by dy size elements
         ~UniformFDMesh() = default;

         void HasSymmetry(bool bSymmetric); ///< Indicates if the mesh has a vertical axis of symmetry on its right hand boundary
         bool HasSymmetry() const; ///< Returns true if the mesh is symmetric

         void AllocateElementRows(IndexType nRows); ///< Allocates element rows for the mesh. This must be called prior to calling AddElements(). AddElements() must be called for every row before the mesh is used (precondition)
         void SetElementSize(Float64 dx, Float64 dy); ///< Sets the size of the mesh elements
         std::pair<Float64,Float64> GetElementSize() const; ///< Gets the size of the mesh elements (dx,dy)
         Float64 GetElementArea() const; ///< Returns the area of a single mesh element
         Float64 GetMeshArea() const; ///< Returns the total mesh area

         /// Adds elements to a previously allocated mesh row. The rows can be defined in any order.
         void AddElements(IndexType gridRowIdx, /**< index of the grid row where elements are being added */
            IndexType gridRowStartIdx, /**< index within the grid row where the first element is located */
            IndexType nElements/**< number of elements to add */
         );

         /// Adds a new row of mesh elements, that can have gaps, at the bottom of the mesh
         /// \param runs the elements from left to right. There must be at least one, and there must be a gap between them (precondition)
         void AddElementRow(const std::vector<FDMeshRun>& runs);

         /// Adds a new row of mesh elements at the bottom of the mesh
         void AddElementRow(IndexType gridRowStartIdx, /**< index within the grid row where the first element is located */
            IndexType nElements/**< number of elements to add */
         );

         IndexType GetElementRowCount() const; ///< Returns the number of element rows in the mesh


         /// Returns the number of runs of elements in a row. It is 1 if the row doesn't have gaps.
         IndexType GetElementRunCount(IndexType gridRowIdx) const;

         /// Gets the range of element indices in a row that doesn't have gaps (precondition)
         /// \param gridRowIdx grid row for which to get the element range
         /// \return GridRowStartIdx, FirstElementIdx, LastElementIdx
         /// GridRowStartIdx = index within the grid row where the first element is located
         /// FirstElementIdx = global index of the first element in the row
         /// LastElementIdx = global index of the last element in the row
         std::tuple<IndexType,IndexType,IndexType> GetElementRange(IndexType gridRowIdx) const;

         /// Gets the range of element indices in one of the runs of a row. Returns the same as GetElementRange(gridRowIdx), for the run.
         std::tuple<IndexType, IndexType, IndexType> GetElementRange(IndexType gridRowIdx, IndexType runIdx) const;

         /// @brief Gets the position of an element
         /// @param elementIdx 
         /// @return GridRowIdx, GridRowPositionIdx
         std::pair<IndexType,IndexType> GetElementPosition(IndexType elementIdx) const;

         IndexType GetElementCount() const; ///< Returns the total number of elements in the mesh
         IndexType GetInteriorNodeCount() const; ///< Returns the number of interior nodes
         IndexType GetMaxIntriorNodesPerRow() const; ///< Returns the maximum number of interior nodes per row

         /// Returns the greatest difference between the index of an interior node and the index of the interior node directly below it.
         /// It can be more than GetMaxIntriorNodesPerRow() if the parts of the mesh above and below a row are on different sides.
         IndexType GetMaxNodeIndexDifference() const;

         /// Returns the specified mesh element or nullptr if the mesh doesn't have this element
         const FDMeshElement* GetElement(IndexType elementIdx /**< global index of the desired element*/) const;

         /// Returns the mesh element directly above the specified element or nullptr if there isn't one
         const FDMeshElement* GetElementAbove(IndexType gridRowIdx /**< row where the element is located*/,
            IndexType elementIdx /**< index of the element within the row. The first element in the row is 0 */
         ) const;

         /// Returns the mesh element directly below the specified element or nullptr if there isn't one
         const FDMeshElement* GetElementBelow(IndexType gridRowIdx /**< row where the element is located*/,
            IndexType elementIdx /**< index of the element within the row. The first element in the row is 0 */
         ) const;

         /// @brief Returns the overall size of the mesh
         /// @return Pair in the form of (Nx,Ny)
         std::pair<IndexType, IndexType> GetGridSize() const;

#if defined _DEBUG
         void Dump(WBFL::Debug::LogContext& os) const;
#endif // _DEBUG

      protected:
         Float64 m_Dx{ 0 }, m_Dy{ 0 }; // element dimensions
         bool m_bIsSymmetric{ false };

         struct ElementRun
         {
            IndexType gridRowStartIdx; // index in the grid row where the first element is located
            IndexType nElements; // number of elements in this run
            IndexType firstElementIdx{ INVALID_INDEX }; // global index of the first element in this run (computed when the mesh is updated)

            inline bool ContainsElement(IndexType elementIdx) const { return firstElementIdx <= elementIdx && elementIdx < (firstElementIdx + nElements); }
         };
         using GridRow = std::vector<ElementRun>; // from left to right. It is empty until the row is defined
         mutable std::vector<GridRow> m_vGridRows;
         mutable std::vector<FDMeshElement> m_vElements;
         mutable IndexType m_Nx{ 0 }; // overall number of grid squares in a row. if the mesh is symmetric, its right hand edge is the axis of symmetry
         mutable IndexType m_nMaxInteriorNodesPerRow{ 0 }; // maximum number of interior nodes in a row
         mutable IndexType m_nMaxNodeIndexDifference{ 0 }; // maximum difference between the indices of nodes above each other
         mutable IndexType m_nInteriorNodes{ 0 }; // number of interior nodes (this is the number of degrees of freedom in the FD model)

         mutable bool m_bIsDirty{ true };
         void Update() const;
         const FDMeshElement* FindElementInRow(IndexType gridRowIdx, IndexType gridElementIdx) const;
         IndexType GetGridElementIndex(IndexType gridRowIdx, IndexType elementIdx) const; // position in the grid row of an element that is counted from the first one in the row
      };
   };
};