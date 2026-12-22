///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// TestLoadErrors.cpp
//
// Reading models from files that aren't valid, or that were written by other versions
#include "pch.h"

#include <System\FileStream.h>
#include <System\StructuredSaveXml.h>
#include <System\StructuredLoadXml.h>
#include <System\XStructuredSave.h>
#include <fstream>
#include <sstream>

namespace FEA2DUnitTests
{

namespace
{
   const wchar_t* FILENAME = L"FEA2DUnitTests_LoadErrors.xml";

   // The text of a file with one of everything in it
   std::string MakeFile()
   {
      Model model;
      model.SetName(_T("Test"));
      model.SetForceEquilibriumTolerance(0.5);
      model.SetMomentEquilibriumTolerance(0.25);
      Joint& joint = model.CreateJoint(1, 0, 0);
      joint.Support();
      joint.ReleaseDof(JointReleaseType::Mz);
      model.CreateJoint(2, 10, 0).Support();
      Member& member = model.CreateMember(3, 1, 2, 100, 200);
      member.ReleaseEnd(MemberEndType::Start, MemberReleaseType::Fx);
      member.ReleaseEnd(MemberEndType::End, MemberReleaseType::Mz);
      model.CreatePOI(4, 3, -0.5);
      Loading& loading = model.CreateLoading(5);
      loading.CreateJointLoad(6, 1, 1, 2, 3);
      loading.CreateDistributedLoad(7, 3, LoadDirection::Fx, 1, 2, 3, 4, LoadOrientation::GlobalProjected);
      loading.CreateMemberStrain(8, 3, 1, 2, 3, 4);
      loading.CreateJointDisplacement(9, 2, 1, 2, 3);
      loading.CreatePointLoad(10, 3, 1, 2, 3, 4, LoadOrientation::Global);

      {
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(FILENAME, false));
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(&file);
         model.Save(&save);
         save.EndSave();
      }

      std::ostringstream text;
      text << std::ifstream(FILENAME, std::ios::binary).rdbuf();
      return text.str();
   }

   // Changes text that must be in the file. It's the first occurrence after "after".
   std::string Replace(std::string text, const std::string& from, const std::string& to, const std::string& after = "")
   {
      const auto pos = text.find(from, text.find(after));
      Assert::IsTrue(pos != std::string::npos, L"the text isn't in the file");
      return text.replace(pos, from.size(), to);
   }

   void Load(Model& model, const std::string& text)
   {
      std::ofstream(FILENAME, std::ios::binary) << text;
      WBFL::System::FileStream file;
      Assert::IsTrue(file.open(FILENAME, true));
      WBFL::System::StructuredLoadXml load;
      load.BeginLoad(&file);
      model.Load(&load);
      load.EndLoad();
   }

   // Loading must fail, and must leave the model empty
   XFEA2D ExpectFailure(const std::string& text, XFEA2D::Reason reason)
   {
      Model model;
      model.CreateJoint(100, 0, 0);
      const auto e = ExpectThrow<XFEA2D>([&] { Load(model, text); });
      Assert::AreEqual((int)reason, (int)e.GetReasonCode());
      Assert::AreEqual((IndexType)0, model.GetJointCount() + model.GetMemberCount() + model.GetPOICount() + model.GetLoadingCount());
      Assert::IsTrue(model.GetName().empty());
      Assert::AreEqual(0.10, model.GetForceEquilibriumTolerance());
      return e;
   }
}

TEST_CLASS(TestLoadErrors)
{
public:
   TEST_METHOD(ValidFile)
   {
      Model model;
      Load(model, MakeFile());
      Assert::IsTrue(model.GetName() == _T("Test"));
      Assert::AreEqual(0.5, model.GetForceEquilibriumTolerance());
      Assert::AreEqual(0.25, model.GetMomentEquilibriumTolerance());
      Assert::IsTrue(model.FindJoint(1)->IsDofReleased(JointReleaseType::Mz));
      Assert::IsTrue(model.FindJoint(1)->IsDofSupported(JointReleaseType::Fx));
      const Member& member = *model.FindMember(3);
      Assert::AreEqual(100.0, member.GetEA());
      Assert::AreEqual(200.0, member.GetEI());
      Assert::IsTrue(member.IsReleased(MemberEndType::Start, MemberReleaseType::Fx));
      Assert::IsFalse(member.IsReleased(MemberEndType::Start, MemberReleaseType::Mz));
      Assert::IsTrue(member.IsReleased(MemberEndType::End, MemberReleaseType::Mz));
      Assert::AreEqual(-0.5, model.FindPOI(4)->GetLocation());
      const Loading& loading = *model.FindLoading(5);
      Assert::AreEqual(2.0, loading.FindJointLoad(6)->GetFy());
      Assert::IsTrue(loading.FindDistributedLoad(7)->GetDirection() == LoadDirection::Fx);
      Assert::IsTrue(loading.FindDistributedLoad(7)->GetOrientation() == LoadOrientation::GlobalProjected);
      Assert::AreEqual(4.0, loading.FindDistributedLoad(7)->GetWEnd());
      Assert::AreEqual(3.0, loading.FindMemberStrain(8)->GetAxialStrain());
      Assert::AreEqual(3.0, loading.FindJointDisplacement(9)->GetRz());
      Assert::IsTrue(loading.FindPointLoad(10)->GetOrientation() == LoadOrientation::Global);
   }

   TEST_METHOD(OldVersions)
   {
      // version 2 had one tolerance, and version 1 had no name
      std::string text = MakeFile();
      text = Replace(text, "<Fem2d version=\"3\">", "<Fem2d version=\"2\">");
      text = Replace(text, "<ForceEquilibriumTolerance>0.5</ForceEquilibriumTolerance><MomentEquilibriumTolerance>0.25</MomentEquilibriumTolerance>", "<EquilibriumTolerance>0.75</EquilibriumTolerance>");
      {
         Model model;
         Load(model, text);
         Assert::IsTrue(model.GetName() == _T("Test"));
         Assert::AreEqual(0.75, model.GetForceEquilibriumTolerance());
         Assert::AreEqual(0.75, model.GetMomentEquilibriumTolerance());
      }

      text = Replace(text, "<Fem2d version=\"2\">", "<Fem2d version=\"1\">");
      text = Replace(text, "<Name>Test</Name>", "");
      {
         Model model;
         Load(model, text);
         Assert::IsTrue(model.GetName().empty());
         Assert::AreEqual(0.75, model.GetMomentEquilibriumTolerance());
      }

      // version 1 of a member could only release the moment
      text = Replace(text, "<Member version=\"2\">", "<Member version=\"1\">");
      for (bool bStart : { false, true })
      {
         text = Replace(text, bStart ? "<EndRelease>1</EndRelease>" : "<StartRelease>2</StartRelease>", bStart ? "<EndRelease>0</EndRelease>" : "<StartRelease>0</StartRelease>");
         const std::string file = bStart ? Replace(text, "<StartRelease>0</StartRelease>", "<StartRelease>1</StartRelease>") : text;
         Model model;
         Load(model, file);
         const Member& member = *model.FindMember(3);
         Assert::AreEqual(bStart, member.IsReleased(MemberEndType::Start, MemberReleaseType::Mz));
         Assert::AreEqual(!bStart, member.IsReleased(MemberEndType::End, MemberReleaseType::Mz));
         Assert::IsFalse(member.IsReleased(MemberEndType::Start, MemberReleaseType::Fx));
      }
   }

   TEST_METHOD(NewerVersions)
   {
      const std::string text = MakeFile();
      ExpectFailure(Replace(text, "<Fem2d version=\"3\">", "<Fem2d version=\"4\">"), XFEA2D::Reason::BadVersion);
      ExpectFailure(Replace(text, "<Member version=\"2\">", "<Member version=\"3\">"), XFEA2D::Reason::BadVersion);
      for (const char* unit : { "Joints", "Joint", "Members", "POIs", "POI", "Loadings", "Loading", "JointLoads", "JointLoad", "DistributedLoads", "DistributedLoad",
         "MemberStrains", "MemberStrain", "JointDeflections", "JointDeflection", "PointLoads", "PointLoad" })
      {
         const std::string start = std::string("<") + unit + " version=";
         ExpectFailure(Replace(text, start + "\"1\">", start + "\"2\">"), XFEA2D::Reason::BadVersion);
      }
   }

   TEST_METHOD(BadValues)
   {
      const std::string text = MakeFile();
      const auto ExpectInvalid = [&](const std::string& from, const std::string& to, const std::string& after, LPCTSTR item)
      {
         const auto e = ExpectFailure(Replace(text, from, to, after), XFEA2D::Reason::InvalidFormat);
         Assert::IsTrue(e.GetContext().front().Value == item);
      };

      ExpectInvalid("<Supports>4<", "<Supports>8<", "<Joint ", _T("Supports"));
      ExpectInvalid("<EA>100<", "<EA>0<", "<Member ", _T("EA"));
      ExpectInvalid("<EI>200<", "<EI>-1<", "<Member ", _T("EI"));
      ExpectInvalid("<EndJoint>2<", "<EndJoint>1<", "<Member ", _T("EndJoint"));
      ExpectInvalid("<StartRelease>2<", "<StartRelease>4<", "<Member ", _T("StartRelease"));
      ExpectInvalid("<EndRelease>1<", "<EndRelease>4<", "<Member ", _T("EndRelease"));
      ExpectInvalid("<Location>-0.5<", "<Location>-1.5<", "<POI ", _T("Location"));
      ExpectInvalid("<Orientation>2<", "<Orientation>3<", "<DistributedLoad ", _T("Orientation"));
      ExpectInvalid("<Direction>0<", "<Direction>2<", "<DistributedLoad ", _T("Direction"));
      ExpectInvalid("<StartLocation>1<", "<StartLocation>-2<", "<DistributedLoad ", _T("StartLocation"));
      ExpectInvalid("<EndLocation>2<", "<EndLocation>-2<", "<MemberStrain ", _T("EndLocation"));
      ExpectInvalid("<Orientation>0<", "<Orientation>-1<", "<PointLoad ", _T("Orientation"));
      ExpectInvalid("<Location>1<", "<Location>-2<", "<PointLoad ", _T("Location"));

      // something is missing
      ExpectInvalid("<X>0</X>", "", "<Joint ", _T("X"));
      ExpectInvalid("<Joints version=\"1\"><Count>2<", "<Joints version=\"1\"><Count>3<", "", _T("Joint"));
   }

   TEST_METHOD(DuplicateIDs)
   {
      // read each item twice
      const std::string text = MakeFile();
      for (const char* unit : { "Joint", "Member", "POI", "Loading", "JointLoad", "DistributedLoad", "MemberStrain", "JointDeflection", "PointLoad" })
      {
         const std::string start = std::string("<") + unit + " version=", end = std::string("</") + unit + ">";
         const auto from = text.find(start);
         const auto to = text.find(end, from) + end.size();
         const std::string count = std::string(unit) == "Joint" ? "<Count>2<" : "<Count>1<";
         const auto countPos = text.rfind(count, from);
         std::string file = text;
         file.insert(to, text.substr(from, to - from));
         file.replace(countPos, count.size(), std::string(unit) == "Joint" ? "<Count>3<" : "<Count>2<");
         const auto e = ExpectFailure(file, XFEA2D::Reason::InvalidFormat);
         Assert::IsTrue(e.GetContext().front().Value == _T("ID"));
      }
   }

   TEST_METHOD(UnreadableValue_HasACause)
   {
      const auto e = ExpectFailure(Replace(MakeFile(), "<X>0<", "<X>abc<"), XFEA2D::Reason::LoadFailed);
      Assert::IsTrue(e.GetCause() != nullptr);
   }

   TEST_METHOD(SaveFailed)
   {
      class FailingSave : public WBFL::System::StructuredSaveXml
      {
      public:
         void BeginUnit(LPCTSTR, Float64) override { throw WBFL::System::XStructuredSave(WBFL::System::XStructuredSaveReason::BadWrite, _T(__FILE__), __LINE__); }
      } save;

      Model model;
      const auto e = ExpectThrow<XFEA2D>([&] { model.Save(&save); });
      Assert::IsTrue(e.GetReasonCode() == XFEA2D::Reason::SaveFailed);
      Assert::IsTrue(e.GetCause() != nullptr);
   }
};
} // namespace FEA2DUnitTests
