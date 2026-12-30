///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

// Tests for EAF's document persistence: the Broker's agent data, the document plug-in data,
// and the mapping of reader/writer errors to CEAFDocument::PersistenceError.
// The data is written and read with the same native reader and writer (StructuredSaveXml and
// StructuredLoadXml on a FileStream) that CEAFDocument uses.

#include "pch.h"
#include "CppUnitTest.h"
#include <System\ExpectThrow.h>
#include <fstream>
#include <map>
#include "..\GraphManagerAgent.h"
#include <Graphing\GraphBuilder.h>
#include <EAF\Broker.h>
#include <EAF\Agent.h>
#include <EAF\DocPluginManager.h>
#include <EAF\DocumentPlugin.h>
#include <EAF\EAFPluginPersist.h>
#include <EAF\EAFDocument.h>
#include <EAF\EAFStrings.h>
#include <EAF\EAFExceptions.h>
#include <EAF\EAFUtilities.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <System\FileStream.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using LoadResult = WBFL::EAF::Broker::LoadResult;
using WBFL::System::ExpectThrow;

namespace EAFUnitTests
{
   namespace
   {
      // {6B0A8C1E-3F5D-4E2A-9C61-1A2B3C4D5E01}
      const CLSID CLSID_PersistAgentA = { 0x6b0a8c1e, 0x3f5d, 0x4e2a, { 0x9c, 0x61, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e, 0x01 } };
      // {6B0A8C1E-3F5D-4E2A-9C61-1A2B3C4D5E02}
      const CLSID CLSID_PersistAgentB = { 0x6b0a8c1e, 0x3f5d, 0x4e2a, { 0x9c, 0x61, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e, 0x02 } };
      // {6B0A8C1E-3F5D-4E2A-9C61-1A2B3C4D5E03} (an agent's old CLSID, mapped to agent A's)
      const CLSID CLSID_OldPersistAgentA = { 0x6b0a8c1e, 0x3f5d, 0x4e2a, { 0x9c, 0x61, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e, 0x03 } };
      // {6B0A8C1E-3F5D-4E2A-9C61-1A2B3C4D5E11}
      const CLSID CLSID_PluginA = { 0x6b0a8c1e, 0x3f5d, 0x4e2a, { 0x9c, 0x61, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e, 0x11 } };
      // {6B0A8C1E-3F5D-4E2A-9C61-1A2B3C4D5E12}
      const CLSID CLSID_PluginB = { 0x6b0a8c1e, 0x3f5d, 0x4e2a, { 0x9c, 0x61, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e, 0x12 } };

      // Text with characters the XML writer must escape, so that the pass-through of data
      // from missing agents and plug-ins is shown to keep it intact
      const LPCTSTR SpecialText = _T("A & B <c> \"d\" 'e'");

      // A temporary file, deleted when it goes out of scope
      class TempFile
      {
      public:
         TempFile()
         {
            TCHAR dir[MAX_PATH], name[MAX_PATH];
            ::GetTempPath(MAX_PATH, dir);
            ::GetTempFileName(dir, _T("eaf"), 0, name);
            m_Path = name;
         }
         ~TempFile() { ::DeleteFile(m_Path.c_str()); }
         LPCTSTR Path() const { return m_Path.c_str(); }
      private:
         std::_tstring m_Path;
      };

      bool Succeeded(bool bResult) { return bResult; }
      bool Succeeded(LoadResult result) { return result != LoadResult::Error; }

      // Writes a document the way CEAFDocument::SaveTheDocument does: a root unit around the data.
      // If fnSave fails, the file is left unfinished, as CEAFDocument does.
      template <typename F>
      auto SaveDocument(LPCTSTR path, F&& fnSave)
      {
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(path, false));
         WBFL::System::StructuredSaveXml save;
         save.BeginSave(&file);
         save.BeginUnit(_T("TestDocument"), 1.0);
         auto result = fnSave(&save);
         if (Succeeded(result))
         {
            save.EndUnit();
            save.EndSave();
         }
         return result;
      }

      // Reads a document the way CEAFDocument::OpenTheDocument does
      template <typename F>
      auto LoadDocument(LPCTSTR path, F&& fnLoad)
      {
         WBFL::System::FileStream file;
         Assert::IsTrue(file.open(path));
         WBFL::System::StructuredLoadXml load;
         load.BeginLoad(&file);
         Assert::IsTrue(load.BeginUnit(_T("TestDocument")));
         auto result = fnLoad(&load);
         if (Succeeded(result))
         {
            load.EndUnit();
            load.EndLoad();
         }
         return result;
      }

      // An agent that saves a text and a number. The priority sets its place in the broker,
      // and so the order of the agents' data in the file.
      class PersistentAgent : public Agent, public IAgentPersist, public IAgentPriority
      {
      public:
         PersistentAgent(LPCTSTR name, const CLSID& clsid, IndexType priority) :
            m_Name(name), m_CLSID(clsid), m_Priority(priority) {}

         std::_tstring GetName() const override { return m_Name; }
         CLSID GetCLSID() const override { return m_CLSID; }
         IndexType GetPriority() const override { return m_Priority; }

         LoadResult Load(WBFL::System::IStructuredLoad* pStrLoad) override
         {
            nLoadCalls++;
            if (!pStrLoad->BeginUnit(_T("AgentData")))
               return LoadResult::Error;

            std::_tstring text;
            Float64 value;
            if (!pStrLoad->Property(_T("Text"), &text) || !pStrLoad->Property(_T("Value"), &value))
               return LoadResult::Error;

            pStrLoad->EndUnit();

            Text = text;
            Value = value;
            return Result;
         }

         void Save(WBFL::System::IStructuredSave* pStrSave) override
         {
            if (bFailSave)
               WBFL_THROW(WBFL::System::XStructuredSave, BadWrite);

            pStrSave->BeginUnit(_T("AgentData"), 1.0);
            pStrSave->Property(_T("Text"), Text.c_str());
            pStrSave->Property(_T("Value"), Value);
            pStrSave->EndUnit();
         }

         std::_tstring Text;
         Float64 Value = 0.0;
         LoadResult Result = LoadResult::Success; // returned by Load when the data reads correctly
         bool bFailSave = false;
         int nLoadCalls = 0;

      private:
         std::_tstring m_Name;
         CLSID m_CLSID;
         IndexType m_Priority;
      };

      std::shared_ptr<PersistentAgent> MakeAgentA(LPCTSTR text = _T(""), Float64 value = 0.0)
      {
         auto agent = std::make_shared<PersistentAgent>(_T("PersistAgentA"), CLSID_PersistAgentA, 10);
         agent->Text = text;
         agent->Value = value;
         return agent;
      }

      std::shared_ptr<PersistentAgent> MakeAgentB(LPCTSTR text = _T(""), Float64 value = 0.0)
      {
         // agent B comes first in the broker, so its data is first in the file
         auto agent = std::make_shared<PersistentAgent>(_T("PersistAgentB"), CLSID_PersistAgentB, 5);
         agent->Text = text;
         agent->Value = value;
         return agent;
      }

      // A broker holding the given agents, shut down when it goes out of scope
      class TestBrokerHolder
      {
      public:
         TestBrokerHolder(std::initializer_list<std::shared_ptr<Agent>> agents)
         {
            m_Broker = std::make_shared<Broker>(std::make_shared<BrokerChecker>());
            for (const auto& agent : agents)
            {
               Assert::IsTrue(m_Broker->AddAgent(agent).first);
            }
            Assert::IsTrue(m_Broker->InitAgents());
         }
         ~TestBrokerHolder() { m_Broker->ShutDown(); }
         Broker* operator->() { return m_Broker.get(); }
      private:
         std::shared_ptr<Broker> m_Broker;
      };

      // A document plug-in that saves a text
      class PersistentPlugin : public IDocumentPlugin, public IPluginPersist
      {
      public:
         PersistentPlugin(LPCTSTR name) : m_Name(name) {}

         BOOL Init(CEAFDocument* pParent) override { return TRUE; }
         void Terminate() override {}
         BOOL IntegrateWithUI(BOOL bIntegrate) override { return TRUE; }
         CString GetName() override { return m_Name; }
         CString GetDocumentationSetName() override { return CString(); }
         std::pair<HelpResult, CString> GetDocumentLocation(LPCTSTR lpszDocSetName, UINT nHID) override { return { HelpResult::DocSetNotFound, CString() }; }

         void Save(WBFL::System::IStructuredSave* pStrSave) override
         {
            if (bFailSave)
               WBFL_THROW(WBFL::System::XStructuredSave, BadWrite);

            pStrSave->BeginUnit(_T("PluginData"), 1.0);
            pStrSave->Property(_T("Text"), Text.c_str());
            pStrSave->EndUnit();
         }

         void Load(WBFL::System::IStructuredLoad* pStrLoad) override
         {
            nLoadCalls++;
            if (bFailLoad)
               THROW_LOAD(InvalidFileFormat, pStrLoad);

            std::_tstring text;
            if (!pStrLoad->BeginUnit(_T("PluginData")) || !pStrLoad->Property(_T("Text"), &text))
               THROW_LOAD(InvalidFileFormat, pStrLoad);

            pStrLoad->EndUnit();
            Text = text;
         }

         std::_tstring Text;
         bool bFailSave = false;
         bool bFailLoad = false;
         int nLoadCalls = 0;

      private:
         CString m_Name;
      };

      std::shared_ptr<PersistentPlugin> MakePlugin(LPCTSTR name, LPCTSTR text = _T(""))
      {
         auto plugin = std::make_shared<PersistentPlugin>(name);
         plugin->Text = text;
         return plugin;
      }
   }

   TEST_CLASS(TestBrokerPersistence)
   {
   public:
      TEST_METHOD(SaveAndLoad_RoundTripsAgentData)
      {
         TempFile file;
         {
            TestBrokerHolder broker({ MakeAgentA(SpecialText, 1.5), MakeAgentB(_T("second"), -2.25) });
            Assert::IsTrue(SaveDocument(file.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto a = MakeAgentA();
         auto b = MakeAgentB();
         TestBrokerHolder broker({ a, b });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(std::_tstring(SpecialText), a->Text);
         Assert::AreEqual(1.5, a->Value);
         Assert::AreEqual(std::_tstring(_T("second")), b->Text);
         Assert::AreEqual(-2.25, b->Value);
      }

      TEST_METHOD(Load_ReturnsModified_WhenAnAgentReportsModified)
      {
         TempFile file;
         {
            TestBrokerHolder broker({ MakeAgentA(_T("a"), 1.0), MakeAgentB(_T("b"), 2.0) });
            Assert::IsTrue(SaveDocument(file.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto a = MakeAgentA();
         auto b = MakeAgentB();
         b->Result = LoadResult::Modified; // B is loaded first; A's Success must not hide B's Modified
         TestBrokerHolder broker({ a, b });
         Assert::IsTrue(LoadResult::Modified == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(1, a->nLoadCalls);
      }

      TEST_METHOD(Load_StopsAtTheFirstAgentError)
      {
         TempFile file;
         {
            TestBrokerHolder broker({ MakeAgentA(_T("a"), 1.0), MakeAgentB(_T("b"), 2.0) });
            Assert::IsTrue(SaveDocument(file.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto a = MakeAgentA();
         auto b = MakeAgentB();
         b->Result = LoadResult::Error; // B's data is first in the file
         TestBrokerHolder broker({ a, b });
         Assert::IsTrue(LoadResult::Error == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(1, b->nLoadCalls);
         Assert::AreEqual(0, a->nLoadCalls);
      }

      TEST_METHOD(Save_PassesOnTheException_WhenAnAgentFails)
      {
         TempFile file;
         auto a = MakeAgentA(_T("a"), 1.0);
         a->bFailSave = true;
         TestBrokerHolder broker({ a, MakeAgentB(_T("b"), 2.0) });
         ExpectThrow<WBFL::System::XStructuredSave>([&] { SaveDocument(file.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }); });
      }

      TEST_METHOD(MissingAgentData_IsKeptWhenTheDocumentIsSavedAgain)
      {
         // Save with agents A and B; open with A only (B isn't installed) and save again;
         // B's data must still be in the file when it's opened with both agents.
         TempFile file1, file2;
         {
            TestBrokerHolder broker({ MakeAgentA(_T("a"), 1.0), MakeAgentB(SpecialText, 2.0) });
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         {
            auto a = MakeAgentA();
            TestBrokerHolder broker({ a });
            // B's data comes before A's in the file, so this also shows that the reader skips it correctly
            Assert::IsTrue(LoadResult::Success == LoadDocument(file1.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
            Assert::AreEqual(std::_tstring(_T("a")), a->Text);
            a->Text = _T("a changed");
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto a = MakeAgentA();
         auto b = MakeAgentB();
         TestBrokerHolder broker({ a, b });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file2.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(std::_tstring(_T("a changed")), a->Text);
         Assert::AreEqual(1, b->nLoadCalls);
         Assert::AreEqual(std::_tstring(SpecialText), b->Text);
         Assert::AreEqual(2.0, b->Value);
      }

      TEST_METHOD(Load_Succeeds_WhenTheFileOnlyHasDataForMissingAgents)
      {
         // Save with agent B only; open with agent A only (B isn't installed), save again,
         // and open with both: B's data is still there
         TempFile file1, file2;
         {
            TestBrokerHolder broker({ MakeAgentB(_T("b"), 2.0) });
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         {
            auto a = MakeAgentA();
            TestBrokerHolder broker({ a });
            Assert::IsTrue(LoadResult::Success == LoadDocument(file1.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
            Assert::AreEqual(0, a->nLoadCalls);
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto b = MakeAgentB();
         TestBrokerHolder broker({ MakeAgentA(), b });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file2.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(std::_tstring(_T("b")), b->Text);
      }

      TEST_METHOD(Load_Succeeds_WhenTheBrokerUnitIsEmpty)
      {
         TempFile file;
         SaveDocument(file.Path(), [&](auto* pSave)
            {
               pSave->BeginUnit(_T("Broker"), 1.0);
               pSave->EndUnit();
               return true;
            });

         auto a = MakeAgentA();
         TestBrokerHolder broker({ a });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(0, a->nLoadCalls);
      }

      TEST_METHOD(MissingAgentData_IsDroppedWhenTheFlagIsCleared)
      {
         TempFile file1, file2;
         {
            TestBrokerHolder broker({ MakeAgentA(_T("a"), 1.0), MakeAgentB(_T("b"), 2.0) });
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         {
            TestBrokerHolder broker({ MakeAgentA() });
            broker->SetSaveMissingAgentDataFlag(false);
            Assert::IsTrue(LoadResult::Success == LoadDocument(file1.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { broker->Save(pSave); return true; }));
         }

         auto b = MakeAgentB();
         TestBrokerHolder broker({ MakeAgentA(), b });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file2.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(0, b->nLoadCalls);
      }

      TEST_METHOD(Load_FindsAnAgentByItsMappedOldCLSID_InAnyCase)
      {
         // A file written when agent A had another CLSID, stored in lower case
         TempFile file;
         CString strOldCLSID(EAFStringFromCLSID(CLSID_OldPersistAgentA).c_str());
         CString strLowerOldCLSID(strOldCLSID);
         strLowerOldCLSID.MakeLower();
         Assert::IsTrue(strLowerOldCLSID != strOldCLSID);
         SaveDocument(file.Path(), [&](auto* pSave)
            {
               pSave->BeginUnit(_T("Broker"), 1.0);
               pSave->BeginUnit(_T("Agent"), 1.0);
               pSave->Property(_T("CLSID"), (LPCTSTR)strLowerOldCLSID);
               pSave->BeginUnit(_T("AgentData"), 1.0);
               pSave->Property(_T("Text"), _T("old"));
               pSave->Property(_T("Value"), 3.0);
               pSave->EndUnit();
               pSave->EndUnit();
               pSave->EndUnit();
               return true;
            });

         auto a = MakeAgentA();
         TestBrokerHolder broker({ a });
         broker->AddMappedCLSID(strOldCLSID, EAFStringFromCLSID(CLSID_PersistAgentA).c_str());
         Assert::IsTrue(LoadResult::Success == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(std::_tstring(_T("old")), a->Text);
         Assert::AreEqual(3.0, a->Value);
      }

      TEST_METHOD(Load_OldFormat_GivesTheDataToTheFirstPersistentAgent)
      {
         // Before the Broker unit existed, the document held one agent's data directly
         TempFile file;
         SaveDocument(file.Path(), [&](auto* pSave)
            {
               pSave->BeginUnit(_T("AgentData"), 1.0);
               pSave->Property(_T("Text"), _T("old format"));
               pSave->Property(_T("Value"), 4.0);
               pSave->EndUnit();
               return true;
            });

         auto a = MakeAgentA();
         auto b = MakeAgentB();
         TestBrokerHolder broker({ a, b });
         Assert::IsTrue(LoadResult::Success == LoadDocument(file.Path(), [&](auto* pLoad) { return broker->Load(pLoad); }));
         Assert::AreEqual(1, b->nLoadCalls); // B is first in the broker
         Assert::AreEqual(std::_tstring(_T("old format")), b->Text);
         Assert::AreEqual(0, a->nLoadCalls);
      }
   };

   TEST_CLASS(TestDocumentationMaps)
   {
      class Documentation : public IAgentDocumentationIntegration
      {
      public:
         std::_tstring File;
         std::map<UINT, CString> Topics;
         std::_tstring GetDocumentationSetName() const override { return _T("Test"); }
         void LoadDocumentationMap() override { EAFReadDocumentationMap(File.c_str(), Topics); }
         std::pair<HelpResult, std::_tstring> GetDocumentLocation(UINT) const override { return { HelpResult::TopicNotFound, _T("") }; }
      };

   public:
      TEST_METHOD(AMapIsRead)
      {
         TempFile file;
         { std::ofstream map(file.Path()); map << "12 = Topic.html\n"; }
         Documentation documentation;
         documentation.File = file.Path();
         LoadAgentDocumentationMap(*MakeAgentA(), documentation);
         Assert::AreEqual(size_t(1), documentation.Topics.size());
         Assert::IsTrue(documentation.Topics[12] == _T("Topic.html"));
      }

      TEST_METHOD(AMapThatIsntThere_DoesntStopTheDocument)
      {
         Documentation documentation;
         documentation.File = _T("C:\\No such folder\\Test.dm");
         const auto e = ExpectThrow<XUnwind>([&] { documentation.LoadDocumentationMap(); });
         Assert::IsFalse(e.GetUserMessage().empty());
         LoadAgentDocumentationMap(*MakeAgentA(), documentation); // logs it
         Assert::IsTrue(documentation.Topics.empty());
      }
   };

   TEST_CLASS(TestGraphManagerAgent)
   {
      class Graph : public WBFL::Graphing::GraphBuilder
      {
      public:
         Graph(LPCTSTR name) { SetName(name); }
         int InitializeGraphController(CWnd*, UINT) override { return 0; }
         void DrawGraph(CWnd*, CDC*) override {}
         std::unique_ptr<WBFL::Graphing::GraphBuilder> Clone() const override { return std::make_unique<Graph>(*this); }
      };

   public:
      TEST_METHOD(AGraphWithANameInUse_CanBeAddedWithAnotherName)
      {
         GraphManagerAgent manager;
         auto first = std::make_unique<Graph>(_T("Alpha"));
         const auto* pFirst = first.get();
         Assert::IsTrue(manager.AddGraphBuilder(std::move(first)));
         Assert::IsTrue(manager.AddGraphBuilder(Graph(_T("Beta"))));
         Assert::IsFalse(manager.AddGraphBuilder(Graph(_T("Beta"))));

         std::unique_ptr<WBFL::Graphing::GraphBuilder> second = std::make_unique<Graph>(_T("Alpha"));
         Assert::IsFalse(manager.AddGraphBuilder(std::move(second)));
         Assert::AreEqual(IndexType(2), manager.GetGraphBuilderCount());
         Assert::IsNotNull(second.get(), L"the caller still has it");
         second->SetName(_T("Gamma"));
         Assert::IsTrue(manager.AddGraphBuilder(std::move(second)));
         Assert::AreEqual(IndexType(3), manager.GetGraphBuilderCount());
         Assert::IsTrue(pFirst == &manager.GetGraphBuilder(_T("Alpha")));
      }
   };

   TEST_CLASS(TestDocPluginPersistence)
   {
   public:
      TEST_METHOD(SaveAndLoad_RoundTripsPluginData)
      {
         TempFile file;
         {
            DocPluginManager mgr;
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"), SpecialText)));
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, MakePlugin(_T("B"), _T("b"))));
            Assert::IsTrue(SaveDocument(file.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         auto a = MakePlugin(_T("A"));
         auto b = MakePlugin(_T("B"));
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, a));
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, b));
         Assert::IsTrue(LoadDocument(file.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
         Assert::AreEqual(std::_tstring(SpecialText), a->Text);
         Assert::AreEqual(std::_tstring(_T("b")), b->Text);
      }

      TEST_METHOD(Load_WithoutPluginData_Succeeds)
      {
         TempFile file;
         SaveDocument(file.Path(), [](auto* pSave) { return true; });

         auto a = MakePlugin(_T("A"));
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, a));
         Assert::IsTrue(LoadDocument(file.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
         Assert::AreEqual(0, a->nLoadCalls);
      }

      TEST_METHOD(Save_PassesOnTheException_WhenAPluginFails)
      {
         TempFile file;
         auto a = MakePlugin(_T("A"), _T("a"));
         a->bFailSave = true;
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, a));
         ExpectThrow<WBFL::System::XStructuredSave>([&] { SaveDocument(file.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }); });
      }

      TEST_METHOD(Load_PassesOnTheException_WhenAPluginFails)
      {
         TempFile file;
         {
            DocPluginManager mgr;
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"), _T("a"))));
            Assert::IsTrue(SaveDocument(file.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         auto a = MakePlugin(_T("A"));
         a->bFailLoad = true;
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, a));
         ExpectThrow<WBFL::System::XStructuredLoad>([&] { LoadDocument(file.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }); });
      }

      TEST_METHOD(Load_WithAWrongPluginID_Throws)
      {
         TempFile file;
         SaveDocument(file.Path(), [](auto* pSave)
            {
               pSave->BeginUnit(_T("Plugins"), 1.0);
               pSave->BeginUnit(_T("Plugin"), 1.0);
               pSave->Property(_T("CLSID"), _T("not a CLSID"));
               pSave->EndUnit();
               pSave->EndUnit();
               return true;
            });
         DocPluginManager mgr;
         const auto e = ExpectThrow<WBFL::System::XStructuredLoad>([&] { LoadDocument(file.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }); });
         Assert::IsTrue(e.GetReasonCode() == WBFL::System::XStructuredLoad::Reason::InvalidFileFormat);
      }

      TEST_METHOD(MissingPluginData_IsKeptWhenTheDocumentIsSavedAgain)
      {
         TempFile file1, file2;
         {
            DocPluginManager mgr;
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"), _T("a"))));
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, MakePlugin(_T("B"), SpecialText)));
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         {
            DocPluginManager mgr; // plug-in B isn't installed
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"))));
            Assert::IsTrue(LoadDocument(file1.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         auto b = MakePlugin(_T("B"));
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"))));
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, b));
         Assert::IsTrue(LoadDocument(file2.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
         Assert::AreEqual(std::_tstring(SpecialText), b->Text);
      }

      TEST_METHOD(MissingPluginData_IsKeptWhenNoPluginIsLoaded)
      {
         // The same as above, but no plug-in at all is installed when the document is saved again
         TempFile file1, file2;
         {
            DocPluginManager mgr;
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, MakePlugin(_T("B"), SpecialText)));
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         {
            DocPluginManager mgr;
            Assert::IsTrue(LoadDocument(file1.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         auto b = MakePlugin(_T("B"));
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, b));
         Assert::IsTrue(LoadDocument(file2.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
         Assert::AreEqual(1, b->nLoadCalls);
         Assert::AreEqual(std::_tstring(SpecialText), b->Text);
      }

      TEST_METHOD(MissingPluginData_IsDroppedWhenTheFlagIsCleared)
      {
         TempFile file1, file2;
         {
            DocPluginManager mgr;
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"), _T("a"))));
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, MakePlugin(_T("B"), _T("b"))));
            Assert::IsTrue(SaveDocument(file1.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         {
            DocPluginManager mgr;
            mgr.SetSaveMissingPluginDataFlag(FALSE);
            Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"))));
            Assert::IsTrue(LoadDocument(file1.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
            Assert::IsTrue(SaveDocument(file2.Path(), [&](auto* pSave) { mgr.SavePluginData(pSave); return true; }));
         }

         auto b = MakePlugin(_T("B"));
         DocPluginManager mgr;
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginA, MakePlugin(_T("A"))));
         Assert::IsTrue(mgr.AddPlugin(CLSID_PluginB, b));
         Assert::IsTrue(LoadDocument(file2.Path(), [&](auto* pLoad) { mgr.LoadPluginData(pLoad); return true; }));
         Assert::AreEqual(0, b->nLoadCalls);
      }
   };

   TEST_CLASS(TestPersistenceError)
   {
   public:
      TEST_METHOD(LoadReasons)
      {
         using X = WBFL::System::XStructuredLoad;
         auto map = [](X::Reason reason) { return CEAFDocument::GetPersistenceError(X(reason, _T(__FILE__), __LINE__)); };
         Assert::IsTrue(CEAFDocument::PersistenceError::InvalidFormat == map(X::Reason::InvalidFileFormat));
         Assert::IsTrue(CEAFDocument::PersistenceError::InvalidFormat == map(X::Reason::EndOfFile));
         Assert::IsTrue(CEAFDocument::PersistenceError::InvalidFormat == map(X::Reason::MissingProperty));
         Assert::IsTrue(CEAFDocument::PersistenceError::InvalidFormat == map(X::Reason::BadValue));
         Assert::IsTrue(CEAFDocument::PersistenceError::BadVersion == map(X::Reason::BadVersion));
         Assert::IsTrue(CEAFDocument::PersistenceError::AlreadyReported == map(X::Reason::UserDefined)); // the application reported it
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::BadRead));
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::MemoryError));
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::CantInitializeTheParser));
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::Unspecified));
      }

      TEST_METHOD(SaveReasons)
      {
         using X = WBFL::System::XStructuredSave;
         auto map = [](X::Reason reason) { return CEAFDocument::GetPersistenceError(X(reason, _T(__FILE__), __LINE__)); };
         Assert::IsTrue(CEAFDocument::PersistenceError::BadWrite == map(X::Reason::BadWrite));
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::CantInitializeTheParser));
         Assert::IsTrue(CEAFDocument::PersistenceError::Unknown == map(X::Reason::Unspecified));
      }
   };
}
