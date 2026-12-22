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
#include <FEA2D\Member.h>
#include <FEA2D\Loading.h>
#include <FEA2D\POI.h>
#include <WBFLTypes.h>
#include <map>
#include <memory>
#include <vector>
#include <string>
#include <tchar.h>

// Native (non-COM) persistence interfaces - FEA2D has no ATL/COM dependency
// anywhere, including here; these headers are lightweight (no ATL/COM).
#include <System\IStructuredSave.h>
#include <System\IStructuredLoad.h>

namespace WBFL
{
   namespace FEA2D
   {
      /// The finite element model - owns every joint, member, loading, and
      /// POI, and exposes one natural signature per result-query type.
      ///
      /// There is no explicit "analyze now" step in this public API. Build
      /// the model, apply loads, and ask for results. The first query after
      /// the structure changes factors its stiffness matrix, and the first
      /// query for a loading after it or the structure changes analyzes that
      /// loading. Results are kept until something they depend on changes.
      ///
      /// IDs must be unique when something is created, and must exist when results are asked for. Those
      /// are preconditions: a violation throws WBFL::System::XProgrammingError. A model or loading that
      /// can't be analyzed throws XFEA2D.
      ///
      /// Index-based access iterates the underlying std::map in key (ID)
      /// order.
      class FEA2DCLASS Model
      {
      public:
         Model();
         ~Model();
         Model(const Model&) = delete;
         Model& operator=(const Model&) = delete;

         /// Makes the model like a new one: removes everything in it, and
         /// resets its name and equilibrium tolerances.
         void Clear() noexcept;

         // Joints
         /// The model must not have a joint with this ID (precondition)
         Joint& CreateJoint(JointIDType id, Float64 x = 0.0, Float64 y = 0.0);
         Joint* FindJoint(JointIDType id) const noexcept;
         Joint* GetJointByIndex(IndexType index) const; ///< The index must be less than the item count (precondition)
         bool RemoveJoint(JointIDType id);
         void ClearJoints() noexcept;
         IndexType GetJointCount() const noexcept;

         // Members
         /// The model must not have a member with this ID, the joints must be different, and EA and EI must be
         /// greater than 0 (preconditions). The joints can be created later.
         Member& CreateMember(MemberIDType id, JointIDType startJoint, JointIDType endJoint, Float64 EA, Float64 EI);
         Member* FindMember(MemberIDType id) const noexcept;
         Member* GetMemberByIndex(IndexType index) const; ///< The index must be less than the item count (precondition)
         bool RemoveMember(MemberIDType id);
         void ClearMembers() noexcept;
         IndexType GetMemberCount() const noexcept;

         /// Returns the IDs of every member whose start or end joint is
         /// jointId. Lives on Model, not Joint, because Model already owns
         /// the full member collection this query scans.
         std::vector<MemberIDType> GetAttachedMembers(JointIDType jointId) const;

         // Loadings
         /// The model must not have a loading with this ID (precondition)
         Loading& CreateLoading(LoadCaseIDType id);
         Loading* FindLoading(LoadCaseIDType id) const noexcept;
         Loading* GetLoadingByIndex(IndexType index) const; ///< The index must be less than the item count (precondition)
         bool RemoveLoading(LoadCaseIDType id);
         void ClearLoadings() noexcept;
         IndexType GetLoadingCount() const noexcept;

         // POIs
         /// The model must not have a POI with this ID, and the location must be a distance from the start of the
         /// member (0 or more) or a fraction of its length (-1 to 0) (preconditions). The member can be created later.
         POI& CreatePOI(PoiIDType id, MemberIDType memberID, Float64 location);
         POI* FindPOI(PoiIDType id) const noexcept;
         POI* GetPOIByIndex(IndexType index) const; ///< The index must be less than the item count (precondition)
         bool RemovePOI(PoiIDType id);
         void ClearPOIs() noexcept;
         IndexType GetPOICount() const noexcept;

         // Tolerances for checking that the solution is in equilibrium: the largest unbalanced force and moment
         // that are allowed (0.10 by default). An imbalance of up to 0.1% of the largest load is always allowed,
         // because rounding is in proportion to the loads.
         Float64 GetForceEquilibriumTolerance() const noexcept;
         void SetForceEquilibriumTolerance(Float64 tol) noexcept;
         Float64 GetMomentEquilibriumTolerance() const noexcept;
         void SetMomentEquilibriumTolerance(Float64 tol) noexcept;

         // An optional, purely descriptive name - persisted, but otherwise
         // unused by FEA2D itself.
         const std::_tstring& GetName() const noexcept;
         void SetName(const std::_tstring& name);

         /// Serializes the full model (name, tolerances, joints, members,
         /// POIs, loadings) into an already-open WBFL::System::IStructuredSave,
         /// in the on-disk format (version 3) of the former Fem2d COM library
         /// (unit/property names and version numbers unchanged, so existing
         /// saved files stay loadable). Throws XFEA2D
         /// (SaveFailed) if it can't be written.
         void Save(WBFL::System::IStructuredSave* psave) const;
         /// Replaces the model's entire contents by deserializing from an
         /// already-open WBFL::System::IStructuredLoad (implicitly Clear()s
         /// first). Reads version 1/2/3 files. If it can't be
         /// read, throws XFEA2D (LoadFailed, BadVersion or InvalidFormat) and leaves
         /// the model empty.
         void Load(WBFL::System::IStructuredLoad* pload);

         // Results. Each function analyzes the loading first, if necessary (see the class description).
         //
         // The loading, the joint, member or POI must be in the model, and orientation must be valid (preconditions).
         //
         // Throws XFEA2D if the loading can't be analyzed: something is wrong with the structure (InvalidModel) or with
         // the loading (MissingJoint, MissingMember, OffMember, DisplacedFreeJoint), or the structure is unstable
         // (UnstableStructure, or EquilibriumNotSatisfied if it's so nearly unstable that the solution isn't
         // accurate). For POIs, also if the POI isn't on a member (MissingMember, OffMember).
         void ComputeJointDeflections(LoadCaseIDType lc, JointIDType jointId, Float64* pDx, Float64* pDy, Float64* pRz) const;
         void ComputeMemberDeflections(LoadCaseIDType lc, MemberIDType memberId, Float64* pStartDx, Float64* pStartDy, Float64* pStartRz, Float64* pEndDx, Float64* pEndDy, Float64* pEndRz) const;
         void ComputeReactions(LoadCaseIDType lc, JointIDType jointId, Float64* pFx, Float64* pFy, Float64* pMz) const;
         /// orientation Member == results in member-local coordinates (the
         /// stored basis); orientation Global/GlobalProjected rotates into
         /// global coordinates.
         void ComputeMemberForces(LoadCaseIDType lc, MemberIDType memberId, LoadOrientation orientation, Float64* pStartFx, Float64* pStartFy, Float64* pStartMz, Float64* pEndFx, Float64* pEndFy, Float64* pEndMz) const;
         void ComputePOIDeflections(LoadCaseIDType lc, PoiIDType poiId, LoadOrientation orientation, Float64* pDx, Float64* pDy, Float64* pRz) const;
         void ComputePOIForces(LoadCaseIDType lc, PoiIDType poiId, MemberFaceType face, LoadOrientation orientation, Float64* pFx, Float64* pFy, Float64* pMz) const;

      private:
         friend class Joint;
         friend class Member;
         friend class Loading;
         friend class JointLoad;
         friend class PointLoad;
         friend class DistributedLoad;
         friend class MemberStrain;
         friend class JointDisplacement;
         friend class POI;

         std::map<JointIDType, std::unique_ptr<Joint>> m_Joints;
         std::map<MemberIDType, std::unique_ptr<Member>> m_Members;
         std::map<LoadCaseIDType, std::unique_ptr<Loading>> m_Loadings;
         std::map<PoiIDType, std::unique_ptr<POI>> m_POIs;

         // Change notifications, called by everything in the model when it changes. They remove
         // the results that depend on what changed.
         void OnStructuralChange() const noexcept;
         void OnLoadingChanged(LoadCaseIDType lc) const noexcept;
         void InvalidatePOI(PoiIDType id) const noexcept;

         // Makes sure that there are current results for a loading. This is const because it only fills in what
         // was already determined by the model: from outside, the model doesn't change.
         void EnsureAnalyzed(LoadCaseIDType lc) const;
         void CheckModel() const;
         void InitModel() const;
         void FactorStiffness() const;
         LONG ComputeBandWidth() const;
         void AnalyzeLoading(LoadCaseIDType lc) const;

         // Computes a POI's result, or gets it if it was computed before. The loading must be analyzed.
         struct PoiResult;
         const PoiResult& GetPoiResult(LoadCaseIDType lc, const POI& poi) const;

         class ModelImpl;
         std::unique_ptr<ModelImpl> m_pImpl;
      };
   };
};
