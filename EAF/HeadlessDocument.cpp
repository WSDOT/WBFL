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

#include "stdafx.h"
#include <EAF\HeadlessDocument.h>
#include <EAF\ComponentManager.h>
#include <EAF\EAFDocument.h>
#include <EAF\EAFReportManager.h>
#include <EAF\SafeSave.h>
#include "HeadlessAgent.h"
#include "ReportManagerAgent.h"
#include <ReportManager\ReportFile.h>
#include <System\Checks.h>
#include <System\FileStream.h>
#include <System\Logger.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include "AgentTools.h"
#include <format>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>

using namespace WBFL::EAF;

#define THROW_DOCUMENTFILE(reason, file) WBFL_THROW(XDocumentFile, reason, { { _T("file"), (file).wstring() } })

namespace
{
   void AddAgent(Broker& broker, const std::shared_ptr<Agent>& pAgent)
   {
      PRECONDITION_NOT_NULL(pAgent);
      const auto [bAdded, error] = broker.AddAgent(pAgent);
      PRECONDITIONX(bAdded, error.reason.c_str()); // two agents with the same ID, or an agent that isn't written right
   }

   // the XML reader's error for other files, such as those of old versions, wouldn't tell that
   bool IsXmlFile(std::istream& file)
   {
      char buffer[8];
      file.read(buffer, sizeof(buffer)); // a shorter file is all right; gcount has what was read
      std::string_view start(buffer, static_cast<std::size_t>(file.gcount()));

      if (start.starts_with("\xEF\xBB\xBF")) // UTF-8 byte order mark
         start.remove_prefix(3);

      using namespace std::string_view_literals;
      return start.starts_with("<?xml")
         || start.starts_with("\xFF\xFE<\0"sv)  // UTF-16
         || start.starts_with("\xFE\xFF\0<"sv); // UTF-16, big endian
   }
}

std::_tstring XDocumentFile::GetReasonText() const
{
   switch (GetReasonCode())
   {
   case Reason::NotFound:    return _T("The file doesn't exist");
   case Reason::CantOpen:    return _T("The file can't be opened");
   case Reason::WrongFormat: return _T("The file isn't XML");
   case Reason::CantLoad:    return _T("An agent can't read its data in the file");
   case Reason::CantSave:    return _T("The file can't be written");
   }
   return XBaseT::GetReasonText();
}

bool WBFL::EAF::IsNewerVersion(const std::_tstring& version, const std::_tstring& thanVersion)
{
   std::_tistringstream a(version), b(thanVersion);
   const auto next = [](std::_tistringstream& stream)
   {
      unsigned long number = 0;
      stream >> number; // 0 if there is none, or it isn't a number
      stream.ignore((std::numeric_limits<std::streamsize>::max)(), _T('.'));
      return number;
   };
   while (a || b)
   {
      const auto x = next(a), y = next(b);
      if (x != y) return y < x;
   }
   return false;
}

HeadlessDocument::HeadlessDocument(DocumentFormat format, const std::vector<std::shared_ptr<Agent>>& agents) :
   m_Format(std::move(format)), m_pAgent(std::make_shared<HeadlessAgent>()), m_pBroker(std::make_shared<Broker>(std::make_shared<BrokerChecker>()))
{
   m_pBroker->MakeCurrent(); // before the agents start: they may use EAFGetBroker
   try
   {
      AddAgent(*m_pBroker, m_pAgent);
      AddAgent(*m_pBroker, std::make_shared<ReportManagerAgent>());
      for (const auto& pAgent : agents)
         AddAgent(*m_pBroker, pAgent);

      m_pBroker->InitAgents();
      m_pBroker->Integrate(false, true, false, false);

      m_pAgent->m_TxnManager.SetCommitHandler([pAgent = m_pAgent.get()] { pAgent->m_ValidationStatus.Update(); });
      m_pAgent->m_ValidationStatus.Update();
   }
   catch (...) // conformance: rethrown. The broker and its agents have each other until the broker is shut down.
   {
      m_pAgent->SetEditTarget(nullptr);
      m_pBroker->ShutDown();
      throw;
   }
}

HeadlessDocument::~HeadlessDocument()
{
   m_pAgent->m_TxnManager.Clear();
   m_pAgent->SetEditTarget(nullptr); // the target is in an agent
   m_pBroker->RemoveIntegration();
   m_pBroker->ShutDown();
}

void HeadlessDocument::Open(const std::filesystem::path& file)
{
   PRECONDITION(!m_bFileRead); // agents are only asked once to load their data, as in an application

   std::error_code error;
   if (!std::filesystem::exists(file, error))
      THROW_DOCUMENTFILE(NotFound, file);
   {
      std::ifstream stream(file, std::ios::binary);
      if (std::filesystem::is_directory(file, error) || !stream)
         THROW_DOCUMENTFILE(CantOpen, file);
      if (!IsXmlFile(stream))
         THROW_DOCUMENTFILE(WrongFormat, file);
   }

   WBFL::System::FileStream stream;
   if (!stream.open(file.c_str()))
      THROW_DOCUMENTFILE(CantOpen, file);

   m_bFileRead = true;
   m_pAgent->m_File = std::filesystem::absolute(file, error);

   WBFL::System::StructuredLoadXml load;
   load.BeginLoad(&stream);
   if (!load.BeginUnit(m_Format.RootName.c_str()))
      THROW_LOAD(InvalidFileFormat, (&load));
   if (m_Format.RootVersion < load.GetVersion())
      THROW_LOAD(BadVersion, (&load));

   std::_tstring version(_T("that isn't in the file"));
   if (m_Format.LastRootVersionWithoutProgramVersion < load.GetVersion() && !load.Property(_T("Version"), &version))
      THROW_LOAD(InvalidFileFormat, (&load));
   WBFL_LOG(_T("EAF.HeadlessDocument"), Info, _T("Opening {}, saved with version {}"), m_pAgent->m_File.wstring(), version);

   try
   {
      if (m_pBroker->Load(&load) == Broker::LoadResult::Error)
         THROW_DOCUMENTFILE(CantLoad, file);
   }
   catch (const WBFL::System::XBase& e)
   {
      // Data that a newer program wrote can look wrong in many ways. The reason to tell is the version.
      const auto* pLoadError = dynamic_cast<const WBFL::System::XStructuredLoad*>(&e);
      const bool isLoadError = pLoadError || dynamic_cast<const XDocumentFile*>(&e);
      const bool isVersionError = pLoadError && pLoadError->GetReasonCode() == WBFL::System::XStructuredLoad::Reason::BadVersion;
      if (isLoadError && !isVersionError && IsNewerVersion(version, m_Format.ProgramVersion))
      {
         WBFL::System::Logger::Exception(_T("EAF.HeadlessDocument"), e, WBFL::System::LogSeverity::Warning);
         THROW_LOAD(BadVersion, (&load));
      }
      throw;
   }

   m_pAgent->m_ValidationStatus.Update(); // a file with problems opens, and the Status Center lists them
   m_pAgent->SetModified(FALSE);
}

void HeadlessDocument::Save(const std::filesystem::path& file)
{
   PRECONDITIONX(!IsEditing(), _T("A file can't be saved while an edit is open"));

   const auto result = SafeSave(file, [&](const std::filesystem::path& temporaryFile)
   {
      WBFL::System::FileStream stream;
      if (!stream.open(temporaryFile.c_str(), false))
         return false;

      WBFL::System::StructuredSaveXml save;
      save.BeginSave(&stream);
      save.BeginUnit(m_Format.RootName.c_str(), m_Format.RootVersion);
      save.Property(_T("Version"), m_Format.ProgramVersion.c_str());
      if (!m_pBroker->Save(&save))
         return false;
      save.EndUnit();
      save.EndSave();
      return true;
   });
   if (result != SafeSaveResult::Saved)
      THROW_DOCUMENTFILE(CantSave, file);

   std::error_code error;
   m_pAgent->m_File = std::filesystem::absolute(file, error);
   m_pAgent->SetModified(FALSE);
}

EditScope HeadlessDocument::Edit(std::_tstring name) const
{
   auto* pTarget = m_pAgent->m_TxnManager.GetEditTarget();
   PRECONDITIONX(pTarget != nullptr, _T("None of the agents has input that is edited in edit scopes"));
   return EditScope(*pTarget, std::move(name));
}

bool HeadlessDocument::IsEditing() const
{
   const auto* pTarget = m_pAgent->m_TxnManager.GetEditTarget();
   return pTarget && pTarget->IsEditing();
}

WBFL::System::ValidationReport HeadlessDocument::Validate() const { return m_pAgent->Validate(); }
StatusCenter& HeadlessDocument::GetStatusCenter() const { return m_pAgent->m_StatusCenter; }
TxnManager& HeadlessDocument::GetTransactionManager() const { return m_pAgent->m_TxnManager; }
UnitMode HeadlessDocument::GetUnitMode() const { return m_pAgent->GetUnitMode(); }
void HeadlessDocument::SetUnitMode(UnitMode unitMode) { m_pAgent->SetUnitMode(unitMode); }

void HeadlessDocument::SetProgressHandler(std::function<void(const std::_tstring&)> handler) { m_pAgent->m_ProgressHandler = std::move(handler); }

void HeadlessDocument::SetNotificationService(std::shared_ptr<INotificationService> pService)
{
   PRECONDITION_NOT_NULL(pService);
   m_pAgent->m_pNotificationService = std::move(pService);
}

std::vector<std::_tstring> HeadlessDocument::GetReportNames() const
{
   GET_IFACE(IEAFReportManager, pReportManager);
   return pReportManager->GetReportNames();
}

std::shared_ptr<WBFL::Reporter::Report> HeadlessDocument::CreateReport(const std::_tstring& name) const
{
   PRECONDITIONX(!IsEditing(), _T("A report can't be created while an edit is open"));

   GET_IFACE(IEAFReportManager, pReportManager);
   const auto pBuilder = pReportManager->FindReportBuilder(name);
   PRECONDITION_NOT_NULL(pBuilder);
   return pBuilder->CreateReport(pBuilder->GetReportSpecificationBuilder()->CreateDefaultReportSpec(pBuilder->GetReportDescription()));
}

std::_tstring WBFL::EAF::GetReportFileErrorMessage(const WBFL::ReportMgr::XReportFile& e)
{
   using Reason = WBFL::ReportMgr::XReportFile::Reason;
   switch (e.GetReasonCode())
   {
   case Reason::CantWrite:
      return _T("It may be open in another program, the disk may be full, or you may not have permission to write to this location.");
   case Reason::NoBrowser:
      return _T("A PDF file needs the Microsoft Edge WebView2 Runtime, which isn't installed on this computer. Install it from Microsoft's web site, or write an HTML file.");
   case Reason::BrowserFailed:
      return _T("The Microsoft Edge WebView2 Runtime, which makes PDF files, doesn't work on this computer. Repair or update it, or write an HTML file.");
   case Reason::EquationsNotShown:
      return _T("The report has equations. They are drawn with MathJax, which is read from the internet (cdn.jsdelivr.net), and it couldn't be read. Check the internet connection and that a firewall doesn't block that address, or write an HTML file.");
   case Reason::TimedOut:
      return _T("The PDF file wasn't ready in time. The computer or the internet connection may be busy. Try it again, or write an HTML file.");
   }
   CHECK(false); // a reason without a text
   return _T("The log has more information.");
}

namespace
{
   std::_tstring GetOpenMessage(const std::filesystem::path& file, CEAFDocument::PersistenceError error)
   {
      return std::format(_T("An error occurred while opening {} ({})"), file.wstring(), CEAFDocument::GetPersistenceErrorText(error));
   }

   std::_tstring GetSaveMessage(const std::filesystem::path& file, CEAFDocument::PersistenceError error)
   {
      return std::format(_T("An error occurred while saving {} ({})"), file.wstring(), CEAFDocument::GetPersistenceErrorText(error));
   }

   std::_tstring GetFileMessage(const XDocumentFile& e, const std::filesystem::path& file)
   {
      using Reason = XDocumentFile::Reason;
      using Error = CEAFDocument::PersistenceError;
      switch (e.GetReasonCode())
      {
      case Reason::NotFound:    return GetOpenMessage(file, Error::FileNotFound);
      case Reason::CantOpen:    return GetOpenMessage(file, Error::CantOpen);
      case Reason::WrongFormat:
      case Reason::CantLoad:    return GetOpenMessage(file, Error::InvalidFormat);
      case Reason::CantSave:    return GetSaveMessage(file, Error::BadWrite);
      }
      CHECK(false); // a reason without a text
      return GetOpenMessage(file, Error::Unknown);
   }

   template <class Exception>
   RequestError LogRejection(const std::_tstring& category, const Exception& e, std::_tstring message)
   {
      WBFL::System::Logger::Exception(category.c_str(), e, WBFL::System::LogSeverity::Warning);
      return { std::move(message), e.GetErrorMessage() };
   }
}

std::optional<RequestError> WBFL::EAF::RunFileRequest(const std::_tstring& category, const std::_tstring& operation, const std::filesystem::path& file, const std::function<void()>& request)
{
   WBFL::System::LogScope scope(operation);
   try
   {
      request();
      return std::nullopt;
   }
   catch (const XDocumentFile& e)
   {
      return LogRejection(category, e, GetFileMessage(e, file));
   }
   catch (const WBFL::System::XStructuredLoad& e)
   {
      return LogRejection(category, e, GetOpenMessage(file, CEAFDocument::GetPersistenceError(e)));
   }
   catch (const WBFL::System::XStructuredSave& e)
   {
      if (e.GetReasonCode() == WBFL::System::XStructuredSave::Reason::BadValue)
         return LogRejection(category, e, CEAFDocument::GetBadValueText(file.c_str(), e));
      return LogRejection(category, e, GetSaveMessage(file, CEAFDocument::GetPersistenceError(e)));
   }
   catch (const WBFL::ReportMgr::XReportFile& e)
   {
      return LogRejection(category, e, std::format(_T("{} can't be written. {}"), file.wstring(), GetReportFileErrorMessage(e)));
   }
   catch (const XComponent& e)
   {
      return LogRejection(category, e, _T("A file that is installed with the program is missing or can't be used. The log has its name. Repair the installation."));
   }
}
