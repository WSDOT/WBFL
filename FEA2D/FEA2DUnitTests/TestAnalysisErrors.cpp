///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// TestAnalysisErrors.cpp
//
// Structures and loadings that can't be analyzed: what they throw, and that they don't affect anything else.
#include "pch.h"

#include <System\ValidationReport.h>
#include <limits>

namespace FEA2DUnitTests
{

namespace
{
   constexpr Float64 NaN = std::numeric_limits<Float64>::quiet_NaN();

   // A cantilever from joint 1 to joint 2, with loading 1
   void MakeCantilever(Model& model)
   {
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, 10, 0);
      model.CreateMember(1, 1, 2, 1.0e6, 1.0e4);
      model.CreateLoading(1);
   }

   void Analyze(const Model& model, LoadCaseIDType lc = 1)
   {
      Float64 x, y, z;
      model.ComputeJointDeflections(lc, 1, &x, &y, &z);
   }

   XFEA2D ExpectFailure(const Model& model, XFEA2D::Reason reason, LoadCaseIDType lc = 1)
   {
      const auto e = ExpectThrow<XFEA2D>([&] { Analyze(model, lc); });
      Assert::AreEqual((int)reason, (int)e.GetReasonCode());
      return e;
   }

   // The value of a context field as text
   std::_tstring GetContext(const XFEA2D& e, LPCTSTR name)
   {
      for (const auto& field : e.GetContext())
      {
         if (field.Name == name) return field.Value;
      }
      Assert::Fail(L"no such context field");
   }

   WBFL::System::ValidationReport GetReport(const XFEA2D& e)
   {
      Assert::IsTrue(e.GetCause() != nullptr);
      return ExpectThrow<WBFL::System::XValidation>([&] { std::rethrow_exception(e.GetCause()); }).GetReport();
   }
}

TEST_CLASS(TestAnalysisErrors)
{
public:
   TEST_METHOD(InvalidModel)
   {
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateLoading(1);
      auto report = GetReport(ExpectFailure(model, XFEA2D::Reason::InvalidModel));
      Assert::AreEqual((size_t)2, report.GetEntries().size());
      Assert::IsTrue(report.Contains(_T("FEA2D.TooFewJoints")));
      Assert::IsTrue(report.Contains(_T("FEA2D.NoMembers")));

      // everything that's wrong with the members is reported
      model.CreateJoint(2, 10, 0);
      model.CreateJoint(3, 10, 0); // same place as 2
      model.CreateMember(1, 1, 2, 100, 100);
      model.CreateMember(2, 2, 3, 100, 100);
      model.CreateMember(3, 88, 99, 100, 100);
      Member& member4 = model.CreateMember(4, 1, 2, 100, 100);
      member4.SetStartJoint(2); // now both ends are at joint 2
      report = GetReport(ExpectFailure(model, XFEA2D::Reason::InvalidModel));
      Assert::AreEqual((size_t)4, report.GetEntries().size());
      Assert::AreEqual((size_t)2, report.FindEntries(_T("FEA2D.ZeroLengthMember")).size());
      Assert::AreEqual((size_t)2, report.FindEntries(_T("FEA2D.MissingJoint")).size());

      // it can be fixed
      model.FindJoint(3)->SetY(5);
      model.RemoveMember(3);
      model.RemoveMember(4);
      Analyze(model);
   }

   TEST_METHOD(UnstableTruss_AtAnyAngle)
   {
      // A four-bar panel without a diagonal. In exact arithmetic the last pivot is zero, but the rounding error
      // depends on the angle, and it can have either sign.
      for (int i = 0; i < 720; i++)
      {
         const Float64 a = i * 0.0087 + 0.003, w = 3.1, h = 1.7;
         const Float64 X[] = { 0, w, w, 0 }, Y[] = { 0, 0, h, h };
         Model model;
         for (int j = 0; j < 4; j++)
         {
            Joint& joint = model.CreateJoint(j + 1, X[j] * cos(a) - Y[j] * sin(a), X[j] * sin(a) + Y[j] * cos(a));
            joint.Support(); // the members don't hold the rotation of any joint
            if (1 < j)
            {
               joint.ReleaseDof(JointReleaseType::Fx);
               joint.ReleaseDof(JointReleaseType::Fy);
            }
         }
         const int ends[][2] = { { 2, 3 }, { 3, 4 }, { 4, 1 }, { 2, 4 } };
         const auto AddBar = [&](int j)
         {
            Member& bar = model.CreateMember(j + 1, ends[j][0], ends[j][1], 29000 * (j + 1.), 1.0e29);
            bar.ReleaseEnd(MemberEndType::Start, MemberReleaseType::Mz);
            bar.ReleaseEnd(MemberEndType::End, MemberReleaseType::Mz);
         };
         for (int j = 0; j < 3; j++) AddBar(j);
         model.CreateLoading(1).CreateJointLoad(1, 3, 100, 37, 0);

         const auto e = ExpectFailure(model, XFEA2D::Reason::UnstableStructure);
         Assert::IsTrue(GetContext(e, _T("joint")) == _T("4"));

         // with a diagonal, it's stable
         AddBar(3);
         Analyze(model);
      }
   }

   TEST_METHOD(UnstableStructure_NamesTheJointAndDirection)
   {
      Model model;
      MakeCantilever(model);
      model.CreateJoint(3, 5, 5); // not connected to anything
      auto e = ExpectFailure(model, XFEA2D::Reason::UnstableStructure);
      Assert::IsTrue(GetContext(e, _T("joint")) == _T("3"));
      Assert::IsTrue(GetContext(e, _T("direction")) == _T("X"));

      model.RemoveJoint(3);
      model.FindMember(1)->ReleaseEnd(MemberEndType::End, MemberReleaseType::Mz);
      e = ExpectFailure(model, XFEA2D::Reason::UnstableStructure);
      Assert::IsTrue(GetContext(e, _T("joint")) == _T("2"));
      Assert::IsTrue(GetContext(e, _T("direction")) == _T("rotation"));
   }

   TEST_METHOD(StiffnessThatVariesALot_IsNotUnstable)
   {
      // A simple beam with members from 0.005 to 10 long. The deflection at midspan is PL^3/48EI.
      const Float64 x[] = { 0, 0.005, 3, 3.01, 10, 19.995, 20, 29.99, 30, 39.99, 40 };
      constexpr Float64 EI = 1.0e10, L = 40;
      Model model;
      JointIDType n = 0;
      for (Float64 X : x) { model.CreateJoint(n++, X, 0); }
      for (JointIDType i = 1; i < n; i++) model.CreateMember(i, i - 1, i, 1.0e10, EI);
      model.FindJoint(0)->Support();
      model.FindJoint(0)->ReleaseDof(JointReleaseType::Mz);
      model.FindJoint(n - 1)->Support();
      model.FindJoint(n - 1)->ReleaseDof(JointReleaseType::Mz);
      model.CreateLoading(1).CreateJointLoad(1, 6, 0, -1.0e6, 0);

      Float64 dx, dy, rz;
      model.ComputeJointDeflections(1, 6, &dx, &dy, &rz);
      const Float64 expected = -1.0e6 * L * L * L / (48 * EI);
      Assert::AreEqual(expected, dy, 1.0e-4 * fabs(expected));

      Float64 fx, fy, mz;
      model.ComputeReactions(1, 0, &fx, &fy, &mz);
      Assert::AreEqual(0.5e6, fy, 50.0);
      Assert::AreEqual(0.0, mz); // no reaction where there's no support
   }

   TEST_METHOD(BothEndsReleasedAxially)
   {
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, 10, 0).Support();
      Member& member = model.CreateMember(7, 1, 2, 1.0e6, 1.0e4);
      member.ReleaseEnd(MemberEndType::Start, MemberReleaseType::Fx);
      member.ReleaseEnd(MemberEndType::End, MemberReleaseType::Fx);
      PointLoad& load = model.CreateLoading(1).CreatePointLoad(1, 7, 4, 0, -100, 0);
      Analyze(model); // nothing pushes the member along

      load.SetFx(50);
      const auto e = ExpectFailure(model, XFEA2D::Reason::UnstableStructure);
      Assert::IsTrue(GetContext(e, _T("member")) == _T("7"));
      Assert::IsTrue(GetContext(e, _T("direction")) == _T("axial"));
   }

   TEST_METHOD(EquilibriumNotSatisfied)
   {
      // a load that isn't a number can't be in equilibrium with anything
      Model model;
      MakeCantilever(model);
      Loading& loading = *model.FindLoading(1);
      loading.CreateJointLoad(1, 2, 0, NaN, 0);
      auto e = ExpectFailure(model, XFEA2D::Reason::EquilibriumNotSatisfied);
      Assert::IsTrue(GetContext(e, _T("member")) == _T("1"));

      loading.ClearJointLoads();
      loading.CreatePointLoad(1, 1, 5, 0, NaN, 0);
      e = ExpectFailure(model, XFEA2D::Reason::EquilibriumNotSatisfied);
      Assert::IsTrue(GetContext(e, _T("member")) == _T("1"));

      loading.ClearPointLoads();
      Analyze(model);
   }

   TEST_METHOD(VeryShortMember)
   {
      // Doubles don't have enough digits for a member that's extremely short compared with the others. As it gets
      // shorter, the answer is still good, then not in equilibrium, and then the stiffness matrix looks singular.
      const auto Deflection = [](Float64 length)
      {
         const Float64 x[] = { 0, 17, 17 + length, 40 };
         Model model;
         for (int i = 0; i < 4; i++) model.CreateJoint(i, x[i], 0);
         for (int i = 1; i < 4; i++) model.CreateMember(i, i - 1, i, 1.0e10, 1.0e10);
         for (int i : { 0, 3 })
         {
            model.FindJoint(i)->Support();
            model.FindJoint(i)->ReleaseDof(JointReleaseType::Mz);
         }
         model.CreateLoading(1).CreateJointLoad(1, 1, 0, -1.0e6, 0);
         Float64 dx, dy, rz;
         model.ComputeJointDeflections(1, 1, &dx, &dy, &rz);
         return dy;
      };

      const Float64 expected = -1.0e6 * 17 * 17 * 23 * 23 / (3 * 1.0e10 * 40); // Pa^2b^2/(3EIL)
      Assert::AreEqual(expected, Deflection(0.01), 1.0e-4 * fabs(expected));
      const auto e = ExpectThrow<XFEA2D>([&] { Deflection(0.0005); });
      Assert::IsTrue(e.GetReasonCode() == XFEA2D::Reason::EquilibriumNotSatisfied);
      Assert::IsTrue(GetContext(e, _T("joint")) == _T("1"));
      ASSERT_THROWS(Deflection(0.00001), XFEA2D::Reason::UnstableStructure);
   }

   TEST_METHOD(LoadsOnMissingJointsAndMembers)
   {
      Model model;
      MakeCantilever(model);
      Loading& loading = *model.FindLoading(1);

      loading.CreateJointLoad(1, 99, 0, 1, 0);
      auto e = ExpectFailure(model, XFEA2D::Reason::MissingJoint);
      Assert::IsTrue(GetContext(e, _T("joint")) == _T("99"));
      Assert::IsTrue(GetContext(e, _T("joint load")) == _T("1"));
      loading.ClearJointLoads();

      loading.CreateJointDisplacement(2, 99, 0, 1, 0);
      e = ExpectFailure(model, XFEA2D::Reason::MissingJoint);
      Assert::IsTrue(GetContext(e, _T("joint displacement")) == _T("2"));
      loading.ClearJointDisplacements();

      loading.CreatePointLoad(3, 99, 0, 0, 1, 0);
      e = ExpectFailure(model, XFEA2D::Reason::MissingMember);
      Assert::IsTrue(GetContext(e, _T("member")) == _T("99"));
      Assert::IsTrue(GetContext(e, _T("point load")) == _T("3"));
      loading.ClearPointLoads();

      loading.CreateDistributedLoad(4, 99, LoadDirection::Fy, 0, 1, 1, 1);
      e = ExpectFailure(model, XFEA2D::Reason::MissingMember);
      Assert::IsTrue(GetContext(e, _T("distributed load")) == _T("4"));
      loading.ClearDistributedLoads();

      loading.CreateMemberStrain(5, 99, 0, 1, 1, 1);
      e = ExpectFailure(model, XFEA2D::Reason::MissingMember);
      Assert::IsTrue(GetContext(e, _T("member strain")) == _T("5"));
      loading.ClearMemberStrains();

      Analyze(model);
   }

   TEST_METHOD(LoadsOffTheMember)
   {
      Model model;
      MakeCantilever(model);
      Loading& loading = *model.FindLoading(1);

      loading.CreatePointLoad(1, 1, 10.001, 0, 1, 0);
      auto e = ExpectFailure(model, XFEA2D::Reason::OffMember);
      Assert::IsTrue(GetContext(e, _T("point load")) == _T("1"));
      loading.ClearPointLoads();

      DistributedLoad& distributed = loading.CreateDistributedLoad(2, 1, LoadDirection::Fy, 0, 10.001, 1, 1);
      e = ExpectFailure(model, XFEA2D::Reason::OffMember);
      Assert::IsTrue(GetContext(e, _T("distributed load")) == _T("2"));
      distributed.SetEndLocation(-1);
      Analyze(model);
      distributed.SetStartLocation(11);
      ExpectFailure(model, XFEA2D::Reason::OffMember);
      loading.ClearDistributedLoads();

      MemberStrain& strain = loading.CreateMemberStrain(3, 1, 0, 10.001, 1, 1);
      e = ExpectFailure(model, XFEA2D::Reason::OffMember);
      Assert::IsTrue(GetContext(e, _T("member strain")) == _T("3"));
      strain.SetEndLocation(-1);
      Analyze(model);
      strain.SetStartLocation(11);
      ExpectFailure(model, XFEA2D::Reason::OffMember);
   }

   TEST_METHOD(PoiNotOnAMember)
   {
      Model model;
      MakeCantilever(model);
      POI& poi = model.CreatePOI(6, 99, 0);
      Float64 x, y, z;
      ASSERT_THROWS(model.ComputePOIForces(1, 6, MemberFaceType::Left, LoadOrientation::Member, &x, &y, &z), XFEA2D::Reason::MissingMember);
      poi.SetMemberID(1);
      poi.SetLocation(10.001);
      ASSERT_THROWS(model.ComputePOIDeflections(1, 6, LoadOrientation::Global, &x, &y, &z), XFEA2D::Reason::OffMember);
      poi.SetLocation(10);
      model.ComputePOIDeflections(1, 6, LoadOrientation::Global, &x, &y, &z);
   }

   TEST_METHOD(DisplacedFreeJoint)
   {
      Model model;
      MakeCantilever(model);
      model.FindLoading(1)->CreateJointDisplacement(4, 2, 0, 0, 0.1);
      const auto e = ExpectFailure(model, XFEA2D::Reason::DisplacedFreeJoint);
      Assert::IsTrue(GetContext(e, _T("joint")) == _T("2"));
      Assert::IsTrue(GetContext(e, _T("direction")) == _T("rotation"));
      Assert::IsTrue(GetContext(e, _T("joint displacement")) == _T("4"));
   }

   TEST_METHOD(BadLoading_DoesNotAffectOthers)
   {
      Model model;
      MakeCantilever(model);
      model.FindLoading(1)->CreateJointLoad(1, 99, 0, 1, 0);
      model.CreateLoading(2).CreateJointLoad(1, 2, 0, -10, 0);

      Float64 fx, fy, mz;
      for (int i = 0; i < 2; i++)
      {
         model.ComputeReactions(2, 1, &fx, &fy, &mz);
         Assert::AreEqual(10.0, fy, 1.0e-9);
         ExpectFailure(model, XFEA2D::Reason::MissingJoint);
      }

      // and it can be fixed
      model.FindLoading(1)->FindJointLoad(1)->SetJointID(2);
      model.ComputeReactions(1, 1, &fx, &fy, &mz);
      Assert::AreEqual(-1.0, fy, 1.0e-9);
   }

   TEST_METHOD(Preconditions)
   {
      Model model;
      MakeCantilever(model);
      Loading& loading = *model.FindLoading(1);
      const auto badOrientation = static_cast<LoadOrientation>(7);
      const auto badDirection = static_cast<LoadDirection>(7);
      const auto General = XProgrammingError::Reason::General;

      ASSERT_PRECONDITION(model.CreateMember(2, 1, 2, 0, 100), General);
      ASSERT_PRECONDITION(model.CreateMember(2, 1, 2, 100, 0), General);
      ASSERT_PRECONDITION(model.CreateMember(2, 1, 2, NaN, 100), General);
      ASSERT_PRECONDITION(model.CreateMember(2, 1, 2, 100, NaN), General);

      for (Float64 bad : { -1.5, NaN, std::numeric_limits<Float64>::infinity() })
      {
         ASSERT_PRECONDITION(model.CreatePOI(1, 1, bad), General);
         ASSERT_PRECONDITION(loading.CreatePointLoad(1, 1, bad, 0, 0, 0), General);
         ASSERT_PRECONDITION(loading.CreateDistributedLoad(1, 1, LoadDirection::Fy, bad, 1, 0, 0), General);
         ASSERT_PRECONDITION(loading.CreateDistributedLoad(1, 1, LoadDirection::Fy, 1, bad, 0, 0), General);
         ASSERT_PRECONDITION(loading.CreateMemberStrain(1, 1, bad, 1, 0, 0), General);
         ASSERT_PRECONDITION(loading.CreateMemberStrain(1, 1, 1, bad, 0, 0), General);
      }
      ASSERT_PRECONDITION(loading.CreatePointLoad(1, 1, 0, 0, 0, 0, badOrientation), General);
      ASSERT_PRECONDITION(loading.CreateDistributedLoad(1, 1, LoadDirection::Fy, 0, 1, 0, 0, badOrientation), General);
      ASSERT_PRECONDITION(loading.CreateDistributedLoad(1, 1, badDirection, 0, 1, 0, 0), General);
      Assert::AreEqual((IndexType)0, model.GetPOICount() + loading.GetPointLoadCount() + loading.GetDistributedLoadCount() + loading.GetMemberStrainCount());

      PointLoad& point = loading.CreatePointLoad(1, 1, 0, 0, 0, 0);
      ASSERT_PRECONDITION(point.SetLocation(-2), General);
      ASSERT_PRECONDITION(point.SetOrientation(badOrientation), General);
      DistributedLoad& distributed = loading.CreateDistributedLoad(1, 1, LoadDirection::Fy, 0, 1, 0, 0);
      ASSERT_PRECONDITION(distributed.SetOrientation(badOrientation), General);
      ASSERT_PRECONDITION(distributed.SetDirection(badDirection), General);
      MemberStrain& strain = loading.CreateMemberStrain(1, 1, 0, 1, 0, 0);
      ASSERT_PRECONDITION(strain.SetStartLocation(-2), General);
      ASSERT_PRECONDITION(strain.SetEndLocation(-2), General);

      model.CreatePOI(1, 1, 0);
      Float64 x, y, z, x2, y2, z2;
      ASSERT_PRECONDITION(model.ComputeMemberForces(1, 1, badOrientation, &x, &y, &z, &x2, &y2, &z2), General);
      ASSERT_PRECONDITION(model.ComputePOIForces(1, 1, MemberFaceType::Left, badOrientation, &x, &y, &z), General);
      ASSERT_PRECONDITION(model.ComputePOIDeflections(1, 1, badOrientation, &x, &y, &z), General);
      ASSERT_PRECONDITION(Member::GetRealLocation(0.0, 1.0), General);
   }

   TEST_METHOD(RealLocation)
   {
      Model model;
      MakeCantilever(model);
      const Member& member = *model.FindMember(1);
      Assert::AreEqual(0.0, member.GetRealLocation(0.0));
      Assert::AreEqual(4.0, member.GetRealLocation(4.0));
      Assert::AreEqual(4.0, member.GetRealLocation(-0.4));
      Assert::AreEqual(10.0, member.GetRealLocation(-1.0));
      Assert::AreEqual(10.0, member.GetRealLocation(10.0));
      Assert::AreEqual(10.0, member.GetRealLocation(10.00001)); // rounding: at the end
      Assert::AreEqual(-1.0, member.GetRealLocation(10.001));   // not on the member
      Assert::AreEqual(-1.0, member.GetRealLocation(-1.1));

      // the member's length is current after a joint moves
      model.FindJoint(2)->SetX(20);
      Assert::AreEqual(10.0, member.GetRealLocation(-0.5));
   }

   TEST_METHOD(ReasonText)
   {
      // every reason has its own text
      std::vector<std::_tstring> texts;
      for (int i = 0; i <= (int)XFEA2D::Reason::InvalidFormat; i++)
      {
         const auto text = XFEA2D((XFEA2D::Reason)i, _T(""), 0).GetReasonText();
         Assert::IsFalse(text.empty());
         for (const auto& other : texts) Assert::IsTrue(text != other);
         texts.push_back(text);
      }
      Assert::IsFalse(XFEA2D((XFEA2D::Reason)1000, _T(""), 0).GetReasonText().empty());
   }
};
} // namespace FEA2DUnitTests
