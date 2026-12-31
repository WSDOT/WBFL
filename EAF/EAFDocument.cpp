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

// EAFDocument.cpp : implementation file
//

#include "stdafx.h"
#include <format>
#include "resource.h"
#include "BackDoor.h"
#include <EAF\EAFDocument.h>
#include <EAF\EAFApp.h>
#include <EAF\EAFMainFrame.h>
#include <EAF\PluginApp.h>
#include <EAF\DocTemplateRegistrar.h>
#include <EAF\EAFHints.h>
#include <EAF\EAFView.h>
#include <EAF\EAFDataRecoveryHandler.h>

// Logging
#include <iostream>
#include <fstream>
#include <System\DateTime.h>
#include <MFCTools\VersionInfo.h>

#include <EAF\TxnManager.h>

#include <EAF\PluginCommandManager.h>

#include "StatusCenterDlg.h"
#include <System\FileStream.h>
#include <System\StructuredLoadXml.h>
#include <System\StructuredSaveXml.h>
#include <EAF\SafeSave.h>
#include <EAF\Boundary.h>
#include <EAF\NotificationService.h>
#include <MfcTools\XUnwind.h>
#include <MfcTools\XShutDown.h>
#include <filesystem>
#include <optional>

namespace
{
   /// The category document open errors are logged in
   constexpr LPCTSTR OpenLogCategory = _T("EAF.Document");
}

class CMyStatusCenterEventSink : public WBFL::EAF::StatusCenterEventSink
{
public:
   CMyStatusCenterEventSink(CEAFDocument* pDoc)
   {
      m_pDoc = pDoc;
   }

   virtual void OnStatusItemAdded(StatusItemIDType id, const WBFL::EAF::StatusEntry& entry)
   {
      m_pDoc->OnStatusChanged();
   }

   virtual void OnStatusItemRemoved(StatusItemIDType id)
   {
      m_pDoc->OnStatusChanged();
   }

private:
   CEAFDocument* m_pDoc;
};

// CEAFDocument

IMPLEMENT_DYNAMIC(CEAFDocument, CDocument)

CEAFDocument::CEAFDocument()
{
   m_PluginCommandMgr = std::make_shared<WBFL::EAF::PluginCommandManager>();

   m_pStatusCenterEventSink = std::make_shared<CMyStatusCenterEventSink>(this);

   m_pStatusCenter = std::make_unique<WBFL::EAF::StatusCenter>();
   m_StatusCenterEventSinkCookie = m_pStatusCenter->RegisterEventSink(m_pStatusCenterEventSink);

   m_pStatusCenterDlg = std::make_unique<CStatusCenterDlg>(*m_pStatusCenter);

   m_DocPluginMgr.SetParent(this);

   CEAFApp* pApp = EAFGetApp();
   pApp->AddUnitModeListener(this);

   m_bUIIntegrated = FALSE;

   m_bUIHints = TRUE;
   m_UIHintSettings = EAF_UIHINT_ENABLE_ALL;
}

CEAFDocument::~CEAFDocument()
{
   CHECK( m_MainMenu == nullptr ); // this should have been deleted by now!

   CEAFApp* pApp = EAFGetApp();
   pApp->RemoveUnitModeListener(this);

   m_pStatusCenter->UnregisterEventSink(m_StatusCenterEventSinkCookie);
}


BEGIN_MESSAGE_MAP(CEAFDocument, CDocument)
   ON_UPDATE_COMMAND_UI(EAFID_VIEW_STATUSCENTER, OnUpdateViewStatusCenter)
   ON_COMMAND(EAFID_VIEW_STATUSCENTER,OnViewStatusCenter)
	ON_COMMAND(ID_EDIT_UNDO, OnUndo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_UNDO, OnUpdateUndo)
	ON_COMMAND(ID_EDIT_REDO, OnRedo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_REDO, OnUpdateRedo)
   ON_COMMAND(EAFID_OPTIONS_HINTS, OnOptionsHints)
END_MESSAGE_MAP()


BOOL CEAFDocument::OnCmdMsg(UINT nID,int nCode,void* pExtra,AFX_CMDHANDLERINFO* pHandlerInfo)
{
   // Do the regular command routing first
   BOOL bResult = CDocument::OnCmdMsg(nID,nCode,pExtra,pHandlerInfo);
   if ( bResult )
   {
      return bResult;
   }

   // Next, see if anyone registered callback commands
   auto [bSuccess, nPluginCmdID, pCallback] = m_PluginCommandMgr->GetCommandCallback(nID);
   if ( bSuccess && pCallback )
   {
      // process the callback command
      bResult = pCallback->OnCommandMessage(nPluginCmdID,nCode,pExtra,pHandlerInfo);
      if ( bResult )
      {
         return bResult;
      }
   }

   // normal mfc command routing will get the message to the application plugin if it
   // handles the command (See CEAFApp::OnCmdMsg)

   // the command wasn't handled here!
   return FALSE;
}

void CEAFDocument::UpdateAllViews(CView* pSender, LPARAM lHint, CObject* pHint)
{
   WBFL::EAF::UI::ViewGuard(*this).UpdateAllViews(*this, pSender, lHint, pHint);
}

void CEAFDocument::UpdateView(CView* pView, const std::function<void()>& update)
{
   PRECONDITION_NOT_NULL(pView);
   WBFL::EAF::UI::ViewGuard(*this).Run(*pView, update);
}

bool CEAFDocument::OnViewFailed(CView* pView, const std::exception_ptr& ex)
{
   PRECONDITION_NOT_NULL(pView);
   return WBFL::EAF::UI::ViewGuard(*this).OnFailed(*pView, ex);
}

bool CEAFDocument::HasInputErrors() const
{
   return m_pStatusCenter->GetSeverity() == WBFL::EAF::StatusSeverityType::Error;
}

std::_tstring CEAFDocument::GetInputErrorMessage() const
{
   auto message = m_pStatusCenter->GetErrorMessages();
   if (message.empty()) message = _T("Errors exist that prevent analysis.");
   return message + _T("\n\nSee Status Center for Details"); // IDS_E_UPDATE adds the period
}

bool CEAFDocument::DiscardResults()
{
   return false;
}

void CEAFDocument::OnUpdateAllViews(CView* pSender, LPARAM lHint,CObject* pHint)
{
   UpdateAllViews(pSender,lHint,pHint);
}

/////////////////////////////////////////////////////////////////////////////
// CEAFDocument diagnostics

#ifdef _DEBUG
void CEAFDocument::AssertValid() const
{
	CDocument::AssertValid();
}

void CEAFDocument::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}

void CEAFDocument::Serialize(CArchive& ar)
{
   ASSERT(FALSE); // should never get here... we aren't using CArchive serialization
}
#endif //_DEBUG

// CEAFDocument message handlers

std::shared_ptr<WBFL::EAF::Menu> CEAFDocument::GetMainMenu()
{
   return m_MainMenu;
}

std::shared_ptr<WBFL::EAF::AcceleratorTable> CEAFDocument::GetAcceleratorTable()
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   return pMainFrame->GetAcceleratorTable();
}

HINSTANCE CEAFDocument::GetResourceInstance()
{
   return GetInstanceHandle();
}

void CEAFDocument::UpdateApplicationIcon()
{
   CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)GetDocTemplate();
   CEAFMainFrame* pFrame = EAFGetMainFrame();
   m_hMainFrameBigIcon = pFrame->GetIcon(TRUE);
   m_hMainFrameSmallIcon = pFrame->GetIcon(FALSE);
   HICON hIcon = ::LoadIcon(GetResourceInstance(),MAKEINTRESOURCE(pTemplate->GetResourceID()));
   if ( hIcon )
   {
      pFrame->SetIcon(hIcon,TRUE);
      pFrame->SetIcon(hIcon,FALSE);
   }
}

void CEAFDocument::ResetApplicationIcon()
{
   // put the main frame toolbar back the way it was
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();

   // Put the main frame icon back the way it was
   pMainFrame->SetIcon(m_hMainFrameBigIcon,TRUE);
   pMainFrame->SetIcon(m_hMainFrameSmallIcon,FALSE);
}

std::shared_ptr<WBFL::EAF::Menu> CEAFDocument::CreateMainMenu()
{
   return WBFL::EAF::Menu::CreateMenu(EAFGetMainFrame(),GetPluginCommandManager());
}

std::shared_ptr<WBFL::EAF::PluginCommandManager> CEAFDocument::GetPluginCommandManager()
{
   return m_PluginCommandMgr;
}

WBFL::EAF::DocPluginManager* CEAFDocument::GetDocPluginMgr()
{
   return &m_DocPluginMgr;
}

BOOL CEAFDocument::InitMainMenu()
{
   // Set up the menu mapping stuff before initializing agents
   m_MainMenu = CreateMainMenu();
   return TRUE;
}

void CEAFDocument::IntegrateWithUI(BOOL bIntegrate)
{
   CHECK(m_bUIIntegrated != bIntegrate);

   // This function is called from CEAFDocTemplate::OnCreateFinalize() and OnCloseDocument()

   if ( bIntegrate )
   {
      InitMainMenu();
   }

   // save toolbar state before they are removed
   if ( !bIntegrate )
   {
      SaveToolbarState();
   }

   DoIntegrateWithUI(bIntegrate);

   // load toolbar state after toolbars are created
   if ( bIntegrate )
   {
      LoadToolbarState();
   }

   m_bUIIntegrated = bIntegrate;
}

void CEAFDocument::DoIntegrateWithUI(BOOL bIntegrate)
{
   auto* pPluginMgr = GetDocPluginMgr();
   auto nPlugins = pPluginMgr->GetPluginCount();
   for (auto idx = 0; idx < nPlugins; idx++)
   {
      auto plugin = pPluginMgr->GetPlugin(idx);
      plugin->IntegrateWithUI(bIntegrate);
   }
}

BOOL CEAFDocument::ProcessCommandLineOptions(CEAFCommandLineInfo& cmdInfo)
{
   auto* pPluginMgr = GetDocPluginMgr();
   auto nPlugins = pPluginMgr->GetPluginCount();
   for (auto idx = 0; idx < nPlugins; idx++)
   {
      auto plugin = pPluginMgr->GetPlugin(idx);

      auto cmdLinePlugin = std::dynamic_pointer_cast<WBFL::EAF::IDocCommandLine>(plugin);
      if (cmdLinePlugin)
      {
         if (cmdLinePlugin->ProcessCommandLineOptions(cmdInfo))
         {
            return TRUE; // handled
         }
      }
   }

   return FALSE;
}

UINT CEAFDocument::CreateToolBar(LPCTSTR lpszName)
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   return pMainFrame->CreateToolBar(lpszName,GetPluginCommandManager());
}

std::shared_ptr<WBFL::EAF::ToolBar> CEAFDocument::GetToolBar(UINT toolbarID)
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   return pMainFrame->GetToolBar(toolbarID);
}

void CEAFDocument::DestroyToolBar(UINT toolbarID)
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->DestroyToolBar(toolbarID);
}

void CEAFDocument::LoadToolbarState()
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->LoadBarState(CString("Toolbars\\")+GetToolbarSectionName());
   pMainFrame->ResizeToolBarButtons();
}

void CEAFDocument::SaveToolbarState()
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->SaveBarState(CString("Toolbars\\")+GetToolbarSectionName());
}

long CEAFDocument::RegisterView(UINT nResourceID, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback, CRuntimeClass* pFrameClass, CRuntimeClass* pViewClass, HMENU hSharedMenu, int maxViewCount)
{
   if (hSharedMenu == nullptr)
   {
      CEAFMainFrame* pMainFrame = EAFGetMainFrame();
      hSharedMenu = pMainFrame->GetMenu()->GetSafeHmenu();
   }

   CEAFDocTemplate* pNewDocTemplate = new CEAFDocTemplate(nResourceID, pCallback, GetRuntimeClass(), pFrameClass, pViewClass, hSharedMenu, maxViewCount);

   CEAFApp* pApp = EAFGetApp();
   auto pRegistrar = pApp->GetDocTemplateRegistrar();

   long key = pRegistrar->AddDocTemplate(pNewDocTemplate);
   return key;
}

void CEAFDocument::RemoveView(long key)
{
   CEAFApp* pApp = EAFGetApp();
   auto pRegistrar = pApp->GetDocTemplateRegistrar();
   pRegistrar->RemoveDocTemplate(key);
}

CView* CEAFDocument::CreateView(long key,LPVOID pData)
{
   CEAFApp* pApp = EAFGetApp();

   // if this assert fires, you probably added AFX_MANAGE_STATE(AfxGetStaticModuleState())
   // in the scope of calling this method
   // Try removing AFX_MANAGE_STATE or re-scoping it
   ASSERT(pApp->IsKindOf(RUNTIME_CLASS(CEAFApp)));

   // the view class will call GetDocument()->GetDocTemplate() in its
   // OnInitialUpdate method. The template that will be returned is pMyTemplate and not
   // the pTemplate pointer we get below.
   //
   // Set the create data into this template
   CEAFDocTemplate* pMyTemplate = (CEAFDocTemplate*)GetDocTemplate();
   pMyTemplate->SetViewCreationData(pData);

   CEAFMainFrame* pMainFrame = EAFGetMainFrame();

   auto pRegistrar = pApp->GetDocTemplateRegistrar();
   CEAFDocTemplate*          pTemplate  = pRegistrar->FindDocTemplate(key);
   pTemplate->SetViewCreationData(pData);
   CView*                    pView      = pMainFrame->CreateOrActivateFrame(pTemplate);
   
   // done with the create data, so nullptr it out
   pTemplate->SetViewCreationData(nullptr);
   pMyTemplate->SetViewCreationData(nullptr);

   return pView;
}

void CEAFDocument::UpdateRegisteredView(long key,CView* pSender,LPARAM lHint,CObject* pHint)
{
   CEAFApp* pApp = EAFGetApp();

   // if this assert fires, you probably added AFX_MANAGE_STATE(AfxGetStaticModuleState())
   // in the scope of calling this method
   // Try removing AFX_MANAGE_STATE or re-scoping it
   ASSERT(pApp->IsKindOf(RUNTIME_CLASS(CEAFApp)));

   auto pRegistrar = pApp->GetDocTemplateRegistrar();
   CEAFDocTemplate*          pTemplate  = pRegistrar->FindDocTemplate(key);
   if ( pTemplate == nullptr )
   {
      // the template was not found.... probably a bad key
      return;
   }

   CRuntimeClass* pViewClass = pTemplate->GetViewClass();

   CEAFMainFrame* pMainFrame = EAFGetMainFrame();

   POSITION pos = GetFirstViewPosition();
   while (pos != nullptr)
   {
      CView* pView = GetNextView(pos);
      if (pView->IsKindOf(pViewClass))
      {
         if ( pView != pSender )
         {
            if ( pView->IsKindOf(RUNTIME_CLASS(CEAFView)) )
            {
               // EAFDocuments can only call OnUpdate on CEAFViews
               // OnUpdate is a protected method so access is restricted
               ((CEAFView*)pView)->OnUpdate(pSender,lHint,pHint);
            }
            else
            {
               // OnInitialUpdate calls OnUpdate, however, the hint parameters can't be sent
               pView->OnInitialUpdate();
            }
         }
      }
   }
}

std::vector<CView*> CEAFDocument::GetRegisteredView(long key)
{
   CEAFApp* pApp = EAFGetApp();
   std::vector<CView*> vViews;

   // if this assert fires, you probably added AFX_MANAGE_STATE(AfxGetStaticModuleState())
   // in the scope of calling this method
   // Try removing AFX_MANAGE_STATE or re-scoping it
   ASSERT(pApp->IsKindOf(RUNTIME_CLASS(CEAFApp)));

   auto pRegistrar = pApp->GetDocTemplateRegistrar();
   CEAFDocTemplate*          pTemplate  = pRegistrar->FindDocTemplate(key);
   if ( pTemplate == nullptr )
   {
      // the template was not found.... probably a bad key
      return vViews;
   }

   CRuntimeClass* pViewClass = pTemplate->GetViewClass();

   CEAFMainFrame* pMainFrame = EAFGetMainFrame();

   POSITION pos = GetFirstViewPosition();
   while (pos != nullptr)
   {
      CView* pView = GetNextView(pos);
      if (pView->IsKindOf(pViewClass))
      {
         vViews.push_back(pView);
      }
   }

   return vViews;
}

void CEAFDocument::SetModifiedFlag(BOOL bModified)
{
   CDocument::SetModifiedFlag(bModified);

   CEAFMainFrame* pFrame = EAFGetMainFrame();

   pFrame->EnableModifiedFlag(IsModified());
}

void CEAFDocument::SetSaveMissingPluginDataFlag(BOOL bSaveDataFromMissingPlugins)
{
   GetDocPluginMgr()->SetSaveMissingPluginDataFlag(bSaveDataFromMissingPlugins);
}

BOOL CEAFDocument::GetSaveMissingPluginDataFlag()
{
   return GetDocPluginMgr()->GetSaveMissingPluginDataFlag();
}

void CEAFDocument::InitFailMessage()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   CString msg, msg1, msg2;

   AfxFormatString1(msg1, IDS_E_BADINSTALL, EAFGetApp()->m_pszExeName );
   AfxFormatString1( msg2, IDS_E_PROBPERSISTS, EAFGetApp()->GetLogFileName() ); // the log's full path
   AfxFormatString2(msg, IDS_E_FORMAT, msg1, msg2 );
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)msg);
}

BOOL CEAFDocument::Init()
{
   if ( !LoadDocumentPlugins() )
   {
      return FALSE;
   }

   LoadDocumentSettings();
   LoadDocumentationMap();

   UpdateApplicationIcon();

   return TRUE;
}

void CEAFDocument::LoadDocumentSettings()
{
   if ( m_bUIHints )
   {
      // Loads the UI Hints settings
      // Be sure to call AFX_MANAGE_STATE(AfxGetStaticModuleState())
      // in your class before calling this method
      CWinApp* pApp = AfxGetApp();
      m_UIHintSettings = pApp->GetProfileInt(_T("Settings"),_T("UIHints"),EAF_UIHINT_ENABLE_ALL); // default, all hints enabled
   }
}

void CEAFDocument::SaveDocumentSettings()
{
   if ( m_bUIHints )
   {
      // Saves the UI Hints settings
      // Be sure to call AFX_MANAGE_STATE(AfxGetStaticModuleState())
      // in your class before calling this method
      CWinApp* pApp = AfxGetApp();
      VERIFY(pApp->WriteProfileInt(_T("Settings"),_T("UIHints"),m_UIHintSettings));
   }
}

CATID CEAFDocument::GetDocumentPluginCATID()
{
   return CLSID_NULL;
}

BOOL CEAFDocument::LoadDocumentPlugins()
{
   CATID catid = GetDocumentPluginCATID();
   if ( catid == CLSID_NULL )
   {
      return TRUE; // no plugins for this document type
   }

   GetDocPluginMgr()->SetCATID(catid);
   if (GetDocPluginMgr()->LoadPlugins())
   {
      GetDocPluginMgr()->InitPlugins();
   }

   return TRUE;
}

void CEAFDocument::UnloadDocumentPlugins()
{
   GetDocPluginMgr()->UnloadPlugins();
}

void CEAFDocument::OnUpdateViewStatusCenter(CCmdUI* pCmdUI)
{
   CString str;
   str.Format(_T("%s Status Center"),m_pStatusCenterDlg->IsWindowVisible() ? _T("Hide") : _T("Show"));
   pCmdUI->SetText(str);
}

void CEAFDocument::OnViewStatusCenter()
{
   m_pStatusCenterDlg->ShowWindow(m_pStatusCenterDlg->IsWindowVisible() ? SW_HIDE : SW_SHOW);
}

BOOL CEAFDocument::SaveModified()
{
   // called when a document is closing. if autosave is enabled, we want to
   // always save a modified document unless the document is new and has not yet saved (pathname is empty).
   if (!m_strPathName.IsEmpty() && IsModified() && AfxGetApp() && AfxGetApp()->SupportsAutosaveAtInterval())
   {
      DoFileSave();
   }

   return __super::SaveModified();
}

BOOL CEAFDocument::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
   {
		return FALSE;
   }

   // Initialize the document
   if ( !Init() ) // init menus and toolbars... subclasses do more initialization
   {
      return FALSE;
   }

   SetModifiedFlag(TRUE);
   OnStatusChanged();

   // update the mainframe
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->UpdateFrameTitle(_T("Untitled"));
   pMainFrame->EnableModifiedFlag( IsModified() );

   return TRUE;
}

BOOL CEAFDocument::OnNewDocumentFromTemplate(LPCTSTR lpszPathName)
{
   CString msg;
   msg.Format(_T("New document from template: %s"), lpszPathName);
   WBFL::System::Logger::Info((LPCTSTR)msg);

   if ( !OnNewDocument() )
   {
      return FALSE;
   }

   if ( OpenTheDocument( lpszPathName ) )
   {
      SetModifiedFlag(TRUE);
      return TRUE;
   }

   return FALSE;
}

BOOL CEAFDocument::OnOpenDocument(LPCTSTR lpszPathName)
{
   CString msg;
   msg.Format(_T("Opening document: %s"), lpszPathName);
   WBFL::System::Logger::Info((LPCTSTR)msg);

   CWaitCursor cursor;

   // don't call the base class method
   // we want to totally replace the default functionality
   //if (!CDocument::OnOpenDocument(lpszPathName))
   //	return FALSE;
	
   // Initialize the document
   if ( !Init() ) // init menus and toolbars... subclasses do more initialization
   {
      return FALSE;
   }

   BOOL bDocumentOpened = OpenTheDocument( lpszPathName );

   // update the mainframe title
   if (bDocumentOpened == TRUE)
   {
      SetPathName(lpszPathName);

      CEAFMainFrame* pMainFrame = EAFGetMainFrame();
      pMainFrame->UpdateFrameTitle(lpszPathName);
   }

   return bDocumentOpened;
}

namespace
{
   // The name that errors are reported under while a document is saved (CEAFDocument::GetSavePathName)
   struct SaveTarget
   {
      CString& m_Target;
      SaveTarget(CString& target, LPCTSTR lpszPathName) : m_Target(target) { m_Target = lpszPathName; }
      ~SaveTarget() { m_Target.Empty(); }
   };

   std::filesystem::path GetDocumentsFolder()
   {
      std::filesystem::path folder;
      LPWSTR path = nullptr;
      if (SUCCEEDED(::SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &path)))
      {
         folder = path;
      }
      ::CoTaskMemFree(path);
      return folder;
   }
}

std::filesystem::path CEAFDocument::SaveRecoveryFile() noexcept
{
   try
   {
      std::filesystem::path original(GetPathName().GetString());
      if (original.empty())
      {
         CString strExtension;
         if (auto* pTemplate = GetDocTemplate())
         {
            pTemplate->GetDocString(strExtension, CDocTemplate::filterExt);
         }
         original = GetDocumentsFolder() / (_T("Untitled") + std::_tstring(strExtension.GetString()));
      }

      for (const auto& file : { original, GetDocumentsFolder() / original.filename() })
      {
         const auto recoveryFile = WBFL::EAF::GetRecoveryFileName(file);
         SaveTarget target(m_strSaveTarget, recoveryFile.c_str());
         const auto result = WBFL::EAF::SafeSave(recoveryFile, [this](const std::filesystem::path& temporaryFile)
            {
               return SaveTheDocument(temporaryFile.c_str()) ? true : false;
            });
         if (result == WBFL::EAF::SafeSaveResult::Saved)
         {
            WBFL_LOG(OpenLogCategory, Warning, _T("Saved the document in the recovery file {}"), recoveryFile.native());
            return recoveryFile;
         }
         if (result == WBFL::EAF::SafeSaveResult::WriteFailed)
         {
            break; // SaveTheDocument has reported it. It's the document, not the folder
         }
      }
   }
   catch (CException* e) // conformance: MFC exceptions are thrown as pointers
   {
      e->Delete();
   }
   catch (...) // conformance: the project is damaged so much that it can't be written. The caller says so
   {
      WBFL::System::Logger::Exception(OpenLogCategory, std::current_exception(), WBFL::System::LogSeverity::Error);
   }
   return {};
}

void CEAFDocument::AddToProblemReport(WBFL::System::ProblemReport& report)
{
   const std::filesystem::path file(GetPathName().GetString());
   std::filesystem::path name = file.filename();
   if (name.empty())
   {
      // never saved: the title and the document type's extension
      CString strExtension;
      if (auto* pTemplate = GetDocTemplate())
      {
         pTemplate->GetDocString(strExtension, CDocTemplate::filterExt);
      }
      name = _T("Untitled") + std::_tstring(strExtension.GetString());
   }

   const auto entry = _T("Project/") + name._tstring();
   std::_tstring cause;
   try
   {
      // A folder for each document, because two can have the same name
      const auto folder = report.GetTemporaryFolder() / std::to_wstring(report.GetItems().size());
      std::filesystem::create_directories(folder);
      const auto copy = folder / name;
      SaveTarget target(m_strSaveTarget, copy.c_str());
      if (SaveTheDocument(copy.c_str()))
      {
         report.AddFile(entry, IsModified() ? _T("Project, with unsaved changes") : _T("Project"), copy);
         return;
      }
      cause = _T("it can't be written");
   }
   catch (CException* e) // conformance: MFC exceptions are thrown as pointers
   {
      e->Delete();
      cause = _T("it can't be written");
   }
   catch (...) // conformance: a damaged project is a reason to report a problem, not to give up
   {
      WBFL::System::Logger::Exception(OpenLogCategory, std::current_exception(), WBFL::System::LogSeverity::Error);
      cause = WBFL::System::XBase::DescribeException(std::current_exception());
   }

   std::error_code ec;
   if (!file.empty() && std::filesystem::exists(file, ec))
   {
      report.AddFile(entry, _T("Project, as it was last saved"), file);
      report.AddNote(std::format(_T("{} is the last saved file, without later changes, because the open project couldn't be copied: {}"), entry, cause));
   }
   else
   {
      report.AddNote(std::format(_T("The open project {} couldn't be copied, and has no file: {}"), name._tstring(), cause));
   }
}

BOOL CEAFDocument::OnSaveDocument(LPCTSTR lpszPathName)
{
   // Not using MFC Serialization so don't call base class.
   //	return CDocument::OnSaveDocument(lpszPathName);

   // F8: the document is written to a temporary file in the same folder, which then replaces the file in one step
   // (WBFL::EAF::SafeSave). A save that fails, throws, or is cut short leaves the file as it was; anything thrown
   // is passed on after the temporary file is deleted. While it runs, SaveTheDocument reports errors under the
   // file's name, not the temporary file's (GetSavePathName).
   WBFL::EAF::SafeSaveResult result;
   {
      SaveTarget target(m_strSaveTarget, lpszPathName);
      result = WBFL::EAF::SafeSave(std::filesystem::path(lpszPathName), [this](const std::filesystem::path& temporaryFile)
         {
            return SaveTheDocument(temporaryFile.c_str()) ? true : false;
         });
   }

   switch (result)
   {
   case WBFL::EAF::SafeSaveResult::Saved:
      break;

   case WBFL::EAF::SafeSaveResult::ReadOnly:
   {
      CString msg;
      msg.Format(_T("Cannot save file. The file %s is read-only. Please try to save again to a different file."), lpszPathName);
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)msg);
      return FALSE;
   }

   case WBFL::EAF::SafeSaveResult::CantCreateTemporaryFile:
      HandleSaveDocumentError(PersistenceError::CantOpen, lpszPathName);
      return FALSE;

   case WBFL::EAF::SafeSaveResult::WriteFailed:
      return FALSE; // SaveTheDocument has reported it

   case WBFL::EAF::SafeSaveResult::CantReplace:
      HandleSaveDocumentError(PersistenceError::BadWrite, lpszPathName);
      return FALSE;

   default:
      CHECK(false);
      return FALSE;
   }

   SetModifiedFlag( FALSE );
   OnStatusChanged();

   // update title frame if this is not an autosave document
   CEAFApp* pApp = EAFGetApp();
   CEAFDataRecoveryHandler* pHandler = (CEAFDataRecoveryHandler*)(pApp->GetDataRecoveryHandler());
   if (!pHandler->IsAutosaving())
   {
      CEAFMainFrame* pMainFrame = EAFGetMainFrame();
      pMainFrame->UpdateFrameTitle(lpszPathName);
   }

   return TRUE;
}

CString CEAFDocument::GetSavePathName(LPCTSTR lpszPathName) const
{
   return m_strSaveTarget.IsEmpty() ? CString(lpszPathName) : m_strSaveTarget;
}

BOOL CEAFDocument::OpenTheDocument(LPCTSTR lpszPathName)
{
   // F5: a failed open leaves nothing behind. Nothing thrown while opening escapes, except a fatal error
   // (XShutDown, MFC's CXShutDown and CMemoryException), which goes on to the UI boundary: the error is reported,
   // FALSE is returned, and MFC destroys the document with its broker and plug-in data. The error is reported
   // once, after the attempt, outside the try (TOGA's HandleOpenDocumentError throws on purpose). A file that
   // ConvertTheDocument converted into a temporary file is deleted on every path.
   struct ConvertedFile
   {
      CString m_File; // empty if the document wasn't converted
      ~ConvertedFile() { if (!m_File.IsEmpty()) { ::DeleteFile(m_File); } } // the file must be closed first
   };

   HRESULT hrConvert = S_FALSE;
   std::optional<PersistenceError> error;
   WBFL::EAF::Broker::LoadResult loadResult = WBFL::EAF::Broker::LoadResult::Success;
   try
   {
      CString real_file_name; // name of actual file to be read may be different than lpszPathName
      hrConvert = ConvertTheDocument(lpszPathName, &real_file_name);
      if (SUCCEEDED(hrConvert))
      {
         ConvertedFile converted{ hrConvert == S_OK ? real_file_name : CString() }; // S_OK: converted into a temporary file

         auto load = [&]() -> std::optional<PersistenceError>
         {
            if (::GetFileAttributes(real_file_name) == INVALID_FILE_ATTRIBUTES)
            {
               return PersistenceError::FileNotFound;
            }

            WBFL::System::FileStream file; // closed before the converted file is deleted
            if (!file.open(real_file_name))
            {
               return PersistenceError::CantOpen;
            }

            WBFL::System::StructuredLoadXml load;
            load.BeginLoad(&file);

            OpenDocumentRootNode(&load);

            loadResult = LoadTheDocument(&load);
            if (loadResult == WBFL::EAF::Broker::LoadResult::Error)
            {
               return PersistenceError::Unknown;
            }

            // If this document type supports plugins, load the plug in data
            if (GetDocumentPluginCATID() != CLSID_NULL)
            {
               GetDocPluginMgr()->LoadPluginData(&load);
            }

            CloseDocumentRootNode(&load);

            load.EndLoad();
            return std::nullopt;
         };

         error = load();
      }
   }
   catch (const WBFL::System::XStructuredLoad& e)
   {
      // a file that isn't right is rejected input (F3)
      WBFL::System::Logger::Exception(OpenLogCategory, e, WBFL::System::LogSeverity::Warning);
      error = GetPersistenceError(e);
   }
   catch (CException* pException)
   {
      if (pException->IsKindOf(RUNTIME_CLASS(CXShutDown)) || pException->IsKindOf(RUNTIME_CLASS(CMemoryException)))
      {
         throw; // fatal: MFC's own path (CEAFApp::ProcessWndProcException)
      }

      std::_tstring message;
      if (pException->IsKindOf(RUNTIME_CLASS(CXUnwind)))
      {
         ((CXUnwind*)pException)->GetErrorMessage(&message);
      }
      else
      {
         TCHAR szCause[512];
         szCause[0] = _T('\0');
         pException->GetErrorMessage(szCause, 512);
         WBFL_LOG(OpenLogCategory, Error, _T("{} while opening {}: {}"), CString(pException->GetRuntimeClass()->m_lpszClassName).GetString(), lpszPathName, (LPCTSTR)szCause);
      }
      pException->Delete();

      if (message.empty())
      {
         error = PersistenceError::Unknown;
      }
      else
      {
         // the request failed with the application's message (UNWIND)
         EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, message);
         error = PersistenceError::AlreadyReported;
      }
   }
   catch (...) // conformance: F5, a failed open discards the document
   {
      auto exception = std::current_exception();
      if (WBFL::EAF::Boundary::Classify(exception).Kind == WBFL::EAF::FailureKind::Fatal)
      {
         throw; // XShutDown: the UI boundary closes the program
      }

      auto failure = WBFL::EAF::Boundary::Handle(OpenLogCategory, exception); // logs it once
      if (failure.Kind == WBFL::EAF::FailureKind::RequestFailed && !failure.UserMessage.empty())
      {
         // XUnwind: the request failed with the application's message
         EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, failure.UserMessage);
         error = PersistenceError::AlreadyReported;
      }
      else
      {
         error = PersistenceError::Unknown;
      }
   }

   if (FAILED(hrConvert))
   {
      HandleConvertDocumentError(hrConvert, lpszPathName);
      return FALSE;
   }

   if (error.has_value())
   {
      HandleOpenDocumentError(error.value(), lpszPathName);
      return FALSE;
   }

   SetModifiedFlag(loadResult == WBFL::EAF::Broker::LoadResult::Modified ? TRUE : FALSE);
   OnStatusChanged();

   return TRUE;
}

HRESULT CEAFDocument::ConvertTheDocument(LPCTSTR lpszPathName, CString* realFileName)
{
   // default - do nothing
   *realFileName = CString(lpszPathName);
   return S_FALSE; // did not convert
}

void CEAFDocument::HandleConvertDocumentError( HRESULT hr, LPCTSTR lpszPathName )
{
   CString strMsg;
   strMsg.Format(_T("An error occurred while converting %s (0x%08X)"),lpszPathName,(unsigned)hr);
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)strMsg);
}

CEAFDocument::PersistenceError CEAFDocument::GetPersistenceError(const WBFL::System::XStructuredLoad& e)
{
   switch (e.GetReasonCode())
   {
   case WBFL::System::XStructuredLoad::Reason::InvalidFileFormat:
   case WBFL::System::XStructuredLoad::Reason::EndOfFile:
   case WBFL::System::XStructuredLoad::Reason::MissingProperty:
   case WBFL::System::XStructuredLoad::Reason::BadValue:
      return PersistenceError::InvalidFormat;

   case WBFL::System::XStructuredLoad::Reason::BadVersion:
      return PersistenceError::BadVersion;

   case WBFL::System::XStructuredLoad::Reason::UserDefined:
      return PersistenceError::AlreadyReported;

   default:
      return PersistenceError::Unknown;
   }
}

CEAFDocument::PersistenceError CEAFDocument::GetPersistenceError(const WBFL::System::XStructuredSave& e)
{
   return e.GetReasonCode() == WBFL::System::XStructuredSave::Reason::BadWrite ? PersistenceError::BadWrite : PersistenceError::Unknown;
}

std::_tstring CEAFDocument::GetBadValueText(LPCTSTR lpszPathName, const WBFL::System::XStructuredSave& e)
{
   std::_tstring property, units;
   for (const auto& field : e.GetContext())
   {
      if (field.Name == _T("property")) property = field.Value;
      if (field.Name == _T("units")) units = field.Value;
   }
   return std::format(_T("{} wasn't saved, because the value of {} isn't a valid number ({}). Correct the value and save again."), lpszPathName, property, units);
}

LPCTSTR CEAFDocument::GetPersistenceErrorText(PersistenceError error)
{
   switch (error)
   {
   case CEAFDocument::PersistenceError::FileNotFound:  return _T("the file was not found");
   case CEAFDocument::PersistenceError::CantOpen:      return _T("the file could not be opened");
   case CEAFDocument::PersistenceError::InvalidFormat: return _T("the file is not in the expected format");
   case CEAFDocument::PersistenceError::BadVersion:    return _T("the file was saved by a newer version of the application");
   case CEAFDocument::PersistenceError::BadWrite:      return _T("the file could not be written");
   default:                                            return _T("unknown error");
   }
}

void CEAFDocument::HandleOpenDocumentError( PersistenceError error, LPCTSTR lpszPathName )
{
   if (error == PersistenceError::AlreadyReported)
      return;

   CString strMsg;
   strMsg.Format(_T("An error occurred while opening %s (%s)"),lpszPathName,GetPersistenceErrorText(error));
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)strMsg);
}

void CEAFDocument::HandleSaveDocumentError( PersistenceError error, LPCTSTR lpszPathName )
{
   if (error == PersistenceError::AlreadyReported)
      return;

   CString strMsg;
   strMsg.Format(_T("An error occurred while saving %s (%s)"),lpszPathName,GetPersistenceErrorText(error));
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)strMsg);
}

bool CEAFDocument::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   // Do nothing by default
   return true;
}

WBFL::EAF::Broker::LoadResult CEAFDocument::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // Do nothing by default
   return WBFL::EAF::Broker::LoadResult::Success;
}

CString CEAFDocument::GetRootNodeName()
{
   CEAFApp* pApp = EAFGetApp();
   CString str = pApp->m_pszAppName;
   str.Trim();
   str.Replace(_T(" "),_T(""));
   return str;
}

Float64 CEAFDocument::GetRootNodeVersion()
{
   return 1.0;
}

void CEAFDocument::OpenDocumentRootNode(WBFL::System::IStructuredSave* pStrSave)
{
   // Open the unit around the entire file
   pStrSave->BeginUnit(GetRootNodeName(),GetRootNodeVersion());
}

void CEAFDocument::CloseDocumentRootNode(WBFL::System::IStructuredSave* pStrSave)
{
   // close the unit around the entire file
   pStrSave->EndUnit();
}

void CEAFDocument::OpenDocumentRootNode(WBFL::System::IStructuredLoad* pStrLoad)
{
   if ( !pStrLoad->BeginUnit(GetRootNodeName()) )
   {
      throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::Reason::InvalidFileFormat, _T(__FILE__), __LINE__);
   }

   Float64 version = pStrLoad->GetVersion();
   if ( GetRootNodeVersion() < version )
   {
      throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::Reason::BadVersion, _T(__FILE__), __LINE__);
   }
}

void CEAFDocument::CloseDocumentRootNode(WBFL::System::IStructuredLoad* pStrLoad)
{
   if ( !pStrLoad->EndUnit() )
   {
      throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::Reason::InvalidFileFormat, _T(__FILE__), __LINE__);
   }
}

BOOL CEAFDocument::SaveTheDocument(LPCTSTR lpszPathName)
{
   // errors are reported under the file's name, not the temporary file's (OnSaveDocument)
   CString strFile = GetSavePathName(lpszPathName);

   WBFL::System::FileStream file;
   if ( !file.open(lpszPathName, false) )
   {
      HandleSaveDocumentError( PersistenceError::CantOpen, strFile );
      return FALSE;
   }

   WBFL::System::StructuredSaveXml save;
   try
   {
      save.BeginSave(&file);

      OpenDocumentRootNode(&save);

      if ( !WriteTheDocument(&save) )
      {
         HandleSaveDocumentError( PersistenceError::Unknown, strFile );
         return FALSE;
      }

      // If this document type supports plugins, save the plug in data
      if ( GetDocumentPluginCATID() != CLSID_NULL )
      {
         GetDocPluginMgr()->SavePluginData(&save);
      }

      CloseDocumentRootNode(&save);

      save.EndSave();
   }
   catch(WBFL::System::XStructuredSave& e)
   {
      WBFL::System::Logger::Exception(OpenLogCategory, e, WBFL::System::LogSeverity::Warning);
      if (e.GetReasonCode() == WBFL::System::XStructuredSave::Reason::BadValue)
      {
         // The file on the disk is still the one that was saved before
         EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, GetBadValueText(strFile, e));
         HandleSaveDocumentError( PersistenceError::AlreadyReported, strFile );
         return FALSE;
      }
      HandleSaveDocumentError( GetPersistenceError(e), strFile );
      return FALSE;
   }

	return TRUE;
}

BOOL CEAFDocument::GetStatusBarMessageString(UINT nID,CString& rMessage) const
{
	// load appropriate string
   BOOL bHandled = FALSE;

	LPTSTR lpsz = rMessage.GetBuffer(255);
	if (AfxLoadString(nID, lpsz) != 0)
	{
		// first newline terminates actual string
		lpsz = _tcschr(lpsz, '\n');
		if (lpsz != nullptr)
      {
			*lpsz = '\0';
      }

      bHandled = TRUE;
	}
	else
	{
		// not found
		TRACE(traceAppMsg, 0, "Warning (CEAFDocument): no message line prompt for ID %d.\n", nID);
      bHandled = FALSE;
	}
	rMessage.ReleaseBuffer();

   return bHandled;
}

BOOL CEAFDocument::GetToolTipMessageString(UINT nID, CString& rMessage) const
{
   CString string;
   // load appropriate string
   BOOL bHandled = FALSE;

   if ( string.LoadString(nID) )
	{
		// tip is after first newline 
      int pos = string.Find('\n');
      if ( 0 < pos )
      {
         rMessage = string.Mid(pos+1);
      }

      bHandled = TRUE;
	}
	else
	{
		// not found
		TRACE1("Warning (CEAFDocument): no tool tip for ID %d.\n", nID);
      bHandled = FALSE;
	}

   return bHandled;
}

void CEAFDocument::EnableUIHints(BOOL bEnable)
{
   m_bUIHints = bEnable;
}

BOOL CEAFDocument::EnableUIHints() const
{
   return m_bUIHints;
}

UINT CEAFDocument::GetUIHintSettings() const
{
   return m_UIHintSettings;
}

void CEAFDocument::SetUIHintSettings(UINT settings)
{
   m_UIHintSettings = settings;
   if ( m_UIHintSettings == EAF_UIHINT_ENABLE_ALL )
   {
      OnUIHintsReset();
   }
}

void CEAFDocument::OnUIHintsReset()
{
   // Does nothing by default
}

void CEAFDocument::DocumentationSourceChanged()
{
   m_strDocumentationMapFile.Empty();
}

CString CEAFDocument::GetDocumentationSetName()
{
   CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)GetDocTemplate();
   auto pluginApp = pTemplate->GetPluginApp();
   return pluginApp->GetDocumentationSetName();
}

CString CEAFDocument::GetDocumentationURL()
{
   CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)GetDocTemplate();
   auto pluginApp = pTemplate->GetPluginApp();
   return pluginApp->GetDocumentationURL();
}

CString CEAFDocument::GetDocumentationMapFile()
{
   if ( m_strDocumentationMapFile.IsEmpty() )
   {
      m_strDocumentationMapFile = EAFGetDocumentationMapFile(GetDocumentationSetName(),GetDocumentationURL());
   }
   return m_strDocumentationMapFile;
}

void CEAFDocument::LoadDocumentationMap()
{
   CString mapFileName(GetDocumentationMapFile());
   VERIFY(EAFLoadDocumentationMap(mapFileName,m_HelpTopics));
}

std::pair<WBFL::EAF::HelpResult,CString> CEAFDocument::GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID)
{
   CString strDocSetName(lpszDocSetName);
   if ( GetDocumentationSetName() == strDocSetName )
   {
      // help topic is supposed to be part of this documentation set
      CString strBaseURL = GetDocumentationURL();

      std::map<UINT,CString>::iterator found(m_HelpTopics.find(nHID));
      if ( found == m_HelpTopics.end() )
      {
         return { WBFL::EAF::HelpResult::TopicNotFound,CString() };
      }

      CString strURL;
      strURL.Format(_T("%s%s"),strBaseURL,found->second);
      return { WBFL::EAF::HelpResult::OK,strURL };
   }
   else
   {
      // check to see of the help topic and documentation set belongs to one of our plug-ins
      auto* pDocPluginMgr = GetDocPluginMgr();
      auto nPlugins = pDocPluginMgr->GetPluginCount();
      for (auto pluginIdx = 0; pluginIdx < nPlugins; pluginIdx++)
      {
         auto pDocPlugin = pDocPluginMgr->GetPlugin(pluginIdx);
         CHECK(pDocPlugin != nullptr);

         if (pDocPlugin->GetDocumentationSetName() == strDocSetName)
         {
            return pDocPlugin->GetDocumentLocation(lpszDocSetName, nHID);
         }
      }
   }

   // if we got this far, the help topic still wasn't found... kick it up to our
   // parent app plug-in
   CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)GetDocTemplate();
   auto pluginApp = pTemplate->GetPluginApp();
   return pluginApp->GetDocumentLocation(lpszDocSetName,nHID);
}

void CEAFDocument::OnCloseDocument()
{
   SetModifiedFlag(FALSE);
   OnStatusChanged();

   // remove ui elements that plug-ins provided
   if ( m_bUIIntegrated )
   {
      CHECK(m_MainMenu != nullptr);
      IntegrateWithUI(FALSE);
      GetPluginCommandManager()->Clear();
   }

   SaveDocumentSettings();

   UnloadDocumentPlugins();

   ResetApplicationIcon();

   // this has to come last as the document deletes itself
   CDocument::OnCloseDocument();

   // DON'T DO ANYTHING ELSE HERE WITH THE DOCUMENT.... Document has deleted itself

   // this must come after OnCloseDocument we the menus reset if there is a start page

   // put the main frame toolbar back the way it was
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->ShowMainFrameToolBar();
   if (pMainFrame->IsWindowVisible()) pMainFrame->ShowStartPage(); // the program hides its window before it closes the last document
   pMainFrame->OnUpdateFrameTitle(FALSE); // now that the document is closed, set the frame title to its default state

   // need to clean up the status bar
   CEAFStatusBar* pStatusBar = pMainFrame->GetStatusBar();
   if ( pStatusBar )
   {
      pStatusBar->Reset();
   }
}

WBFL::EAF::StatusCenter& CEAFDocument::GetStatusCenter()
{
   return *m_pStatusCenter;
}

void CEAFDocument::OnUnitsModeChanging()
{
   OnUpdateAllViews(nullptr,EAF_HINT_UNITS_CHANGING,0);
}

void CEAFDocument::OnUnitsModeChanged(WBFL::EAF::UnitMode newUnitMode)
{
   OnUpdateAllViews(nullptr,EAF_HINT_UNITS_CHANGED,0);
}

WBFL::EAF::TxnManager& CEAFDocument::GetTransactionManager()
{
   return const_cast<WBFL::EAF::TxnManager&>(std::as_const(*this).GetTransactionManager());
}

const WBFL::EAF::TxnManager& CEAFDocument::GetTransactionManager() const
{
   if (!m_pTxnManager)
   {
      m_pTxnManager = const_cast<CEAFDocument*>(this)->CreateTransactionManager();
      CHECK(m_pTxnManager != nullptr);
      m_pValidationStatus = std::make_unique<WBFL::EAF::ValidationStatus>(*m_pStatusCenter, *m_pTxnManager);
      m_pTxnManager->SetCommitHandler([pStatus = m_pValidationStatus.get()] { pStatus->Update(); });
   }
   return *m_pTxnManager;
}

std::unique_ptr<WBFL::EAF::TxnManager> CEAFDocument::CreateTransactionManager()
{
   return std::make_unique<WBFL::EAF::TxnManager>();
}

void CEAFDocument::Execute(const WBFL::EAF::Transaction& rTxn)
{
   CWaitCursor wait;
   GetTransactionManager().Execute(rTxn);
}

void CEAFDocument::Execute(std::unique_ptr<WBFL::EAF::Transaction>&& pTxn)
{
   CWaitCursor wait;
   GetTransactionManager().Execute(std::move(pTxn));
}

void CEAFDocument::Undo()
{
   CWaitCursor wait;
   GetTransactionManager().Undo();
}

void CEAFDocument::Redo()
{
   CWaitCursor wait;
   GetTransactionManager().Redo();
}

void CEAFDocument::Repeat()
{
   CWaitCursor wait;
   GetTransactionManager().Repeat();
}

bool CEAFDocument::CanUndo() const
{
   return GetTransactionManager().CanUndo();
}

bool CEAFDocument::CanRedo() const
{
   return GetTransactionManager().CanRedo();
}

bool CEAFDocument::CanRepeat() const
{
   return GetTransactionManager().CanRepeat();
}

std::_tstring CEAFDocument::UndoName() const
{
   return GetTransactionManager().UndoName();
}

std::_tstring CEAFDocument::RedoName() const
{
   return GetTransactionManager().RedoName();
}

std::_tstring CEAFDocument::RepeatName() const
{
   return GetTransactionManager().RepeatName();
}

IndexType CEAFDocument::GetTxnCount() const
{
   return GetTransactionManager().GetTxnCount();
}

IndexType CEAFDocument::GetUndoCount() const
{
   return GetTransactionManager().GetUndoCount();
}

void CEAFDocument::OnUndo() 
{
   Undo();
}

void CEAFDocument::OnUpdateUndo(CCmdUI* pCmdUI) 
{
   if ( CanUndo() )
   {
      pCmdUI->Enable(TRUE);
      CString strCommand;
      strCommand.Format(_T("Undo %s\tCtrl+Z"),UndoName().c_str());
      pCmdUI->SetText(strCommand);
   }
   else
   {
      pCmdUI->SetText(_T("Undo\tCtrl+Z"));
      pCmdUI->Enable(FALSE);
   }
}

void CEAFDocument::OnRedo() 
{
   ASSERT( CanRedo() );
   Redo();
}

void CEAFDocument::OnUpdateRedo(CCmdUI* pCmdUI) 
{
   if ( CanRedo() )
   {
      pCmdUI->Enable(TRUE);
      CString strCommand;
      strCommand.Format(_T("Redo %s\tCtrl+Y"),RedoName().c_str());
      pCmdUI->SetText(strCommand);
   }
   else
   {
      pCmdUI->SetText(_T("Redo\tCtrl+Y"));
      pCmdUI->Enable(FALSE);
   }
}

void CEAFDocument::ResetUIHints(bool bPrompt)
{
   if (bPrompt)
   {
      CString strText;
      strText = _T("Reset all user interface hints?");
      int result = AfxMessageBox(strText, MB_YESNO);
      if (result == IDNO)
      {
         return;
      }
   }

   UINT hintSettings = GetUIHintSettings();
   hintSettings = EAF_UIHINT_ENABLE_ALL;
   SetUIHintSettings(hintSettings);
}

void CEAFDocument::OnOptionsHints()
{
   ResetUIHints();
}

void CEAFDocument::OnStatusChanged()
{
   CEAFMainFrame* pFrame = EAFGetMainFrame();
   pFrame->OnStatusChanged();
}

void CEAFDocument::DeleteContents()
{
   CDocument::DeleteContents();
   m_MainMenu = nullptr;
   if (m_pTxnManager)
   {
      m_pTxnManager->Clear(); // the transactions were made on the contents that are gone
   }
}

void CEAFDocument::OnCreateInitialize()
{
   // does nothing by default
}

void CEAFDocument::OnCreateFinalize()
{
   if (m_pTxnManager)
   {
      m_pTxnManager->Clear(); // an importer or a wizard makes a new document with edits, but there is nothing before it to go back to
   }

   IntegrateWithUI(TRUE);
   if (m_pValidationStatus)
   {
      m_pValidationStatus->Update(); // a file with problems opens, and the Status Center lists them
   }
   // If the document is in an error state, present the status center to the user
   if (m_pStatusCenter && m_pStatusCenter->GetSeverity() == WBFL::EAF::StatusSeverityType::Error)
   {
      OnViewStatusCenter();
   }
   OnStatusChanged();

   // Sets the AutoSave state on the status bar
   CEAFStatusBar* pStatusBar = EAFGetMainFrame()->GetStatusBar();
   pStatusBar->AutoSaveEnabled(EAFGetApp()->IsAutoSaveEnabled());
}