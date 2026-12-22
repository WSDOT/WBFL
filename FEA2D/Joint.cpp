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
#include <FEA2D\Joint.h>
#include <FEA2D\JointLoad.h>
#include <FEA2D\JointDisplacement.h>
#include <FEA2D\XFEA2D.h>
#include <FEA2D\Member.h>
#include <FEA2D\Model.h>
#include <System\Checks.h>

#include <MathEx.h>

using namespace WBFL::FEA2D;

namespace
{
   constexpr long ALL_FIXED = static_cast<long>(JointReleaseType::None);
   constexpr long ALL_FREE = static_cast<long>(JointReleaseType::All);
}

Joint::Joint(Model* pModel, JointIDType id, Float64 x, Float64 y) :
   m_pModel(pModel), m_ID(id), m_X(x), m_Y(y), m_Releases(ALL_FREE)
{
   m_CondensedDOF.fill(-1);
}

JointIDType Joint::GetID() const noexcept
{
   return m_ID;
}

Float64 Joint::GetX() const noexcept
{
   return m_X;
}

bool Joint::SetX(Float64 x) noexcept
{
   if (m_X != x)
   {
      m_X = x;
      m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

Float64 Joint::GetY() const noexcept
{
   return m_Y;
}

bool Joint::SetY(Float64 y) noexcept
{
   if (m_Y != y)
   {
      m_Y = y;
      m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

bool Joint::IsDofReleased(JointReleaseType rel) const noexcept
{
   if (rel == JointReleaseType::None)
   {
      return m_Releases == ALL_FIXED;
   }

   const long relFlag = static_cast<long>(rel);
   return (m_Releases & relFlag) == relFlag;
}

bool Joint::IsDofSupported(JointReleaseType rel) const noexcept
{
   if (rel == JointReleaseType::None)
   {
      return IsDofReleased(JointReleaseType::All);
   }

   if (rel == JointReleaseType::All)
   {
      return IsDofReleased(JointReleaseType::None);
   }

   return !IsDofReleased(rel);
}

bool Joint::IsSupport() const noexcept
{
   return m_Releases != ALL_FREE;
}

bool Joint::Support() noexcept
{
   if (m_Releases != ALL_FIXED)
   {
      m_Releases = ALL_FIXED;
      m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

bool Joint::Free() noexcept
{
   if (m_Releases != ALL_FREE)
   {
      m_Releases = ALL_FREE;
      m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

bool Joint::ReleaseDof(JointReleaseType rel) noexcept
{
   if (!IsDofReleased(rel))
   {
      m_Releases |= static_cast<long>(rel);
      m_pModel->OnStructuralChange();
      return true;
   }
   return false;
}

LPCTSTR Joint::GetDirectionName(LONG dof) noexcept
{
   static constexpr LPCTSTR names[NumDof] = { _T("X"), _T("Y"), _T("rotation") };
   return names[dof];
}

LONG Joint::InitModel(LONG nextDOF)
{
   // Members link themselves to their joints after all joints are initialized
   m_AttachedMembers.clear();

   for (LONG i = 0; i < NumDof; i++)
   {
      const bool bIsFree = (m_Releases & (1 << i)) != 0;
      m_CondensedDOF[i] = bIsFree ? nextDOF++ : -1;
   }

   return nextDOF;
}

void Joint::Link(Member* pMember, MemberEndType end)
{
   m_AttachedMembers.emplace_back(pMember, end);
}

LONG Joint::GetCondensedDOF(LONG dof) const
{
   CHECK(0 <= dof && dof < NumDof);
   return m_CondensedDOF[dof];
}

void Joint::ClearLoads()
{
   m_Load.fill(0.0);
   m_AppliedDeflection.fill(0.0);
   m_Reaction.fill(0.0);
   m_Deflection.fill(0.0);
}

void Joint::ApplyLoad(const JointLoad* ld)
{
   Float64 fx, fy, mz;
   ld->GetForce(&fx, &fy, &mz);
   m_Load[0] += fx;
   m_Load[1] += fy;
   m_Load[2] += mz;
}

void Joint::ApplyLoad(const JointDisplacement* ld)
{
   std::array<Float64, NumDof> d;
   ld->GetDeflection(&d[0], &d[1], &d[2]);
   for (LONG i = 0; i < NumDof; i++)
   {
      if (d[i] != 0.0 && m_CondensedDOF[i] != -1)
      {
         THROW_FEA2D(DisplacedFreeJoint, {{_T("joint"), m_ID}, {_T("direction"), GetDirectionName(i)}, {_T("loading"), ld->GetLoadingID()}, {_T("joint displacement"), ld->GetID()}});
      }
      m_AppliedDeflection[i] += d[i];
   }
}

const std::array<Float64, Joint::NumDof>& Joint::GetLoad() const noexcept
{
   return m_Load;
}

const std::array<Float64, Joint::NumDof>& Joint::GetAppliedDeflection() const noexcept
{
   return m_AppliedDeflection;
}

void Joint::SetDeflection(const std::vector<Float64>& solution)
{
   for (LONG i = 0; i < NumDof; i++)
   {
      m_Deflection[i] = (m_CondensedDOF[i] == -1) ? m_AppliedDeflection[i] : solution[m_CondensedDOF[i]];
   }
}

const std::array<Float64, Joint::NumDof>& Joint::GetDeflection() const noexcept
{
   return m_Deflection;
}

void Joint::ComputeReactions(Float64 forceTolerance, Float64 momentTolerance)
{
   // The member end forces are what the joint applies to the members, so what isn't
   // applied to the joint by its loads has to come from its supports.
   m_Reaction.fill(0.0);
   for (const auto& [pMember, end] : m_AttachedMembers)
   {
      const auto force = pMember->GetGlobalEndForces(end);
      for (LONG i = 0; i < NumDof; i++) m_Reaction[i] += force[i];
   }

   for (LONG i = 0; i < NumDof; i++)
   {
      m_Reaction[i] -= m_Load[i];

      if (m_CondensedDOF[i] != -1)
      {
         // There's no support in this direction, so the joint must be in equilibrium without one
         if (!IsZero(m_Reaction[i], i < 2 ? forceTolerance : momentTolerance))
         {
            THROW_FEA2D(EquilibriumNotSatisfied, {{_T("joint"), m_ID}, {_T("direction"), GetDirectionName(i)}, {_T("unbalanced force"), m_Reaction[i]}});
         }
         m_Reaction[i] = 0.0;
      }
   }
}

const std::array<Float64, Joint::NumDof>& Joint::GetReactions() const noexcept
{
   return m_Reaction;
}
