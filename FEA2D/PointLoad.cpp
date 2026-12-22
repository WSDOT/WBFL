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
#include <FEA2D\PointLoad.h>
#include <FEA2D\Member.h>
#include <FEA2D\Model.h>
#include <FEA2D\XFEA2D.h>
#include "Beam.h"
#include "MbrLoad.h"
#include <System\Checks.h>

#include <cmath>

using namespace WBFL::FEA2D;

// MbrLoadView - implements the internal MbrLoad interface by reading back
// through the owning PointLoad's fields. See the Pimpl design note in
// Include\FEA2D\PointLoad.h.
class PointLoad::MbrLoadView : public Internals::MbrLoad
{
public:
   explicit MbrLoadView(const PointLoad* pOwner) : m_pOwner(pOwner) {}

   Internals::BeamEnds GetReactions(const Internals::MemberProperties& mbr, long leftBC, long rightBC) const override
   {
      Internals::BeamEnds sum{};
      ForEachComponent(mbr, leftBC, rightBC, [&](const auto& beam) { Internals::Accumulate(sum, beam.GetReactions()); });
      return sum;
   }

   Internals::BeamEnds GetEndDeflections(const Internals::MemberProperties& mbr, long leftBC, long rightBC) const override
   {
      Internals::BeamEnds sum{};
      ForEachComponent(mbr, leftBC, rightBC, [&](const auto& beam) { Internals::Accumulate(sum, beam.GetDeflections()); });
      return sum;
   }

   Internals::BeamDeflection GetFixedEndDeflection(const Internals::MemberProperties& mbr, Float64 x) const override
   {
      Internals::BeamDeflection sum;
      ForEachComponent(mbr, Internals::BEAM_FIXED, Internals::BEAM_FIXED, [&](const auto& beam) { sum += beam.GetFixedEndDeflection(x); });
      return sum;
   }

   Internals::SectionForces GetInternalForces(const Internals::MemberProperties& mbr, Float64 x, MemberFaceType face) const override
   {
      const Float64 La = GetLoadLocation(mbr);

      const Float64 L_EPS = 1.0e-10; // TRICKY: tolerance is very finicky
                                      // found that 1.0e-07 was too loose and 1.0e-15 too tight

      // Load contributes to the internal forces if it occurs before a left
      // cut face or the load and the left face cut are at the right end of
      // the member; symmetric logic for the right face.
      if (((face == MemberFaceType::Left) && (x <= La + L_EPS)) ||
          ((face == MemberFaceType::Right) && (x >= La - L_EPS)))
      {
         return { 0, 0, 0 };
      }

      const auto [Px, Py, Mz] = GetLoadComponents(mbr.Angle);
      return { Px, Py, Mz + Py * (La - x) };
   }

   Internals::SectionForces GetOriginForces(const Internals::MemberProperties& mbr) const override
   {
      const auto [Px, Py, Mz] = GetLoadComponents(mbr.Angle);
      return { Px, Py, Mz + Py * GetLoadLocation(mbr) };
   }

private:
   const PointLoad* m_pOwner;

   // Calls fn with the solution for each component of the load that isn't zero
   template <class Fn>
   void ForEachComponent(const Internals::MemberProperties& mbr, long leftBC, long rightBC, Fn fn) const
   {
      using Internals::ConcLdBeam;
      const Float64 La = GetLoadLocation(mbr);
      const auto [Px, Py, Mz] = GetLoadComponents(mbr.Angle);
      if (Px != 0.0) fn(ConcLdBeam(Px, La, ConcLdBeam::LoadDir::ForceX, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC));
      if (Py != 0.0) fn(ConcLdBeam(Py, La, ConcLdBeam::LoadDir::ForceY, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC));
      if (Mz != 0.0) fn(ConcLdBeam(Mz, La, ConcLdBeam::LoadDir::MomentZ, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC));
   }

   // The load in the member's coordinates
   Internals::SectionForces GetLoadComponents(Float64 angle) const
   {
      const Float64 Fx = m_pOwner->m_Fx;
      const Float64 Fy = m_pOwner->m_Fy;
      if (m_pOwner->m_Orientation == LoadOrientation::Member)
      {
         return { Fx, Fy, m_pOwner->m_Mz };
      }

      // there's no difference between global and global projected for a point load
      const Float64 c = cos(angle);
      const Float64 s = sin(angle);
      return { Fx * c + Fy * s, -Fx * s + Fy * c, m_pOwner->m_Mz };
   }

   Float64 GetLoadLocation(const Internals::MemberProperties& mbr) const
   {
      return Internals::GetLocationOnMember(mbr, m_pOwner->m_Location, m_pOwner->m_MemberID, m_pOwner->m_LoadingID, _T("point load"), m_pOwner->m_ID);
   }
};

PointLoad::PointLoad(Model* pModel, LoadCaseIDType loadingID, LoadIDType id, MemberIDType memberID, Float64 location, Float64 Fx, Float64 Fy, Float64 Mz, LoadOrientation orientation) :
   m_pModel(pModel), m_LoadingID(loadingID), m_ID(id), m_MemberID(memberID), m_Orientation(orientation), m_Location(location), m_Fx(Fx), m_Fy(Fy), m_Mz(Mz),
   m_pMbrLoadView(std::make_unique<MbrLoadView>(this))
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
}

PointLoad::~PointLoad() = default;

LoadIDType PointLoad::GetID() const noexcept { return m_ID; }

MemberIDType PointLoad::GetMemberID() const noexcept { return m_MemberID; }

bool PointLoad::SetMemberID(MemberIDType id) noexcept
{
   if (m_MemberID != id) { m_MemberID = id; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

LoadOrientation PointLoad::GetOrientation() const noexcept { return m_Orientation; }

bool PointLoad::SetOrientation(LoadOrientation orientation)
{
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
   if (m_Orientation != orientation) { m_Orientation = orientation; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

Float64 PointLoad::GetLocation() const noexcept { return m_Location; }

bool PointLoad::SetLocation(Float64 location)
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   if (m_Location != location) { m_Location = location; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

void PointLoad::GetForce(Float64* pFx, Float64* pFy, Float64* pMz) const noexcept
{
   *pFx = m_Fx; *pFy = m_Fy; *pMz = m_Mz;
}

void PointLoad::SetForce(Float64 Fx, Float64 Fy, Float64 Mz) noexcept
{
   m_Fx = Fx; m_Fy = Fy; m_Mz = Mz;
   m_pModel->OnLoadingChanged(m_LoadingID);
}

Float64 PointLoad::GetFx() const noexcept { return m_Fx; }
bool PointLoad::SetFx(Float64 fx) noexcept { if (m_Fx != fx) { m_Fx = fx; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }
Float64 PointLoad::GetFy() const noexcept { return m_Fy; }
bool PointLoad::SetFy(Float64 fy) noexcept { if (m_Fy != fy) { m_Fy = fy; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }
Float64 PointLoad::GetMz() const noexcept { return m_Mz; }
bool PointLoad::SetMz(Float64 mz) noexcept { if (m_Mz != mz) { m_Mz = mz; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }

LoadCaseIDType PointLoad::GetLoadingID() const noexcept { return m_LoadingID; }

Internals::MbrLoad* PointLoad::GetMbrLoad() const noexcept { return m_pMbrLoadView.get(); }
