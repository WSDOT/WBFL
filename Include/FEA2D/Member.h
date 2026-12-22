///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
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

#include <FEA2D\FEA2DExp.h>
#include <FEA2D\Enums.h>
#include <FEA2D\Joint.h>
#include <WBFLTypes.h>
#include <array>
#include <memory>

namespace WBFL
{
   namespace FEA2D
   {
      class Model;
      class Joint;
      class Loading;

      // An internal type. This public header doesn't include FEA2D's private headers, so clients
      // don't need them on their include path.
      namespace Internals
      {
         class MbrLoad;
      };

      /// A 2-joint beam-column element. Owned exclusively by the Model it
      /// was created on - see the design note on ownership/lifetime in
      /// Joint.h; the same applies here (private constructor and
      /// destructor, Model as the only friend).
      ///
      /// Member's mutators do not fire change notifications themselves;
      /// they return bool to report whether a change occurred - see the
      /// design note in Joint.h.
      class FEA2DCLASS Member
      {
      public:
         static constexpr int NumJoints = 2;
         static constexpr int TotalDOF = 6;

         Member(const Member&) = delete;
         Member& operator=(const Member&) = delete;

         MemberIDType GetID() const noexcept;

         JointIDType GetStartJoint() const noexcept;
         /// Returns true if this changed the start joint
         bool SetStartJoint(JointIDType id) noexcept;
         JointIDType GetEndJoint() const noexcept;
         /// Returns true if this changed the end joint
         bool SetEndJoint(JointIDType id) noexcept;

         Float64 GetEA() const noexcept;
         /// EA must be greater than 0 (precondition).
         /// Returns true if this changed EA.
         bool SetEA(Float64 EA);
         Float64 GetEI() const noexcept;
         /// EI must be greater than 0 (precondition).
         /// Returns true if this changed EI.
         bool SetEI(Float64 EI);

         /// The distance between the joints where they are now. Throws XFEA2D if a joint isn't in the
         /// model (MissingJoint) or if the joints are at the same place (ZeroLengthMember).
         Float64 GetLength() const;

         /// Adds a release to an end, or removes them all (None). Always returns true.
         bool ReleaseEnd(MemberEndType end, MemberReleaseType releaseType) noexcept;
         bool IsReleased(MemberEndType end, MemberReleaseType releaseType) const noexcept;

         bool operator==(const Member& mbr) const noexcept;

         /// The distance from the start of a member to a location on it. loc is a distance if it's 0 or more,
         /// or a fraction of the length if it's from -1 to 0. A location that's beyond the end by no more
         /// than the tolerance that WBFL compares locations with is taken to be at the end.
         /// Returns -1 if the location isn't on the member.
         static Float64 GetRealLocation(Float64 length, Float64 loc);
         /// The same, for this member's length. Throws XFEA2D if the member has no length: see GetLength.
         Float64 GetRealLocation(Float64 loc) const;

      private:
         friend class Model;
         friend class Joint;
         friend class Loading;
         friend struct std::default_delete<Member>; // see the design note in Joint.h

         Member(Model* pModel, MemberIDType id, JointIDType startJoint, JointIDType endJoint, Float64 EA, Float64 EI);
         ~Member(); // defined out-of-line in Member.cpp - MemberImpl is incomplete here

         // Analysis functions, called by Model, Joint and Loading

         /// Finds the joints, links to them and builds the stiffness. Model::CheckModel must have succeeded.
         void InitModel();
         /// Angle from the start joint to the end joint (radians)
         Float64 GetAngle() const;
         /// Number of the degree of freedom at the start (0-2) or end (3-5) joint; -1 if it's supported
         LONG GetCondensedDOF(LONG dof) const;
         Float64 GetKglobal(LONG DOFi, LONG DOFj) const;

         void ClearLoads();
         void ApplyLoad(const Internals::MbrLoad* load);
         /// Computes the equivalent joint loads, in global coordinates, for the loads on the member and the
         /// applied deflections of its joints
         std::array<Float64, TotalDOF> AssembleF();

         /// Computes the end forces and deflections from the deflections of the joints
         void ComputeResults();
         std::array<Float64, Joint::NumDof> GetGlobalEndForces(MemberEndType end) const;
         const std::array<Float64, TotalDOF>& GetForces() const noexcept;      ///< In the member's coordinates
         const std::array<Float64, TotalDOF>& GetDeflections() const noexcept; ///< In the member's coordinates
         void SetResults(const std::array<Float64, TotalDOF>& forces, const std::array<Float64, TotalDOF>& deflections);

         /// Throws XFEA2D if the loads and end forces aren't in equilibrium (EquilibriumNotSatisfied), or if
         /// the member can slide because both ends are released axially (UnstableStructure)
         void CheckEquilibrium(Float64 forceTolerance, Float64 momentTolerance) const;

         // Results at a distance from the start, in the member's coordinates
         std::array<Float64, Joint::NumDof> GetInternalForces(Float64 x, MemberFaceType face) const;
         std::array<Float64, Joint::NumDof> GetDeflection(Float64 x) const;

         void BuildStiffness();
         void AdjustReleasedEnds();

         class MemberImpl;
         std::unique_ptr<MemberImpl> m_pImpl;
      };
   };
};
