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

#include <EAF\Agent.h>
#include <EAF\EAFUIIntegration.h>
#include <EAF\EAFProgress.h>
#include <EAF\EAFProjectLog.h>
#include <EAF\EAFStatusCenter.h>
#include <EAF\EAFTransactions.h>
#include <EAF\EAFValidation.h>
#include <EAF\EAFNotification.h>
#include <EAF\StatusCenter.h>
#include <EAF\TxnManager.h>
#include <EAF\ValidationStatus.h>
#include "DisplayUnitsBase.h"
#include <filesystem>
#include <functional>
#include <string>

namespace WBFL::EAF
{
   /// Gives the agents of a HeadlessDocument what CEAFDocProxyAgent gives them in an application, as far as it makes sense without windows.
   /// The interfaces for views, menus, toolbars and accelerator keys aren't there: agents use them in IAgentUIIntegration, which isn't called.
   class HeadlessAgent : public Agent,
      public CProxyIEAFDisplayUnitsEventSink<IEAFDisplayUnitsEventSink>,
      public DisplayUnitsBase,
      public IEAFDocument,
      public IEAFStatusCenter,
      public IEAFTransactions,
      public IEAFValidation,
      public IEAFNotification,
      public IEAFProgress,
      public IEAFProjectLog
   {
   public:
      std::filesystem::path m_File;
      StatusCenter m_StatusCenter;
      TxnManager m_TxnManager;
      ValidationStatus m_ValidationStatus{ m_StatusCenter, m_TxnManager };
      std::function<void(const std::_tstring&)> m_ProgressHandler;
      std::shared_ptr<INotificationService> m_pNotificationService = std::make_shared<LoggingNotificationService>();

      // Agent
      std::_tstring GetName() const override { return _T("HeadlessAgent"); }
      bool RegisterInterfaces() override;
      CLSID GetCLSID() const override;

      // IEAFDisplayUnits
      void SetUnitMode(UnitMode unitMode) override;
      UnitMode GetUnitMode() override { return m_UnitMode; }

      // IEAFDocument
      BOOL IsModified() override { return m_bModified; }
      void SetModified(BOOL bModified) override { m_bModified = bModified; }
      void Save() override;
      void SaveAs(LPCTSTR strPathName, BOOL bReplace) override;
      CString GetFileName() override { return m_File.filename().c_str(); }
      CString GetFileTitle() override { return m_File.stem().c_str(); }
      CString GetFilePath() override { return m_File.c_str(); }
      CString GetFileRoot() override { return m_File.parent_path().c_str(); }
      void UpdateAllViews(CView*, LPARAM, CObject*) override {} // there are none

      // IEAFStatusCenter
      StatusCallbackIDType RegisterCallback(std::shared_ptr<StatusCallback> pCallback) override { return m_StatusCenter.RegisterCallbackItem(pCallback); }
      StatusGroupIDType CreateStatusGroupID() override { return m_StatusCenter.CreateStatusGroupID(); }
      StatusItemIDType Add(std::shared_ptr<StatusItem> pItem) override { return m_StatusCenter.Add(pItem); }
      bool RemoveByID(StatusItemIDType id) override { return m_StatusCenter.RemoveByID(id); }
      bool RemoveByIndex(IndexType index) override { return m_StatusCenter.RemoveByIndex(index); }
      bool RemoveByStatusGroupID(StatusGroupIDType id) override { return m_StatusCenter.RemoveByStatusGroupID(id); }
      std::shared_ptr<StatusItem> FindByID(StatusItemIDType id) override { return m_StatusCenter.FindByID(id); }
      std::shared_ptr<StatusItem> GetByIndex(IndexType index) override { return m_StatusCenter.GetByIndex(index); }
      StatusSeverityType GetSeverity(std::shared_ptr<const StatusItem> pItem) override { return m_StatusCenter.GetSeverity(pItem->GetCallbackID()); }
      StatusSeverityType GetSeverity() override { return m_StatusCenter.GetSeverity(); }
      IndexType Count() override { return m_StatusCenter.Count(); }
      StatusItemIDType Post(StatusGroupIDType groupID, StatusEntry entry) override { return m_StatusCenter.Post(groupID, std::move(entry)); }
      std::vector<StatusItemIDType> GetItems() const override { return m_StatusCenter.GetItems(); }
      StatusEntry GetEntry(StatusItemIDType id) const override { return m_StatusCenter.GetEntry(id); }
      void Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const ResolutionValues& values) override { m_StatusCenter.Resolve(id, resolutionID, values); }
      bool CanRemove(StatusItemIDType id) const override { return m_StatusCenter.CanRemove(id); }
      void Remove(StatusItemIDType id) override { m_StatusCenter.Remove(id); }

      // IEAFTransactions
      void Execute(const Transaction& rTxn) override { m_TxnManager.Execute(rTxn); }
      void Execute(std::unique_ptr<Transaction>&& pTxn) override { m_TxnManager.Execute(std::move(pTxn)); }
      void Undo() override { m_TxnManager.Undo(); }
      void Redo() override { m_TxnManager.Redo(); }
      void Repeat() override { m_TxnManager.Repeat(); }
      bool CanUndo() const override { return m_TxnManager.CanUndo(); }
      bool CanRedo() const override { return m_TxnManager.CanRedo(); }
      bool CanRepeat() const override { return m_TxnManager.CanRepeat(); }
      std::_tstring UndoName() const override { return m_TxnManager.UndoName(); }
      std::_tstring RedoName() const override { return m_TxnManager.RedoName(); }
      std::_tstring RepeatName() const override { return m_TxnManager.RepeatName(); }
      IndexType GetTxnCount() const override { return m_TxnManager.GetTxnCount(); }
      IndexType GetUndoCount() const override { return m_TxnManager.GetUndoCount(); }
      void SetEditTarget(EditTarget* pTarget) override { m_TxnManager.SetEditTarget(pTarget); }
      void JoinEdits(EditTarget& target) override { m_TxnManager.JoinEdits(target); }
      void LeaveEdits(EditTarget& target) override { m_TxnManager.LeaveEdits(target); }

      // IEAFValidation
      WBFL::System::ValidationReport Validate() const override { return m_TxnManager.GetValidationReport(); }

      // IEAFNotification
      INotificationService& GetNotificationService() const override { return *m_pNotificationService; }

      // IEAFProgress: the messages go to whoever asked for them. The gauge isn't shown, and nobody can cancel.
      HRESULT CreateProgressWindow(DWORD, UINT) override { return S_OK; }
      HRESULT Init(short, short, short) override { return S_OK; }
      HRESULT Increment() override { return S_OK; }
      HRESULT UpdateMessage(LPCTSTR msg) override { if (m_ProgressHandler) m_ProgressHandler(msg); return S_OK; }
      HRESULT Continue() override { return S_OK; }
      HRESULT DestroyProgressWindow() override { return S_OK; }

      // IEAFProjectLog
      void LogMessage(WBFL::System::LogSeverity severity, LPCTSTR lpszMsg) override;

   protected:
      const WBFL::Units::IndirectMeasure& GetIndirectMeasure() const override;

   private:
      using Agent::Init;
      UnitMode m_UnitMode = UnitMode::US;
      BOOL m_bModified = FALSE;
   };
}
