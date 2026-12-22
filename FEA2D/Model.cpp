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
#include "ModelImpl.h"
#include "MbrLoad.h"
#include <FEA2D\XFEA2D.h>

#include <System\Checks.h>
#include <MathEx.h>
#include <System\ValidationReport.h>

#include <cmath>
#include <cstdlib>

using namespace WBFL::FEA2D;

namespace
{
   // Rotates the x and y components of a result from a member's coordinates to global coordinates.
   // The third component is about z, so it's the same in both.
   void RotateToGlobal(Float64 angle, Float64* pX, Float64* pY)
   {
      const Float64 c = cos(angle);
      const Float64 s = sin(angle);
      const Float64 x = *pX;
      const Float64 y = *pY;
      *pX = x * c - y * s;
      *pY = x * s + y * c;
   }
}

Model::Model() :
   m_pImpl(std::make_unique<ModelImpl>())
{
}

Model::~Model() = default;

void Model::Clear() noexcept
{
   m_Joints.clear();
   m_Members.clear();
   m_Loadings.clear();
   m_POIs.clear();

   // back to how a new model is, including the name and tolerances
   *m_pImpl = ModelImpl();
}

Joint& Model::CreateJoint(JointIDType id, Float64 x, Float64 y)
{
   PRECONDITIONX(m_Joints.count(id) == 0, _T("the model already has a joint with this ID"));

   auto joint = std::unique_ptr<Joint>(new Joint(this, id, x, y));
   Joint* pJoint = joint.get();
   m_Joints.emplace(id, std::move(joint));
   OnStructuralChange();
   return *pJoint;
}

Joint* Model::FindJoint(JointIDType id) const noexcept
{
   auto it = m_Joints.find(id);
   return it == m_Joints.end() ? nullptr : it->second.get();
}

Joint* Model::GetJointByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_Joints.size());

   auto it = m_Joints.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Model::RemoveJoint(JointIDType id)
{
   bool removed = m_Joints.erase(id) != 0;
   if (removed)
   {
      OnStructuralChange();
   }
   return removed;
}

void Model::ClearJoints() noexcept
{
   if (!m_Joints.empty())
   {
      m_Joints.clear();
      OnStructuralChange();
   }
}

IndexType Model::GetJointCount() const noexcept
{
   return m_Joints.size();
}

Member& Model::CreateMember(MemberIDType id, JointIDType startJoint, JointIDType endJoint, Float64 EA, Float64 EI)
{
   PRECONDITIONX(startJoint != endJoint, _T("a member can't start and end at the same joint"));
   PRECONDITION(0.0 < EA);
   PRECONDITION(0.0 < EI);
   PRECONDITIONX(m_Members.count(id) == 0, _T("the model already has a member with this ID"));

   auto member = std::unique_ptr<Member>(new Member(this, id, startJoint, endJoint, EA, EI));
   Member* pMember = member.get();
   m_Members.emplace(id, std::move(member));
   OnStructuralChange();
   return *pMember;
}

Member* Model::FindMember(MemberIDType id) const noexcept
{
   auto it = m_Members.find(id);
   return it == m_Members.end() ? nullptr : it->second.get();
}

Member* Model::GetMemberByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_Members.size());

   auto it = m_Members.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Model::RemoveMember(MemberIDType id)
{
   bool removed = m_Members.erase(id) != 0;
   if (removed)
   {
      OnStructuralChange();
   }
   return removed;
}

void Model::ClearMembers() noexcept
{
   if (!m_Members.empty())
   {
      m_Members.clear();
      OnStructuralChange();
   }
}

IndexType Model::GetMemberCount() const noexcept
{
   return m_Members.size();
}

std::vector<MemberIDType> Model::GetAttachedMembers(JointIDType jointId) const
{
   std::vector<MemberIDType> result;
   for (const auto& [id, pMember] : m_Members)
   {
      if (pMember->GetStartJoint() == jointId || pMember->GetEndJoint() == jointId)
      {
         result.push_back(id);
      }
   }
   return result;
}

Loading& Model::CreateLoading(LoadCaseIDType id)
{
   PRECONDITIONX(m_Loadings.count(id) == 0, _T("the model already has a loading with this ID"));

   auto loading = std::unique_ptr<Loading>(new Loading(this, id));
   Loading* pLoading = loading.get();
   m_Loadings.emplace(id, std::move(loading));
   return *pLoading;
}

Loading* Model::FindLoading(LoadCaseIDType id) const noexcept
{
   auto it = m_Loadings.find(id);
   return it == m_Loadings.end() ? nullptr : it->second.get();
}

Loading* Model::GetLoadingByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_Loadings.size());

   auto it = m_Loadings.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Model::RemoveLoading(LoadCaseIDType id)
{
   bool removed = m_Loadings.erase(id) != 0;
   if (removed)
   {
      // a loading that's created later with the same ID must not get these results
      OnLoadingChanged(id);
   }
   return removed;
}

void Model::ClearLoadings() noexcept
{
   if (!m_Loadings.empty())
   {
      m_Loadings.clear();
      m_pImpl->ClearResults();
   }
}

IndexType Model::GetLoadingCount() const noexcept
{
   return m_Loadings.size();
}

POI& Model::CreatePOI(PoiIDType id, MemberIDType memberID, Float64 location)
{
   PRECONDITIONX(m_POIs.count(id) == 0, _T("the model already has a POI with this ID"));

   auto poi = std::unique_ptr<POI>(new POI(this, id, memberID, location));
   POI* pPOI = poi.get();
   m_POIs.emplace(id, std::move(poi));
   return *pPOI;
}

POI* Model::FindPOI(PoiIDType id) const noexcept
{
   auto it = m_POIs.find(id);
   return it == m_POIs.end() ? nullptr : it->second.get();
}

POI* Model::GetPOIByIndex(IndexType index) const
{
   PRECONDITION_INDEX(index, m_POIs.size());

   auto it = m_POIs.begin();
   std::advance(it, index);
   return it->second.get();
}

bool Model::RemovePOI(PoiIDType id)
{
   bool removed = m_POIs.erase(id) != 0;
   if (removed)
   {
      // a POI that's created later with the same ID must not get these results
      InvalidatePOI(id);
   }
   return removed;
}

void Model::ClearPOIs() noexcept
{
   m_POIs.clear();
   for (auto& [lc, results] : m_pImpl->m_Results) results.POIs.clear();
   m_pImpl->m_LastPoiResult.reset();
}

IndexType Model::GetPOICount() const noexcept
{
   return m_POIs.size();
}

////////////////////////////////////////////////////////////////////////////////
/////////// Change notifications: results that aren't current are removed //////
////////////////////////////////////////////////////////////////////////////////

void Model::OnStructuralChange() const noexcept
{
   m_pImpl->m_bFactored = false;
   m_pImpl->ClearResults();
}

void Model::OnLoadingChanged(LoadCaseIDType lc) const noexcept
{
   m_pImpl->m_Results.erase(lc);
   m_pImpl->m_LastPoiResult.reset();
}

void Model::InvalidatePOI(PoiIDType id) const noexcept
{
   for (auto& [lc, results] : m_pImpl->m_Results) results.POIs.erase(id);
   m_pImpl->m_LastPoiResult.reset();
}

Float64 Model::GetForceEquilibriumTolerance() const noexcept
{
   return m_pImpl->m_ForceEquilibriumTolerance;
}

void Model::SetForceEquilibriumTolerance(Float64 tol) noexcept
{
   m_pImpl->m_ForceEquilibriumTolerance = tol;
}

Float64 Model::GetMomentEquilibriumTolerance() const noexcept
{
   return m_pImpl->m_MomentEquilibriumTolerance;
}

void Model::SetMomentEquilibriumTolerance(Float64 tol) noexcept
{
   m_pImpl->m_MomentEquilibriumTolerance = tol;
}

const std::_tstring& Model::GetName() const noexcept
{
   return m_pImpl->m_Name;
}

void Model::SetName(const std::_tstring& name)
{
   m_pImpl->m_Name = name;
}

////////////////////////////////////////////////////////////////////////////////
/////////// Analysis ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

// [K]{d} = {F}: K depends only on the structure (joints, members, releases, EA and EI), so it's assembled and
// factored once, and then each loading is a back substitution with the factored K. Only the loading that's asked
// for is analyzed, so a loading that can't be analyzed doesn't affect the others.
void Model::EnsureAnalyzed(LoadCaseIDType lc) const
{
   if (m_pImpl->m_Results.count(lc) != 0) return;

   if (!m_pImpl->m_bFactored)
   {
      CheckModel();
      InitModel();
      FactorStiffness();
      m_pImpl->m_bFactored = true;
   }

   AnalyzeLoading(lc);
}

void Model::CheckModel() const
{
   const auto CheckSize = [this](WBFL::System::ValidationReport& report)
   {
      if (m_Joints.size() < 2)
      {
         report.AddError(_T("FEA2D.TooFewJoints"), _T("The model must have at least two joints"), {{_T("joints"), m_Joints.size()}});
      }

      if (m_Members.empty())
      {
         report.AddError(_T("FEA2D.NoMembers"), _T("The model must have at least one member"));
      }
   };

   const auto CheckMembers = [this](WBFL::System::ValidationReport& report)
   {
      for (const auto& [id, pMember] : m_Members)
      {
         const JointIDType jointIDs[] = { pMember->GetStartJoint(), pMember->GetEndJoint() };
         const Joint* joints[] = { FindJoint(jointIDs[0]), FindJoint(jointIDs[1]) };
         for (int i = 0; i < 2; i++)
         {
            if (joints[i] == nullptr)
            {
               report.AddError(_T("FEA2D.MissingJoint"), _T("A member refers to a joint that isn't in the model"), {{_T("member"), id}, {_T("joint"), jointIDs[i]}});
            }
         }

         if (joints[0] && joints[1] && joints[0]->GetX() == joints[1]->GetX() && joints[0]->GetY() == joints[1]->GetY())
         {
            report.AddError(_T("FEA2D.ZeroLengthMember"), _T("A member has zero length"), {{_T("member"), id}});
         }
      }
   };

   WBFL::System::ValidationReport report;
   report.Tier(CheckSize) && report.Tier(CheckMembers);
   WBFL::System::ThrowIfErrors<XFEA2D>(report, XFEA2D::Reason::InvalidModel, _T(__FILE__), __LINE__);
}

void Model::InitModel() const
{
   LONG nDOF = 0;
   m_pImpl->m_MaxMemberLength = 0;
   for (const auto& [id, pJoint] : m_Joints)
   {
      nDOF = pJoint->InitModel(nDOF);
   }
   m_pImpl->m_NumDOF = nDOF;

   for (const auto& [id, pMember] : m_Members)
   {
      pMember->InitModel();
      m_pImpl->m_MaxMemberLength = Max(m_pImpl->m_MaxMemberLength, pMember->GetLength());
   }
}

void Model::FactorStiffness() const
{
   if (m_pImpl->m_NumDOF == 0) return; // every joint is fixed

   m_pImpl->m_K.Resize(m_pImpl->m_NumDOF, ComputeBandWidth());
   for (const auto& [id, pMember] : m_Members)
   {
      for (LONG i = 0; i < Member::TotalDOF; i++)
      {
         const LONG row = pMember->GetCondensedDOF(i);
         for (LONG j = 0; j < Member::TotalDOF; j++)
         {
            const LONG col = pMember->GetCondensedDOF(j);
            if (0 <= row && row <= col) // only the upper triangle is stored
            {
               m_pImpl->m_K.Add(row, col, pMember->GetKglobal(i, j));
            }
         }
      }
   }

   const auto unstableDOF = m_pImpl->m_K.Factor();
   if (unstableDOF)
   {
      for (const auto& [id, pJoint] : m_Joints)
      {
         for (LONG i = 0; i < Joint::NumDof; i++)
         {
            if (pJoint->GetCondensedDOF(i) == *unstableDOF)
            {
               THROW_FEA2D(UnstableStructure, {{_T("joint"), id}, {_T("direction"), Joint::GetDirectionName(i)}});
            }
         }
      }
   }
}

LONG Model::ComputeBandWidth() const
{
   LONG bw = 1;
   for (const auto& [id, pMember] : m_Members)
   {
      for (LONG j = 0; j < Member::TotalDOF; j++)
      {
         for (LONG k = 0; k < Member::TotalDOF; k++)
         {
            const LONG dof1 = pMember->GetCondensedDOF(j);
            const LONG dof2 = pMember->GetCondensedDOF(k);
            if (dof1 >= 0 && dof2 >= 0)
            {
               bw = Max(bw, static_cast<LONG>(std::abs(dof1 - dof2) + 1));
            }
         }
      }
   }

   return bw;
}

void Model::AnalyzeLoading(LoadCaseIDType lc) const
{
   // Joints and members hold the loads and results of one loading at a time
   for (const auto& [id, pJoint] : m_Joints) pJoint->ClearLoads();
   for (const auto& [id, pMember] : m_Members) pMember->ClearLoads();
   FindLoading(lc)->ApplyLoads(this);

   // Assemble the force vector. Also keep track of the largest force and moment, for the equilibrium tolerances.
   std::vector<Float64> F(m_pImpl->m_NumDOF, 0.0);
   Float64 maxForce = 0;
   Float64 maxMoment = 0;
   const auto AddForce = [&](LONG i, LONG dof, Float64 force)
   {
      Float64& maximum = (i % Joint::NumDof < 2) ? maxForce : maxMoment;
      maximum = Max(maximum, fabs(force));
      if (0 <= dof) F[dof] += force;
   };

   for (const auto& [id, pJoint] : m_Joints)
   {
      const auto& f = pJoint->GetLoad();
      for (LONG i = 0; i < Joint::NumDof; i++) AddForce(i, pJoint->GetCondensedDOF(i), f[i]);
   }

   for (const auto& [id, pMember] : m_Members)
   {
      const auto f = pMember->AssembleF();
      for (LONG i = 0; i < Member::TotalDOF; i++) AddForce(i, pMember->GetCondensedDOF(i), f[i]);
   }

   // Solve
   if (0 < m_pImpl->m_NumDOF)
   {
      m_pImpl->m_K.Solve(F);
   }

   for (const auto& [id, pJoint] : m_Joints) pJoint->SetDeflection(F);
   for (const auto& [id, pMember] : m_Members) pMember->ComputeResults();

   // The imbalance from rounding is in proportion to the loads, so a fixed tolerance alone is too small for large loads
   constexpr Float64 RELATIVE_TOLERANCE = 1.0e-3;
   const Float64 forceTolerance = Max(m_pImpl->m_ForceEquilibriumTolerance, RELATIVE_TOLERANCE * Max(maxForce, maxMoment / m_pImpl->m_MaxMemberLength));
   const Float64 momentTolerance = Max(m_pImpl->m_MomentEquilibriumTolerance, RELATIVE_TOLERANCE * Max(maxMoment, maxForce * m_pImpl->m_MaxMemberLength));
   for (const auto& [id, pMember] : m_Members) pMember->CheckEquilibrium(forceTolerance, momentTolerance);
   for (const auto& [id, pJoint] : m_Joints) pJoint->ComputeReactions(forceTolerance, momentTolerance);

   // Store the results. They are complete before they are added to the model's.
   ModelImpl::LoadingResults results;
   for (const auto& [id, pJoint] : m_Joints)
   {
      results.Joints.emplace(id, ModelImpl::JointResult{ pJoint->GetReactions(), pJoint->GetDeflection() });
   }
   for (const auto& [id, pMember] : m_Members)
   {
      results.Members.emplace(id, ModelImpl::MemberResult{ pMember->GetForces(), pMember->GetDeflections() });
   }
   m_pImpl->m_Results.emplace(lc, std::move(results));
}

////////////////////////////////////////////////////////////////////////////////
/////////// Results query surface ///////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

void Model::ComputeJointDeflections(LoadCaseIDType lc, JointIDType jointId, Float64* pDx, Float64* pDy, Float64* pRz) const
{
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(FindJoint(jointId), jointId);
   EnsureAnalyzed(lc);

   const auto& d = m_pImpl->m_Results.at(lc).Joints.at(jointId).Deflection;
   *pDx = d[0];
   *pDy = d[1];
   *pRz = d[2];
}

void Model::ComputeMemberDeflections(LoadCaseIDType lc, MemberIDType memberId, Float64* pStartDx, Float64* pStartDy, Float64* pStartRz, Float64* pEndDx, Float64* pEndDy, Float64* pEndRz) const
{
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(FindMember(memberId), memberId);
   EnsureAnalyzed(lc);

   const auto& d = m_pImpl->m_Results.at(lc).Members.at(memberId).Deflection;
   *pStartDx = d[0];
   *pStartDy = d[1];
   *pStartRz = d[2];
   *pEndDx = d[3];
   *pEndDy = d[4];
   *pEndRz = d[5];
}

void Model::ComputeReactions(LoadCaseIDType lc, JointIDType jointId, Float64* pFx, Float64* pFy, Float64* pMz) const
{
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(FindJoint(jointId), jointId);
   EnsureAnalyzed(lc);

   const auto& r = m_pImpl->m_Results.at(lc).Joints.at(jointId).Reaction;
   *pFx = r[0];
   *pFy = r[1];
   *pMz = r[2];
}

void Model::ComputeMemberForces(LoadCaseIDType lc, MemberIDType memberId, LoadOrientation orientation, Float64* pStartFx, Float64* pStartFy, Float64* pStartMz, Float64* pEndFx, Float64* pEndFy, Float64* pEndMz) const
{
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(FindMember(memberId), memberId);
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
   EnsureAnalyzed(lc);

   const auto& f = m_pImpl->m_Results.at(lc).Members.at(memberId).Force;
   *pStartFx = f[0];
   *pStartFy = f[1];
   *pStartMz = f[2];
   *pEndFx = f[3];
   *pEndFy = f[4];
   *pEndMz = f[5];

   if (orientation != LoadOrientation::Member)
   {
      const Float64 angle = FindMember(memberId)->GetAngle();
      RotateToGlobal(angle, pStartFx, pStartFy);
      RotateToGlobal(angle, pEndFx, pEndFy);
   }
}

const Model::PoiResult& Model::GetPoiResult(LoadCaseIDType lc, const POI& poi) const
{
   const PoiIDType poiID = poi.GetID();
   const MemberIDType memberID = poi.GetMemberID();

   if (m_pImpl->m_LastPoiResult && m_pImpl->m_LastPoiResult->LoadingID == lc && m_pImpl->m_LastPoiResult->PoiID == poiID)
   {
      return m_pImpl->m_LastPoiResult->Result;
   }

   auto& loadingResults = m_pImpl->m_Results.at(lc);
   const auto found = loadingResults.POIs.find(poiID);
   if (found != loadingResults.POIs.end())
   {
      return found->second;
   }

   Member* pMember = FindMember(memberID);
   if (pMember == nullptr)
   {
      THROW_FEA2D(MissingMember, {{_T("member"), memberID}, {_T("POI"), poiID}});
   }

   const Float64 x = pMember->GetRealLocation(poi.GetLocation());
   if (x < 0.0)
   {
      THROW_FEA2D(OffMember, {{_T("member"), memberID}, {_T("length"), pMember->GetLength()}, {_T("location"), poi.GetLocation()}, {_T("POI"), poiID}});
   }

   // restore the member to its solution for this loading
   const auto& memberResult = loadingResults.Members.at(memberID);
   pMember->ClearLoads();
   FindLoading(lc)->ApplyLoads(pMember);
   pMember->SetResults(memberResult.Force, memberResult.Deflection);

   PoiResult result{ pMember->GetInternalForces(x, MemberFaceType::Left), pMember->GetInternalForces(x, MemberFaceType::Right), pMember->GetDeflection(x) };

   // reverse sign of forces to comply with sign conventions
   for (Float64& f : result.LeftForce) f = -f;
   for (Float64& f : result.RightForce) f = -f;

   if (lc < 0)
   {
      m_pImpl->m_LastPoiResult = ModelImpl::LastPoiResult{ lc, poiID, result };
      return m_pImpl->m_LastPoiResult->Result;
   }

   return loadingResults.POIs.emplace(poiID, result).first->second;
}

void Model::ComputePOIDeflections(LoadCaseIDType lc, PoiIDType poiId, LoadOrientation orientation, Float64* pDx, Float64* pDy, Float64* pRz) const
{
   const POI* pPOI = FindPOI(poiId);
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(pPOI, poiId);
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
   EnsureAnalyzed(lc);

   const auto& d = GetPoiResult(lc, *pPOI).Deflection;
   *pDx = d[0];
   *pDy = d[1];
   *pRz = d[2];

   if (orientation != LoadOrientation::Member)
   {
      RotateToGlobal(FindMember(pPOI->GetMemberID())->GetAngle(), pDx, pDy);
   }
}

void Model::ComputePOIForces(LoadCaseIDType lc, PoiIDType poiId, MemberFaceType face, LoadOrientation orientation, Float64* pFx, Float64* pFy, Float64* pMz) const
{
   const POI* pPOI = FindPOI(poiId);
   PRECONDITION_FOUND(FindLoading(lc), lc);
   PRECONDITION_FOUND(pPOI, poiId);
   PRECONDITIONX(Internals::IsValidOrientation(orientation), _T("orientation must be a LoadOrientation value"));
   EnsureAnalyzed(lc);

   const auto& result = GetPoiResult(lc, *pPOI);
   const auto& f = (face == MemberFaceType::Left) ? result.LeftForce : result.RightForce;
   *pFx = f[0];
   *pFy = f[1];
   *pMz = f[2];

   if (orientation != LoadOrientation::Member)
   {
      RotateToGlobal(FindMember(pPOI->GetMemberID())->GetAngle(), pFx, pFy);
   }
}
