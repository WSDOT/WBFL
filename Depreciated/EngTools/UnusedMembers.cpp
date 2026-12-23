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

// Unused code that was in the EngTools library.

// From EngTools/FDMeshGenerator.h and .cpp, members of FDMeshGenerator. m_DxMax and m_DyMax are now m_DxMin and m_DyMin

FDMeshGenerator(); ///< Default constructor. Call Initialize() before calling GenerateMesh()
void Initialize(Float64 dxMax, Float64 dyMax); ///< Initializes the mesh generator with the maximum element dimensions

FDMeshGenerator::FDMeshGenerator()
{
}

void FDMeshGenerator::Initialize(Float64 dxMax, Float64 dyMax)
{
   m_DxMax = dxMax;
   m_DyMax = dyMax;
}
