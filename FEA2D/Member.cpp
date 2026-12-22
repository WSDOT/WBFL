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

#include <FEA2D\FEA2DLib.h>
#include "MemberImpl.h"
#include <FEA2D\Model.h>
#include <FEA2D\XFEA2D.h>
#include <System\Checks.h>

#include <cmath>
#include <MathEx.h>

using namespace WBFL::FEA2D;

namespace
{
   // A location can be this far beyond the end of a member. Clients find the member that a location is on with
   // WBFL's default tolerance (TOLERANCE in MathEx.h), so this is a little larger than that.
   constexpr Float64 END_TOLERANCE = 1.0e-4;

   static_assert(static_cast<long>(MemberReleaseType::None) == Internals::BEAM_FIXED);
   static_assert(static_cast<long>(MemberReleaseType::Mz) == Internals::BEAM_RELEASE_MZ);
   static_assert(static_cast<long>(MemberReleaseType::Fx) == Internals::BEAM_RELEASE_FX);
}

Member::Member(Model* pModel, MemberIDType id, JointIDType startJoint, JointIDType endJoint, Float64 EA, Float64 EI) :
   m_pImpl(std::make_unique<MemberImpl>(pModel, id, startJoint, endJoint, EA, EI))
{
}

Member::~Member() = default;

MemberIDType Member::GetID() const noexcept
{
   return m_pImpl->m_ID;
}

JointIDType Member::GetStartJoint() const noexcept
{
   return m_pImpl->m_StartJointID;
}

bool Member::SetStartJoint(JointIDType id) noexcept
{
   if (m_pImpl->m_StartJointID != id)
   {
      m_pImpl->m_StartJointID = id;
      m_pImpl->m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

JointIDType Member::GetEndJoint() const noexcept
{
   return m_pImpl->m_EndJointID;
}

bool Member::SetEndJoint(JointIDType id) noexcept
{
   if (m_pImpl->m_EndJointID != id)
   {
      m_pImpl->m_EndJointID = id;
      m_pImpl->m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

Float64 Member::GetEA() const noexcept
{
   return m_pImpl->m_EA;
}

bool Member::SetEA(Float64 EA)
{
   PRECONDITION(0.0 < EA);
   if (m_pImpl->m_EA != EA)
   {
      m_pImpl->m_EA = EA;
      m_pImpl->m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

Float64 Member::GetEI() const noexcept
{
   return m_pImpl->m_EI;
}

bool Member::SetEI(Float64 EI)
{
   PRECONDITION(0.0 < EI);
   if (m_pImpl->m_EI != EI)
   {
      m_pImpl->m_EI = EI;
      m_pImpl->m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

Float64 Member::GetLength() const
{
   // Computed every time because the joints can move
   const auto GetJoint = [this](JointIDType jointID) -> const Joint&
   {
      const Joint* pJoint = m_pImpl->m_pModel->FindJoint(jointID);
      if (pJoint == nullptr)
      {
         THROW_FEA2D(MissingJoint, {{_T("member"), m_pImpl->m_ID}, {_T("joint"), jointID}});
      }
      return *pJoint;
   };

   const Joint& start = GetJoint(m_pImpl->m_StartJointID);
   const Joint& end = GetJoint(m_pImpl->m_EndJointID);

   const Float64 dx = start.GetX() - end.GetX();
   const Float64 dy = start.GetY() - end.GetY();
   const Float64 length = sqrt(dx * dx + dy * dy);
   if (length == 0.0)
   {
      THROW_FEA2D(ZeroLengthMember, {{_T("member"), m_pImpl->m_ID}});
   }
   return length;
}

bool Member::ReleaseEnd(MemberEndType end, MemberReleaseType releaseType) noexcept
{
   long& releases = (end == MemberEndType::Start) ? m_pImpl->m_StartReleases : m_pImpl->m_EndReleases;

   if (releaseType == MemberReleaseType::None)
   {
      // all member end releases are being removed
      releases = 0;
   }
   else
   {
      releases |= static_cast<long>(releaseType);
   }
   m_pImpl->m_pModel->OnStructuralChange();
   return true;
}

bool Member::IsReleased(MemberEndType end, MemberReleaseType releaseType) const noexcept
{
   const long releases = (end == MemberEndType::Start) ? m_pImpl->m_StartReleases : m_pImpl->m_EndReleases;
   return (releaseType == MemberReleaseType::None) ? releases == 0 : (releases & static_cast<long>(releaseType)) != 0;
}

bool Member::operator==(const Member& mbr) const noexcept
{
   return m_pImpl->m_ID == mbr.m_pImpl->m_ID;
}

Float64 Member::GetRealLocation(Float64 length, Float64 loc)
{
   PRECONDITION(0.0 < length);

   if (loc < 0.0)
   {
      // fraction of the length
      return (-1.0 <= loc) ? -loc * length : -1.0;
   }

   // distance from the start
   return (loc <= length + END_TOLERANCE) ? Min(loc, length) : -1.0;
}

Float64 Member::GetRealLocation(Float64 loc) const
{
   return GetRealLocation(GetLength(), loc);
}

////////////////////////////////////////////////////////////////////////////////
// Analysis

Float64 Member::GetAngle() const
{
   return m_pImpl->m_Properties.Angle;
}

void Member::InitModel()
{
   const Model& model = *m_pImpl->m_pModel;
   Joint* pStart = model.FindJoint(m_pImpl->m_StartJointID);
   Joint* pEnd = model.FindJoint(m_pImpl->m_EndJointID);
   CHECK(pStart != nullptr && pEnd != nullptr); // Model::CheckModel

   m_pImpl->m_pStartJoint = pStart;
   m_pImpl->m_pEndJoint = pEnd;
   pStart->Link(this, MemberEndType::Start);
   pEnd->Link(this, MemberEndType::End);

   m_pImpl->m_Properties = { GetLength(), atan2(pEnd->GetY() - pStart->GetY(), pEnd->GetX() - pStart->GetX()), m_pImpl->m_EA, m_pImpl->m_EI };

   BuildStiffness();
}

void Member::BuildStiffness()
{
   // Transformation from global to local coordinates
   // [ c  s  0  0  0  0]
   // [-s  c  0  0  0  0]
   // [ 0  0  1  0  0  0]
   // [ 0  0  0  c  s  0]
   // [ 0  0  0 -s  c  0]
   // [ 0  0  0  0  0  1]
   const Float64 c = cos(m_pImpl->m_Properties.Angle);
   const Float64 s = sin(m_pImpl->m_Properties.Angle);
   Internals::Matrix6 T;
   for (LONG i = 0; i <= 3; i += 3)
   {
      T(i, i) = c;       T(i, i + 1) = s;
      T(i + 1, i) = -s;  T(i + 1, i + 1) = c;
      T(i + 2, i + 2) = 1;
   }

   // Local stiffness. Releases are condensed out of the matrix.
   const Float64 length = m_pImpl->m_Properties.Length;
   const Float64 EA = m_pImpl->m_EA;
   const Float64 EI = m_pImpl->m_EI;

   const Float64 vk = IsReleased(MemberEndType::Start, MemberReleaseType::Fx) || IsReleased(MemberEndType::End, MemberReleaseType::Fx) ? 0 : 1;
   const Float64 vi = IsReleased(MemberEndType::Start, MemberReleaseType::Mz) ? 0 : 1;
   const Float64 vj = IsReleased(MemberEndType::End, MemberReleaseType::Mz) ? 0 : 1;
   const Float64 v = 4 - vi * vj;

   const Float64 A = EA / length * vk;
   const Float64 G = (12 * EI / pow(length, 3)) * (vi + vi * vj + vj) / v;
   const Float64 H = (6 * EI / pow(length, 2)) * (2 * vi + vi * vj) / v;
   const Float64 K = (6 * EI / pow(length, 2)) * (2 * vj + vi * vj) / v;
   const Float64 L = (4 * EI / length) * (3 * vi) / v;
   const Float64 O = (2 * EI / length) * (3 * vi * vj) / v;
   const Float64 U = (4 * EI / length) * (3 * vj) / v;

   Internals::Matrix6 Klocal;
   Klocal(0, 0) = A;   Klocal(0, 3) = -A;
   Klocal(3, 0) = -A;  Klocal(3, 3) = A;
   Klocal(1, 1) = G;   Klocal(1, 2) = H;   Klocal(1, 4) = -G;  Klocal(1, 5) = K;
   Klocal(2, 1) = H;   Klocal(2, 2) = L;   Klocal(2, 4) = -H;  Klocal(2, 5) = O;
   Klocal(4, 1) = -G;  Klocal(4, 2) = -H;  Klocal(4, 4) = G;   Klocal(4, 5) = -K;
   Klocal(5, 1) = K;   Klocal(5, 2) = O;   Klocal(5, 4) = -K;  Klocal(5, 5) = U;

   m_pImpl->m_TransMatrix = T;
   m_pImpl->m_Kglobal = T.MultiplyTransposed(Klocal).Multiply(T);
}

LONG Member::GetCondensedDOF(LONG dof) const
{
   return (dof < Joint::NumDof) ? m_pImpl->m_pStartJoint->GetCondensedDOF(dof) : m_pImpl->m_pEndJoint->GetCondensedDOF(dof - Joint::NumDof);
}

Float64 Member::GetKglobal(LONG DOFi, LONG DOFj) const
{
   return m_pImpl->m_Kglobal(DOFi, DOFj);
}

void Member::ClearLoads()
{
   m_pImpl->m_Loads.clear();
}

void Member::ApplyLoad(const Internals::MbrLoad* load)
{
   m_pImpl->m_Loads.push_back(load);
}

std::array<Float64, Member::TotalDOF> Member::AssembleF()
{
   // The equivalent joint loads are the opposite of the reactions of the loads on the member
   Internals::Vector6 Flocal{};
   for (const auto* pLoad : m_pImpl->m_Loads)
   {
      const auto reactions = pLoad->GetReactions(m_pImpl->m_Properties, m_pImpl->m_StartReleases, m_pImpl->m_EndReleases);
      for (LONG i = 0; i < TotalDOF; i++) Flocal[i] -= reactions[i];
   }
   m_pImpl->m_Fglobal = m_pImpl->m_TransMatrix.MultiplyTransposed(Flocal);

   // Less the forces that the applied joint deflections cause
   const auto& start = m_pImpl->m_pStartJoint->GetAppliedDeflection();
   const auto& end = m_pImpl->m_pEndJoint->GetAppliedDeflection();
   const auto displacementForces = m_pImpl->m_Kglobal.Multiply({ start[0], start[1], start[2], end[0], end[1], end[2] });

   Internals::Vector6 F;
   for (LONG i = 0; i < TotalDOF; i++) F[i] = m_pImpl->m_Fglobal[i] - displacementForces[i];
   return F;
}

void Member::ComputeResults()
{
   const auto& start = m_pImpl->m_pStartJoint->GetDeflection();
   const auto& end = m_pImpl->m_pEndJoint->GetDeflection();
   const Internals::Vector6 Dglobal{ start[0], start[1], start[2], end[0], end[1], end[2] };

   m_pImpl->m_Rglobal = m_pImpl->m_Kglobal.Multiply(Dglobal);
   for (LONG i = 0; i < TotalDOF; i++) m_pImpl->m_Rglobal[i] -= m_pImpl->m_Fglobal[i];
   m_pImpl->m_Rlocal = m_pImpl->m_TransMatrix.Multiply(m_pImpl->m_Rglobal);

   m_pImpl->m_Dlocal = m_pImpl->m_TransMatrix.Multiply(Dglobal);
   AdjustReleasedEnds();
}

void Member::AdjustReleasedEnds()
{
   // In a released direction, the end of the member doesn't move with the joint. Its deflection is
   // the sum of what the loads on the member cause, and what the deflections of the other directions cause.
   const long start = m_pImpl->m_StartReleases;
   const long end = m_pImpl->m_EndReleases;
   if (start == 0 && end == 0) return;

   Internals::BeamEnds load{};
   for (const auto* pLoad : m_pImpl->m_Loads)
   {
      Internals::Accumulate(load, pLoad->GetEndDeflections(m_pImpl->m_Properties, start, end));
   }

   auto& [Dxl, Dyl, Rzl, Dxr, Dyr, Rzr] = m_pImpl->m_Dlocal;
   const Float64 chordRotation = (Dyr - Dyl) / m_pImpl->m_Properties.Length;

   const bool bStartPinned = IsReleased(MemberEndType::Start, MemberReleaseType::Mz);
   const bool bEndPinned = IsReleased(MemberEndType::End, MemberReleaseType::Mz);
   if (bStartPinned && bEndPinned)
   {
      Rzl = load[2] + chordRotation;
      Rzr = load[5] + chordRotation;
   }
   else if (bStartPinned)
   {
      Rzl = load[2] + 1.5 * chordRotation - Rzr / 2;
   }
   else if (bEndPinned)
   {
      Rzr = load[5] + 1.5 * chordRotation - Rzl / 2;
   }

   // If both ends are released, the member can slide. Take it to move with the end joint.
   if (IsReleased(MemberEndType::Start, MemberReleaseType::Fx))
   {
      Dxl = Dxr + load[0];
   }
   else if (IsReleased(MemberEndType::End, MemberReleaseType::Fx))
   {
      Dxr = Dxl + load[3];
   }
}

std::array<Float64, Joint::NumDof> Member::GetGlobalEndForces(MemberEndType end) const
{
   const auto& R = m_pImpl->m_Rglobal;
   if (end == MemberEndType::Start)
      return { R[0], R[1], R[2] };
   else
      return { R[3], R[4], R[5] };
}

const std::array<Float64, Member::TotalDOF>& Member::GetForces() const noexcept
{
   return m_pImpl->m_Rlocal;
}

const std::array<Float64, Member::TotalDOF>& Member::GetDeflections() const noexcept
{
   return m_pImpl->m_Dlocal;
}

void Member::SetResults(const std::array<Float64, TotalDOF>& forces, const std::array<Float64, TotalDOF>& deflections)
{
   m_pImpl->m_Rlocal = forces;
   m_pImpl->m_Dlocal = deflections;
}

std::array<Float64, Joint::NumDof> Member::GetInternalForces(Float64 x, MemberFaceType face) const
{
   std::array<Float64, Joint::NumDof> force{};
   for (const auto* pLoad : m_pImpl->m_Loads)
   {
      const auto f = pLoad->GetInternalForces(m_pImpl->m_Properties, x, face);
      for (LONG i = 0; i < Joint::NumDof; i++) force[i] += f[i];
   }

   // Add the forces at the end of the member on the same side of the section
   const auto& R = m_pImpl->m_Rlocal;
   if (face == MemberFaceType::Right)
   {
      force[0] += R[3];
      force[1] += R[4];
      force[2] += R[4] * (m_pImpl->m_Properties.Length - x) + R[5];
   }
   else
   {
      force[0] += R[0];
      force[1] += R[1];
      force[2] += -R[1] * x + R[2];
   }
   return force;
}

std::array<Float64, Joint::NumDof> Member::GetDeflection(Float64 x) const
{
   // The deflection is what the loads cause if both ends are fixed, plus what the end deflections cause
   Internals::BeamDeflection d;
   for (const auto* pLoad : m_pImpl->m_Loads)
   {
      d += pLoad->GetFixedEndDeflection(m_pImpl->m_Properties, x);
   }

   // The end deflections cause a cubic,
   //    y = ax^3  + bx^2 + cx + d
   //    y'= 3ax^2 + 2bx  + c
   // with y(0) = D0, y(L) = DL, y'(0) = R0, y'(L) = RL
   const Float64 L = m_pImpl->m_Properties.Length;
   const auto& [Dxl, D0, R0, Dxr, DL, RL] = m_pImpl->m_Dlocal;
   const Float64 a = (RL + R0) / (L * L) + 2.0 * (D0 - DL) / (L * L * L);
   const Float64 b = (RL - R0) / (2.0 * L) - (3.0 * a * L) / 2.0;

   return { d.Dx + Dxl + (Dxr - Dxl) * x / L,
            d.Dy + a * x * x * x + b * x * x + R0 * x + D0,
            d.Rz + 3.0 * a * x * x + 2.0 * b * x + R0 };
}

void Member::CheckEquilibrium(Float64 forceTolerance, Float64 momentTolerance) const
{
   Internals::SectionForces load{}; // about the start of the member
   for (const auto* pLoad : m_pImpl->m_Loads)
   {
      const auto f = pLoad->GetOriginForces(m_pImpl->m_Properties);
      for (size_t i = 0; i < load.size(); i++) load[i] += f[i];
   }

   if (IsReleased(MemberEndType::Start, MemberReleaseType::Fx) && IsReleased(MemberEndType::End, MemberReleaseType::Fx) && !IsZero(load[0], forceTolerance))
   {
      // nothing resists the load, so the member slides
      THROW_FEA2D(UnstableStructure, {{_T("member"), m_pImpl->m_ID}, {_T("direction"), _T("axial")}, {_T("axial load"), load[0]}});
   }

   const auto& R = m_pImpl->m_Rlocal;
   const Float64 Fx = load[0] + R[0] + R[3];
   const Float64 Fy = load[1] + R[1] + R[4];
   const Float64 Mz = load[2] + R[2] + R[5] + m_pImpl->m_Properties.Length * R[4];
   if (!IsZero(Fx, forceTolerance) || !IsZero(Fy, forceTolerance) || !IsZero(Mz, momentTolerance))
   {
      THROW_FEA2D(EquilibriumNotSatisfied, {{_T("member"), m_pImpl->m_ID}, {_T("unbalanced Fx"), Fx}, {_T("unbalanced Fy"), Fy}, {_T("unbalanced Mz"), Mz}});
   }
}
