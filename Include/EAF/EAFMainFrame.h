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

// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include <EAF\EAFExp.h>
#include <EAF\EAFDocTemplate.h>
#include <EAF\Menu.h>
#include <EAF\ToolBar.h>
#include <EAF\EAFStatusBar.h>
#include <EAF\AcceleratorTable.h>
#include <EAF\EAFStartPageWnd.h>
#include <vector>

// The following control bar id's are reserved by MFC. (see AFXRES.h)
// We must start numbering our control bars after 0xE803
//#define AFX_IDW_TOOLBAR                 0xE800  // main Toolbar for window
//#define AFX_IDW_STATUS_BAR              0xE801  // Status bar window
//#define AFX_IDW_PREVIEW_BAR             0xE802  // PrintPreview Dialog Bar
//#define AFX_IDW_RESIZE_BAR              0xE803  // OLE in-place resize bar
#define ID_MAINFRAME_TOOLBAR              0xE804

class CPluginCommnadManager;
class CEAFDocument;

class EAFCLASS CEAFMainFrame : public CMDIFrameWnd
{
	DECLARE_DYNAMIC(CEAFMainFrame)
public:
	CEAFMainFrame();

// Attributes
public:

// Operations
public:
   CEAFDocument* GetDocument();
   CView* CreateOrActivateFrame(CEAFDocTemplate* pTemplate);

	// For customizing the default messages on the status bar
   virtual void GetMessageString(UINT nID, CString& rMessage) const;

   // Creating a window was canceled by a user action.
   // Call this method before creation is complete and
   // the window will be destroyed (as if it was never created).
   void CreateCanceled();

   // Call this method if you don't want the view failed error message displayed.
   BOOL DisableFailCreateMessage() const;
   void DisableFailCreateMessage(BOOL bDisable = TRUE);

   std::shared_ptr<WBFL::EAF::Menu> GetMainMenu();
   std::shared_ptr<WBFL::EAF::AcceleratorTable> GetAcceleratorTable();
   CEAFStatusBar* GetStatusBar();
   void SetStatusBar(CEAFStatusBar* pStatusBar);

   void HideMainFrameToolBar();
   void ShowMainFrameToolBar();

   // Start Page handling

   /// @brief Sets whether the start page should remain open when HideStartPage() is called
   /// @param bKeepOpen TRUE to keep the start page open, FALSE to allow it to be hidden
   /// @return The previous value of this setting
   BOOL KeepStartPageOpen(BOOL bKeepOpen);

   /// @brief Indicates whether the start page is kept open when HideStartPage() is called
   /// @return TRUE if the start page is kept open, otherwise FALSE
   BOOL KeepStartPageOpen() const;

   /// @brief Shows the start page. If it isn't open, it is created with CreateStartPage()
   void ShowStartPage();

   /// @brief Closes the start page window, unless KeepStartPageOpen() is set to TRUE. It disappears at once, and is destroyed when the
   /// messages that were sent before are handled. A start page that opens a document must post a command for it, as for the File menu
   /// (ID_FILE_OPEN, ID_FILE_MRU_FILE1), so that it isn't destroyed while it handles a click.
   void HideStartPage();

   UINT CreateToolBar(LPCTSTR lpszName, std::shared_ptr<WBFL::EAF::PluginCommandManager> pCmdMgr);
   std::shared_ptr<WBFL::EAF::ToolBar> GetToolBar(UINT toolbarID);
   void DestroyToolBar(UINT toolbarID);

   /// Enables/disables the "Modified" flag on the status bar
   void EnableModifiedFlag(BOOL bEnable);

   virtual void UpdateFrameTitle(LPCTSTR lpszDocName);

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMainFrame)
   virtual void OnClose();
   virtual void OnDestroy();

public:
   BOOL PreCreateWindow(CREATESTRUCT& cs);
   BOOL PreTranslateMessage(MSG* pMsg);
	//}}AFX_VIRTUAL

protected:
   // Guards the window procedure: a failure in any message is caught, then presented once Windows' callback returns (EAFUIBoundary.h)
   virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) override;

   // Names each command in the log (an OperationScope, "Command <id>")
   virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;

public:

   // called by the framework when the status center status changes
   virtual void OnStatusChanged();

   void InitMDIChildWndEnum();
   CMDIChildWnd* GetNextMDIChildWnd();
   int GetCountMDIChildWnds();

// Implementation
public:
	virtual ~CEAFMainFrame();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:  
   CWnd m_wndMDIClient;
   CWnd* m_pWndCurrentChild;

   // Factory method for creating the main frame main menu object
   virtual std::shared_ptr<WBFL::EAF::Menu> CreateMainMenu();
   std::shared_ptr<WBFL::EAF::Menu> m_pMainMenu;

   // control bar embedded members
   CEAFStatusBar*  m_pStatusBar;
   CToolBar* m_pMainFrameToolBar;
   bool m_bIsPlacementRestored{ false }; // the position and size of the window are restored once
   BOOL m_bDisableHideMainToolBar;

   struct ToolBarRecord
   {
      std::shared_ptr<WBFL::EAF::ToolBar> m_ToolBar;
      UINT m_ToolBarID;

      bool operator<(const ToolBarRecord& other) const
      { return m_ToolBarID < other.m_ToolBarID; }

      bool operator==(const ToolBarRecord& other) const
      { return m_ToolBarID == other.m_ToolBarID; }
   };

   using ToolBarInfo = std::vector<ToolBarRecord>;
   ToolBarInfo m_ToolBarInfo;
   std::vector<UINT> m_ToolBarIDs;
   void SetToolBarState(CToolBar* pToolBar,BOOL bShow);
   UINT GetNextToolBarID();
   void RecycleToolBarID(UINT id);

   BOOL m_bDisableFailCreateMsg;
   BOOL m_bCreateCanceled;

   virtual CEAFStatusBar* CreateStatusBar();
   virtual CToolBar* CreateMainFrameToolBar();

   /// @brief Creates the start page window. Override this method in your CEAFMainFrame-derived
   /// main frame class to supply a CEAFStartPageWnd-derived window for your application's start
   /// page. Construct the window with "new" but do not call Create() on it - the framework does
   /// that for you. Ownership passes to the framework, which follows MFC's normal convention for
   /// frame windows: the window deletes itself (via the inherited CFrameWnd::PostNcDestroy())
   /// when it is destroyed. The default implementation returns nullptr, meaning the application
   /// has no start page.
   /// @return The start page window, or nullptr if the application has no start page
   virtual CEAFStartPageWnd* CreateStartPage();

private:
   /// @brief Lays out the start page window within the main frame's client area. Called
   /// automatically by the framework; not intended to be overridden.
   void ResizeStartPage();

   /// @brief Closes and releases the start page window. Called automatically by the framework;
   /// not intended to be overridden.
   void DestroyStartPage();

   /// @brief The start page window created by CreateStartPage(), or nullptr if the application
   /// has no start page or the start page has not yet been created. Non-owning: the window
   /// owns itself per MFC convention and is torn down via DestroyWindow() in DestroyStartPage().
   CEAFStartPageWnd* m_pStartPageWnd;

   /// @brief Indicates whether the start page should remain open (visible) when HideStartPage()
   /// is called
   BOOL m_bKeepStartPageOpen;


// Generated message map functions
protected:
	//{{AFX_MSG(CEAFMainFrame)
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code!
   afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
   afx_msg void OnDropFiles(HDROP hDropInfo);
   afx_msg void OnViewToolBar();
   afx_msg void OnUpdateViewToolBar(CCmdUI* pCmdUI);
   afx_msg void OnToolbarMenuSelected(UINT id);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_MSG
   afx_msg BOOL OnToolTipText(UINT nID,NMHDR* pTTTStruct,LRESULT* pResult);
   afx_msg BOOL OnToolbarDropDown(UINT nID,NMHDR* pnmhdr,LRESULT* plr);
   afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);

   virtual void OnUpdateFrameTitle(BOOL bAddToTitle);
   void UpdateFrameTitleForDocument(LPCTSTR lpszDocName);

	DECLARE_MESSAGE_MAP()

   friend CEAFDocument;

private:
   void DockControlBarLeftOf(CToolBar* Bar,CToolBar* LeftOf);
   std::vector<BOOL> GetToolBarStates();
   std::vector<CString> GetToolBarNames();
   void SetToolBarStates(const std::vector<BOOL>& vStates);
   void ToggleToolBarState(UINT idx);
	void LoadBarState(LPCTSTR lpszProfileName);
	void SaveBarState(LPCTSTR lpszProfileName) const;
   void ResizeToolBarButtons();
   void ResizeToolBarButtons(CToolBar* pToolBar);
   void ResizeToolBarButtons(CToolBar* pToolBar, UINT Xdpi, UINT Ydpi);
   void GetDpi(UINT* pXdpi, UINT* pYdpi);

   BOOL m_bShowToolTips;
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

