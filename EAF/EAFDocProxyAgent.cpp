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

// EAFDocProxyAgent.cpp: implementation of the CEAFDocProxyAgent class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "EAFDocProxyAgent.h"
#include "StatusEntryDlg.h"

#include <EAF\StatusCenter.h>

#include "AgentTools.h"
#include <iostream>

// TODO: Fix the unit mode events
// The App class needs to have a generic connection point for firing unit mode events
// this Agent needs to sink the event and fire it through the IDisplayUnitEventSink interface
//
// Need persistence of unit mode

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CEAFDocProxyAgent::CEAFDocProxyAgent(CEAFBrokerDocument* pDoc, CEAFMainFrame* pFrame) :
   m_pDoc(pDoc), m_pMainFrame(pFrame)
{
   CEAFApp* pApp = EAFGetApp();
   pApp->AddUnitModeListener(this);
}

CEAFMainFrame* CEAFDocProxyAgent::GetMainFrame()
{
   return m_pMainFrame;
}

//////////////////////////////////////////
// Agent
bool CEAFDocProxyAgent::Init()
{
   EAF_AGENT_INIT;

   m_CommandLineDisplayMode = EAFGetApp()->GetCommandLineMode();

   m_pDoc->GetStatusCenter().SetEntryWindow([this](StatusItemIDType id) { ShowStatusEntry(m_pDoc->GetStatusCenter(), m_InputWindows, id); });
   return true;
}

bool CEAFDocProxyAgent::RegisterInterfaces()
{
   EAF_AGENT_REGISTER_INTERFACES;

   REGISTER_INTERFACE(IEAFViewRegistrar);
   REGISTER_INTERFACE(IEAFMainMenu);
   REGISTER_INTERFACE(IEAFToolbars);
   REGISTER_INTERFACE(IEAFDocument);
   REGISTER_INTERFACE(IEAFAcceleratorTable);
   REGISTER_INTERFACE(IEAFDisplayUnits);
   REGISTER_INTERFACE(IEAFStatusCenter);
   REGISTER_INTERFACE(IEAFInputWindows);
   REGISTER_INTERFACE(IEAFTransactions);
   REGISTER_INTERFACE(IEAFValidation);
   REGISTER_INTERFACE(IEAFNotification);
   REGISTER_INTERFACE(IEAFProjectLog);
   REGISTER_INTERFACE(IEAFProgress);

   return true;
}


bool CEAFDocProxyAgent::ShutDown()
{
   EAF_AGENT_SHUTDOWN;

   CEAFApp* pApp = EAFGetApp();
   pApp->RemoveUnitModeListener(this);

   m_pProgressWindow.reset();

   if (m_CommandLineDisplayMode == CEAFCommandLineInfo::cldEchoProgress)
   {
      // echo message when app is finished
      std::cout << "Finished." << std::endl;
   }
   m_pDoc->GetStatusCenter().SetEntryWindow(nullptr);
   m_InputWindows.Clear(); // the functions belong to agents that are shut down
   return true;
}

CLSID CEAFDocProxyAgent::GetCLSID() const
{
   return CLSID_EAFDocProxyAgent;
}

///////////////////////////////////////////////////////
// IEAFViewRegistrar
long CEAFDocProxyAgent::RegisterView(UINT nResourceID, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback,CRuntimeClass* pFrameClass,CRuntimeClass* pViewClass,HMENU hSharedMenu,int maxViewCount)
{
   return m_pDoc->RegisterView(nResourceID,pCallback,pFrameClass,pViewClass,hSharedMenu,maxViewCount);
}

void CEAFDocProxyAgent::RemoveView(long key)
{
   m_pDoc->RemoveView(key);
}

CView* CEAFDocProxyAgent::CreateView(long key,LPVOID pData)
{
   return m_pDoc->CreateView(key,pData);
}

void CEAFDocProxyAgent::UpdateRegisteredView(long key,CView* pSender,LPARAM lHint,CObject* pHint)
{
   m_pDoc->UpdateRegisteredView(key,pSender,lHint,pHint);
}

std::vector<CView*> CEAFDocProxyAgent::GetRegisteredView(long key)
{
   return m_pDoc->GetRegisteredView(key);
}

///////////////////////////////////////////////////////
// IEAFMainMenu
std::shared_ptr<WBFL::EAF::Menu> CEAFDocProxyAgent::GetMainMenu()
{
   return m_pDoc->GetMainMenu();
}

std::shared_ptr<WBFL::EAF::Menu> CEAFDocProxyAgent::CreateContextMenu()
{
   return WBFL::EAF::Menu::CreateContextMenu(m_pDoc->GetPluginCommandManager());
}

///////////////////////////////////////////////////////
// IEAFToolbars
UINT CEAFDocProxyAgent::CreateToolBar(LPCTSTR lpszName)
{
   return m_pDoc->CreateToolBar(lpszName);
}

std::shared_ptr<WBFL::EAF::ToolBar> CEAFDocProxyAgent::GetToolBar(UINT toolbarID)
{
   return m_pDoc->GetToolBar(toolbarID);
}

void CEAFDocProxyAgent::DestroyToolBar(UINT toolbarID)
{
   m_pDoc->DestroyToolBar(toolbarID);
}

///////////////////////////////////////////////////////
// IEAFAcceleratorTable
BOOL CEAFDocProxyAgent::AddAccelTable(HACCEL hAccel, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback)
{
   return m_pDoc->GetAcceleratorTable()->AddAccelTable(hAccel,pCallback);
}

BOOL CEAFDocProxyAgent::AddAccelKey(BYTE fVirt,WORD key,WORD cmd, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback)
{
   return m_pDoc->GetAcceleratorTable()->AddAccelKey(fVirt,key,cmd,pCallback);
}

BOOL CEAFDocProxyAgent::RemoveAccelKey(WORD cmd, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback)
{
   return m_pDoc->GetAcceleratorTable()->RemoveAccelKey(cmd,pCallback);
}

BOOL CEAFDocProxyAgent::RemoveAccelKey(BYTE fVirt,WORD key)
{
   return m_pDoc->GetAcceleratorTable()->RemoveAccelKey(fVirt,key);
}

///////////////////////////////////////////////////////
// IEAFDocument
BOOL CEAFDocProxyAgent::IsModified()
{
   return m_pDoc->IsModified();
}

void CEAFDocProxyAgent::SetModified(BOOL bModified)
{
   m_pDoc->SetModifiedFlag(bModified);
}

void CEAFDocProxyAgent::Save()
{
   m_pDoc->SaveModified();
}

void CEAFDocProxyAgent::SaveAs(LPCTSTR lpszPathname,BOOL bReplace)
{
   m_pDoc->DoSave(lpszPathname,bReplace);
}

CString CEAFDocProxyAgent::GetFileName()
{
   CFileFind finder;
   CString strResult;
   if ( finder.FindFile(m_pDoc->GetPathName()) )
   {
      finder.FindNextFile();
      strResult = finder.GetFileName();
      finder.Close();
   }

   return strResult;
}

CString CEAFDocProxyAgent::GetFileTitle()
{
   CFileFind finder;
   CString strResult;
   if ( finder.FindFile(m_pDoc->GetPathName()) )
   {
      finder.FindNextFile();
      strResult = finder.GetFileTitle();
      finder.Close();
   }

   if ( strResult.IsEmpty() )
   {
      strResult = m_pDoc->GetTitle();
   }

   return strResult;
}

CString CEAFDocProxyAgent::GetFilePath()
{
   CFileFind finder;
   CString strResult;
   if ( finder.FindFile(m_pDoc->GetPathName()) )
   {
      finder.FindNextFile();
      strResult = finder.GetFilePath();
      finder.Close();
   }

   return strResult;
}

CString CEAFDocProxyAgent::GetFileRoot()
{
   CFileFind finder;
   CString strResult;
   if ( finder.FindFile(m_pDoc->GetPathName()) )
   {
      finder.FindNextFile();
      strResult = finder.GetRoot();
      finder.Close();
   }

   return strResult;
}

void CEAFDocProxyAgent::UpdateAllViews(CView* pSender,LPARAM lHint,CObject* pHint)
{
   m_pDoc->OnUpdateAllViews(pSender,lHint,pHint);
}

////////////////////////////////////////////////////////////////////////
// IEAFDisplayUnits
//
void CEAFDocProxyAgent::SetUnitMode(WBFL::EAF::UnitMode unitMode)
{
   CEAFApp* pApp = EAFGetApp();
   pApp->SetUnitsMode(unitMode);
}

const WBFL::Units::IndirectMeasure& CEAFDocProxyAgent::GetIndirectMeasure() const
{
   return *EAFGetApp()->GetDisplayUnits();
}

WBFL::EAF::UnitMode CEAFDocProxyAgent::GetUnitMode()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetUnitsMode();
}

//////////////////////////////////////////////////////////////
// IEAFStatusCenter
StatusCallbackIDType CEAFDocProxyAgent::RegisterCallback(std::shared_ptr<WBFL::EAF::StatusCallback> pCallback)
{
   return m_pDoc->GetStatusCenter().RegisterCallbackItem(pCallback);
}

StatusGroupIDType CEAFDocProxyAgent::CreateStatusGroupID()
{
   return m_pDoc->GetStatusCenter().CreateStatusGroupID();
}

StatusItemIDType CEAFDocProxyAgent::Add(std::shared_ptr<WBFL::EAF::StatusItem> pItem)
{
   return m_pDoc->GetStatusCenter().Add(pItem);
}

bool CEAFDocProxyAgent::RemoveByID(StatusItemIDType id)
{
   return m_pDoc->GetStatusCenter().RemoveByID(id);
}

bool CEAFDocProxyAgent::RemoveByIndex(IndexType index)
{
   return m_pDoc->GetStatusCenter().RemoveByIndex(index);
}

bool CEAFDocProxyAgent::RemoveByStatusGroupID(StatusGroupIDType id)
{
   return m_pDoc->GetStatusCenter().RemoveByStatusGroupID(id);
}

std::shared_ptr<WBFL::EAF::StatusItem> CEAFDocProxyAgent::FindByID(StatusItemIDType id)
{
   return m_pDoc->GetStatusCenter().FindByID(id);
}

std::shared_ptr<WBFL::EAF::StatusItem> CEAFDocProxyAgent::GetByIndex(IndexType index)
{
   return m_pDoc->GetStatusCenter().GetByIndex(index);
}

WBFL::EAF::StatusSeverityType CEAFDocProxyAgent::GetSeverity(std::shared_ptr<const WBFL::EAF::StatusItem> pItem)
{
   return m_pDoc->GetStatusCenter().GetSeverity(pItem->GetCallbackID());
}

WBFL::EAF::StatusSeverityType CEAFDocProxyAgent::GetSeverity()
{
   return m_pDoc->GetStatusCenter().GetSeverity();
}

IndexType CEAFDocProxyAgent::Count()
{
   return m_pDoc->GetStatusCenter().Count();
}

StatusItemIDType CEAFDocProxyAgent::Post(StatusGroupIDType statusGroupID, WBFL::EAF::StatusEntry entry)
{
   return m_pDoc->GetStatusCenter().Post(statusGroupID, std::move(entry));
}

std::vector<StatusItemIDType> CEAFDocProxyAgent::GetItems() const
{
   return m_pDoc->GetStatusCenter().GetItems();
}

WBFL::EAF::StatusEntry CEAFDocProxyAgent::GetEntry(StatusItemIDType id) const
{
   return m_pDoc->GetStatusCenter().GetEntry(id);
}

void CEAFDocProxyAgent::Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const WBFL::EAF::ResolutionValues& values)
{
   m_pDoc->GetStatusCenter().Resolve(id, resolutionID, values);
}

bool CEAFDocProxyAgent::CanRemove(StatusItemIDType id) const
{
   return m_pDoc->GetStatusCenter().CanRemove(id);
}

void CEAFDocProxyAgent::Remove(StatusItemIDType id)
{
   m_pDoc->GetStatusCenter().Remove(id);
}

///////////////////////////////////////////////////////////////////////////////////
// IEAFInputWindows
bool CEAFDocProxyAgent::AddInputWindow(const std::_tstring& part, std::function<void(const WBFL::EAF::InputLocation&)> open)
{
   return m_InputWindows.AddInputWindow(part, std::move(open));
}

bool CEAFDocProxyAgent::CanOpen(const WBFL::EAF::InputLocation& location) const
{
   return m_InputWindows.CanOpen(location);
}

void CEAFDocProxyAgent::Open(const WBFL::EAF::InputLocation& location) const
{
   m_InputWindows.Open(location);
}

bool CEAFDocProxyAgent::AddResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID, std::function<void(StatusItemIDType)> open)
{
   return m_InputWindows.AddResolutionWindow(rule, resolutionID, std::move(open));
}

///////////////////////////////////////////////////////////////////////////////////
// IEAFTransactions
void CEAFDocProxyAgent::Execute(const WBFL::EAF::Transaction& rTxn)
{
   m_pDoc->Execute(rTxn);
}

void CEAFDocProxyAgent::Execute(std::unique_ptr<WBFL::EAF::Transaction>&& pTxn)
{
   m_pDoc->Execute(std::move(pTxn));
}

void CEAFDocProxyAgent::Undo()
{
   m_pDoc->Undo();
}

void CEAFDocProxyAgent::Redo()
{
   m_pDoc->Redo();
}

void CEAFDocProxyAgent::Repeat()
{
  m_pDoc->Repeat();
}

bool CEAFDocProxyAgent::CanUndo() const
{
   return m_pDoc->CanUndo();
}

bool CEAFDocProxyAgent::CanRedo() const
{
   return m_pDoc->CanRedo();
}

bool CEAFDocProxyAgent::CanRepeat() const
{
   return m_pDoc->CanRepeat();
}

std::_tstring CEAFDocProxyAgent::UndoName() const
{
   return m_pDoc->UndoName();
}

std::_tstring CEAFDocProxyAgent::RedoName() const
{
   return m_pDoc->RedoName();
}

std::_tstring CEAFDocProxyAgent::RepeatName() const
{
   return m_pDoc->RepeatName();
}

IndexType CEAFDocProxyAgent::GetTxnCount() const
{
   return m_pDoc->GetTxnCount();
}

IndexType CEAFDocProxyAgent::GetUndoCount() const
{
   return m_pDoc->GetUndoCount();
}

void CEAFDocProxyAgent::SetEditTarget(WBFL::EAF::EditTarget* pTarget)
{
   m_pDoc->GetTransactionManager().SetEditTarget(pTarget);
}

void CEAFDocProxyAgent::JoinEdits(WBFL::EAF::EditTarget& target)
{
   m_pDoc->GetTransactionManager().JoinEdits(target);
}

void CEAFDocProxyAgent::LeaveEdits(WBFL::EAF::EditTarget& target)
{
   m_pDoc->GetTransactionManager().LeaveEdits(target);
}

///////////////////////////////////////////////////////////////////////////////////
// IEAFValidation
WBFL::System::ValidationReport CEAFDocProxyAgent::Validate() const
{
   return m_pDoc->GetTransactionManager().GetValidationReport();
}


//////////////////////////////////////////////////////////////////////////////////
// IEAFProjectLog implementation
void CEAFDocProxyAgent::LogMessage( WBFL::System::LogSeverity severity, LPCTSTR lpszMsg )
{
   if (!WBFL::System::Logger::IsEnabled(severity))
   {
      return;
   }

   CString strDocument = m_pDoc->GetPathName();
   if (strDocument.IsEmpty())
   {
      strDocument = m_pDoc->GetTitle(); // not saved yet
   }
   WBFL_LOG_SCOPE(_T("Project"), _T("{}"), (LPCTSTR)strDocument);
   WBFL::System::Logger::LogText(_T("EAF.Project"), severity, _T(__FILE__), __LINE__, lpszMsg);
}

//////////////////////////////////////////////////////////////////////////////////
// IEAFProgress implementation
//
// Backed by WBFL::EAF::ProgressWindow, which is itself a stand-alone class with
// no broker/agent dependency. This agent just adds the nesting/ref-count and
// command-line-mode behavior that IEAFProgress callers expect.
STDMETHODIMP CEAFDocProxyAgent::CreateProgressWindow(DWORD dwMask, UINT nDelay)
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      // do nothing if UI is not to be shown
      return S_OK;
   }
   else
   {
      m_cProgressRef++;

      if (1 == m_cProgressRef)
      {
         m_pProgressWindow = std::make_unique<WBFL::EAF::ProgressWindow>(m_pMainFrame, dwMask, nDelay);
      }

      // Save last message that was issued by the previous window
      if (0 < m_LastMessage.size())
      {
         m_MessageStack.push_back(m_LastMessage);
      }
      else
      {
         UpdateMessage(_T("Working..."));
      }

      return S_OK;
   }
}

STDMETHODIMP CEAFDocProxyAgent::Init(short begin, short end, short inc)
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      // do nothing if UI is not to be shown
      return S_OK;
   }
   else
   {
      m_pProgressWindow->Init(begin, end, inc);
      return S_OK;
   }
}

STDMETHODIMP CEAFDocProxyAgent::Increment()
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      // do nothing if UI is not to be shown
      return S_OK;
   }
   else
   {
      m_pProgressWindow->Increment();
      return S_OK;
   }
}

STDMETHODIMP CEAFDocProxyAgent::UpdateMessage(LPCTSTR msg)
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      if (m_CommandLineDisplayMode == CEAFCommandLineInfo::cldEchoProgress)
      {
         // Don't show "Working...". There are 10's of thousands
         int result = lstrcmp(msg, _T("Wor"));
         if (result != 0)
         {
            std::cout << CStringA(msg) << std::endl;
         }
      }

      return S_OK;
   }
   else
   {
      m_LastMessage = msg;
      m_pProgressWindow->UpdateMessage(msg);

      return S_OK;
   }
}

STDMETHODIMP CEAFDocProxyAgent::Continue()
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      // do nothing if UI is not to be shown
      return S_OK;
   }
   else
   {
      return m_pProgressWindow->Continue() ? S_OK : S_FALSE;
   }
}

STDMETHODIMP CEAFDocProxyAgent::DestroyProgressWindow()
{
   if (m_CommandLineDisplayMode != CEAFCommandLineInfo::cldDefault)
   {
      // do nothing if UI is not to be shown
      return S_OK;
   }
   else
   {
      m_cProgressRef--;
      CHECK(0 <= m_cProgressRef);

      if (m_cProgressRef == 0)
      {
         m_pProgressWindow.reset();
      }
      else
      {
         // restore message from previous window in stack
         if (!m_MessageStack.empty())
         {
            m_LastMessage = m_MessageStack.back();
            m_MessageStack.pop_back();
            m_pProgressWindow->UpdateMessage(m_LastMessage.c_str());
         }
      }

      return S_OK;
   }
}
