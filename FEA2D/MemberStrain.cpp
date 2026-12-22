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
#include <FEA2D\MemberStrain.h>
#include <FEA2D\Member.h>
#include <FEA2D\Model.h>
#include <FEA2D\XFEA2D.h>
#include "Beam.h"
#include "MbrLoad.h"
#include <System\Checks.h>

#include <algorithm>

using namespace WBFL::FEA2D;

// MbrLoadView - implements the internal MbrLoad interface by reading back
// through the owning MemberStrain's fields. See the Pimpl design note in
// Include\FEA2D\PointLoad.h.
class MemberStrain::MbrLoadView : public Internals::MbrLoad
{
public:
   explicit MbrLoadView(const MemberStrain* pOwner) : m_pOwner(pOwner) {}

   Internals::BeamEnds GetReactions(const Internals::MemberProperties& mbr, long leftBC, long rightBC) const override
   {
      return MakeBeam(mbr, leftBC, rightBC).GetReactions();
   }

   Internals::BeamEnds GetEndDeflections(const Internals::MemberProperties& mbr, long leftBC, long rightBC) const override
   {
      return MakeBeam(mbr, leftBC, rightBC).GetDeflections();
   }

   Internals::BeamDeflection GetFixedEndDeflection(const Internals::MemberProperties& mbr, Float64 x) const override
   {
      return MakeBeam(mbr, Internals::BEAM_FIXED, Internals::BEAM_FIXED).GetDeflection(x);
   }

   // A strain isn't a force
   Internals::SectionForces GetInternalForces(const Internals::MemberProperties&, Float64, MemberFaceType) const override { return {}; }
   Internals::SectionForces GetOriginForces(const Internals::MemberProperties&) const override { return {}; }

private:
   const MemberStrain* m_pOwner;

   Internals::UniformMemberDistortionBeam MakeBeam(const Internals::MemberProperties& mbr, long leftBC, long rightBC) const
   {
      const auto GetLocation = [&](Float64 location)
      {
         return Internals::GetLocationOnMember(mbr, location, m_pOwner->m_MemberID, m_pOwner->m_LoadingID, _T("member strain"), m_pOwner->m_ID);
      };

      const auto [La, Lb] = std::minmax({ GetLocation(m_pOwner->m_StartLocation), GetLocation(m_pOwner->m_EndLocation) });
      return { m_pOwner->m_AxialStrain, m_pOwner->m_CurvatureStrain, La, Lb, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC };
   }
};

MemberStrain::MemberStrain(Model* pModel, LoadCaseIDType loadingID, LoadIDType id, MemberIDType memberID, Float64 xStart, Float64 xEnd, Float64 axialStrain, Float64 curvatureStrain) :
   m_pModel(pModel), m_LoadingID(loadingID), m_ID(id), m_MemberID(memberID),
   m_AxialStrain(axialStrain), m_CurvatureStrain(curvatureStrain), m_StartLocation(xStart), m_EndLocation(xEnd),
   m_pMbrLoadView(std::make_unique<MbrLoadView>(this))
{
   PRECONDITIONX(Internals::IsValidLocation(xStart), _T("xStart must be a distance (0 or more) or a fraction (-1 to 0)"));
   PRECONDITIONX(Internals::IsValidLocation(xEnd), _T("xEnd must be a distance (0 or more) or a fraction (-1 to 0)"));
}

MemberStrain::~MemberStrain() = default;

LoadIDType MemberStrain::GetID() const noexcept { return m_ID; }

MemberIDType MemberStrain::GetMemberID() const noexcept { return m_MemberID; }

bool MemberStrain::SetMemberID(MemberIDType id) noexcept
{
   if (m_MemberID != id) { m_MemberID = id; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

Float64 MemberStrain::GetAxialStrain() const noexcept { return m_AxialStrain; }
bool MemberStrain::SetAxialStrain(Float64 strain) noexcept { if (m_AxialStrain != strain) { m_AxialStrain = strain; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }
Float64 MemberStrain::GetCurvatureStrain() const noexcept { return m_CurvatureStrain; }
bool MemberStrain::SetCurvatureStrain(Float64 strain) noexcept { if (m_CurvatureStrain != strain) { m_CurvatureStrain = strain; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }

Float64 MemberStrain::GetStartLocation() const noexcept { return m_StartLocation; }
bool MemberStrain::SetStartLocation(Float64 location)
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   if (m_StartLocation != location) { m_StartLocation = location; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}
Float64 MemberStrain::GetEndLocation() const noexcept { return m_EndLocation; }
bool MemberStrain::SetEndLocation(Float64 location)
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   if (m_EndLocation != location) { m_EndLocation = location; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

LoadCaseIDType MemberStrain::GetLoadingID() const noexcept { return m_LoadingID; }

Internals::MbrLoad* MemberStrain::GetMbrLoad() const noexcept { return m_pMbrLoadView.get(); }
