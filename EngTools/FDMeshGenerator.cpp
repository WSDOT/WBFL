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
#include "FDMeshGenerator.h"

#include <GeomModel/Shape.h>
#include <GeomModel/Primitives.h>
#include <GeomModel/ShapeProperties.h>
#include <System/Threads.h>

#include <vector>
#include <algorithm>
#include <future>

using namespace WBFL::EngTools;

FDMeshGenerator::FDMeshGenerator(Float64 dxMin, Float64 dyMin) :
   m_DxMin(dxMin), m_DyMin(dyMin)
{
}

std::unique_ptr<UniformFDMesh> FDMeshGenerator::GenerateMesh(const WBFL::Geometry::Shape* shape, bool bIgnoreSymmetry) const
{
   if (!bIgnoreSymmetry && IsZero(shape->GetProperties().GetIxy()))
   {
      // Ixy is also zero when the only axis of symmetry is horizontal. The mesh isn't created if the left and right halves of the shape are different
      if (auto mesh = CreateMesh(shape, true))
      {
         return mesh;
      }
   }

   return CreateMesh(shape, false);
}

std::unique_ptr<UniformFDMesh> FDMeshGenerator::CreateMesh(const WBFL::Geometry::Shape* shape, bool bSymmetric) const
{
   std::unique_ptr<UniformFDMesh> mesh = std::make_unique<UniformFDMesh>();

   auto bbox = shape->GetBoundingBox();
   Float64 width = bbox.Width();
   Float64 height = bbox.Height();

   if (bSymmetric)
   {
      // only the left half of the shape is modeled
      width /= 2;
      mesh->HasSymmetry(true);
   }

   // the elements are at least the minimum size, unless the shape is smaller than one element
   IndexType Nx = Max(IndexType(width / m_DxMin), IndexType(1));
   IndexType Ny = Max(IndexType(height / m_DyMin), IndexType(1));

   if (mesh->HasSymmetry() && ::IsOdd(Nx))
   {
      // for a symmetric mesh the rows must have an even number of elements
      Nx++;
   }

   Float64 Dx = width / Nx;
   Float64 Dy = height / Ny;

   mesh->SetElementSize(Dx, Dy);

   auto pntTopLeft = bbox.TopLeft();
   auto [tlx,tly] = pntTopLeft.GetLocation();

   // The rows are generated in several threads. The threads don't have access to the mesh. The rows are added to the mesh when they are all done
   std::vector<MeshRow> vRows(Ny);
   std::atomic<bool> bHalvesMatch{ true };
   auto generate_rows = [&](IndexType rowStart, IndexType rowEnd)
   {
      for (IndexType row = rowStart; row < rowEnd; row++)
      {
         vRows[row] = GenerateMeshRow(row, Nx, Dx, Dy, tlx, tly, shape);
         if (bSymmetric && !IsRowSymmetric(row, Nx, Dx, Dy, tlx, tly, shape))
         {
            bHalvesMatch = false;
         }
      }
   };

   IndexType nWorkerThreads, nRowsPerThread;
   WBFL::System::Threads::GetThreadParameters(Ny, nWorkerThreads, nRowsPerThread);
   std::vector<std::future<void>> vFutures;
   IndexType rowStart = 0;
   for (IndexType t = 0; t < nWorkerThreads; t++)
   {
      IndexType rowEnd = rowStart + nRowsPerThread;
      vFutures.emplace_back(std::async(generate_rows, rowStart, rowEnd));
      rowStart = rowEnd;
   }
   generate_rows(rowStart, Ny);

   for (auto& f : vFutures)
   {
      f.get();
   }

   if (!bHalvesMatch)
   {
      return nullptr;
   }

   FillEnclosedVoids(vRows, bSymmetric);

   for (auto& row : vRows)
   {
      if (std::ranges::find(row, 1) == row.end())
      {
         // The row doesn't have any elements that meet the meshing criteria
         // however, the row can't be empty. add one element
         row.back() = 1;
      }

      std::vector<FDMeshRun> runs;
      for (IndexType col = 0; col < Nx; col++)
      {
         if (!row[col]) continue;
         if (col == 0 || !row[col - 1])
            runs.push_back({ col, 1 });
         else
            runs.back().nElements++;
      }
      mesh->AddElementRow(runs);
   }

   return mesh;
}

bool FDMeshGenerator::IsRowSymmetric(IndexType row, IndexType Nx, Float64 dx, Float64 dy, Float64 tlx, Float64 tly, const WBFL::Geometry::Shape* shape)
{
   // Shapes often have horizontal edges exactly at the center of a row, where round off decides if a point is in the shape.
   // Move the row a little so both halves have the same result
   tly -= 0.001 * dy;

   // The right half is generated from the right edge towards the axis of symmetry
   const auto left = GenerateMeshRow(row, Nx, dx, dy, tlx, tly, shape);
   const auto right = GenerateMeshRow(row, Nx, -dx, dy, tlx + 2 * Nx * dx, tly, shape);

   // round off can also move a vertical edge by one element
   for (IndexType col = 0; col < Nx; col++)
   {
      if (left[col] == right[col]) continue;

      const bool bEdgeMoved = (0 < col && right[col - 1] == left[col]) || (col + 1 < Nx && right[col + 1] == left[col]);
      if (!bEdgeMoved) return false;
   }
   return true;
}

FDMeshGenerator::MeshRow FDMeshGenerator::GenerateMeshRow(IndexType row, IndexType Nx, Float64 dx, Float64 dy, Float64 tlx, Float64 tly, const WBFL::Geometry::Shape* shape)
{
   const Float64 cy = tly - row * dy - dy / 2;

   MeshRow elements(Nx);
   for (IndexType col = 0; col < Nx; col++)
   {
      elements[col] = shape->PointInShape(WBFL::Geometry::Point2d(tlx + col * dx + dx / 2, cy)) ? 1 : 0;
   }
   return elements;
}

void FDMeshGenerator::FillEnclosedVoids(std::vector<MeshRow>& rows, bool bSymmetric)
{
   const IndexType Ny = rows.size();
   const IndexType Nx = rows.front().size();

   // Start at the edges of the grid and go to every element outside the shape that can be reached. The right edge of a symmetric mesh is
   // inside the shape's bounding box, so a void at the axis isn't open there.
   constexpr char outside = 2;
   std::vector<std::pair<IndexType, IndexType>> stack;
   auto visit = [&](IndexType row, IndexType col)
   {
      if (rows[row][col] == 0)
      {
         rows[row][col] = outside;
         stack.emplace_back(row, col);
      }
   };

   for (IndexType row = 0; row < Ny; row++)
   {
      visit(row, 0);
      if (!bSymmetric) visit(row, Nx - 1);
   }

   for (IndexType col = 0; col < Nx; col++)
   {
      visit(0, col);
      visit(Ny - 1, col);
   }

   while (!stack.empty())
   {
      const auto [row, col] = stack.back();
      stack.pop_back();
      if (0 < row) visit(row - 1, col);
      if (row + 1 < Ny) visit(row + 1, col);
      if (0 < col) visit(row, col - 1);
      if (col + 1 < Nx) visit(row, col + 1);
   }

   for (auto& row : rows)
   {
      for (auto& element : row) element = (element == outside ? 0 : 1);
   }
}
