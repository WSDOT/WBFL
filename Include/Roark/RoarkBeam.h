///////////////////////////////////////////////////////////////////////
// Roark - Simple span beam formula, patterned after Roark's formulas
//         for Stress and Strain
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

/************************************************************************
   Reference:
   Formulas For Stress and Strain 4th Edition R.J. Roark
   Table III pp 104-113

   Naming Conversion:
      Class Names -
         Class Names are of the form [C|P|F][C|P|F]{loadtype}
         where :
         [C|P|F] = Cantilever, Pinned, or Fixed end support
         the first one is for the left support and the second for the right
         support.
         {loadtype} can be EndLoad, IntermediateLoad,UniformLoad,PartUniformLoad,
         LeftTriangle,PartLeftTriangle,RightTriangle,PartRightTriangle,
         EndCouple,IntermediateCouple,CenterLoad, or CenterCouple

         Example:  PFRightTriangle - Pinned-Fixed beam with a right triangle
                   load. See Loading 25.
*************************************************************************/

#include <Roark/RoarkExp.h>
#include <System/SectionValue.h>

namespace WBFL
{
   namespace Beams
   {
      /// Abstract base class for simple span beam analysis based on Roark's Formulas for Stress and Strain, 4th Edition, R.J. Roark
      /// Table III, pp 104-113
      ///
      /// Sign convention, for every beam in the library: x is measured from the left end of the beam; loads,
      /// reactions and deflections are positive upward; couples and rotations are positive counterclockwise
      /// (rotation = dy/dx); moment is positive when it puts the bottom of the beam in tension; shear = dM/dx
      /// (the upward forces left of the section).
      class ROARKCLASS RoarkBeam
      {
      public:
         RoarkBeam() = default;
         RoarkBeam(Float64 length,Float64 ei);
         RoarkBeam(const RoarkBeam&) = default;
         virtual ~RoarkBeam() {}

         RoarkBeam& operator=(const RoarkBeam&) = default;

      public:
         /// Beam length
         /// \pre 0 < l, and the beam's loads (or parts) still fit
         void SetL(Float64 l);

         /// Beam length
         Float64 GetL() const;

         /// Flexural stiffness
         /// \pre 0 < ei (a composite's beams have the same EI)
         void SetEI(Float64 ei);

         /// Flexural stiffness
         Float64 GetEI() const;

         /// Returns a copy of the sub-class beam
         virtual std::shared_ptr<RoarkBeam> CreateClone() const = 0;

         /// Gets the vertical reactions at the end supports
         virtual std::pair<Float64,Float64> GetReactions() const = 0;

         /// Gets the moment reactions at the end supports (zero at a pinned support)
         virtual std::pair<Float64,Float64> GetMoments() const = 0;

         /// Gets the rotation at the end supports
         virtual std::pair<Float64, Float64> GetRotations() const = 0;

         /// Gets the deflection at the end supports
         virtual std::pair<Float64, Float64> GetDeflections() const = 0;

         /// Computes the shear at a specified point from the left end of the beam
         virtual WBFL::System::SectionValue ComputeShear(Float64 x) const = 0;

         /// Computes the moment at a specified point from the left end of the beam
         virtual WBFL::System::SectionValue ComputeMoment(Float64 x) const = 0;

         /// Computes the rotation at a specified point from the left end of the beam
         virtual Float64 ComputeRotation(Float64 x) const = 0;

         /// Computes the deflection at a specified point from the left end of the beam
         virtual Float64 ComputeDeflection(Float64 x) const = 0;

      protected:
         /// Called by SetL and SetEI before they change the beam: a subclass checks, with preconditions, that its
         /// loads and parts still fit a beam of length l and flexural stiffness ei
         virtual void CheckProperties(Float64 l, Float64 ei) const = 0;

         /// Gets the length and flexural stiffness of the beam
         std::pair<Float64, Float64> GetProperties() const;

      private:
         Float64 L{ 1.0 }, EI{ 1.0 };
      };
   };
};
