///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// TestChanges.cpp
//
// Results are kept until something they depend on changes. These tests change everything that can be changed after
// results were computed, and check that the results are the same as for a model that had the change from the start.
#include "pch.h"

#include <array>
#include <functional>

namespace FEA2DUnitTests
{

namespace
{
   // A two-span frame, with a loading that has every kind of load, a second loading, and POIs
   void MakeModel(Model& model)
   {
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, 10, 1);
      model.CreateJoint(3, 20, 0).Support();
      model.CreateJoint(4, 10, -8).Support();
      model.CreateMember(1, 1, 2, 1.0e4, 1.0e4);
      model.CreateMember(2, 2, 3, 1.0e4, 1.0e4);
      model.CreateMember(3, 4, 2, 1.0e4, 1.0e4);
      Loading& loading = model.CreateLoading(1);
      loading.CreateJointLoad(1, 2, 3, -5, 7);
      loading.CreateJointDisplacement(1, 3, 0.01, -0.02, 0.003);
      loading.CreatePointLoad(1, 1, 3, 4, -20, 6);
      loading.CreateDistributedLoad(1, 2, LoadDirection::Fy, 1, 6, -3, -4);
      loading.CreateMemberStrain(1, 1, 2, 5, 0.001, 0.002);
      model.CreateLoading(-2).CreateJointLoad(1, 2, 1, 1, 1); // loadings with negative IDs keep only their last POI result
      model.CreatePOI(1, 1, 4);
      model.CreatePOI(2, 2, -0.5);
   }

   using Results = std::array<Float64, 2 * (3 + 6 + 2 * 9)>;

   Results GetResults(const Model& model)
   {
      Results r{};
      Float64* p = r.data();
      for (LoadCaseIDType lc : { 1, -2 })
      {
         model.ComputeReactions(lc, 3, p, p + 1, p + 2);
         p += 3;
         model.ComputeMemberForces(lc, 1, LoadOrientation::Global, p, p + 1, p + 2, p + 3, p + 4, p + 5);
         p += 6;
         for (PoiIDType poi : { 1, 2 })
         {
            model.ComputePOIForces(lc, poi, MemberFaceType::Left, LoadOrientation::Member, p, p + 1, p + 2);
            model.ComputePOIForces(lc, poi, MemberFaceType::Right, LoadOrientation::Global, p + 3, p + 4, p + 5);
            model.ComputePOIDeflections(lc, poi, LoadOrientation::Global, p + 6, p + 7, p + 8);
            p += 9;
         }
      }
      return r;
   }

   // change returns true if it changed something
   void CheckChange(const char* name, const std::function<bool(Model&)>& change)
   {
      const std::wstring message(name, name + strlen(name));

      Model model;
      MakeModel(model);
      const Results before = GetResults(model);
      Assert::IsTrue(before == GetResults(model), message.c_str()); // the results that were kept

      Assert::IsTrue(change(model), message.c_str());
      const Results after = GetResults(model);
      Assert::IsTrue(before != after, message.c_str());

      Model expected;
      MakeModel(expected);
      change(expected);
      Assert::IsTrue(GetResults(expected) == after, message.c_str());

      // the same value isn't a change
      Assert::IsFalse(change(model), message.c_str());
      Assert::IsTrue(after == GetResults(model), message.c_str());
   }
}

#define CHECK_CHANGE(expr) CheckChange(#expr, [](Model& m) { return expr; })

TEST_CLASS(TestChanges)
{
public:
   TEST_METHOD(Structure)
   {
      CHECK_CHANGE(m.FindJoint(2)->SetX(11));
      CHECK_CHANGE(m.FindJoint(2)->SetY(2));
      CHECK_CHANGE(m.FindJoint(1)->ReleaseDof(JointReleaseType::Mz));
      CHECK_CHANGE(m.FindJoint(4)->Free());
      CHECK_CHANGE(m.FindJoint(2)->Support());
      CHECK_CHANGE(m.FindMember(1)->SetEA(2.0e4));
      CHECK_CHANGE(m.FindMember(1)->SetEI(2.0e4));
      CHECK_CHANGE(m.FindMember(2)->SetStartJoint(4));
      CHECK_CHANGE(m.FindMember(3)->SetEndJoint(1));
      CHECK_CHANGE(m.RemoveMember(3));
   }

   TEST_METHOD(MemberReleases)
   {
      // ReleaseEnd always returns true
      const auto Release = [](Model& m, MemberReleaseType release)
      {
         const bool bReleased = m.FindMember(1)->IsReleased(MemberEndType::End, release);
         return m.FindMember(1)->ReleaseEnd(MemberEndType::End, release) && !bReleased;
      };
      CheckChange("Mz", [&](Model& m) { return Release(m, MemberReleaseType::Mz); });
      CheckChange("Fx", [&](Model& m) { return Release(m, MemberReleaseType::Fx); });

      Model model;
      MakeModel(model);
      const auto before = GetResults(model);
      Member& member = *model.FindMember(1);
      for (auto end : { MemberEndType::Start, MemberEndType::End })
      {
         Assert::IsTrue(member.IsReleased(end, MemberReleaseType::None));
         member.ReleaseEnd(end, MemberReleaseType::Mz);
         Assert::IsFalse(member.IsReleased(end, MemberReleaseType::None));
         Assert::IsTrue(before != GetResults(model));
         member.ReleaseEnd(end, MemberReleaseType::None);
         Assert::IsTrue(before == GetResults(model));
      }
   }

   TEST_METHOD(JointLoads)
   {
      CHECK_CHANGE(m.FindLoading(1)->FindJointLoad(1)->SetFx(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointLoad(1)->SetFy(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointLoad(1)->SetMz(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointLoad(1)->SetJointID(3));
      CHECK_CHANGE(m.FindLoading(1)->RemoveJointLoad(1));
      CHECK_CHANGE(m.FindLoading(-2)->FindJointLoad(1)->SetFx(5));
   }

   TEST_METHOD(JointDisplacements)
   {
      CHECK_CHANGE(m.FindLoading(1)->FindJointDisplacement(1)->SetDx(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointDisplacement(1)->SetDy(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointDisplacement(1)->SetRz(1));
      CHECK_CHANGE(m.FindLoading(1)->FindJointDisplacement(1)->SetJointID(4));
      CHECK_CHANGE(m.FindLoading(1)->RemoveJointDisplacement(1));
   }

   TEST_METHOD(PointLoads)
   {
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetFx(1));
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetFy(1));
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetMz(1));
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetLocation(5));
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetOrientation(LoadOrientation::Global));
      CHECK_CHANGE(m.FindLoading(1)->FindPointLoad(1)->SetMemberID(3));
      CHECK_CHANGE(m.FindLoading(1)->RemovePointLoad(1));
   }

   TEST_METHOD(DistributedLoads)
   {
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetWStart(1));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetWEnd(1));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetStartLocation(2));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetEndLocation(-1));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetDirection(LoadDirection::Fx));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetOrientation(LoadOrientation::Global));
      CHECK_CHANGE(m.FindLoading(1)->FindDistributedLoad(1)->SetMemberID(3));
      CHECK_CHANGE(m.FindLoading(1)->RemoveDistributedLoad(1));
   }

   TEST_METHOD(MemberStrains)
   {
      CHECK_CHANGE(m.FindLoading(1)->FindMemberStrain(1)->SetAxialStrain(0.01));
      CHECK_CHANGE(m.FindLoading(1)->FindMemberStrain(1)->SetCurvatureStrain(0.01));
      CHECK_CHANGE(m.FindLoading(1)->FindMemberStrain(1)->SetStartLocation(1));
      CHECK_CHANGE(m.FindLoading(1)->FindMemberStrain(1)->SetEndLocation(6));
      CHECK_CHANGE(m.FindLoading(1)->FindMemberStrain(1)->SetMemberID(3));
      CHECK_CHANGE(m.FindLoading(1)->RemoveMemberStrain(1));
   }

   TEST_METHOD(POIs)
   {
      CHECK_CHANGE(m.FindPOI(1)->SetLocation(6));
      CHECK_CHANGE(m.FindPOI(1)->SetMemberID(3));
   }

   // An item that's removed and created again, with the same ID, must not get the results of the first one
   TEST_METHOD(SameIDAgain)
   {
      Model model, expected;
      MakeModel(model);
      MakeModel(expected);
      GetResults(model);

      model.RemovePOI(1);
      Assert::IsFalse(model.RemovePOI(1));
      model.CreatePOI(1, 3, 2);
      expected.FindPOI(1)->SetMemberID(3);
      expected.FindPOI(1)->SetLocation(2);
      Assert::IsTrue(GetResults(expected) == GetResults(model));

      model.ClearPOIs();
      Assert::AreEqual((IndexType)0, model.GetPOICount());
      model.CreatePOI(1, 1, 7);
      model.CreatePOI(2, 1, 8);
      expected.FindPOI(1)->SetMemberID(1);
      expected.FindPOI(1)->SetLocation(7);
      expected.FindPOI(2)->SetMemberID(1);
      expected.FindPOI(2)->SetLocation(8);
      Assert::IsTrue(GetResults(expected) == GetResults(model));

      model.RemoveLoading(1);
      Assert::IsFalse(model.RemoveLoading(1));
      model.CreateLoading(1).CreateJointLoad(1, 2, 0, 9, 0);
      Loading& loading = *expected.FindLoading(1);
      loading.ClearJointDisplacements();
      loading.ClearPointLoads();
      loading.ClearDistributedLoads();
      loading.ClearMemberStrains();
      loading.FindJointLoad(1)->SetForce(0, 9, 0);
      Assert::IsTrue(GetResults(expected) == GetResults(model));

      model.ClearLoadings();
      model.ClearLoadings(); // nothing to do
      Assert::AreEqual((IndexType)0, model.GetLoadingCount());
      model.CreateLoading(1).CreatePointLoad(1, 1, 2, 0, -3, 0);
      model.CreateLoading(-2).CreateJointLoad(1, 2, 4, 0, 0);
      loading.ClearJointLoads();
      loading.CreatePointLoad(1, 1, 2, 0, -3, 0);
      expected.FindLoading(-2)->FindJointLoad(1)->SetForce(4, 0, 0);
      Assert::IsTrue(GetResults(expected) == GetResults(model));
   }

   TEST_METHOD(ClearTheStructure)
   {
      Model model;
      MakeModel(model);
      GetResults(model);

      for (int i = 0; i < 2; i++) // there's nothing to do the second time
      {
         model.ClearMembers();
         Assert::AreEqual((IndexType)0, model.GetMemberCount());
         Assert::AreEqual((IndexType)4, model.GetJointCount());
      }
      Float64 x, y, z;
      ASSERT_THROWS(model.ComputeReactions(1, 1, &x, &y, &z), XFEA2D::Reason::InvalidModel);

      for (int i = 0; i < 2; i++)
      {
         model.ClearJoints();
         Assert::AreEqual((IndexType)0, model.GetJointCount());
      }
      ASSERT_PRECONDITION(model.ComputeReactions(1, 1, &x, &y, &z), XProgrammingError::Reason::NotFound);
   }

   TEST_METHOD(ItemsByIndex)
   {
      Model model;
      MakeModel(model);
      const auto IndexError = XProgrammingError::Reason::IndexOutOfRange;
      Assert::AreEqual((JointIDType)2, model.GetJointByIndex(1)->GetID());
      Assert::AreEqual((MemberIDType)3, model.GetMemberByIndex(2)->GetID());
      Assert::AreEqual((LoadCaseIDType)1, model.GetLoadingByIndex(1)->GetID()); // in order of ID
      Assert::AreEqual((PoiIDType)2, model.GetPOIByIndex(1)->GetID());
      ASSERT_PRECONDITION(model.GetJointByIndex(4), IndexError);
      ASSERT_PRECONDITION(model.GetMemberByIndex(3), IndexError);
      ASSERT_PRECONDITION(model.GetLoadingByIndex(2), IndexError);
      ASSERT_PRECONDITION(model.GetPOIByIndex(2), IndexError);

      const Loading& loading = *model.FindLoading(1);
      Assert::AreEqual((LoadCaseIDType)1, loading.GetJointLoadByIndex(0)->GetLoadingID());
      Assert::AreEqual((LoadCaseIDType)1, loading.GetJointDisplacementByIndex(0)->GetLoadingID());
      Assert::AreEqual((LoadCaseIDType)1, loading.GetPointLoadByIndex(0)->GetLoadingID());
      Assert::AreEqual((LoadCaseIDType)1, loading.GetDistributedLoadByIndex(0)->GetLoadingID());
      Assert::AreEqual((LoadCaseIDType)1, loading.GetMemberStrainByIndex(0)->GetLoadingID());
      ASSERT_PRECONDITION(loading.GetJointLoadByIndex(1), IndexError);
      ASSERT_PRECONDITION(loading.GetJointDisplacementByIndex(1), IndexError);
      ASSERT_PRECONDITION(loading.GetPointLoadByIndex(1), IndexError);
      ASSERT_PRECONDITION(loading.GetDistributedLoadByIndex(1), IndexError);
      ASSERT_PRECONDITION(loading.GetMemberStrainByIndex(1), IndexError);

      Assert::IsTrue(*model.FindMember(1) == *model.GetMemberByIndex(0));
      Assert::IsFalse(*model.FindMember(1) == *model.FindMember(2));
   }

   TEST_METHOD(JointReleases)
   {
      Model model;
      Joint& joint = model.CreateJoint(1);
      Assert::IsFalse(joint.IsSupport());
      Assert::IsTrue(joint.IsDofReleased(JointReleaseType::All));
      Assert::IsTrue(joint.IsDofSupported(JointReleaseType::None));
      Assert::IsFalse(joint.IsDofReleased(JointReleaseType::None));
      Assert::IsFalse(joint.Free());

      joint.Support();
      Assert::IsTrue(joint.IsSupport());
      Assert::IsTrue(joint.IsDofReleased(JointReleaseType::None));
      Assert::IsTrue(joint.IsDofSupported(JointReleaseType::All));

      joint.ReleaseDof(JointReleaseType::Fx);
      Assert::IsTrue(joint.IsDofReleased(JointReleaseType::Fx));
      Assert::IsTrue(joint.IsDofSupported(JointReleaseType::Fy));
      Assert::IsFalse(joint.IsDofSupported(JointReleaseType::All));
      Assert::IsFalse(joint.ReleaseDof(JointReleaseType::Fx));
   }
};
} // namespace FEA2DUnitTests
