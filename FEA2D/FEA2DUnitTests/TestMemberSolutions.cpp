///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// TestMemberSolutions.cpp
//
// Checks the results for a loaded member against the same beam split into two members at the point where the
// results are wanted. The split beam's results there are a joint's deflections and member end forces, so they don't
// depend on the equations for the deflections and forces along a member. Every kind of load is checked with every
// combination of end releases.
#include "pch.h"

#include <string>

namespace FEA2DUnitTests
{

namespace
{
   constexpr Float64 EA = 1.0e6;
   constexpr Float64 EI = 1.0e4;
   constexpr Float64 L = 10.0;

   struct Results3
   {
      Float64 v[3] = { 0, 0, 0 };
   };

   void ExpectNear(const Results3& expected, const Results3& actual, const Float64(&scale)[3], const std::wstring& what)
   {
      for (int i = 0; i < 3; i++)
      {
         const std::wstring message = what + L", component " + std::to_wstring(i) + L": expected " + std::to_wstring(expected.v[i]) + L", got " + std::to_wstring(actual.v[i]);
         Assert::IsTrue(fabs(expected.v[i] - actual.v[i]) <= 1.0e-8 * scale[i], message.c_str());
      }
   }

   enum class Kind { PointFx, PointFy, PointMz, TrapezoidFx, TrapezoidFy, TrapezoidGlobal, TrapezoidProjected, Antisymmetric, ReversedTrapezoid, AxialStrain, CurvatureStrain, Count };

   // Applies the part of a load that's between start and end, which are measured from the start of the beam, to a member
   void ApplyLoad(Loading& loading, Kind kind, MemberIDType memberID, Float64 start, Float64 end)
   {
      if (kind == Kind::PointFx || kind == Kind::PointFy || kind == Kind::PointMz)
      {
         constexpr Float64 x = 3.0;
         if (start < x && x < end)
         {
            loading.CreatePointLoad(memberID, memberID, x - start, kind == Kind::PointFx ? 900. : 0., kind == Kind::PointFy ? 70. : 0., kind == Kind::PointMz ? 80. : 0.);
         }
         return;
      }

      constexpr Float64 A = 2.0, B = 7.0; // the load is from A to B
      const Float64 a = Max(A, start);
      const Float64 b = Min(B, end);
      if (b <= a) return;

      if (kind == Kind::AxialStrain || kind == Kind::CurvatureStrain)
      {
         loading.CreateMemberStrain(memberID, memberID, a - start, b - start, kind == Kind::AxialStrain ? 0.001 : 0., kind == Kind::CurvatureStrain ? 0.001 : 0.);
         return;
      }

      const Float64 wA = 30, wB = (kind == Kind::Antisymmetric) ? -30 : -10;
      const auto w = [&](Float64 x) { return wA + (wB - wA) * (x - A) / (B - A); };
      const LoadDirection direction = (kind == Kind::TrapezoidFx) ? LoadDirection::Fx : LoadDirection::Fy;
      const LoadOrientation orientation = (kind == Kind::TrapezoidGlobal) ? LoadOrientation::Global : (kind == Kind::TrapezoidProjected) ? LoadOrientation::GlobalProjected : LoadOrientation::Member;
      if (kind == Kind::ReversedTrapezoid)
         loading.CreateDistributedLoad(memberID, memberID, direction, b - start, a - start, w(b), w(a), orientation);
      else
         loading.CreateDistributedLoad(memberID, memberID, direction, a - start, b - start, w(a), w(b), orientation);
   }

   struct Case
   {
      Kind kind;
      int startReleases; // bit 0: Mz, bit 1: Fx
      int endReleases;
      bool bEndJointFree;
      Float64 angle;
   };

   // Makes a beam from joint 1 to joint 3. If split isn't 0, the beam is members 1 and 2 with joint 2 between them; otherwise it's member 1.
   void MakeBeam(Model& model, const Case& c, Float64 split)
   {
      const Float64 cs = cos(c.angle), sn = sin(c.angle);
      model.CreateJoint(1, 0, 0).Support();
      Joint& end = model.CreateJoint(3, L * cs, L * sn);
      if (c.bEndJointFree)
      {
         model.CreateJoint(4, 2 * L * cs, 2 * L * sn).Support();
         model.CreateMember(3, 3, 4, EA, EI);
      }
      else
      {
         end.Support();
      }

      Loading& loading = model.CreateLoading(1);
      Member* pStart;
      Member* pEnd;
      if (0 < split)
      {
         model.CreateJoint(2, split * cs, split * sn);
         pStart = &model.CreateMember(1, 1, 2, EA, EI);
         pEnd = &model.CreateMember(2, 2, 3, EA, EI);
         ApplyLoad(loading, c.kind, 1, 0, split);
         ApplyLoad(loading, c.kind, 2, split, L);
      }
      else
      {
         pStart = pEnd = &model.CreateMember(1, 1, 3, EA, EI);
         ApplyLoad(loading, c.kind, 1, 0, L);
      }

      if (c.startReleases & 1) pStart->ReleaseEnd(MemberEndType::Start, MemberReleaseType::Mz);
      if (c.startReleases & 2) pStart->ReleaseEnd(MemberEndType::Start, MemberReleaseType::Fx);
      if (c.endReleases & 1) pEnd->ReleaseEnd(MemberEndType::End, MemberReleaseType::Mz);
      if (c.endReleases & 2) pEnd->ReleaseEnd(MemberEndType::End, MemberReleaseType::Fx);
   }

   void Check(const Case& c)
   {
      const std::wstring name = L"load " + std::to_wstring((int)c.kind) + L", releases " + std::to_wstring(c.startReleases) + L"/" + std::to_wstring(c.endReleases)
         + (c.bEndJointFree ? L", end joint free" : L", end joint fixed") + L", angle " + std::to_wstring(c.angle);
      constexpr Float64 deflectionScale[] = { 0.01, 0.1, 0.1 };
      constexpr Float64 forceScale[] = { 1000, 100, 1000 };

      Model whole;
      MakeBeam(whole, c, 0);
      Results3 d[2], f[2];
      whole.ComputeMemberDeflections(1, 1, &d[0].v[0], &d[0].v[1], &d[0].v[2], &d[1].v[0], &d[1].v[1], &d[1].v[2]);
      whole.ComputeMemberForces(1, 1, LoadOrientation::Member, &f[0].v[0], &f[0].v[1], &f[0].v[2], &f[1].v[0], &f[1].v[1], &f[1].v[2]);

      PoiIDType poiID = 0;
      for (Float64 x : { 1.0, 2.0, 2.5, 4.0, 6.5, 7.0, 9.0 })
      {
         const std::wstring at = name + L", x = " + std::to_wstring(x);
         Model split;
         MakeBeam(split, c, x);

         // ends of the beam
         Results3 sd[2], sf[2], mid, unused;
         split.ComputeMemberDeflections(1, 1, &sd[0].v[0], &sd[0].v[1], &sd[0].v[2], &mid.v[0], &mid.v[1], &mid.v[2]);
         split.ComputeMemberDeflections(1, 2, &unused.v[0], &unused.v[1], &unused.v[2], &sd[1].v[0], &sd[1].v[1], &sd[1].v[2]);
         Results3 left, right; // at the split
         split.ComputeMemberForces(1, 1, LoadOrientation::Member, &sf[0].v[0], &sf[0].v[1], &sf[0].v[2], &left.v[0], &left.v[1], &left.v[2]);
         split.ComputeMemberForces(1, 2, LoadOrientation::Member, &right.v[0], &right.v[1], &right.v[2], &sf[1].v[0], &sf[1].v[1], &sf[1].v[2]);
         for (int i = 0; i < 2; i++)
         {
            ExpectNear(sd[i], d[i], deflectionScale, at + (i ? L", end deflection" : L", start deflection"));
            ExpectNear(sf[i], f[i], forceScale, at + (i ? L", end force" : L", start force"));
         }

         // the point along the beam
         whole.CreatePOI(++poiID, 1, x);
         Results3 pd, pl, pr;
         whole.ComputePOIDeflections(1, poiID, LoadOrientation::Member, &pd.v[0], &pd.v[1], &pd.v[2]);
         whole.ComputePOIForces(1, poiID, MemberFaceType::Left, LoadOrientation::Member, &pl.v[0], &pl.v[1], &pl.v[2]);
         whole.ComputePOIForces(1, poiID, MemberFaceType::Right, LoadOrientation::Member, &pr.v[0], &pr.v[1], &pr.v[2]);
         ExpectNear(mid, pd, deflectionScale, at + L", deflection");
         ExpectNear(left, pl, forceScale, at + L", left force");
         ExpectNear(right, pr, forceScale, at + L", right force");

         // the ends of the beam, asked for as POIs
         for (int i = 0; i < 2; i++)
         {
            whole.CreatePOI(++poiID, 1, i ? -1.0 : 0.0);
            Results3 e;
            whole.ComputePOIDeflections(1, poiID, LoadOrientation::Member, &e.v[0], &e.v[1], &e.v[2]);
            ExpectNear(d[i], e, deflectionScale, at + L", POI at an end");
         }
      }
   }
}

TEST_CLASS(TestMemberSolutions)
{
public:
   TEST_METHOD(SameAsSplitBeam_EveryLoadAndRelease)
   {
      for (int kind = 0; kind < (int)Kind::Count; kind++)
      {
         for (int start = 0; start < 4; start++)
         {
            for (int end = 0; end < 4; end++)
            {
               if ((start & 2) && (end & 2)) continue; // both ends released axially: see TestInstability
               for (bool bEndJointFree : { false, true })
               {
                  Check({ (Kind)kind, start, end, bEndJointFree, 0.0 });
                  Check({ (Kind)kind, start, end, bEndJointFree, 0.5 });
               }
            }
         }
      }
   }

   TEST_METHOD(PointForce_StartReleased_Rotation)
   {
      // Propped cantilever, pinned at the start: the rotation there is Pab^2/(4EIL)
      for (Float64 a : { 1.0, 2.5, 5.0, 8.0 })
      {
         Model model;
         Joint& joint = model.CreateJoint(1, 0, 0);
         joint.Support();
         joint.ReleaseDof(JointReleaseType::Mz);
         model.CreateJoint(2, L, 0).Support();
         model.CreateMember(1, 1, 2, EA, EI);
         model.CreateLoading(1).CreatePointLoad(1, 1, a, 0, -100, 0);
         const Float64 b = L - a;
         const Float64 expected = -100 * a * b * b / (4 * EI * L);

         Float64 dx, dy, rz;
         model.ComputeJointDeflections(1, 1, &dx, &dy, &rz);
         Assert::AreEqual(expected, rz, 1.0e-12);

         // the same, with the release in the member
         joint.Support();
         model.FindMember(1)->ReleaseEnd(MemberEndType::Start, MemberReleaseType::Mz);
         Float64 ex, ey, erz;
         model.ComputeMemberDeflections(1, 1, &dx, &dy, &rz, &ex, &ey, &erz);
         Assert::AreEqual(expected, rz, 1.0e-12);
      }
   }

   TEST_METHOD(Settlement_BothJointsFixed)
   {
      // 6EId/L^2 = 60 and 12EId/L^3 = 12 for d = 0.1
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0).Support();
      model.CreateMember(1, 1, 2, EA, EI);
      model.CreateLoading(1).CreateJointDisplacement(1, 2, 0, -0.1, 0);

      Float64 fx1, fy1, mz1, fx2, fy2, mz2;
      model.ComputeMemberForces(1, 1, LoadOrientation::Member, &fx1, &fy1, &mz1, &fx2, &fy2, &mz2);
      Assert::AreEqual(12.0, fy1, 1.0e-9);
      Assert::AreEqual(60.0, mz1, 1.0e-9);
      Assert::AreEqual(-12.0, fy2, 1.0e-9);
      Assert::AreEqual(60.0, mz2, 1.0e-9);

      Float64 rx, ry, rm;
      model.ComputeReactions(1, 2, &rx, &ry, &rm);
      Assert::AreEqual(-12.0, ry, 1.0e-9);
      Assert::AreEqual(60.0, rm, 1.0e-9);

      model.CreatePOI(1, 1, -0.5);
      Float64 dx, dy, rz;
      model.ComputePOIDeflections(1, 1, LoadOrientation::Global, &dx, &dy, &rz);
      Assert::AreEqual(-0.05, dy, 1.0e-12);
   }

   TEST_METHOD(AntisymmetricLoad_MomentIsNotZero)
   {
      // Cantilever. The load has no resultant force, but its moment is constant beyond the load.
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0);
      model.CreateMember(1, 1, 2, EA, EI);
      model.CreateLoading(1).CreateDistributedLoad(1, 1, LoadDirection::Fy, 2, 6, 1, -1);

      // each half is a triangle with a resultant of 1, and the resultants are 8/3 apart
      Float64 fx, fy, mz;
      model.CreatePOI(1, 1, 1.0);
      for (auto face : { MemberFaceType::Left, MemberFaceType::Right })
      {
         model.ComputePOIForces(1, 1, face, LoadOrientation::Member, &fx, &fy, &mz);
         Assert::AreEqual(0.0, fy, 1.0e-9);
         Assert::AreEqual(8. / 3., fabs(mz), 1.0e-9);
      }
      model.ComputeReactions(1, 1, &fx, &fy, &mz);
      Assert::AreEqual(8. / 3., mz, 1.0e-9);
   }

   TEST_METHOD(AxialStrain_PartOfTheMember)
   {
      // Strain of 0.001 in the first half of a fixed-fixed member: midspan moves 0.0025
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0).Support();
      model.CreateMember(1, 1, 2, EA, EI);
      model.CreatePOI(1, 1, -0.5);
      model.CreateLoading(1).CreateMemberStrain(1, 1, 0, 5, 0.001, 0);
      Float64 dx, dy, rz;
      model.ComputePOIDeflections(1, 1, LoadOrientation::Global, &dx, &dy, &rz);
      Assert::AreEqual(0.0025, dx, 1.0e-12);
   }

   TEST_METHOD(AxialLoad_EndReleased)
   {
      // 1000 at L/4 with the far end released: everything beyond the load moves 0.0025
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0).Support();
      model.CreateMember(1, 1, 2, EA, EI).ReleaseEnd(MemberEndType::End, MemberReleaseType::Fx);
      model.CreatePOI(1, 1, -0.5);
      model.CreateLoading(1).CreatePointLoad(1, 1, 2.5, 1000, 0, 0);
      Float64 dx, dy, rz;
      model.ComputePOIDeflections(1, 1, LoadOrientation::Global, &dx, &dy, &rz);
      Assert::AreEqual(0.0025, dx, 1.0e-12);

      Float64 sx, sy, sz;
      model.ComputeMemberDeflections(1, 1, &sx, &sy, &sz, &dx, &dy, &rz);
      Assert::AreEqual(0.0, sx, 1.0e-12);
      Assert::AreEqual(0.0025, dx, 1.0e-12);
   }

   TEST_METHOD(DistributedLoadWithNoLength_HasNoEffect)
   {
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0);
      model.CreateMember(1, 1, 2, EA, EI);
      model.CreatePOI(1, 1, 4.0);
      Loading& loading = model.CreateLoading(1);
      loading.CreateDistributedLoad(1, 1, LoadDirection::Fy, 4.0, 4.0, 5.0, 5.0);
      loading.CreateMemberStrain(1, 1, 4.0, 4.0, 0.1, 0.1);

      Float64 x, y, z;
      for (auto face : { MemberFaceType::Left, MemberFaceType::Right })
      {
         model.ComputePOIForces(1, 1, face, LoadOrientation::Member, &x, &y, &z);
         Assert::AreEqual(0.0, y, 1.0e-12);
         Assert::AreEqual(0.0, z, 1.0e-12);
      }
      model.ComputeJointDeflections(1, 2, &x, &y, &z);
      Assert::AreEqual(0.0, x, 1.0e-12);
      Assert::AreEqual(0.0, y, 1.0e-12);
   }

   TEST_METHOD(BothEndsReleasedAxially_StrainMovesWithTheEndJoint)
   {
      Model model;
      model.CreateJoint(1, 0, 0).Support();
      model.CreateJoint(2, L, 0).Support();
      Member& member = model.CreateMember(1, 1, 2, EA, EI);
      member.ReleaseEnd(MemberEndType::Start, MemberReleaseType::Fx);
      member.ReleaseEnd(MemberEndType::End, MemberReleaseType::Fx);
      model.CreateLoading(1).CreateMemberStrain(1, 1, 0, -1, 0.001, 0);
      Float64 sx, sy, sz, ex, ey, ez;
      model.ComputeMemberDeflections(1, 1, &sx, &sy, &sz, &ex, &ey, &ez);
      Assert::AreEqual(-0.01, sx, 1.0e-12);
      Assert::AreEqual(0.0, ex, 1.0e-12);
   }
};
} // namespace FEA2DUnitTests
