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
#include <FEA2D\DistributedLoad.h>
#include <FEA2D\Member.h>
#include <FEA2D\Model.h>
#include <FEA2D\XFEA2D.h>
#include "Beam.h"
#include "MbrLoad.h"
#include <System\Checks.h>

#include <algorithm>
#include <cmath>

using namespace WBFL::FEA2D;

namespace
{
   // The part of the load between two locations: the intensities vary linearly from the start (a) to the end (b)
   struct LocalLoad
   {
      Float64 La = 0, Lb = 0; // La <= Lb
      Float64 Wxa = 0, Wxb = 0;
      Float64 Wya = 0, Wyb = 0;

      // The part of this load between start and end
      LocalLoad Clip(Float64 start, Float64 end) const
      {
         const auto GetValue = [this](Float64 wa, Float64 wb, Float64 x) { return wa + (wb - wa) * (x - La) / (Lb - La); };

         LocalLoad part(*this);
         if (La < start)
         {
            part.La = start;
            part.Wxa = GetValue(Wxa, Wxb, start);
            part.Wya = GetValue(Wya, Wyb, start);
         }
         if (end < Lb)
         {
            part.Lb = end;
            part.Wxb = GetValue(Wxa, Wxb, end);
            part.Wyb = GetValue(Wya, Wyb, end);
         }
         return part;
      }

      // The resultant force, and its moment about x
      WBFL::FEA2D::Internals::SectionForces GetResultant(Float64 x) const
      {
         // The moment is the sum for two triangles, so it's right even if the force is zero
         const Float64 c = Lb - La;
         const Float64 a = La - x;
         const Float64 b = Lb - x;
         return { (Wxa + Wxb) / 2 * c, (Wya + Wyb) / 2 * c, c * (Wya * (2 * a + b) + Wyb * (a + 2 * b)) / 6 };
      }
   };
}

// MbrLoadView - implements the internal MbrLoad interface by reading back
// through the owning DistributedLoad's fields. See the Pimpl design note
// in Include\FEA2D\PointLoad.h.
class DistributedLoad::MbrLoadView : public Internals::MbrLoad
{
public:
   explicit MbrLoadView(const DistributedLoad* pOwner) : m_pOwner(pOwner) {}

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
      const LocalLoad load = GetLocalLoad(mbr);
      if (face == MemberFaceType::Left)
      {
         return (load.La < x && load.La < load.Lb) ? load.Clip(load.La, x).GetResultant(x) : Internals::SectionForces{};
      }

      return (x < load.Lb && load.La < load.Lb) ? load.Clip(x, load.Lb).GetResultant(x) : Internals::SectionForces{};
   }

   Internals::SectionForces GetOriginForces(const Internals::MemberProperties& mbr) const override
   {
      return GetLocalLoad(mbr).GetResultant(0.0);
   }

private:
   const DistributedLoad* m_pOwner;

   // Calls fn with the solution for each component of the load that isn't zero
   template <class Fn>
   void ForEachComponent(const Internals::MemberProperties& mbr, long leftBC, long rightBC, Fn fn) const
   {
      using Internals::TrapezoidalLdBeam;
      const LocalLoad load = GetLocalLoad(mbr);
      if (load.La == load.Lb) return; // the load has no length, so it has no effect

      if (load.Wxa != 0.0 || load.Wxb != 0.0)
      {
         fn(TrapezoidalLdBeam(load.Wxa, load.Wxb, load.La, load.Lb, TrapezoidalLdBeam::LoadDir::ForceX, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC));
      }
      if (load.Wya != 0.0 || load.Wyb != 0.0)
      {
         fn(TrapezoidalLdBeam(load.Wya, load.Wyb, load.La, load.Lb, TrapezoidalLdBeam::LoadDir::ForceY, mbr.Length, mbr.EA, mbr.EI, leftBC, rightBC));
      }
   }

   // The load in the member's coordinates
   LocalLoad GetLocalLoad(const Internals::MemberProperties& mbr) const
   {
      const auto GetLocation = [&](Float64 location)
      {
         return Internals::GetLocationOnMember(mbr, location, m_pOwner->m_MemberID, m_pOwner->m_LoadingID, _T("distributed load"), m_pOwner->m_ID);
      };

      // Unit load in the load's direction, in the member's coordinates
      Float64 ux = (m_pOwner->m_Direction == LoadDirection::Fx) ? 1.0 : 0.0;
      Float64 uy = 1.0 - ux;
      if (m_pOwner->m_Orientation != LoadOrientation::Member)
      {
         const Float64 c = cos(mbr.Angle);
         const Float64 s = sin(mbr.Angle);

         // A projected load is per length of the member's projection perpendicular to the load
         const Float64 projection = (m_pOwner->m_Orientation != LoadOrientation::GlobalProjected) ? 1.0 :
            (m_pOwner->m_Direction == LoadDirection::Fx) ? fabs(s) : fabs(c);

         const Float64 gx = ux * projection;
         const Float64 gy = uy * projection;
         ux = gx * c + gy * s;
         uy = -gx * s + gy * c;
      }

      const Float64 wStart = m_pOwner->m_WStart;
      const Float64 wEnd = m_pOwner->m_WEnd;
      LocalLoad load{ GetLocation(m_pOwner->m_StartLocation), GetLocation(m_pOwner->m_EndLocation), wStart * ux, wEnd * ux, wStart * uy, wEnd * uy };
      if (load.Lb < load.La)
      {
         // the start is after the end
         std::swap(load.La, load.Lb);
         std::swap(load.Wxa, load.Wxb);
         std::swap(load.Wya, load.Wyb);
      }
      return load;
   }
};

DistributedLoad::DistributedLoad(Model* pModel, LoadCaseIDType loadingID, LoadIDType id, MemberIDType memberID, LoadDirection direction, Float64 startLocation, Float64 endLocation, Float64 wStart, Float64 wEnd, LoadOrientation orientation) :
   m_pModel(pModel), m_LoadingID(loadingID), m_ID(id), m_MemberID(memberID), m_Orientation(orientation), m_Direction(direction),
   m_StartLocation(startLocation), m_EndLocation(endLocation), m_WStart(wStart), m_WEnd(wEnd),
   m_pMbrLoadView(std::make_unique<MbrLoadView>(this))
{
   PRECONDITIONX(Internals::IsValidDirection(direction), _T("direction must be a LoadDirection value"));
   PRECONDITIONX(Internals::IsValidLocation(startLocation), _T("startLocation must be a distance (0 or more) or a fraction (-1 to 0)"));
   PRECONDITIONX(Internals::IsValidLocation(endLocation), _T("endLocation must be a distance (0 or more) or a fraction (-1 to 0)"));
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
}

DistributedLoad::~DistributedLoad() = default;

LoadIDType DistributedLoad::GetID() const noexcept { return m_ID; }

MemberIDType DistributedLoad::GetMemberID() const noexcept { return m_MemberID; }

bool DistributedLoad::SetMemberID(MemberIDType id) noexcept
{
   if (m_MemberID != id) { m_MemberID = id; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

LoadOrientation DistributedLoad::GetOrientation() const noexcept { return m_Orientation; }

bool DistributedLoad::SetOrientation(LoadOrientation orientation)
{
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
   if (m_Orientation != orientation) { m_Orientation = orientation; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

LoadDirection DistributedLoad::GetDirection() const noexcept { return m_Direction; }

bool DistributedLoad::SetDirection(LoadDirection direction)
{
   PRECONDITIONX(Internals::IsValidDirection(direction), _T("direction must be a LoadDirection value"));
   if (m_Direction != direction) { m_Direction = direction; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

Float64 DistributedLoad::GetStartLocation() const noexcept { return m_StartLocation; }

bool DistributedLoad::SetStartLocation(Float64 location)
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   if (m_StartLocation != location) { m_StartLocation = location; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

Float64 DistributedLoad::GetEndLocation() const noexcept { return m_EndLocation; }

bool DistributedLoad::SetEndLocation(Float64 location)
{
   PRECONDITIONX(Internals::IsValidLocation(location), _T("location must be a distance (0 or more) or a fraction (-1 to 0)"));
   if (m_EndLocation != location) { m_EndLocation = location; m_pModel->OnLoadingChanged(m_LoadingID); return true; }
   return false;
}

Float64 DistributedLoad::GetWStart() const noexcept { return m_WStart; }
bool DistributedLoad::SetWStart(Float64 w) noexcept { if (m_WStart != w) { m_WStart = w; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }
Float64 DistributedLoad::GetWEnd() const noexcept { return m_WEnd; }
bool DistributedLoad::SetWEnd(Float64 w) noexcept { if (m_WEnd != w) { m_WEnd = w; m_pModel->OnLoadingChanged(m_LoadingID); return true; } return false; }

LoadCaseIDType DistributedLoad::GetLoadingID() const noexcept { return m_LoadingID; }

Internals::MbrLoad* DistributedLoad::GetMbrLoad() const noexcept { return m_pMbrLoadView.get(); }
