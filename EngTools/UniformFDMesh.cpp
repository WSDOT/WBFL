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

#include <EngTools/EngToolsLib.h>
#include <EngTools/UniformFDMesh.h>

using namespace WBFL::EngTools;

UniformFDMesh::UniformFDMesh(Float64 dx, Float64 dy) :
   m_Dx(dx), m_Dy(dy)
{
}

void UniformFDMesh::HasSymmetry(bool bSymmetric)
{
   m_bIsSymmetric = bSymmetric;
   m_bIsDirty = true;
}

bool UniformFDMesh::HasSymmetry() const
{
   return m_bIsSymmetric;
}

void UniformFDMesh::AllocateElementRows(IndexType nRows)
{
   m_vGridRows.resize(nRows);
   m_bIsDirty = true;
}

void UniformFDMesh::SetElementSize(Float64 dx, Float64 dy)
{
   m_Dx = dx;
   m_Dy = dy;
}

std::pair<Float64,Float64> UniformFDMesh::GetElementSize() const
{
   return { m_Dx,m_Dy };
}

Float64 UniformFDMesh::GetElementArea() const
{
   return m_Dx*m_Dy;
}

Float64 UniformFDMesh::GetMeshArea() const
{
   return (HasSymmetry() ? 2 : 1) * GetElementCount() * GetElementArea();
}

void UniformFDMesh::AddElements(IndexType gridRowIdx, IndexType gridRowStartIdx, IndexType nElements)
{
   PRECONDITION_INDEX(gridRowIdx, m_vGridRows.size());
   m_vGridRows[gridRowIdx] = GridRow{ { gridRowStartIdx, nElements } };
   m_bIsDirty = true;
}

void UniformFDMesh::AddElementRow(IndexType gridRowStartIdx, IndexType nElements)
{
   AddElementRow({ { gridRowStartIdx, nElements } });
}

void UniformFDMesh::AddElementRow(const std::vector<FDMeshRun>& runs)
{
   PRECONDITIONX(!runs.empty(), _T("a mesh row must have elements"));

   GridRow row;
   for (const auto& run : runs)
   {
      // runs without a gap between them would have a boundary where there isn't one
      PRECONDITIONX((row.empty() || row.back().gridRowStartIdx + row.back().nElements < run.gridRowStartIdx), _T("the runs of a mesh row must be from left to right with gaps between them"));
      row.push_back({ run.gridRowStartIdx, run.nElements });
   }
   m_vGridRows.push_back(std::move(row));
   m_bIsDirty = true;
}

IndexType UniformFDMesh::GetElementRowCount() const
{
   return m_vGridRows.size();
}

IndexType UniformFDMesh::GetElementRunCount(IndexType gridRowIdx) const
{
   PRECONDITION_INDEX(gridRowIdx, m_vGridRows.size());
   return m_vGridRows[gridRowIdx].size();
}

std::tuple<IndexType, IndexType, IndexType> UniformFDMesh::GetElementRange(IndexType gridRowIdx) const
{
   PRECONDITIONX(GetElementRunCount(gridRowIdx) == 1, _T("the mesh row has gaps, get the range of each of its runs"));
   return GetElementRange(gridRowIdx, 0);
}

std::tuple<IndexType, IndexType, IndexType> UniformFDMesh::GetElementRange(IndexType gridRowIdx, IndexType runIdx) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   PRECONDITION_INDEX(gridRowIdx, m_vGridRows.size());
   PRECONDITION_INDEX(runIdx, m_vGridRows[gridRowIdx].size());
   const auto& run(m_vGridRows[gridRowIdx][runIdx]);
   return { run.gridRowStartIdx, run.firstElementIdx, run.firstElementIdx + run.nElements - 1 };
}

std::pair<IndexType, IndexType> UniformFDMesh::GetElementPosition(IndexType elementIdx) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   IndexType gridRowIdx = 0; // keep track of the rows
   for (const auto& gridRow : m_vGridRows)
   {
      for (const auto& run : gridRow)
      {
         if (run.ContainsElement(elementIdx))
         {
            IndexType d = elementIdx - run.firstElementIdx; // element count from first element of the run to current element
            IndexType gridRowPositionIdx = run.gridRowStartIdx + d; // position of the element from the start of the grid row
            return { gridRowIdx, gridRowPositionIdx };
         }
      }

      gridRowIdx++;
   }

   PRECONDITIONX(false, _T("the element index isn't in the mesh"));
}

IndexType UniformFDMesh::GetElementCount() const
{
   if (m_bIsDirty)
   {
      Update();
   }
   return m_vElements.size();
}

IndexType UniformFDMesh::GetInteriorNodeCount() const
{
   if (m_bIsDirty)
   {
      Update();
   }

   return m_nInteriorNodes;
}

IndexType UniformFDMesh::GetMaxIntriorNodesPerRow() const
{
   if (m_bIsDirty)
   {
      Update();
   }

   return m_nMaxInteriorNodesPerRow;
}

IndexType UniformFDMesh::GetMaxNodeIndexDifference() const
{
   if (m_bIsDirty)
   {
      Update();
   }

   return m_nMaxNodeIndexDifference;
}

const FDMeshElement* UniformFDMesh::GetElement(IndexType elementIdx) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   return (m_vElements.size() <= elementIdx ? nullptr : &m_vElements[elementIdx]);
}

const FDMeshElement* UniformFDMesh::GetElementAbove(IndexType gridRowIdx, IndexType elementIdx) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   PRECONDITION_INDEX(gridRowIdx, m_vGridRows.size());
   return gridRowIdx == 0 ? nullptr : FindElementInRow(gridRowIdx - 1, GetGridElementIndex(gridRowIdx, elementIdx));
}

const FDMeshElement* UniformFDMesh::GetElementBelow(IndexType gridRowIdx, IndexType elementIdx) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   PRECONDITION_INDEX(gridRowIdx, m_vGridRows.size());
   return gridRowIdx + 1 == m_vGridRows.size() ? nullptr : FindElementInRow(gridRowIdx + 1, GetGridElementIndex(gridRowIdx, elementIdx));
}

const FDMeshElement* UniformFDMesh::FindElementInRow(IndexType gridRowIdx, IndexType gridElementIdx) const
{
   // gridElementIdx is the index of the element counting from the left edge of the overall mesh
   for (const auto& run : m_vGridRows[gridRowIdx])
   {
      if (run.gridRowStartIdx <= gridElementIdx && gridElementIdx < run.gridRowStartIdx + run.nElements)
      {
         return &m_vElements[gridElementIdx - run.gridRowStartIdx + run.firstElementIdx];
      }
   }
   return nullptr;
}

IndexType UniformFDMesh::GetGridElementIndex(IndexType gridRowIdx, IndexType elementIdx) const
{
   const auto& row = m_vGridRows[gridRowIdx];
   for (const auto& run : row)
   {
      if (elementIdx < run.nElements)
      {
         return run.gridRowStartIdx + elementIdx;
      }
      elementIdx -= run.nElements;
   }
   return row.back().gridRowStartIdx + row.back().nElements + elementIdx; // to the right of the row
}

std::pair<IndexType,IndexType> UniformFDMesh::GetGridSize() const
{
   if (m_bIsDirty)
   {
      Update();
   }

   return std::make_pair(m_Nx,m_vGridRows.size());
}

void UniformFDMesh::Update() const
{
   PRECONDITIONX(!m_vGridRows.empty(), _T("the mesh must have at least one row"));
   const bool bAllRowsDefined = std::none_of(m_vGridRows.begin(), m_vGridRows.end(), [](const auto& row) {return row.empty(); });
   PRECONDITIONX(bAllRowsDefined, _T("every mesh row must be defined (AddElements or AddElementRow) before the mesh is used"));

   // number the elements, row by row
   IndexType nElements = 0;
   m_Nx = 0;
   for (auto& row : m_vGridRows)
   {
      for (auto& run : row)
      {
         run.firstElementIdx = nElements;
         nElements += run.nElements;
         m_Nx = Max(m_Nx, run.gridRowStartIdx + run.nElements);
      }
   }

   m_nMaxInteriorNodesPerRow = 0;
   m_nMaxNodeIndexDifference = 0;
   m_vElements.clear();
   m_vElements.reserve(nElements); // pointers to the elements are used below so the vector can't be reallocated

   // create elements for the first row
   // by definition, the top left and top right nodes are boundary nodes
   // the bottom left node of the first element and the bottom right node of the last
   // element of a run are also boundary nodes. we'll deal with the interior nodes as we build the 
   // remaining element rows
   for (const auto& run : m_vGridRows.front())
   {
      m_vElements.resize(m_vElements.size() + run.nElements);
   }

   m_nInteriorNodes = 0; // interior node index
   for (IndexType rowIdx = 1; rowIdx < m_vGridRows.size(); rowIdx++)
   {
      IndexType nInteriorNodesThisRow = 0;
      for (const auto& run : m_vGridRows[rowIdx])
      {
         // loop over all elements in the run
         // the bottom right corner of the last element is a boundary node, unless the mesh is symmetric and the element is at the axis
         const IndexType lastElementThisRunIdx = run.nElements - 1;
         for (IndexType i = 0; i < run.nElements; i++)
         {
            const IndexType elementIdxThisRow = i + run.gridRowStartIdx;

            m_vElements.emplace_back(FDMeshElement());
            FDMeshElement* pElement = &m_vElements.back();

            const FDMeshElement* pElementAbove = FindElementInRow(rowIdx - 1, elementIdxThisRow);

            if (i != 0)
            {
               const FDMeshElement* pPrevElement = &m_vElements[m_vElements.size() - 2];
               pElement->Node[+FDMeshElement::Corner::TopLeft] = pPrevElement->Node[+FDMeshElement::Corner::TopRight];
               if (pElementAbove)
               {
                  // bottom left node of the element above this element shares this element's top left node
                  (const_cast<FDMeshElement*>(pElementAbove))->Node[+FDMeshElement::Corner::BottomLeft] = pElement->Node[+FDMeshElement::Corner::TopLeft];
               }
            }

            if (pElementAbove)
            {
               const FDMeshElement* pElementAboveRight = FindElementInRow(rowIdx - 1, elementIdxThisRow + 1);
               if (
                  // if this is not the last element in the run and there is an element above and to the right of this element, the right nodes aren't on a boundary
                  (i != lastElementThisRunIdx && pElementAboveRight != nullptr)
                  || // -OR-
                  // if this is the last element in the run, and there is symmetry, and this element is in the last column of the grid, this is an "interior" node (on the symmetry axis)
                  (i == lastElementThisRunIdx && m_bIsSymmetric && elementIdxThisRow == m_Nx - 1)
                  )
               {
                  pElement->Node[+FDMeshElement::Corner::TopRight] = m_nInteriorNodes; // this is an interior node

                  // the element above has the same node, and the node above it
                  const auto nodeAbove = pElementAbove->Node[+FDMeshElement::Corner::TopRight];
                  if (nodeAbove != INVALID_INDEX)
                     m_nMaxNodeIndexDifference = Max(m_nMaxNodeIndexDifference, m_nInteriorNodes - nodeAbove);

                  nInteriorNodesThisRow++;
                  m_nInteriorNodes++;

                  // bottom right node of the element above this element shares this element's top right node
                  (const_cast<FDMeshElement*>(pElementAbove))->Node[+FDMeshElement::Corner::BottomRight] = pElement->Node[+FDMeshElement::Corner::TopRight];
               }
            }
         } // next element in the run
      } // next run
      m_nMaxInteriorNodesPerRow = Max(m_nMaxInteriorNodesPerRow, nInteriorNodesThisRow);
   } // next row

   m_bIsDirty = false;
}

#if defined _DEBUG
void UniformFDMesh::Dump(WBFL::Debug::LogContext& os) const
{
   if (m_bIsDirty)
   {
      Update();
   }

   for (const auto& row : m_vGridRows)
   {
      os << _T("[");
      const IndexType firstElementIdx = row.front().firstElementIdx, nElements = row.back().firstElementIdx + row.back().nElements - firstElementIdx;
      for (IndexType i = 0; i < nElements; i++)
      {
         IndexType elementIdx = firstElementIdx + i;
         os << elementIdx << _T(" (");
         for (int j = 0; j < 4; j++)
         {
            if (m_vElements[elementIdx].Node[j] == INVALID_INDEX)
            {
               os << _T("-");
            }
            else
            {
               os << m_vElements[elementIdx].Node[j];
            }
            os << _T(", ");
         }
         os << _T(") ");
      }
      os << _T("]") << WBFL::Debug::endl;
   }
}
#endif // _DEBUG
