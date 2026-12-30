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

// Tests of HeadlessDocument: agents get what they need without an application, files can be saved and opened, and what is wrong
// with a file is told; and RunFileRequest, which turns those errors into text for users.

#include "pch.h"
#include "CppUnitTest.h"
#include <initguid.h>
#include <EAF\HeadlessDocument.h>
#include <EAF\AutoProgress.h>
#include <EAF\ComponentLoader.h>
#include <EAF\ConsoleProgram.h>
#include <EAF\EAFDisplayUnits.h>
#include <EAF\EAFProgress.h>
#include <EAF\EAFReportManager.h>
#include <EAF\EAFStatusCenter.h>
#include <EAF\EAFTransactions.h>
#include <EAF\EAFValidation.h>
#include <EAF\EAFNotification.h>
#include <EAF\EditableInput.h>
#include <EAF\StatusCenter.h>
#include <EAF\TxnManager.h>
#include <ReportManager\ReportBuilder.h>
#include <System\Checks.h>
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>
#include <System\XStructuredLoad.h>
#include <AgentTools.h>
#include <fstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using WBFL::System::ExpectThrow;

namespace EAFUnitTests
{
   namespace
   {
      class HeadlessInput : public EditableInput
      {
      public:
         EditPart<int> Value{ *this, 1 };
         void Validate(WBFL::System::ValidationReport& report) const override { if (Value.Get() < 0) report.AddError(_T("Value"), _T("The value can't be negative")); }
      };

      // {1F7B1B0E-6E0A-4E58-8B53-7E5C1D3A9F01}
      const CLSID CLSID_ValueAgent = { 0x1f7b1b0e, 0x6e0a, 0x4e58, { 0x8b, 0x53, 0x7e, 0x5c, 0x1d, 0x3a, 0x9f, 0x01 } };

      class ValueAgent : public Agent, public IAgentPersist
      {
      public:
         HeadlessInput Input;
         bool& Destroyed;
         EAF_DECLARE_AGENT_DATA;

         explicit ValueAgent(bool& destroyed) : Destroyed(destroyed) { Destroyed = false; }
         ~ValueAgent() { Destroyed = true; }
         std::_tstring GetName() const override { return _T("ValueAgent"); }
         CLSID GetCLSID() const override { return CLSID_ValueAgent; }

         bool Init() override
         {
            EAF_AGENT_INIT;
            GET_IFACE(IEAFTransactions, pTransactions);
            pTransactions->SetEditTarget(&Input);
            GET_IFACE(IEAFReportManager, pReportManager);
            auto pReport = std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("Values"));
            VERIFY(pReportManager->AddReportBuilder(pReport));
            return true;
         }

         Broker::LoadResult Load(WBFL::System::IStructuredLoad* pLoad) override
         {
            GET_IFACE(IEAFProgress, pProgress);
            AutoProgress progress(pProgress);
            pProgress->UpdateMessage(_T("Reading the value"));
            long value;
            if (!pLoad->Property(_T("Value"), &value)) return Broker::LoadResult::Error;
            Input.Value.Load(value);
            return Broker::LoadResult::Success;
         }

         void Save(WBFL::System::IStructuredSave* pSave) override
         {
            pSave->Property(_T("Value"), (long)Input.Value.Get());
         }
      };

      struct Document
      {
         bool AgentDestroyed;
         std::shared_ptr<ValueAgent> pAgent{ std::make_shared<ValueAgent>(AgentDestroyed) };
         HeadlessDocument document;
         explicit Document(Float64 version = 1.0, Float64 lastWithoutProgramVersion = 0.0) : document({ _T("Test"), version, _T("1.2.3"), lastWithoutProgramVersion }, { pAgent }) {}
         HeadlessDocument* operator->() { return &document; }

         void SetValue(int value)
         {
            EditScope edit(pAgent->Input, _T("Set value"));
            pAgent->Input.Value.Edit() = value;
            edit.Commit();
         }
      };

      struct TempFile
      {
         std::filesystem::path Path = std::filesystem::temp_directory_path() / (L"EAFHeadless" + std::to_wstring(::GetCurrentProcessId()) + L".xml");
         TempFile() { std::error_code error; std::filesystem::remove(Path, error); }
         explicit TempFile(const char* text) : TempFile() { std::ofstream(Path) << text; }
         ~TempFile() { std::error_code error; std::filesystem::remove(Path, error); }
      };

      XDocumentFile::Reason OpenAndFail(const std::filesystem::path& file)
      {
         Document document;
         return ExpectThrow<XDocumentFile>([&] { document->Open(file); }).GetReasonCode();
      }
   }

   TEST_CLASS(TestHeadlessDocument)
   {
   public:
      TEST_METHOD(ASavedFileCanBeOpened)
      {
         TempFile file;
         {
            Document document;
            document.SetValue(42);
            document->Save(file.Path);
         }
         Document document;
         document->Open(file.Path);
         Assert::AreEqual(42, document.pAgent->Input.Value.Get());
      }

      TEST_METHOD(ProgressCanBeShown)
      {
         TempFile file;
         Document()->Save(file.Path);
         Document document;
         std::vector<std::_tstring> messages;
         document->SetProgressHandler([&](const std::_tstring& message) { messages.push_back(message); });
         document->Open(file.Path);
         Assert::AreEqual(size_t(1), messages.size());
         Assert::AreEqual(_T("Reading the value"), messages[0].c_str());
      }

      TEST_METHOD(ProgressIsOneLineThatIsOverwritten)
      {
         size_t length = 0;
         Assert::AreEqual(L"Building", FitProgressText(L"Building", 10, length).c_str());
         Assert::AreEqual(L"Rating  ", FitProgressText(L"Rating", 10, length).c_str()); // covers the end of the one before
         Assert::AreEqual(L"A long mes", FitProgressText(L"A long message", 10, length).c_str());
         Assert::AreEqual(L"a b       ", FitProgressText(L"a\nb", 10, length).c_str());
         Assert::AreEqual(L"   ", FitProgressText(L"", 10, length).c_str());
         Assert::AreEqual(size_t(0), length);
      }

      TEST_METHOD(EditsAreInTheUndoList)
      {
         Document document;
         document.SetValue(2);
         Assert::AreEqual(_T("Set value"), document->GetTransactionManager().UndoName().c_str());
         document->GetTransactionManager().Undo();
         Assert::AreEqual(1, document.pAgent->Input.Value.Get());
      }

      TEST_METHOD(ChangesCanBeOneEdit)
      {
         Document document;
         {
            auto edit = document->Edit(_T("Two changes"));
            document.SetValue(2);
            document.SetValue(3);
            ExpectThrow<WBFL::System::XProgrammingError>([&] { document->CreateReport(document->GetReportNames().front()); });
            ExpectThrow<WBFL::System::XProgrammingError>([&] { document->Save(_T("none")); });
            edit.Commit();
         }
         Assert::AreEqual(_T("Two changes"), document->GetTransactionManager().UndoName().c_str());
         document->GetTransactionManager().Undo();
         Assert::AreEqual(1, document.pAgent->Input.Value.Get());

         {
            const auto trial = document->Edit(_T("Try it"));
            document.SetValue(4);
         }
         Assert::AreEqual(1, document.pAgent->Input.Value.Get());
      }

      TEST_METHOD(VersionsAreComparedByNumber)
      {
         Assert::IsTrue(IsNewerVersion(_T("10.0.0"), _T("9.1.0")));
         Assert::IsTrue(IsNewerVersion(_T("9.1.0.5"), _T("9.1")));
         Assert::IsFalse(IsNewerVersion(_T("9.1.0"), _T("9.1")));
         Assert::IsFalse(IsNewerVersion(_T("4.0.9"), _T("4.0.11")));
         Assert::IsFalse(IsNewerVersion(_T(""), _T("1.0")));
         Assert::IsFalse(IsNewerVersion(_T(""), _T("")));
      }

      TEST_METHOD(MessagesForTheUser_GoToTheHost)
      {
         class Recorder : public INotificationService
         {
         public:
            std::vector<std::_tstring> Messages;
            bool CanAsk() const override { return false; }
            void Notify(NotificationSeverity, const std::_tstring& message) override { Messages.push_back(message); }
            IndexType Ask(const std::_tstring&, const std::vector<std::_tstring>&, IndexType defaultChoice) override { return defaultChoice; }
         };

         Document document;
         GET_IFACE2(document->GetBroker(), IEAFNotification, pNotification);
         Assert::IsFalse(pNotification->GetNotificationService().CanAsk()); // there is no user

         const auto recorder = std::make_shared<Recorder>();
         document->SetNotificationService(recorder);
         pNotification->GetNotificationService().Notify(NotificationSeverity::Warning, _T("message"));
         Assert::AreEqual(size_t(1), recorder->Messages.size());
         ExpectThrow<WBFL::System::XProgrammingError>([&] { document->SetNotificationService(nullptr); });
      }

      TEST_METHOD(TheProblemsOfEveryOwnerAreListed)
      {
         HeadlessInput extension; // before the document, which has it until it is destroyed
         Document document;
         GET_IFACE2(document->GetBroker(), IEAFTransactions, pTransactions);
         GET_IFACE2(document->GetBroker(), IEAFValidation, pValidation);
         pTransactions->JoinEdits(extension);
         extension.Value.Load(-1); // as from a file that has problems
         document.pAgent->Input.Value.Load(-1);
         Assert::AreEqual(IndexType(2), pValidation->Validate().GetCount());
         Assert::AreEqual(IndexType(2), document->Validate().GetCount());

         auto& statusCenter = document->GetStatusCenter();
         Assert::AreEqual(IndexType(0), statusCenter.Count());
         document.SetValue(2); // any edit lists the problems that are left
         Assert::AreEqual(IndexType(1), statusCenter.Count());
         Assert::AreEqual(_T("The value can't be negative"), statusCenter.GetEntry(statusCenter.GetItems().front()).Finding.Message.c_str());
         Assert::IsTrue(StatusSeverityType::Error == statusCenter.GetSeverity());

         const auto id = statusCenter.GetItems().front();
         document.SetValue(3); // the same problems: the list isn't touched
         Assert::AreEqual(id, statusCenter.GetItems().front());

         document->GetTransactionManager().Execute(*extension.Value.CreateTransaction(_T("Correct it"), 5));
         Assert::AreEqual(IndexType(0), statusCenter.Count());
         document->GetTransactionManager().Undo();
         Assert::AreEqual(IndexType(1), statusCenter.Count());
      }

      TEST_METHOD(AFileWithProblemsOpensAndTheyAreListed)
      {
         const auto file = std::filesystem::temp_directory_path() / _T("EAFUnitTests_problems.xml");
         {
            Document document;
            document.pAgent->Input.Value.Load(-1);
            document->Save(file);
         }
         Document document;
         document->Open(file);
         Assert::AreEqual(IndexType(1), document->GetStatusCenter().Count());
         std::filesystem::remove(file);
      }

      TEST_METHOD(EachDocumentHasItsOwnUnitsAndStatusCenter)
      {
         Document a, b;
         a->SetUnitMode(UnitMode::SI);
         GET_IFACE2(a->GetBroker(), IEAFDisplayUnits, pUnitsA);
         GET_IFACE2(b->GetBroker(), IEAFDisplayUnits, pUnitsB);
         Assert::AreEqual(_T("m"), pUnitsA->GetSpanLengthUnit().UnitOfMeasure.UnitTag().c_str());
         Assert::AreEqual(_T("ft"), pUnitsB->GetSpanLengthUnit().UnitOfMeasure.UnitTag().c_str());
         Assert::IsTrue(&a->GetStatusCenter() != &b->GetStatusCenter());
         Assert::AreEqual(IndexType(0), a->GetStatusCenter().Count());
      }

      TEST_METHOD(ReportsCanBeCreated)
      {
         Document document;
         Assert::AreEqual(size_t(1), document->GetReportNames().size());
         Assert::IsNotNull(document->CreateReport(_T("Values")).get());
      }

      TEST_METHOD(TheAgentsAreDestroyedWithTheDocument)
      {
         bool destroyed = false;
         {
            HeadlessDocument document({ _T("Test"), 1.0, _T("1.2.3") }, { std::make_shared<ValueAgent>(destroyed) });
            Assert::IsFalse(destroyed);
         }
         Assert::IsTrue(destroyed); // no circular references
      }

      TEST_METHOD(AFileThatCantBeUsedTellsWhy)
      {
         using Reason = XDocumentFile::Reason;
         Assert::IsTrue(Reason::NotFound == OpenAndFail(L"C:\\No such folder\\file.xml"));
         Assert::IsTrue(Reason::CantOpen == OpenAndFail(std::filesystem::temp_directory_path()));
         Assert::IsTrue(Reason::WrongFormat == OpenAndFail(TempFile("not XML").Path));
         Assert::IsTrue(Reason::CantLoad == OpenAndFail(TempFile("<?xml version=\"1.0\"?><Test version=\"1.0\"><Version>1</Version><Broker version=\"1.0\"><Agent version=\"1.0\"><CLSID>{1F7B1B0E-6E0A-4E58-8B53-7E5C1D3A9F01}</CLSID></Agent></Broker></Test>").Path));
      }

      TEST_METHOD(AFileOfAnotherProgramOrANewerVersionIsRefused)
      {
         using WBFL::System::XStructuredLoad;
         TempFile file;
         Document(2.0)->Save(file.Path);
         Document document;
         auto e = ExpectThrow<XStructuredLoad>([&] { document->Open(file.Path); });
         Assert::IsTrue(XStructuredLoad::Reason::BadVersion == e.GetReasonCode());

         TempFile other("<?xml version=\"1.0\"?><Other version=\"1.0\"></Other>");
         Document document2;
         e = ExpectThrow<XStructuredLoad>([&] { document2->Open(other.Path); });
         Assert::IsTrue(XStructuredLoad::Reason::InvalidFileFormat == e.GetReasonCode());
      }

      TEST_METHOD(AFileThatCantBeRead_OfANewerProgram_IsReportedAsThat)
      {
         // the same file as CantLoad, but saved by version 9
         TempFile file("<?xml version=\"1.0\"?><Test version=\"1.0\"><Version>9.0.0</Version><Broker version=\"1.0\"><Agent version=\"1.0\"><CLSID>{1F7B1B0E-6E0A-4E58-8B53-7E5C1D3A9F01}</CLSID></Agent></Broker></Test>");
         Document document;
         const auto e = ExpectThrow<WBFL::System::XStructuredLoad>([&] { document->Open(file.Path); });
         Assert::IsTrue(WBFL::System::XStructuredLoad::Reason::BadVersion == e.GetReasonCode());
      }

      TEST_METHOD(OldFilesCanBeWithoutTheProgramVersion)
      {
         using WBFL::System::XStructuredLoad;
         TempFile file;
         {
            Document document;
            document.SetValue(42);
            document->Save(file.Path);
         }
         std::string text;
         {
            std::ifstream stream(file.Path);
            text.assign(std::istreambuf_iterator<char>(stream), {});
         }
         const std::string version("<Version>1.2.3</Version>");
         const auto position = text.find(version);
         Assert::IsTrue(position != std::string::npos);
         std::ofstream(file.Path) << text.erase(position, version.size());

         Document document(1.0, 1.0);
         document->Open(file.Path);
         Assert::AreEqual(42, document.pAgent->Input.Value.Get());

         Document strict; // by default the version must be there
         Assert::IsTrue(XStructuredLoad::Reason::InvalidFileFormat == ExpectThrow<XStructuredLoad>([&] { strict->Open(file.Path); }).GetReasonCode());

         Document newer(1.0, 0.9); // the file is newer than those that can be without it
         Assert::IsTrue(XStructuredLoad::Reason::InvalidFileFormat == ExpectThrow<XStructuredLoad>([&] { newer->Open(file.Path); }).GetReasonCode());
      }

      TEST_METHOD(AFileThatCantBeWrittenTellsWhy)
      {
         Document document;
         auto e = ExpectThrow<XDocumentFile>([&] { document->Save(L"C:\\No such folder\\file.xml"); });
         Assert::IsTrue(XDocumentFile::Reason::CantSave == e.GetReasonCode());
      }

      TEST_METHOD(AValueThatIsNotANumberIsNamedForTheUser)
      {
         const auto error = RunFileRequest(_T("Test"), _T("save"), L"file.xml", []
         {
            WBFL::System::XStructuredSave e(WBFL::System::XStructuredSave::Reason::BadValue, _T(__FILE__), __LINE__);
            e.AddContext(_T("units"), _T("Bridge > Span"));
            e.AddContext(_T("property"), _T("Length"));
            throw e;
         });
         Assert::AreEqual(std::_tstring(_T("file.xml wasn't saved, because the value of Length isn't a valid number (Bridge > Span). Correct the value and save again.")), error->UserMessage);
      }

      TEST_METHOD(RunFileRequestTellsTheUserWhatWentWrong)
      {
         Assert::IsFalse(RunFileRequest(_T("Test"), _T("nothing"), L"a.xml", [] {}).has_value());

         const std::filesystem::path file = L"C:\\No such folder\\file.xml";
         Document document;
         auto error = RunFileRequest(_T("Test"), _T("open"), file, [&] { document->Open(file); });
         Assert::AreEqual(_T("An error occurred while opening C:\\No such folder\\file.xml (the file was not found)"), error->UserMessage.c_str());
         Assert::IsFalse(error->Details.empty());

         error = RunFileRequest(_T("Test"), _T("save"), file, [&] { document->Save(file); });
         Assert::AreEqual(_T("An error occurred while saving C:\\No such folder\\file.xml (the file could not be written)"), error->UserMessage.c_str());

         // a fault in the program goes on
         ExpectThrow<WBFL::System::XProgrammingError>([&] { RunFileRequest(_T("Test"), _T("fault"), file, [] { PRECONDITION(false); }); });
      }

      TEST_METHOD(AMissingAgentIsAnIncompleteInstallation)
      {
         const CATID category = { 0x1f7b1b0e, 0x6e0a, 0x4e58, { 0x8b, 0x53, 0x7e, 0x5c, 0x1d, 0x3a, 0x9f, 0x02 } };
         ExpectThrow<XComponent>([&] { LoadAgents(category, { std::filesystem::temp_directory_path() }); }); // none at all

         ComponentManager::GetInstance().RegisterComponent(_T("Missing"), CLSID_ValueAgent, _T("NoSuchAgent.dll"), category);
         auto e = ExpectThrow<XComponent>([&] { LoadAgents(category, { std::filesystem::temp_directory_path() }); });
         Assert::IsTrue(XComponent::Reason::NoFactory == e.GetReasonCode());
      }
   };
}
