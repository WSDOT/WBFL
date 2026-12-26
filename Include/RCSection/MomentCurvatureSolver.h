///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#pragma once

#include <RCSection/RCSectionExp.h>
#include <RCSection/GeneralSection.h>
#include <RCSection/MomentCurvatureSolution.h>

namespace WBFL
{
   namespace RCSection
   {
      class MomentCurvatureSolverImpl;

      /// Performs a moment curvature analysis for a GeneralSection objects.
      /// This solver increases curvature from zero until the maximum strain limit of a material is reached.
      class RCSCLASS MomentCurvatureSolver
      {
      public:
         MomentCurvatureSolver();
         MomentCurvatureSolver(const MomentCurvatureSolver& other) = delete; // can't copy because of unique_ptr - also don't need copy semantics
         ~MomentCurvatureSolver();
         
         MomentCurvatureSolver& operator=(const MomentCurvatureSolver& other) = delete; // can't assign

         /// GeneralSection object to be analyzed
         void SetSection(const std::shared_ptr<const IGeneralSection>& section);
         const std::shared_ptr<const IGeneralSection>& GetSection() const;
         
         /// Number of slices where the stress in a material varies nonlinearly, such as the compression zone of concrete. See \ref WBFL_RCSection_Slices
         void SetSlices(IndexType nSlices);
         IndexType GetSlices() const;

         /// Convergance tolerance for axial force equilibrium
         void SetTolerance(Float64 tolerance);
         Float64 GetTolerance() const;

         /// Maximum number of iterations before solution fails
         void SetMaxIterations(IndexType maxIter);
         IndexType GetMaxIterations() const;

         /// The initial step size used for curvature increments. The step size is automatically reduced as the analysis nears the failure point.
         void SetInitialCurvatureStep(Float64 k);
         Float64 GetInitialCurvatureStep() const;

         /// Performs the moment curvature analysis.
         ///
         /// The solution has no points if the axial force alone exceeds a strain limit, and only the point (0,0) if the section has no capacity.
         /// Throws XRCSection if there's no solution at a step, or if a strain limit is never reached.
         std::unique_ptr<MomentCurvatureSolution> Solve(
            Float64 Fz, ///< Externally applied axial force.
            Float64 angle ///< Direction of the neutral axis (radians), measured counter-clockwise from the X axis
         ) const;

      private:
         std::unique_ptr<MomentCurvatureSolverImpl> m_pImpl;
      };
   };
};