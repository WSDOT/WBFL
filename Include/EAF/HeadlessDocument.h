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

#pragma once

/// \file HeadlessDocument.h
/// Using a broker and its agents without an EAF application: in command line programs, scripts, servers and unit tests

#include <EAF\EAFExp.h>
#include <EAF\Agent.h>
#include <EAF\Broker.h>
#include <EAF\EditScope.h>
#include <EAF\EAFTypes.h>
#include <Reporter\Report.h>
#include <ReportManager\ReportFile.h>
#include <System\Exception.h>
#include <System\ValidationReport.h>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251 4275) // std members and the template base class of exported classes

namespace WBFL::EAF
{
   class HeadlessAgent;
   class INotificationService;
   class StatusCenter;
   class TxnManager;

   /// Reasons for XDocumentFile
   enum class XDocumentFileReason
   {
      NotFound,    ///< The file doesn't exist; context: file
      CantOpen,    ///< The file can't be opened; context: file
      WrongFormat, ///< The file isn't XML; context: file
      CantLoad,    ///< An agent can't read its data in the file. The log has more; context: file
      CantSave     ///< The file can't be written; context: file
   };

   /// The file of a HeadlessDocument can't be used. Errors inside a file can also be WBFL::System::XStructuredLoad.
   class EAFCLASS XDocumentFile : public WBFL::System::XBaseT<XDocumentFile, XDocumentFileReason>
   {
   public:
      using Reason = XDocumentFileReason;
      using XBaseT::XBaseT;

      std::_tstring GetReasonText() const override;
   };

   /// What the files of a kind of document have around the data of the agents
   struct DocumentFormat
   {
      std::_tstring RootName;       ///< The name of the outer unit, such as XBeamRate
      Float64 RootVersion = 1.0;    ///< The newest version of the outer unit that can be read
      std::_tstring ProgramVersion; ///< The version of the program, which is saved in the file

      /// Files whose outer unit has this version or an older one don't have the version of the program that saved them. By default all
      /// files must have it.
      Float64 LastRootVersionWithoutProgramVersion = 0.0;
   };

   /// Returns true if a version of a program, such as "9.1.0", is newer than another one. The numbers are compared one by one, and one
   /// that is missing is 0. When a file can't be read, this tells if the reason can be that a newer program saved it.
   bool EAFFUNC IsNewerVersion(const std::_tstring& version, const std::_tstring& thanVersion);

   /// A document without windows: a broker with an application's agents, one file, a Status Center, an Undo list and reports.
   ///
   /// The agents must not use the EAF application, its main frame or its document, and get everything from the broker. They are asked to
   /// integrate with reporting, but not with the user interface, graphing or documentation.
   ///
   /// Create one for each file. Documents don't share data, except what an application keeps for the whole program.
   class EAFCLASS HeadlessDocument
   {
   public:
      /// \param agents The application's agents. LoadAgents creates those in the manifests.
      HeadlessDocument(DocumentFormat format, const std::vector<std::shared_ptr<Agent>>& agents);
      ~HeadlessDocument();
      HeadlessDocument(const HeadlessDocument&) = delete;
      HeadlessDocument& operator=(const HeadlessDocument&) = delete;

      /// Reads a file. A document reads one file; if that fails it can't be used any more.
      /// \throws XDocumentFile or WBFL::System::XStructuredLoad if the file can't be used
      void Open(const std::filesystem::path& file);

      /// Writes a file. A file that existed before hasn't changed if this fails. An edit must not be open.
      /// \throws XDocumentFile or WBFL::System::XStructuredSave if the file can't be written
      void Save(const std::filesystem::path& file);

      const std::shared_ptr<Broker>& GetBroker() const { return m_pBroker; }
      /// Starts an edit that makes several changes into one: they are checked together, and are one step in the Undo list. Nothing is kept
      /// without a Commit.
      ///
      ///    auto edit = document.Edit(_T("Shift piers"));
      ///    ... change the input through the interfaces of the broker ...
      ///    edit.Commit();
      EditScope Edit(std::_tstring name) const;

      /// Checks all of the input, that of every agent, and returns everything that is wrong or unusual. The Status Center lists the same.
      WBFL::System::ValidationReport Validate() const;

      StatusCenter& GetStatusCenter() const;
      TxnManager& GetTransactionManager() const;

      UnitMode GetUnitMode() const;
      void SetUnitMode(UnitMode unitMode);

      /// Sets what gets the messages about the progress of long operations, as a progress window would show them. Without it, they aren't
      /// shown. It is called in the thread that does the work, often many times, and must not throw.
      void SetProgressHandler(std::function<void(const std::_tstring& message)> handler);

      /// Sets what gets the messages and questions for the user, before the file is opened. Without it, messages are logged and questions
      /// take their default answers.
      void SetNotificationService(std::shared_ptr<INotificationService> pService);

      std::vector<std::_tstring> GetReportNames() const;

      /// Creates a report with all of its chapters. The name must be one that GetReportNames has. An edit must not be open: the input may be
      /// incomplete part way through.
      std::shared_ptr<WBFL::Reporter::Report> CreateReport(const std::_tstring& name) const;

   private:
      DocumentFormat m_Format;
      std::shared_ptr<HeadlessAgent> m_pAgent;
      std::shared_ptr<Broker> m_pBroker;
      bool m_bFileRead = false;

      bool IsEditing() const;
   };

   /// Returns the text users see if a report can't be written
   EAFFUNC std::_tstring GetReportFileErrorMessage(const WBFL::ReportMgr::XReportFile& e);

   /// Why a request, such as opening a file, wasn't done
   struct RequestError
   {
      std::_tstring UserMessage; ///< for the user
      std::_tstring Details;     ///< for the developer. They are in the log too.
   };

   /// Runs a request that works on a file, and turns the errors that users can do something about into text: those of files, reports and an
   /// incomplete installation. They are logged as warnings. This is the one place where that is done for programs without windows. Anything
   /// else that is thrown isn't caught: it is a fault in the program.
   /// \param category The category for the log, such as XBR.Command
   /// \param operation What is done, for the log
   /// \param file The file that is worked on, for the messages
   /// \param request Does the work
   /// \return nothing if the request was done
   EAFFUNC std::optional<RequestError> RunFileRequest(const std::_tstring& category, const std::_tstring& operation, const std::filesystem::path& file, const std::function<void()>& request);
}

#pragma warning(pop)
