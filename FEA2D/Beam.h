///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// Internal implementation detail. Closed-form solutions for one loaded beam: the reactions and end
// deflections for its end conditions, and the deflection along it when both ends are fixed. Member adds the
// effect of its actual end deflections to the fixed-end deflection, so no other end conditions are needed there.
//
// Sign convention: x along the beam from its start, y up, moments and rotations counterclockwise.
// Reactions are the forces that the supports apply to the beam.

#pragma once

#include <WBFLTypes.h>
#include <array>

namespace WBFL
{
   namespace FEA2D
   {
      namespace Internals
      {
         // End conditions, combined with |. The values are the same as MemberReleaseType's.
         constexpr long BEAM_FIXED = 0;
         constexpr long BEAM_RELEASE_MZ = 0x0001;
         constexpr long BEAM_RELEASE_FX = 0x0002;

         // Values at the ends of a beam: x, y and rotation at the start, then at the end
         using BeamEnds = std::array<Float64, 6>;

         // Deflection at a point of a beam
         struct BeamDeflection
         {
            Float64 Dx = 0;
            Float64 Dy = 0;
            Float64 Rz = 0;

            BeamDeflection& operator+=(const BeamDeflection& other)
            {
               Dx += other.Dx;
               Dy += other.Dy;
               Rz += other.Rz;
               return *this;
            }
         };

         class Beam
         {
         public:
            const BeamEnds& GetReactions() const { return m_Reactions; }

            // Deflections of the ends. Not zero only for released directions.
            const BeamEnds& GetDeflections() const { return m_Deflections; }

         protected:
            Beam(Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC);

            bool IsLeftPinned() const { return (m_LeftBC & BEAM_RELEASE_MZ) != 0; }
            bool IsRightPinned() const { return (m_RightBC & BEAM_RELEASE_MZ) != 0; }

            // If both ends are released axially, only the start is. (Member rejects an axial load in that case, because nothing resists it.)
            bool IsLeftAxialReleased() const { return (m_LeftBC & BEAM_RELEASE_FX) != 0; }
            bool IsRightAxialReleased() const { return !IsLeftAxialReleased() && (m_RightBC & BEAM_RELEASE_FX) != 0; }

            Float64 m_L;
            Float64 m_EA;
            Float64 m_EI;
            BeamEnds m_Reactions{};
            BeamEnds m_Deflections{};

         private:
            long m_LeftBC;
            long m_RightBC;
         };

         // A concentrated force or moment at la
         class ConcLdBeam : public Beam
         {
         public:
            enum class LoadDir { ForceX, ForceY, MomentZ };

            ConcLdBeam(Float64 q, Float64 la, LoadDir dir, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC);

            // Deflection at x if both ends are fixed (the beam must have been made with fixed ends)
            BeamDeflection GetFixedEndDeflection(Float64 x) const;

         private:
            void SolveForceX();
            void SolveForceY();
            void SolveMomentZ();

            Float64 m_Q;
            Float64 m_a; // distance from the start to the load
            Float64 m_b; // distance from the load to the end
            LoadDir m_Dir;
         };

         // A load that varies from wa at la to wb at lb (la < lb)
         // Equations based on Roark, Raymond J. and Young, Warren C. Formulas for Stress and Strain,
         // Fifth Edition, McGraw Hill, 1975, p104-113.
         class TrapezoidalLdBeam : public Beam
         {
         public:
            enum class LoadDir { ForceX, ForceY };

            TrapezoidalLdBeam(Float64 wa, Float64 wb, Float64 la, Float64 lb, LoadDir dir, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC);

            // Deflection at x if both ends are fixed (the beam must have been made with fixed ends)
            BeamDeflection GetFixedEndDeflection(Float64 x) const;

         private:
            void SolveForceX();
            void SolvePinnedPinned();
            void SolvePinnedFixed();
            void SolveFixedPinned();
            void SolveFixedFixed();
            Float64 GetFixedEndDx(Float64 x) const;
            BeamDeflection GetFixedEndBending(Float64 x) const;
            Float64 ComputeFreeEndDeltaX(Float64 x) const;

            Float64 m_wa, m_wb;
            Float64 m_La, m_Lb;
            LoadDir m_Dir;

            // reactions of the uniform and triangular portions of the load
            Float64 m_Fyl_u = 0, m_Fyl_t = 0;
            Float64 m_Fyr_u = 0;
            Float64 m_Mzl_u = 0, m_Mzl_t = 0;
            Float64 m_Mzr_u = 0;
         };

         // Uniform member distortion from point a to the end of the beam
         class MemberStrainBeam : public Beam
         {
         public:
            MemberStrainBeam(Float64 qAxial, Float64 qCurvature, Float64 a, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC);

            // Deflection at x
            BeamDeflection GetDeflection(Float64 x) const;

         private:
            Float64 m_A;
            Float64 m_Qx; // axial strain
            Float64 m_Qz; // curvature
         };

         // Uniform member distortion from point a to point b: the distortion from a to the end of the beam
         // less the distortion from b to the end of the beam
         class UniformMemberDistortionBeam
         {
         public:
            UniformMemberDistortionBeam(Float64 qAxial, Float64 qCurvature, Float64 a, Float64 b, Float64 l, Float64 ea, Float64 ei, long leftBC, long rightBC);

            BeamEnds GetReactions() const;
            BeamEnds GetDeflections() const;
            BeamDeflection GetDeflection(Float64 x) const;

         private:
            MemberStrainBeam m_FromA;
            MemberStrainBeam m_FromB;
         };
      }; // namespace Internals
   }; // namespace FEA2D
}; // namespace WBFL
