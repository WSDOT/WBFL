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
#include <FEA2D\Loading.h>
#include <FEA2D\Model.h>
#include <FEA2D\Joint.h>
#include <FEA2D\Member.h>
#include <FEA2D\XFEA2D.h>

using namespace WBFL::FEA2D;

Loading::Loading(Model* pModel, LoadCaseIDType id) :
   m_pModel(pModel), m_ID(id)
{
}

LoadCaseIDType Loading::GetID() const noexcept
{
   return m_ID;
}

//
// Joint loads
//
JointLoad& Loading::CreateJointLoad(LoadIDType id, JointIDType jointID, Float64 Fx, Float64 Fy, Float64 Mz)
{
   PRECONDITIONX(m_JointLoads.count(id) == 0, _T("the loading already has a joint load with this ID"));

   auto load = std::unique_ptr<JointLoad>(new JointLoad(m_pModel, m_ID, id, jointID, Fx, Fy, Mz));
   JointLoad* pLoad = load.get();
   m_JointLoads.emplace(id, std::move(load));
   m_pModel->OnLoadingChanged(m_ID);
   return *pLoad;
}

JointLoad* Loading::FindJointLoad(LoadIDType id) const noexcept
{
   auto it = m_JointLoads.find(id);
   return it == m_JointLoads.end() ? nullptr : it->second.get();
}

JointLoad* Loading::GetJointLoadByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_JointLoads.size());
   auto it = m_JointLoads.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Loading::RemoveJointLoad(LoadIDType id)
{
   bool removed = m_JointLoads.erase(id) != 0;
   if (removed) { m_pModel->OnLoadingChanged(m_ID); }
   return removed;
}

void Loading::ClearJointLoads() noexcept
{
   if (!m_JointLoads.empty())
   {
      m_JointLoads.clear();
      m_pModel->OnLoadingChanged(m_ID);
   }
}

IndexType Loading::GetJointLoadCount() const noexcept
{
   return m_JointLoads.size();
}

//
// Joint displacements
//
JointDisplacement& Loading::CreateJointDisplacement(LoadIDType id, JointIDType jointID, Float64 Dx, Float64 Dy, Float64 Rz)
{
   PRECONDITIONX(m_JointDisplacements.count(id) == 0, _T("the loading already has a joint displacement with this ID"));

   auto load = std::unique_ptr<JointDisplacement>(new JointDisplacement(m_pModel, m_ID, id, jointID, Dx, Dy, Rz));
   JointDisplacement* pLoad = load.get();
   m_JointDisplacements.emplace(id, std::move(load));
   m_pModel->OnLoadingChanged(m_ID);
   return *pLoad;
}

JointDisplacement* Loading::FindJointDisplacement(LoadIDType id) const noexcept
{
   auto it = m_JointDisplacements.find(id);
   return it == m_JointDisplacements.end() ? nullptr : it->second.get();
}

JointDisplacement* Loading::GetJointDisplacementByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_JointDisplacements.size());
   auto it = m_JointDisplacements.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Loading::RemoveJointDisplacement(LoadIDType id)
{
   bool removed = m_JointDisplacements.erase(id) != 0;
   if (removed) { m_pModel->OnLoadingChanged(m_ID); }
   return removed;
}

void Loading::ClearJointDisplacements() noexcept
{
   if (!m_JointDisplacements.empty())
   {
      m_JointDisplacements.clear();
      m_pModel->OnLoadingChanged(m_ID);
   }
}

IndexType Loading::GetJointDisplacementCount() const noexcept
{
   return m_JointDisplacements.size();
}

//
// Point loads
//
PointLoad& Loading::CreatePointLoad(LoadIDType id, MemberIDType memberID, Float64 location, Float64 Fx, Float64 Fy, Float64 Mz, LoadOrientation orientation)
{
   PRECONDITIONX(m_PointLoads.count(id) == 0, _T("the loading already has a point load with this ID"));

   auto load = std::unique_ptr<PointLoad>(new PointLoad(m_pModel, m_ID, id, memberID, location, Fx, Fy, Mz, orientation));
   PointLoad* pLoad = load.get();
   m_PointLoads.emplace(id, std::move(load));
   m_pModel->OnLoadingChanged(m_ID);
   return *pLoad;
}

PointLoad* Loading::FindPointLoad(LoadIDType id) const noexcept
{
   auto it = m_PointLoads.find(id);
   return it == m_PointLoads.end() ? nullptr : it->second.get();
}

PointLoad* Loading::GetPointLoadByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_PointLoads.size());
   auto it = m_PointLoads.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Loading::RemovePointLoad(LoadIDType id)
{
   bool removed = m_PointLoads.erase(id) != 0;
   if (removed) { m_pModel->OnLoadingChanged(m_ID); }
   return removed;
}

void Loading::ClearPointLoads() noexcept
{
   if (!m_PointLoads.empty())
   {
      m_PointLoads.clear();
      m_pModel->OnLoadingChanged(m_ID);
   }
}

IndexType Loading::GetPointLoadCount() const noexcept
{
   return m_PointLoads.size();
}

//
// Distributed loads
//
DistributedLoad& Loading::CreateDistributedLoad(LoadIDType id, MemberIDType memberID, LoadDirection direction, Float64 startLocation, Float64 endLocation, Float64 wStart, Float64 wEnd, LoadOrientation orientation)
{
   PRECONDITIONX(m_DistributedLoads.count(id) == 0, _T("the loading already has a distributed load with this ID"));

   auto load = std::unique_ptr<DistributedLoad>(new DistributedLoad(m_pModel, m_ID, id, memberID, direction, startLocation, endLocation, wStart, wEnd, orientation));
   DistributedLoad* pLoad = load.get();
   m_DistributedLoads.emplace(id, std::move(load));
   m_pModel->OnLoadingChanged(m_ID);
   return *pLoad;
}

DistributedLoad* Loading::FindDistributedLoad(LoadIDType id) const noexcept
{
   auto it = m_DistributedLoads.find(id);
   return it == m_DistributedLoads.end() ? nullptr : it->second.get();
}

DistributedLoad* Loading::GetDistributedLoadByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_DistributedLoads.size());
   auto it = m_DistributedLoads.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Loading::RemoveDistributedLoad(LoadIDType id)
{
   bool removed = m_DistributedLoads.erase(id) != 0;
   if (removed) { m_pModel->OnLoadingChanged(m_ID); }
   return removed;
}

void Loading::ClearDistributedLoads() noexcept
{
   if (!m_DistributedLoads.empty())
   {
      m_DistributedLoads.clear();
      m_pModel->OnLoadingChanged(m_ID);
   }
}

IndexType Loading::GetDistributedLoadCount() const noexcept
{
   return m_DistributedLoads.size();
}

//
// Member strains
//
MemberStrain& Loading::CreateMemberStrain(LoadIDType id, MemberIDType memberID, Float64 startLocation, Float64 endLocation, Float64 axialStrain, Float64 curvatureStrain)
{
   PRECONDITIONX(m_MemberStrains.count(id) == 0, _T("the loading already has a member strain with this ID"));

   auto load = std::unique_ptr<MemberStrain>(new MemberStrain(m_pModel, m_ID, id, memberID, startLocation, endLocation, axialStrain, curvatureStrain));
   MemberStrain* pLoad = load.get();
   m_MemberStrains.emplace(id, std::move(load));
   m_pModel->OnLoadingChanged(m_ID);
   return *pLoad;
}

MemberStrain* Loading::FindMemberStrain(LoadIDType id) const noexcept
{
   auto it = m_MemberStrains.find(id);
   return it == m_MemberStrains.end() ? nullptr : it->second.get();
}

MemberStrain* Loading::GetMemberStrainByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_MemberStrains.size());
   auto it = m_MemberStrains.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Loading::RemoveMemberStrain(LoadIDType id)
{
   bool removed = m_MemberStrains.erase(id) != 0;
   if (removed) { m_pModel->OnLoadingChanged(m_ID); }
   return removed;
}

void Loading::ClearMemberStrains() noexcept
{
   if (!m_MemberStrains.empty())
   {
      m_MemberStrains.clear();
      m_pModel->OnLoadingChanged(m_ID);
   }
}

IndexType Loading::GetMemberStrainCount() const noexcept
{
   return m_MemberStrains.size();
}

//
// Fem-related functions
//
void Loading::ApplyLoads(const Model* pModel) const
{
   const auto GetJoint = [&](JointIDType jointID, LPCTSTR loadType, LoadIDType loadID)
   {
      Joint* pJoint = pModel->FindJoint(jointID);
      if (pJoint == nullptr)
      {
         THROW_FEA2D(MissingJoint, {{_T("joint"), jointID}, {_T("loading"), m_ID}, {loadType, loadID}});
      }
      return pJoint;
   };

   const auto GetMember = [&](MemberIDType memberID, LPCTSTR loadType, LoadIDType loadID)
   {
      Member* pMember = pModel->FindMember(memberID);
      if (pMember == nullptr)
      {
         THROW_FEA2D(MissingMember, {{_T("member"), memberID}, {_T("loading"), m_ID}, {loadType, loadID}});
      }
      return pMember;
   };

   for (const auto& [id, pLoad] : m_JointLoads)
   {
      GetJoint(pLoad->GetJointID(), _T("joint load"), id)->ApplyLoad(pLoad.get());
   }

   for (const auto& [id, pLoad] : m_JointDisplacements)
   {
      GetJoint(pLoad->GetJointID(), _T("joint displacement"), id)->ApplyLoad(pLoad.get());
   }

   for (const auto& [id, pLoad] : m_PointLoads)
   {
      GetMember(pLoad->GetMemberID(), _T("point load"), id)->ApplyLoad(pLoad->GetMbrLoad());
   }

   for (const auto& [id, pLoad] : m_DistributedLoads)
   {
      GetMember(pLoad->GetMemberID(), _T("distributed load"), id)->ApplyLoad(pLoad->GetMbrLoad());
   }

   for (const auto& [id, pLoad] : m_MemberStrains)
   {
      GetMember(pLoad->GetMemberID(), _T("member strain"), id)->ApplyLoad(pLoad->GetMbrLoad());
   }
}

void Loading::ApplyLoads(Member* pMember) const
{
   const auto Apply = [pMember](const auto& loads)
   {
      for (const auto& [id, pLoad] : loads)
      {
         if (pLoad->GetMemberID() == pMember->GetID()) pMember->ApplyLoad(pLoad->GetMbrLoad());
      }
   };

   Apply(m_PointLoads);
   Apply(m_DistributedLoads);
   Apply(m_MemberStrains);
}
