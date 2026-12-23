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

#include <EngTools/UniformFDMesh.h>

namespace WBFL
{
   namespace Geometry
   {
      class Shape;
   };

   namespace EngTools
   {
      //////////////////////////////////////////////////
      /// Generates a finite difference mesh for a shape
      //////////////////////////////////////////////////
      class FDMeshGenerator
      {
      public:
         FDMeshGenerator(Float64 dxMin, Float64 dyMin); ///< Initializes the mesh generator with the minimum element dimensions

         /// Generates a finite difference mesh, taking advantage of a vertical axis of symmetry if present
         /// \param[in] shape the shape to generate the mesh for
         /// \param[in] bIgnoreSymmetry if true, symmetry of the shape is ignored and a full mesh is generated
         std::unique_ptr<UniformFDMesh> GenerateMesh(const WBFL::Geometry::Shape* shape, bool bIgnoreSymmetry = false) const; ///< Generates a finite difference mesh, taking advantage of a vertical axis of symmetry if present

      private:
         Float64 m_DxMin, m_DyMin;

         /// Returns the index of the first element and the number of elements in a mesh row
         static std::pair<IndexType, IndexType> GenerateMeshRow(IndexType rowIdx, IndexType Nx, Float64 dx, Float64 dy, Float64 tlx, Float64 tly, const WBFL::Geometry::Shape* shape);
      };
   };
};
