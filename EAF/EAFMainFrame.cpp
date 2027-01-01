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

// MainFrm.cpp : implementation of the CMainFrame class
//

#include "stdafx.h"
#include "resource.h"
#include <EAF\EAFMainFrame.h>
#include <EAF\ToolBar.h>
#include <EAF\EAFBrokerDocument.h>
#include <EAF\EAFSplashScreen.h>
#include <EAF\EAFApp.h>
#include <EAF\PluginCommandManager.h>
#include <EAF\EAFChildFrame.h>
#include <EAF\EAFUIBoundary.h>
#include <format>
#include <set>
#include "ToolBarDlg.h"

#include "MFCToolBar.h"

#include <ShellScalingApi.h> // needed for Per Monitor DPI information
#include <System\Flags.h>
#include <System\Logger.h>


/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNAMIC(CEAFMainFrame, CMDIFrameWnd)

LRESULT CEAFMainFrame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
   if (message == WBFL::EAF::UI::GetWindowProcExceptionMessage() && lParam != 0)
   {
      // a window outside EAF caught an exception (DManip's CDisplayView)
      WBFL::EAF::UI::ReportWindowProcException(*reinterpret_cast<const std::exception_ptr*>(lParam), (UINT)wParam);
      return TRUE;
   }

   return WBFL::EAF::UI::GuardWindowProc(m_hWnd, message, [&] { return CMDIFrameWnd::WindowProc(message, wParam, lParam); });
}

BOOL CEAFMainFrame::OnCommand(WPARAM wParam, LPARAM lParam)
{
   WBFL::EAF::OperationScope operation(std::format(_T("Command {}"), LOWORD(wParam)));
   return CMDIFrameWnd::OnCommand(wParam, lParam);
}

BEGIN_MESSAGE_MAP(CEAFMainFrame, CMDIFrameWnd)
	//{{AFX_MSG_MAP(CEAFMainFrame)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code !
   ON_WM_SIZE()
   ON_WM_SHOWWINDOW()
   ON_WM_CREATE()
   ON_WM_CLOSE()
   ON_WM_DESTROY()
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXT, 0, 0xFFFF, OnToolTipText)
   ON_NOTIFY_EX_RANGE(TBN_DROPDOWN, 0, 0xFFFF, OnToolbarDropDown)

	ON_COMMAND(ID_CONTEXT_HELP, CMDIFrameWnd::OnContextHelp)
	ON_WM_DROPFILES()

   ON_COMMAND(ID_VIEW_TOOLBAR, OnViewToolBar)
   ON_UPDATE_COMMAND_UI(ID_VIEW_TOOLBAR, OnUpdateViewToolBar)
   ON_COMMAND_RANGE(EAF_TOOLBAR_MENU_BASE, EAF_TOOLBAR_MENU_BASE+EAF_TOOLBAR_MENU_COUNT, OnToolbarMenuSelected)

   ON_MESSAGE(WM_DPICHANGED,OnDpiChanged)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEAFMainFrame construction/destruction

CEAFMainFrame::CEAFMainFrame()
{
   m_pWndCurrentChild = nullptr;

   m_bDisableFailCreateMsg = FALSE;
   m_bCreateCanceled = FALSE;

   m_bDisableHideMainToolBar = FALSE;

   m_pStatusBar = nullptr;
   m_pMainFrameToolBar = nullptr;
   m_pMainMenu = nullptr;
   m_pStartPageWnd = nullptr;

   m_bShowToolTips = TRUE;

   m_bKeepStartPageOpen = FALSE;

   m_ToolBarIDs.push_back(ID_MAINFRAME_TOOLBAR+1);
}

CEAFMainFrame::~CEAFMainFrame()
{
   if ( m_pStatusBar )
   {
      delete m_pStatusBar;
   }

   if (m_pMainFrameToolBar)
   {
      delete m_pMainFrameToolBar;
   }

   m_wndMDIClient.Detach();
}

CEAFStatusBar* CEAFMainFrame::CreateStatusBar()
{
   CEAFStatusBar* pStatusBar = new CEAFStatusBar();
	if (!pStatusBar->Create(this) )
	{
      delete pStatusBar;
      return nullptr;
	}

   return pStatusBar;
}

CToolBar* CEAFMainFrame::CreateMainFrameToolBar()
{
   CToolBar* pToolBar = new CMyToolBar();
   
   DWORD dwToolBarStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_SIZE_DYNAMIC | CBRS_GRIPPER;
   if ( m_bShowToolTips )
   {
      dwToolBarStyle |= CBRS_TOOLTIPS | CBRS_FLYBY;
   }

   if ( !pToolBar->CreateEx(this,TBSTYLE_FLAT | TBSTYLE_TRANSPARENT,dwToolBarStyle,CRect(0,0,0,0), ID_MAINFRAME_TOOLBAR) ||
        !pToolBar->LoadToolBar(IDR_MAINFRAME) )
   {
      delete pToolBar;
      return nullptr;
   }

   pToolBar->GetToolBarCtrl().SetExtendedStyle(TBSTYLE_EX_DRAWDDARROWS);
   int idx = pToolBar->CommandToIndex(ID_FILE_OPEN);
   DWORD dwStyle = pToolBar->GetButtonStyle(idx);
   dwStyle |= BTNS_DROPDOWN;
   pToolBar->SetButtonStyle(idx,dwStyle);

   pToolBar->EnableDocking(CBRS_ALIGN_ANY);
   pToolBar->SetWindowText(AfxGetAppName());

   return pToolBar;
}

CEAFStartPageWnd* CEAFMainFrame::CreateStartPage()
{
   return nullptr;
}

void CEAFMainFrame::DestroyStartPage()
{
   if (m_pStartPageWnd)
   {
      // DestroyWindow() is synchronous and, per normal MFC frame window convention,
      // deletes the CEAFStartPageWnd object itself (via the inherited
      // CFrameWnd::PostNcDestroy()) before returning. m_pStartPageWnd is only a
      // non-owning pointer, so we just clear it here - we must not dereference it again.
      m_pStartPageWnd->DestroyWindow();
      m_pStartPageWnd = nullptr;
   }
}

void CEAFMainFrame::OnSize(UINT nType, int cx, int cy)
{
   CMDIFrameWnd::OnSize(nType,cx,cy);
   ResizeStartPage();
}

void CEAFMainFrame::ResizeStartPage()
{
   if (m_pStartPageWnd )
   {
      // get the range of control bar IDs
      UINT minID = UINT_MAX;
      UINT maxID = 0;

      POSITION pos = m_listControlBars.GetHeadPosition();
      while (pos != nullptr)
      {
         CControlBar* pBar = (CControlBar*)m_listControlBars.GetNext(pos);
         UINT id = pBar->GetDlgCtrlID();
         minID = Min(id, minID);
         maxID = Max(id, maxID);
      }

      CRect rect;
      UINT bkID = m_pStartPageWnd->GetDlgCtrlID();
      RepositionBars(minID, maxID, bkID, CWnd::reposQuery, &rect);
      m_pStartPageWnd->SetWindowPos(nullptr, 0/*rect.left*/, 0/*rect.top*/, rect.Size().cx, rect.Size().cy, SWP_NOZORDER);
   }
}

int CEAFMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CMDIFrameWnd::OnCreate(lpCreateStruct) == -1)
   {
		return -1;
   }

   if ( m_wndMDIClient.Attach(m_hWndMDIClient) == 0 )
   {
      TRACE0("Failed to attach to MDIClient.\n");
      return -1;
   }
	
   // Restore tool tips mode
   m_bShowToolTips = (EAFGetApp()->GetProfileInt(CString((LPCTSTR)IDS_REG_SETTINGS),
                                                 CString((LPCTSTR)IDS_TOOLTIP_STATE),
                                                 1) !=0 );

   // Status Bar
   m_pStatusBar = CreateStatusBar();
   if ( !m_pStatusBar )
   {
      return -1;
   }
   m_pStatusBar->EnableModifiedFlag(FALSE);


   // Tool Bars
   EnableDocking(CBRS_ALIGN_ANY | CBRS_FLOAT_MULTI);
   m_pMainFrameToolBar = CreateMainFrameToolBar();
   if ( !m_pMainFrameToolBar )
	{
		TRACE0("Failed to create toolbar\n");
		return -1;      // fail to create
	}

   // Set the initial scale for the main toolbar
   ResizeToolBarButtons(m_pMainFrameToolBar);
   
   DockControlBar( m_pMainFrameToolBar );

   // Load the state of the application toolbar
   LoadBarState( CString("Toolbars\\") + CString((LPCTSTR)IDS_TOOLBAR_STATE) );

   // Main Menu
   m_pMainMenu = CreateMainMenu();

   // Start Page Window
   ShowStartPage();

	return 0;
}

void CEAFMainFrame::OnShowWindow(BOOL bShow, UINT nStatus)
{
   CMDIFrameWnd::OnShowWindow(bShow, nStatus);

   // Only when the window is shown for the first time. This is also called when MFC hides the window to close
   // the program, before the documents are closed. Changing the size of the window at that time moves the toolbars,
   // and the documents save the wrong positions.
   if (!bShow || m_bIsPlacementRestored)
   {
      return;
   }
   m_bIsPlacementRestored = true;

   // Restore the layout of the application window
   WINDOWPLACEMENT wp;
   if (EAFGetApp()->ReadWindowPlacement(CString((LPCTSTR)IDS_WINDOW_POSITIONS), AfxGetAppName(), &wp))
   {
      HMONITOR hMonitor = MonitorFromRect(&wp.rcNormalPosition, MONITOR_DEFAULTTONULL); // get the monitor that has maximum overlap with the dialog rectangle (returns null if none)
      if (hMonitor != NULL)
      {
         // if dialog is within a monitor, set its position... otherwise the default position will be sued
         SetWindowPos(NULL, wp.rcNormalPosition.left, wp.rcNormalPosition.top, wp.rcNormalPosition.right - wp.rcNormalPosition.left, wp.rcNormalPosition.bottom - wp.rcNormalPosition.top, 0);
         if (wp.flags == WPF_RESTORETOMAXIMIZED)
         {
            ShowWindow(SW_MAXIMIZE);
         }
      }
   }
}

void CEAFMainFrame::OnClose()
{
   CEAFApp* pApp = EAFGetApp();

   // The log tells a program that was closed from one that ended for another reason
   WBFL_LOG(_T("EAF.App"), Info, _T("The main window was asked to close"));

   // Save the layout of the application window
   WINDOWPLACEMENT wp;
   if (GetWindowPlacement(&wp))
   {
      pApp->WriteWindowPlacement(CString((LPCTSTR)IDS_WINDOW_POSITIONS), AfxGetAppName(),&wp);
   }

   // Save the ToolTips state
   pApp->WriteProfileInt(CString((LPCTSTR)IDS_REG_SETTINGS),
                         CString((LPCTSTR)IDS_TOOLTIP_STATE),
                        (m_bShowToolTips != 0) );

   pApp->OnMainFrameClosing();

   DestroyStartPage();

   CMDIFrameWnd::OnClose();
}

void CEAFMainFrame::OnDestroy()
{
   // Save the state of the application toolbar
   SaveBarState( CString("Toolbars\\") + CString((LPCTSTR)IDS_TOOLBAR_STATE) );

   CMDIFrameWnd::OnDestroy();
}

BOOL CEAFMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
   cs.style &= ~WS_VISIBLE;

   return CMDIFrameWnd::PreCreateWindow(cs);
}

BOOL CEAFMainFrame::PreTranslateMessage(MSG* pMsg)
{
   if ( CMDIFrameWnd::PreTranslateMessage(pMsg) )
   {
      return TRUE;
   }

   // Add a toolbar popup menu if a right click happens in the docking space
   if (pMsg->message == WM_RBUTTONDOWN)
   {
      CWnd* pWnd = CWnd::FromHandlePermanent(pMsg->hwnd);
      CControlBar* pBar = DYNAMIC_DOWNCAST(CControlBar, pWnd);

      if (pBar != nullptr)
      {
         CMenu menu;
         menu.CreatePopupMenu();

         int offset = 0;
         std::vector<CString> vNames  = GetToolBarNames();
         std::vector<BOOL>    vStates = GetToolBarStates();
         std::vector<CString>::iterator nameIter  = vNames.begin();
         std::vector<BOOL>::iterator    stateIter = vStates.begin();

         for ( ; nameIter != vNames.end(); nameIter++, stateIter++, offset++ )
         {
            ASSERT( offset <= EAF_TOOLBAR_MENU_COUNT );

            CString strName = *nameIter;
            BOOL bVisible = *stateIter;
            UINT iFlags = MF_STRING | MF_ENABLED;
            if ( bVisible )
            {
               iFlags |= MF_CHECKED;
            }

            CString strToolBarName;
            menu.AppendMenu( iFlags, EAF_TOOLBAR_MENU_BASE + offset, strName );
         }

         CPoint pt;
         pt.x = LOWORD(pMsg->lParam);
         pt.y = HIWORD(pMsg->lParam);
         pBar->ClientToScreen(&pt);

         menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, this );

         return TRUE;
      }
   }
   
	if ( WM_KEYFIRST <= pMsg->message && pMsg->message <= WM_KEYLAST )
   {
      if ( GetAcceleratorTable()->TranslateMessage(this,pMsg) )
      {
         return TRUE;
      }

      CEAFDocument* pDoc = GetDocument();
      if ( pDoc )
      {
         if ( ((CEAFDocTemplate*)pDoc->GetDocTemplate())->GetAcceleratorTable()->TranslateMessage(this,pMsg) )
         {
            return TRUE;
         }

         if (pDoc->GetDocPluginMgr()->GetAcceleratorTable()->TranslateMessage(this, pMsg))
         {
            return TRUE;
         }
      }
   }

   return FALSE; // message needs further processing
}

void CEAFMainFrame::GetMessageString(UINT nID, CString& rMessage) const
{
   BOOL bHandledByPlugin = FALSE;

   CDocument* pActiveDoc = nullptr;
   CMDIChildWnd* pChildWnd = MDIGetActive();
   if ( pChildWnd )
   {
      pActiveDoc = pChildWnd->GetActiveDocument();
   }

   if ( pActiveDoc && pActiveDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)) )
   {
      CEAFDocument* pDoc = (CEAFDocument*)pActiveDoc;
      auto [bSuccess,nPluginCmdID, pCallback] = pDoc->GetPluginCommandManager()->GetCommandCallback(nID);
      if ( bSuccess )
      {
         // this command belongs to one of the plug-ins
         bHandledByPlugin = TRUE;
         if ( pCallback )
         {
            pCallback->GetStatusBarMessageString(nPluginCmdID,rMessage);
         }
         else
         {
            pDoc->GetStatusBarMessageString(nID,rMessage);
         }
      }
   }

   if ( !bHandledByPlugin )
   {
      CEAFApp* pApp = EAFGetApp();
      auto [bSuccess, nPluginCmdID, pCallback] = pApp->GetPluginCommandManager()->GetCommandCallback(nID);
      if ( bSuccess && pCallback )
      {
         // this command belongs to one application of the plug-ins
         bHandledByPlugin = TRUE;
         pCallback->GetStatusBarMessageString(nPluginCmdID,rMessage);
      }
   }

   if ( !bHandledByPlugin && pActiveDoc && pActiveDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)))
   {
      CEAFDocument* pDoc = (CEAFDocument*)pActiveDoc;
      CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();
      if (pTemplate && (pTemplate->GetCommandCallback()))
      {
         bHandledByPlugin = pTemplate->GetCommandCallback()->GetStatusBarMessageString(nID, rMessage);
      }
      else
      {
         bHandledByPlugin = pDoc->GetStatusBarMessageString(nID, rMessage);
      }
   }

   if ( !bHandledByPlugin )
   {
      CMDIFrameWnd::GetMessageString(nID,rMessage);
   }
}

BOOL CEAFMainFrame::OnToolTipText(UINT ,NMHDR* pTTTStruct,LRESULT* pResult)
{
	// need to handle both ANSI and UNICODE versions of the message
	TOOLTIPTEXTA* pTTTA = (TOOLTIPTEXTA*)pTTTStruct;
	TOOLTIPTEXTW* pTTTW = (TOOLTIPTEXTW*)pTTTStruct;

	UINT_PTR nID = pTTTStruct->idFrom;
	if (pTTTStruct->code == TTN_NEEDTEXTA && (pTTTA->uFlags & TTF_IDISHWND) ||
	 	 pTTTStruct->code == TTN_NEEDTEXTW && (pTTTW->uFlags & TTF_IDISHWND))
	{
		// idFrom is actually the HWND of the tool
      nID = ::GetDlgCtrlID((HWND)nID);
	}

   CEAFDocument* pDoc = GetDocument();
   BOOL bHandledByPlugin = FALSE;
   CString strTipText;

   if ( nID != 0 && pDoc && pDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)) )
   {
      auto [bSuccess, nPluginCmdID, pCallback] = pDoc->GetPluginCommandManager()->GetCommandCallback((UINT)nID);
      if ( bSuccess )
      {
         // this command belongs to one of the plug-ins
         if ( pCallback )
         {
            bHandledByPlugin = pCallback->GetToolTipMessageString(nPluginCmdID,strTipText);
         }
         else
         {
            bHandledByPlugin = pDoc->GetToolTipMessageString((UINT)nID,strTipText);
         }
      }
   }

   if ( !bHandledByPlugin )
   {
      CEAFApp* pApp = EAFGetApp();
      auto [bSuccess, nPluginCmdID, pCallback] = pApp->GetPluginCommandManager()->GetCommandCallback((UINT)nID);
      if ( bSuccess && pCallback )
      {
         // this command belongs to one of the application plug-ins
         bHandledByPlugin = pCallback->GetToolTipMessageString(nPluginCmdID,strTipText);
      }
   }

   if (!bHandledByPlugin && pDoc && pDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)) )
   {
      CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();
      if ( pTemplate->GetCommandCallback())
      {
         bHandledByPlugin = pTemplate->GetCommandCallback()->GetToolTipMessageString((UINT)nID,strTipText);
      }
      else
      {
         bHandledByPlugin = pDoc->GetToolTipMessageString((UINT)nID,strTipText);
      }
   }

   if ( bHandledByPlugin )
   {
#ifndef _UNICODE
	   if (pTTTStruct->code == TTN_NEEDTEXTA)
      {
		   lstrcpyn(pTTTA->szText, strTipText, strTipText.GetLength()+1);
      }
	   else
      {
		   _mbstowcsz(pTTTW->szText, strTipText, strTipText.GetLength()+1);
      }
#else
	   if (pTTTStruct->code == TTN_NEEDTEXTA)
      {
		   _wcstombsz(pTTTA->szText, strTipText, strTipText.GetLength()+1);
      }
	   else
      {
		   lstrcpyn(pTTTW->szText, strTipText, strTipText.GetLength()+1);
      }
#endif

      *pResult = 0;

      return TRUE;
   }

   return FALSE; // not handled here
}

BOOL CEAFMainFrame::OnToolbarDropDown(UINT nToolbarID,NMHDR* pnmhdr,LRESULT* plr)
{
   NMTOOLBAR* pnmtb = (NMTOOLBAR*)(pnmhdr);
   UINT nID;

   switch(pnmtb->iItem)
   {
   case ID_FILE_OPEN:
      nID = IDR_RECENT_FILE;
      break;

   default:
      return FALSE;
   }

   CMenu menu;
   menu.LoadMenu(nID);
   CMenu* pPopup = menu.GetSubMenu(0);
   ASSERT(pPopup);

   CRect rc;
   ::SendMessage(pnmtb->hdr.hwndFrom,TB_GETRECT,pnmtb->iItem,(LPARAM)&rc);

   CPoint pntBottomLeft(rc.left,rc.bottom);
   ::ClientToScreen(pnmtb->hdr.hwndFrom,&pntBottomLeft);

   pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_VERTICAL, pntBottomLeft.x, pntBottomLeft.y, this, &rc);

   return TRUE;
}

LRESULT CEAFMainFrame::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
   // Windows expects the application to resize based on the provided rectangle
   RECT* const pRect = (RECT*)lParam;
   if (pRect)
   {
      SetWindowPos(nullptr, pRect->left, pRect->top, pRect->right - pRect->left, pRect->bottom - pRect->top, SWP_NOZORDER | SWP_NOACTIVATE);
   }

   auto Xdpi = LOWORD(wParam);
   auto Ydpi = HIWORD(wParam);

   // resize the toolbar buttons
   ResizeToolBarButtons(m_pMainFrameToolBar, Xdpi, Ydpi);
   for (auto& toolbarInfo : m_ToolBarInfo)
   {
      ResizeToolBarButtons(toolbarInfo.m_ToolBar->m_pToolBar,Xdpi,Ydpi);
   }
   RecalcLayout();

   return 0;
}

void CEAFMainFrame::UpdateFrameTitle(LPCTSTR lpszDocName)
{
   UpdateFrameTitleForDocument(lpszDocName);
}

void CEAFMainFrame::OnUpdateFrameTitle(BOOL bAddToTitle)
{
   // Copied from CMDIFrameWnd
   // Modified to not check if the window is maximized.
   // The filename is always displayed.

   if ((GetStyle() & FWS_ADDTOTITLE) == 0)
   {
      return;     // leave it alone!
   }

   CEAFDocument* pDoc = GetDocument();

   if (bAddToTitle && pDoc)
   {
      if (pDoc->GetPathName().GetLength() == 0)
      {
         UpdateFrameTitleForDocument(pDoc->GetTitle());
      }
      else
      {
         TCHAR title[_MAX_PATH];
         WORD cbBuf = _MAX_PATH;

         ::GetFileTitle(pDoc->GetPathName(),title,cbBuf);

         UpdateFrameTitleForDocument(title);
      }
   }
   else
   {
      UpdateFrameTitleForDocument(nullptr);
   }
}

void CEAFMainFrame::UpdateFrameTitleForDocument(LPCTSTR lpszDocName)
{
   // Copied from CFrameWnd.
   // Modified to remove the :n

   // copy first part of title loaded at time of frame creation
   TCHAR szText[256+_MAX_PATH];


   CString strTitle = m_strTitle;
   CEAFDocument* pDoc = GetDocument();
   if (pDoc)
   {
      CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();
      auto pluginApp = pTemplate->GetPluginApp();
      strTitle = pluginApp->GetName();
   }


   if (GetStyle() & FWS_PREFIXTITLE)
   {
      szText[0] = '\0';   // start with nothing

      // get name of currently active view
      if (lpszDocName != nullptr)
      {
         lstrcpy(szText, lpszDocName);
         lstrcat(szText, _T(" - "));
      }
      lstrcat(szText, strTitle);
   }
   else
   {
      // get name of currently active view
      lstrcpy(szText, strTitle);
      if (lpszDocName != nullptr)
      {
         lstrcat(szText, _T(" - "));
         lstrcat(szText, lpszDocName);
      }
   }

   // set title if changed, but don't remove completely
   // Note: will be excessive for MDI Frame with maximized child
   AfxSetWindowText(m_hWnd, szText);
}

/////////////////////////////////////////////////////////////////////////////
// CEAFMainFrame diagnostics

#ifdef _DEBUG
void CEAFMainFrame::AssertValid() const
{
   // Make sure the module state is that for the CWinApp class
   // before diving down into MFC (if the module state isn't
   // correct, all sorts of asserts will fire)
   AFX_MANAGE_STATE(AfxGetAppModuleState());
	CMDIFrameWnd::AssertValid();
}

void CEAFMainFrame::Dump(CDumpContext& dc) const
{
	CMDIFrameWnd::Dump(dc);
}

#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CEAFMainFrame message handlers
BOOL CEAFMainFrame::DisableFailCreateMessage() const
{
   return m_bDisableFailCreateMsg;
}

void CEAFMainFrame::DisableFailCreateMessage(BOOL bDisable)
{
   m_bDisableFailCreateMsg = bDisable;
}

void CEAFMainFrame::CreateCanceled()
{
   m_bCreateCanceled = TRUE;
}

CEAFDocument* CEAFMainFrame::GetDocument()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   CDocument* pDoc = GetActiveDocument();
   if ( pDoc == nullptr )
   {
      CWinApp* pApp = AfxGetApp();
      if ( pApp->GetOpenDocumentCount() == 1 )
      {
         POSITION templatePosition = pApp->m_pDocManager->GetFirstDocTemplatePosition();
         while (templatePosition != nullptr)
         {
            CDocTemplate* pTemplate = pApp->m_pDocManager->GetNextDocTemplate(templatePosition);
            POSITION docPosition = pTemplate->GetFirstDocPosition();
            if ( docPosition != nullptr )
            {
               pDoc = pTemplate->GetNextDoc(docPosition);
               break;
            }
         }
      }
   }

   if ( pDoc && pDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)) )
   {
      return (CEAFDocument*)pDoc;
   }
   else
   {
      return nullptr;
   }
}

CView* CEAFMainFrame::CreateOrActivateFrame(CEAFDocTemplate* pTemplate)
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   // If a view (specified by pTemplate->GetViewClass()) already exists, 
   // then activate the MDI child window containing
   // the view.  Otherwise, create a new view for the document.
   m_bCreateCanceled = false;
   m_bDisableFailCreateMsg = false;

   CMDIChildWnd* pMDIActive = MDIGetActive();
   ASSERT(pMDIActive != nullptr);

   CDocument* pDoc = pMDIActive->GetActiveDocument();
   ASSERT(pDoc != nullptr);

   // How many of this type of view can we create?
   int max_view_count = pTemplate->GetMaxViewCount();

   if (1 <= max_view_count)
   {
      // Scan all views attached to the document, counting the number
      // of views that are the same type as pViewClass.  Retain a pointer
      // to the last view of this type for activation if necessary
      int view_count = 0;
      CView* pView;
      CView* pLastView = nullptr;
      POSITION pos = pDoc->GetFirstViewPosition();
      while (pos != nullptr && view_count <= max_view_count)
      {
         pView = pDoc->GetNextView(pos);
         if (pView->IsKindOf(pTemplate->GetViewClass()))
         {
            pLastView = pView;
            view_count++;
         }
      }

      if (max_view_count <= view_count)
      {
         // This attempt would cause the maximum view count to be
         // exceeded. Activate the last view of this type.
         CFrameWnd* pFrame = pLastView->GetParentFrame();
         if (pFrame->IsKindOf(RUNTIME_CLASS(CEAFChildFrame)))
         {
            CEAFChildFrame* pEAFFrame = (CEAFChildFrame*)(pFrame);
            pEAFFrame->OnBeforeMaxViewActivate(pTemplate->GetViewCreationData());
         }
         pFrame->ActivateFrame();
         return pLastView;
      }
   }
   

   // If we get this far, the view count is less than the maximum or the
   // maximum is unlimited (-1). Create a new view
   CView* pNewView = 0;
   CMDIChildWnd* pNewFrame = (CMDIChildWnd*)(pTemplate->CreateNewFrame(pDoc, pMDIActive));
   BOOL bCreated = (pNewFrame == nullptr ? FALSE : TRUE);
   if ( !bCreated )
   {
      // Child frame was not created
      if ( !m_bDisableFailCreateMsg )
      {
         // We aren't disabling the message.
         CString msg;
         CString msg1;
         msg1.LoadString( IDS_E_CREATEWND );
         CString msg2;
         msg2.LoadString( IDS_E_LOWRESOURCES );
         AfxFormatString2( msg, IDS_E_FORMAT, msg1, msg2 );
         AfxMessageBox( msg );
      }

      pNewView = 0;
   }
   else
   {
      ASSERT_KINDOF(CMDIChildWnd, pNewFrame);

      pNewFrame->ActivateFrame();
      pTemplate->InitialUpdateFrame(pNewFrame, pDoc);
      pNewFrame->RecalcLayout();
      pNewView = pNewFrame->GetActiveView();
   }

   if ( m_bCreateCanceled )
   {
      // During the initial update process, the user canceled the creation of this
      // view (most likely the OnInitialUpdate() method (or one it calls) displayed
      // a progress window and ther user pressed the cancel button).

      // We need to destroy the view, but lets do it by destroying its frame window.
      pNewFrame->MDIDestroy();

      m_bCreateCanceled = false;
   }

   m_bCreateCanceled = false;
   m_bDisableFailCreateMsg = false;

   return pNewView;
}

std::shared_ptr<WBFL::EAF::Menu> CEAFMainFrame::GetMainMenu()
{
   return m_pMainMenu;
}

std::shared_ptr<WBFL::EAF::AcceleratorTable> CEAFMainFrame::GetAcceleratorTable()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetPluginAppManager()->GetAcceleratorTable();
}

CEAFStatusBar* CEAFMainFrame::GetStatusBar()
{
   return m_pStatusBar;
}

void CEAFMainFrame::SetStatusBar(CEAFStatusBar* pStatusBar)
{
   m_pStatusBar->DestroyWindow();
   delete m_pStatusBar;
   if ( pStatusBar )
   {
      m_pStatusBar = pStatusBar;
      m_pStatusBar->Reset();
   }
   else
   {
      m_pStatusBar = CreateStatusBar();
   }
}

void CEAFMainFrame::HideMainFrameToolBar()
{
   if ( m_bDisableHideMainToolBar )
   {
      return;
   }

   ShowControlBar(m_pMainFrameToolBar,FALSE,FALSE);
}

void CEAFMainFrame::ShowMainFrameToolBar()
{
   if ( m_bDisableHideMainToolBar )
   {
      return;
   }

   ShowControlBar(m_pMainFrameToolBar,TRUE,FALSE);
}

BOOL CEAFMainFrame::KeepStartPageOpen() const
{
   return m_bKeepStartPageOpen;
}

BOOL CEAFMainFrame::KeepStartPageOpen(BOOL bKeepOpen)
{
   BOOL bOldValue = m_bKeepStartPageOpen;
   m_bKeepStartPageOpen = bKeepOpen;
   return bOldValue;
}

void CEAFMainFrame::HideStartPage()
{
   if (!m_bKeepStartPageOpen && m_pStartPageWnd)
   {
      // The start page is an MDI child window. Windows lists those in the Window menu, also when they are hidden, so it has to be closed.
      // ShowStartPage makes a new one when the document closes. It is closed with a posted message, because the user can have opened
      // the document with a click in the start page, and a window can't be destroyed while it handles a click.
      m_pStartPageWnd->ShowWindow(SW_HIDE);
      m_pStartPageWnd->PostMessage(WM_CLOSE);
      m_pStartPageWnd = nullptr; // it deletes itself
   }
}

void CEAFMainFrame::ShowStartPage()
{
   if (m_pStartPageWnd == nullptr)
   {
      m_pStartPageWnd = CreateStartPage();
      if (m_pStartPageWnd)
      {
         m_pStartPageWnd->Create(nullptr, _T("Start Page"), WS_CHILD | WS_VISIBLE, rectDefault, this);
         ResizeStartPage();
      }
   }
   else
   {
      m_pStartPageWnd->ShowWindow(SW_SHOW);
   }
}

UINT CEAFMainFrame::GetNextToolBarID()
{
   // If this assert fires, you probably didn't get the main window from the correct module state
   ASSERT(m_ToolBarIDs.size() != 0);
  
   std::vector<UINT>::iterator iter;
   for ( iter = m_ToolBarIDs.begin(); iter != m_ToolBarIDs.end(); iter++ )
   {
      UINT id = *iter;
      if ( id == -1 )
      {
         iter--;     // back up one
         id = *iter; // get the id
         iter++;     // advance the iter
         id++;       // increment the id
         *iter = id; // assign id to this place in the vector
         return id;  // done
      }
   }

   // if we got this far, then all of the spots in the vector are used... add one at the end
   UINT id = m_ToolBarIDs.back();
   id++;
   m_ToolBarIDs.push_back(id);
   return id;
}

void CEAFMainFrame::RecycleToolBarID(UINT id)
{
   std::vector<UINT>::iterator iter;
   for ( iter = m_ToolBarIDs.begin(); iter != m_ToolBarIDs.end(); iter++ )
   {
      if ( *iter == id )
      {
         *iter = -1;
         return;
      }
   }

   CHECK(false); // should never get here... id wasn't in the vector
}

UINT CEAFMainFrame::CreateToolBar(LPCTSTR lpszName, std::shared_ptr<WBFL::EAF::PluginCommandManager> pCmdMgr)
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());

   if ( EAF_TOOLBAR_MENU_COUNT <= m_ToolBarInfo.size() )
   {
      CHECK(false); // can't load any more toolbars as the maximum has been reached
      return -1;
   }

   CHECK(pCmdMgr != nullptr);
   if ( pCmdMgr == nullptr )
   {
      return -1; // must have a command manager
   }

   UINT tbID = GetNextToolBarID(); // this is a unique child window ID


   auto pToolBar = std::make_unique<CMyToolBar>();
   DWORD dwToolBarStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_SIZE_DYNAMIC | CBRS_GRIPPER;
   if ( m_bShowToolTips )
   {
      dwToolBarStyle |= CBRS_TOOLTIPS | CBRS_FLYBY;
   }

   pToolBar->CreateEx(this,TBSTYLE_FLAT | TBSTYLE_TRANSPARENT,dwToolBarStyle,CRect(0,0,0,0),tbID);
   pToolBar->EnableDocking(CBRS_ALIGN_ANY);
   pToolBar->SetWindowText(lpszName);

   ToolBarRecord tbRecord;
   tbRecord.m_ToolBar = std::make_shared<WBFL::EAF::ToolBar>();
   tbRecord.m_ToolBarID = tbID;
   tbRecord.m_ToolBar->m_ToolBarID  = tbID;
   tbRecord.m_ToolBar->m_pCmdMgr    = pCmdMgr;
   tbRecord.m_ToolBar->m_pToolBar = pToolBar.release();;
   tbRecord.m_ToolBar->bOwnsToolBar = true;

   if ( m_ToolBarInfo.size() == 0 )
   {
      DockControlBar(tbRecord.m_ToolBar->m_pToolBar);
   }
   else
   {
      CToolBar* pPrevToolBar = m_ToolBarInfo.back().m_ToolBar->m_pToolBar;
      DockControlBarLeftOf(tbRecord.m_ToolBar->m_pToolBar,pPrevToolBar);
   }

   // Scale toolbars as they are created
   ResizeToolBarButtons(tbRecord.m_ToolBar->m_pToolBar);

   m_ToolBarInfo.push_back(tbRecord);

   return tbID;
}

std::shared_ptr<WBFL::EAF::ToolBar> CEAFMainFrame::GetToolBar(UINT toolbarID)
{
   if ( m_ToolBarInfo.size() == 0 )
   {
      return nullptr;
   }

   ToolBarRecord key;
   key.m_ToolBarID = toolbarID;
   ToolBarInfo::iterator found = std::find(m_ToolBarInfo.begin(),m_ToolBarInfo.end(),key);
   if ( found == m_ToolBarInfo.end() )
   {
      return nullptr; // like CFrameWnd::GetControlBar
   }

   ToolBarRecord tbRecord = *found;
   return tbRecord.m_ToolBar;
}

void CEAFMainFrame::DestroyToolBar(UINT tbID)
{
   ToolBarRecord key;
   key.m_ToolBarID = tbID;
   ToolBarInfo::iterator found = std::find(m_ToolBarInfo.begin(),m_ToolBarInfo.end(),key);
   if ( found == m_ToolBarInfo.end() )
   {
      CHECK(false); // not found? why?
      return;
   }

   ToolBarRecord& tbRecord = *found;

   m_ToolBarInfo.erase(found);

   RecycleToolBarID(tbID);

   RecalcLayout();
}

void CEAFMainFrame::EnableModifiedFlag(BOOL bEnable)
{
   if ( m_pStatusBar && m_pStatusBar->GetSafeHwnd() )
   {
      m_pStatusBar->EnableModifiedFlag(bEnable);
   }
}

void CEAFMainFrame::OnStatusChanged()
{
   if ( m_pStatusBar && m_pStatusBar->GetSafeHwnd() )
   {
      m_pStatusBar->OnStatusChanged();
   }
}

void CEAFMainFrame::OnDropFiles(HDROP hDropInfo) 
{
   // Don't allow multiple files to be dropped
	UINT nFiles = ::DragQueryFile(hDropInfo, (UINT)-1, nullptr, 0);
   if (1 < nFiles)
   {
      ::AfxMessageBox(_T("Error - Multiple file drop not allowed. Please drop one file at a time."),MB_ICONEXCLAMATION|MB_OK);
   }
   else
   {
      CMDIFrameWnd::OnDropFiles(hDropInfo);
   }
}

void CEAFMainFrame::OnViewToolBar() 
{
   CToolBarDlg dlg;
   dlg.m_strToolBarNames = GetToolBarNames();
   dlg.m_ToolBarStates   = GetToolBarStates();
   dlg.m_bShowToolTips   = m_bShowToolTips;
   
   if ( dlg.DoModal() == IDOK )
   {
      m_bShowToolTips = dlg.m_bShowToolTips;
      SetToolBarStates( dlg.m_ToolBarStates );
   }
}

void CEAFMainFrame::OnUpdateViewToolBar(CCmdUI* pCmdUI) 
{
   // Does nothing... Gobble up this message so the MFC
   // framework wont put a check mark next to the menu item.
}

void CEAFMainFrame::OnToolbarMenuSelected(UINT id)
{
   CHECK(EAF_TOOLBAR_MENU_BASE <= id && id < EAF_TOOLBAR_MENU_BASE + EAF_TOOLBAR_MENU_COUNT);
   UINT base = EAF_TOOLBAR_MENU_BASE;
   UINT idx = id - base;
   CHECK(idx < EAF_TOOLBAR_MENU_COUNT);
   ToggleToolBarState( idx );
}

void CEAFMainFrame::DockControlBarLeftOf(CToolBar* Bar,CToolBar* LeftOf)
{
   CRect rect;
   DWORD dw;
   UINT n;

   // get MFC to adjust the dimensions of all docked ToolBars
   // so that GetWindowRect will be accurate
   RecalcLayout();
   LeftOf->GetWindowRect(&rect);
   rect.OffsetRect(1,0);
   dw=LeftOf->GetBarStyle();
   n = 0;
   n = (dw&CBRS_ALIGN_TOP) ? AFX_IDW_DOCKBAR_TOP : n;
   n = (dw&CBRS_ALIGN_BOTTOM && n==0) ? AFX_IDW_DOCKBAR_BOTTOM : n;
   n = (dw&CBRS_ALIGN_LEFT && n==0) ? AFX_IDW_DOCKBAR_LEFT : n;
   n = (dw&CBRS_ALIGN_RIGHT && n==0) ? AFX_IDW_DOCKBAR_RIGHT : n;

   // When we take the default parameters on rect, DockControlBar will dock
   // each Toolbar on a separate line.  By calculating a rectangle, we in effect
   // are simulating a Toolbar being dragged to that location and docked.
   DockControlBar(Bar,n,&rect);
}

std::vector<CString> CEAFMainFrame::GetToolBarNames()
{
   std::vector<CString> vNames;

   // Resource ID's of the toolbars.
   for ( auto& info : m_ToolBarInfo )
   {
      CString strName;
      info.m_ToolBar->GetWindowText(strName);
      vNames.push_back( strName );
   }

   if ( vNames.size() == 0 )
   {
      ASSERT(GetActiveDocument() == nullptr); // there shouldn't be a document open (unless the current document does not have toolbars)
      if ( GetActiveDocument() == nullptr )
      {
         CString strName;
         m_pMainFrameToolBar->GetWindowText(strName);
         vNames.push_back(strName);
      }
   }

   return vNames;
}

std::vector<BOOL> CEAFMainFrame::GetToolBarStates()
{
   std::vector<BOOL> vStates;

   for(auto& tbRecord : m_ToolBarInfo)
   {
      vStates.push_back( tbRecord.m_ToolBar->IsWindowVisible() ? TRUE : FALSE );
   }


   if ( vStates.size() == 0 )
   {
      ASSERT(GetActiveDocument() == nullptr); // there shouldn't be a document open (unless the current document does not have toolbars)
      if ( GetActiveDocument() == nullptr )
      {
         CString strName;
         vStates.push_back(m_pMainFrameToolBar->IsWindowVisible() ? TRUE : FALSE);
      }
   }

   return vStates;
}

void CEAFMainFrame::SetToolBarStates(const std::vector<BOOL>& vStates)
{
   if ( m_ToolBarInfo.size() == 0 )
   {
      CHECK(vStates.size() == 1 );
      // this is the main frame toolbar state
      SetToolBarState(m_pMainFrameToolBar,vStates.front());
   }
   else
   {
      CHECK( vStates.size() == m_ToolBarInfo.size() );

      ToolBarInfo::iterator tb_iter = m_ToolBarInfo.begin();
      std::vector<BOOL>::const_iterator state_iter = vStates.begin();
      for ( ; tb_iter < m_ToolBarInfo.end() && state_iter < vStates.end(); tb_iter++, state_iter++ )
      {
         auto& tbRecord = *tb_iter;
         BOOL bShow = *state_iter;
         SetToolBarState(tbRecord.m_ToolBar->m_pToolBar,bShow);
      }
   }
}

void CEAFMainFrame::SetToolBarState(CToolBar* pToolBar,BOOL bShow)
{
   BOOL bIsVisible = pToolBar->IsWindowVisible();

   if ( bIsVisible && !bShow || !bIsVisible && bShow )
   {
     ShowControlBar( pToolBar, bShow, FALSE );
   }

   DWORD dwStyle = pToolBar->GetBarStyle();
   BOOL bToolTipsEnabled = WBFL::System::IsAnySet( dwStyle, CBRS_TOOLTIPS );
   if ( bToolTipsEnabled && !m_bShowToolTips || !bToolTipsEnabled && m_bShowToolTips )
   {
      if ( m_bShowToolTips )
      {
         WBFL::System::SetFlags(dwStyle, CBRS_TOOLTIPS | CBRS_FLYBY );
      }
      else
      {
         WBFL::System::ClearFlags(dwStyle, CBRS_TOOLTIPS | CBRS_FLYBY );
      }

      pToolBar->SetBarStyle( dwStyle );
   }
}

void CEAFMainFrame::ToggleToolBarState(UINT idx)
{
   if ( m_ToolBarInfo.size() == 0 )
   {
      BOOL bIsVisible = m_pMainFrameToolBar->IsWindowVisible();
      ShowControlBar( m_pMainFrameToolBar, !bIsVisible, FALSE );
   }
   else
   {
      auto& tbRecord = m_ToolBarInfo[idx];
      BOOL bIsVisible = tbRecord.m_ToolBar->IsWindowVisible();
      ShowControlBar( tbRecord.m_ToolBar->m_pToolBar, !bIsVisible, FALSE );
   }
}

namespace
{
   // Removes the records from a toolbar layout that isUsable returns false for
   template <typename Predicate>
   void RemoveUnusableRecords(CDockState& state, Predicate isUsable)
   {
      for (INT_PTR i = state.m_arrBarInfo.GetSize() - 1; 0 <= i; i--)
      {
         auto* pInfo = (CControlBarInfo*)state.m_arrBarInfo[i];
         if (!isUsable(*pInfo))
         {
            state.m_arrBarInfo.RemoveAt(i);
            delete pInfo;
         }
      }
   }

   // The list of a dock bar also has 0 for the end of a row, and place holders, which are greater than 0xffff
   bool IsToolBarID(UINT id) { return id != 0 && id <= 0xffff; }

   // MFC makes a floating frame for every floating record of a layout. A frame without a toolbar is never destroyed, but it
   // is saved. When such records are loaded, their number doubles every time a document is opened.
   bool HasToolBar(const CControlBarInfo& info)
   {
      for (INT_PTR i = 0; i < info.m_arrBarID.GetSize(); i++)
      {
         if (IsToolBarID(info.m_arrBarID[i])) return true;
      }
      return false;
   }

   int GetSavedRecordCount(LPCTSTR lpszProfileName)
   {
      return (int)AfxGetApp()->GetProfileInt(CString(lpszProfileName) + _T("-Summary"), _T("Bars"), 0); // names are from MFC, dockstat.cpp
   }
}

void CEAFMainFrame::LoadBarState(LPCTSTR lpszProfileName)
{
	CDockState state;
	state.LoadState(lpszProfileName);
   {
      AFX_MANAGE_STATE(AfxGetAppModuleState());

      // The layout can be from another time, or a mix of the layouts of two programs that were closed together.
      // Keep the records of toolbars that exist, and a toolbar in one place only. Docked comes before floating.
      std::set<UINT> placed;
      for (bool bFloating : { false, true })
      {
         for (INT_PTR i = 0; i < state.m_arrBarInfo.GetSize(); i++)
         {
            auto* pInfo = (CControlBarInfo*)state.m_arrBarInfo[i];
            if ((pInfo->m_bFloating != FALSE) != bFloating) continue;
            for (INT_PTR j = pInfo->m_arrBarID.GetSize() - 1; 0 <= j; j--)
            {
               const UINT id = pInfo->m_arrBarID[j];
               if (IsToolBarID(id) && (GetControlBar(id) == nullptr || !placed.insert(id).second))
               {
                  pInfo->m_arrBarID.RemoveAt(j);
               }
            }
         }
      }
      RemoveUnusableRecords(state, [this](const CControlBarInfo& info) { return info.m_bFloating ? HasToolBar(info) : GetControlBar(info.m_nBarID) != nullptr; });

   	SetDockState(state);
   }
}

void CEAFMainFrame::SaveBarState(LPCTSTR lpszProfileName) const
{
	CDockState state;
   {
      AFX_MANAGE_STATE(AfxGetAppModuleState());
	   GetDockState(state);
   }
   RemoveUnusableRecords(state, [](const CControlBarInfo& info) { return !info.m_bFloating || HasToolBar(info); });

   const int nOldRecords = GetSavedRecordCount(lpszProfileName);
	state.SaveState(lpszProfileName);

   // MFC leaves the records after the last one in the registry
   for (int i = GetSavedRecordCount(lpszProfileName); i < nOldRecords; i++)
   {
      CString strSection;
      strSection.Format(_T("%s-Bar%d"), lpszProfileName, i);
      AfxGetApp()->WriteProfileString(strSection, nullptr, nullptr);
   }
}

void CEAFMainFrame::GetDpi(UINT* pXdpi, UINT* pYdpi)
{
   HMONITOR hMonitor = MonitorFromWindow(GetSafeHwnd(), MONITOR_DEFAULTTONEAREST);
   HRESULT hr = GetDpiForMonitor(hMonitor, MDT_DEFAULT, pXdpi, pYdpi);
   CHECK(*pXdpi == *pYdpi);
}

void CEAFMainFrame::ResizeToolBarButtons()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());

   UINT Xdpi, Ydpi;
   GetDpi(&Xdpi, &Ydpi);
   WPARAM wParam = MAKEWPARAM(Xdpi, Ydpi);
   OnDpiChanged(wParam, 0L);
}

void CEAFMainFrame::ResizeToolBarButtons(CToolBar* pToolBar)
{
   UINT Xdpi, Ydpi;
   GetDpi(&Xdpi, &Ydpi);
   ResizeToolBarButtons(pToolBar, Xdpi, Ydpi);
}

void CEAFMainFrame::ResizeToolBarButtons(CToolBar* pToolBar, UINT Xdpi, UINT Ydpi)
{
   CSize bmpSize(16, 15);
   CSize btnSize(MulDiv(bmpSize.cx + 7, Xdpi, USER_DEFAULT_SCREEN_DPI), MulDiv(bmpSize.cy + 6, Ydpi, USER_DEFAULT_SCREEN_DPI));
   pToolBar->SetSizes(btnSize, bmpSize);
   pToolBar->Invalidate();
}

std::shared_ptr<WBFL::EAF::Menu> CEAFMainFrame::CreateMainMenu()
{
   CEAFApp* pApp = EAFGetApp();
   return WBFL::EAF::Menu::CreateMenu(this,pApp->GetPluginCommandManager());
}

//----------------------------------------------------------------
// This function finds the CMDIChildWnd in the list of windows
// maintained by the application's MDIClient window following the
// one pointed to by the member variable m_pWndCurrentChild. If no
// further CMDIChildWnds are in the list, nullptr is returned.
//----------------------------------------------------------------
void CEAFMainFrame::InitMDIChildWndEnum()
{
   m_pWndCurrentChild = nullptr;
}

CMDIChildWnd* CEAFMainFrame::GetNextMDIChildWnd()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());

   if (!m_pWndCurrentChild)
     {
      // Get the first child window.
      m_pWndCurrentChild = m_wndMDIClient.GetWindow(GW_CHILD);
     }
   else
     {
      // Get the next child window in the list.
        m_pWndCurrentChild=
           (CMDIChildWnd*)m_pWndCurrentChild->GetWindow(GW_HWNDNEXT);
     }

   if (!m_pWndCurrentChild)
     {
      // No child windows exist in the MDIClient,
      // or you are at the end of the list. This check
      // will terminate any recursion.
      return nullptr;
     }

  // Check the kind of window
    if (!m_pWndCurrentChild->GetWindow(GW_OWNER))
      {
        if (m_pWndCurrentChild->
                           IsKindOf(RUNTIME_CLASS(CMDIChildWnd)))
          {
                 // CMDIChildWnd or a derived class.
                 return (CMDIChildWnd*)m_pWndCurrentChild;
          }
        else
          {
                 // Window is foreign to the MFC framework.
                 // Check the next window in the list recursively.
                 return GetNextMDIChildWnd();
          }
      }
    else
      {
          // Title window associated with an iconized child window.
          // Recurse over the window manager's list of windows.
          return GetNextMDIChildWnd();
      }
}

//-----------------------------------------------------------------
// This function counts the number of CMDIChildWnd objects
// currently maintained by the MDIClient.
//-----------------------------------------------------------------

int CEAFMainFrame::GetCountMDIChildWnds()
{
 int count = 0;

 CMDIChildWnd* pChild = GetNextMDIChildWnd();
 while (pChild)
  {
    count++;
    pChild = GetNextMDIChildWnd();
  }
 return count;
}
				