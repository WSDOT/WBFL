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

#include <EAF\EAFExp.h>
#include <EAF\EAFViewGuard.h>
#include <EAF\Menu.h>
#include <EAF\ToolBar.h>
#include <EAF\DocPluginManager.h>
#include <EAF\EAFApp.h>
#include <EAF\StatusCenter.h>
#include <EAF\Broker.h>
#include <EAF\TxnManager.h>
#include <EAF\ValidationStatus.h>
#include <System\IStructuredLoad.h>
#include <filesystem>
#include <System\IStructuredSave.h>
#include <System\XStructuredLoad.h>
#include <System\ProblemReport.h>

class CEAFDocTemplate;
class CEAFMainFrame;
class CStatusCenterDlg;
class IEAFStatusCenterEventSink;
class CMyStatusCenterEventSink;

namespace WBFL
{
   namespace EAF
   {
	  class PluginCommandManager;
     class Transaction;
   };
};

/////////////////////////////////////////////////////////////
// CEAFDocument
//
// Derived from CDocument, the CEAFDocument class is the base class
// for all EAF documents. This document class provides users with
// predefined implementations for an application Status Center,
// Transaction based editing (Undo/Redo), and plug-in components.
//
// Plug-in components can add menus, menu commands to existing menus,
// toolbars, and buttons to existing toolbars.
//
// Use this as the base class for documents that do not use the 
// Agent/Broker architecture

class EAFCLASS CEAFDocument : public CDocument, public iUnitModeListener, public WBFL::EAF::UI::IViewGuardDocument
{
public:
   /// Why a document couldn't be opened or saved. Passed to HandleOpenDocumentError and HandleSaveDocumentError.
   ///
   /// To report a specific error from LoadTheDocument, WriteTheDocument or the root-node functions, throw
   /// WBFL::System::XStructuredLoad or XStructuredSave with a reason; the framework maps it:
   /// InvalidFileFormat and EndOfFile -> InvalidFormat, BadVersion -> BadVersion, BadWrite -> BadWrite,
   /// UserDefined -> AlreadyReported (the error has been shown to the user), anything else -> Unknown.
   enum class PersistenceError
   {
      FileNotFound,    ///< the file doesn't exist
      CantOpen,        ///< the file couldn't be opened
      InvalidFormat,   ///< the file isn't in the expected format
      BadVersion,      ///< the file was saved by a newer version of the application
      BadWrite,        ///< the file couldn't be written
      AlreadyReported, ///< the error has already been shown to the user; don't show another message
      Unknown          ///< any other failure, including LoadTheDocument returning Error or WriteTheDocument returning false
   };

   /// Maps a native structured-load exception to a PersistenceError (see PersistenceError)
   static PersistenceError GetPersistenceError(const WBFL::System::XStructuredLoad& e);

   /// Maps a native structured-save exception to a PersistenceError (see PersistenceError)
   static PersistenceError GetPersistenceError(const WBFL::System::XStructuredSave& e);

   /// Returns the text users see if a file isn't saved because a value isn't a finite number (XStructuredSave::Reason::BadValue).
   /// It names the value, so the user can correct it.
   static std::_tstring GetBadValueText(LPCTSTR lpszPathName, const WBFL::System::XStructuredSave& e);

   /// Returns the text users see for an error, such as "the file was not found". The windows and command lines use the same text.
   static LPCTSTR GetPersistenceErrorText(PersistenceError error);

	DECLARE_DYNAMIC(CEAFDocument)

public:
	CEAFDocument();
	virtual ~CEAFDocument();

#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
   virtual void Serialize(CArchive& ar);
#endif

   WBFL::EAF::StatusCenter& GetStatusCenter();

   // iUnitModeListener
   virtual void OnUnitsModeChanging();
   virtual void OnUnitsModeChanged(WBFL::EAF::UnitMode newUnitMode);

   // Transactions
   // Each document has its own transaction manager, made by CreateTransactionManager the first time it's needed.
   WBFL::EAF::TxnManager& GetTransactionManager();
   const WBFL::EAF::TxnManager& GetTransactionManager() const;

   virtual void Execute(const WBFL::EAF::Transaction& rTxn);
   virtual void Execute(std::unique_ptr<WBFL::EAF::Transaction>&& pTxn);
   virtual void Undo();
   virtual void Redo();
   virtual void Repeat();
   virtual bool CanUndo() const;
   virtual bool CanRedo() const;
   virtual bool CanRepeat() const;
   virtual std::_tstring UndoName() const;
   virtual std::_tstring RedoName() const;
   virtual std::_tstring RepeatName() const;
   virtual IndexType GetTxnCount() const;
   virtual IndexType GetUndoCount() const;

   virtual void SetModifiedFlag(BOOL bModified = TRUE);

   // Sets/Gets the SaveMissingPluginDataFlag
   // When reading a document file, if it contains data from a plugin that is not
   // currently installed, the data for that plugin is saved in a temporary cache.
   // If this flag is set, the data for the missing plugin is saved in the file,
   // otherwise the data is not saved and it is lost forever.
   virtual void SetSaveMissingPluginDataFlag(BOOL bSaveDataFromMissingPlugins = TRUE);
   virtual BOOL GetSaveMissingPluginDataFlag();

   // Updates the views. A view that fails shows the message, and the others are updated as usual (EAFViewGuard.h).
   // It hides MFC's function, which stops at the first view that fails. Don't call it through a CDocument pointer.
   void UpdateAllViews(CView* pSender, LPARAM lHint = 0L, CObject* pHint = nullptr);

   // Does some work for one view, such as Update Now, with the same rules
   void UpdateView(CView* pView, const std::function<void()>& update);

   // Handles an exception from a view, in the catch block. Returns false if the program can't go on after it. Throw it again then.
   bool OnViewFailed(CView* pView, const std::exception_ptr& ex);

   // The Status Center has an error
   bool HasInputErrors() const override;

   // The messages of the errors in the Status Center, an empty line, and "See Status Center for Details"
   std::_tstring GetInputErrorMessage() const override;

   // Override it in a document that can discard all its calculated results. This one can't, so an unexpected error in
   // one of its views closes the program.
   bool DiscardResults() override;

   // MFC's UpdateAllViews is not virtual so there is no way to modify it's behavior
   // This method is virtual and can be over-ridden. It calls UpdateAllViews
   virtual void OnUpdateAllViews(CView* pSender, LPARAM lHint = 0L,CObject* pHint = nullptr);

protected:
// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEAFDocument)

public:
   BOOL SaveModified() override;
   BOOL OnNewDocument() override;
   BOOL OnOpenDocument(LPCTSTR lpszPathName) override;
   BOOL OnSaveDocument(LPCTSTR lpszPathName) override;
   void OnCloseDocument() override;
   BOOL OnCmdMsg(UINT nID,int nCode,void* pExtra,AFX_CMDHANDLERINFO* pHandlerInfo) override;

   virtual BOOL OnNewDocumentFromTemplate(LPCTSTR lpszPathName);


	//}}AFX_VIRTUAL

   /// called when a document is created (New or Open)
   virtual BOOL Init(); 

   // Called by the framework during document creation. Load any registry settings.
   // Default implementation saves the UIHints settings
   // This method is pure because you must override it and call AFX_MANAGE_STATE(AfxGetStaticModuleState())
   // before calling into this method
   virtual void LoadDocumentSettings() = 0;
   
   // Called by the framework during document creation. Save any registry settings
   // Default implementation saves the UIHints settings
   // This method is pure because you must override it and call AFX_MANAGE_STATE(AfxGetStaticModuleState())
   // before calling into this method
   virtual void SaveDocumentSettings() = 0;

   // returns the main menu object
   std::shared_ptr<WBFL::EAF::Menu> GetMainMenu();

   // returns the accelerator table
   std::shared_ptr<WBFL::EAF::AcceleratorTable> GetAcceleratorTable();

   // returns the plug-in command manager
   virtual std::shared_ptr<WBFL::EAF::PluginCommandManager> GetPluginCommandManager();

   // returns the document plugin manager
   virtual WBFL::EAF::DocPluginManager* GetDocPluginMgr();

   // Called by the framework to give plug-ins an opportunity to integrated with the
   // user interface of the application. Plug-ins can add toolbars, menu items, and keyboard accelerators
   virtual void DoIntegrateWithUI(BOOL bIntegrate);

   // Called by the framework to give plug-ins an opportunity to process command line options
   // Return TRUE if the command line options where handled
   virtual BOOL ProcessCommandLineOptions(CEAFCommandLineInfo& cmdInfo);

   ///////////////////////////////////////////////////////////
   // Toolbars

   // Creates a new toolbar, returns the toolbar id
   UINT CreateToolBar(LPCTSTR lpszName);

   // returns a toolbar for with an ID of toolbarID
   std::shared_ptr<WBFL::EAF::ToolBar> GetToolBar(UINT toolbarID);

   // destroys a toolbar by id
   void DestroyToolBar(UINT toolbarID);

   virtual void LoadToolbarState();
   virtual void SaveToolbarState();

   //////////////////////////////////////////////////////////////
   // Views

   // registers a view with the doc/view model. returns a key value that is used to identify the view
   virtual long RegisterView(UINT nResourceID, std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback, CRuntimeClass* pFrameClass, CRuntimeClass* pViewClass, HMENU hSharedMenu = nullptr, int maxViewCount = -1);

   // removes a previously registered view
   virtual void RemoveView(long key);

   // creates a view. pass optional creation data to the view through pData
   virtual CView* CreateView(long key,LPVOID pData=0);

   virtual void UpdateRegisteredView(long key,CView* pSender,LPARAM lHint,CObject* pHint);

   virtual std::vector<CView*> GetRegisteredView(long key);

   //////////////////////////////////////////////////////////////
   // Document Initialization

   /// called by the framework where there is an initialization failure
   virtual void InitFailMessage();

   // called before the document data is created/loaded
   virtual void OnCreateInitialize();

   // called after the document data is created/loaded
   virtual void OnCreateFinalize();

   /// Opens the document from lpszPathName (ConvertTheDocument, then LoadTheDocument and the plug-ins' data).
   /// A failed open leaves nothing behind (F5): nothing thrown escapes except a fatal error (XShutDown, CXShutDown,
   /// CMemoryException); the error is reported once with HandleConvertDocumentError or HandleOpenDocumentError, after
   /// the attempt, and FALSE is returned, so MFC destroys the document. A converted temporary file is always deleted.
   virtual BOOL OpenTheDocument(LPCTSTR lpszPathName);
   virtual void HandleOpenDocumentError( PersistenceError error, LPCTSTR lpszPathName );

   /// Saves the document in a recovery file, when the program closes after an error: next to its own file
   /// (WBFL::EAF::GetRecoveryFileName), or in the Documents folder if that folder can't be written or the document has never been
   /// saved. The document's own file isn't changed. Returns the recovery file, or an empty path if it couldn't be saved. Never throws.
   std::filesystem::path SaveRecoveryFile() noexcept;

   /// Adds a copy of the document to a problem report, with the changes that aren't saved. The document's own file and its
   /// modified state don't change. If the copy can't be made, the last saved file is added, and the report says so.
   /// A document type with linked files can add them too.
   virtual void AddToProblemReport(WBFL::System::ProblemReport& report);

   /// Writes the document to lpszPathName. When called from OnSaveDocument, lpszPathName is a temporary file in the
   /// file's folder, which replaces the file only if this returns TRUE (F8, WBFL::EAF::SafeSave): so an override
   /// reports errors under GetSavePathName(lpszPathName), the name the user knows.
   virtual BOOL SaveTheDocument(LPCTSTR lpszPathName);
   virtual void HandleSaveDocumentError( PersistenceError error, LPCTSTR lpszPathName );

   /// Returns the name of the file being saved: during OnSaveDocument, the file the temporary file will replace;
   /// otherwise lpszPathName (SaveTheDocument called directly, e.g. to export).
   CString GetSavePathName(LPCTSTR lpszPathName) const;

   virtual HRESULT ConvertTheDocument(LPCTSTR lpszPathName, CString* realFileName);
   virtual void HandleConvertDocumentError( HRESULT hr, LPCTSTR lpszPathName );

   // Called by the framework when the document is to be loaded and saved.
   // WriteTheDocument returns false if the document couldn't be written. LoadTheDocument returns Modified
   // if the data was changed while loading (the document is then marked as modified), or Error.
   // Either may throw WBFL::System::XStructuredSave/XStructuredLoad to report a specific error (see PersistenceError).
   virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave);
   virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad);

   // Called by OpenDocumentRootNode to get the root node name
   // By default the root node name is pApp->m_pszAppName with all whitespace removed
   virtual CString GetRootNodeName();

   // Returns the version number of the root data block
   virtual Float64 GetRootNodeVersion();

   // Called before WriteTheDocument to write a root node BeginUnit block
   virtual void OpenDocumentRootNode(WBFL::System::IStructuredSave* pStrSave);
   // Called after WriteTheDocument and after saving of plugin data to write a root node EndUnit block
   virtual void CloseDocumentRootNode(WBFL::System::IStructuredSave* pStrSave);

   // Called before LoadTheDocument to read a root node BeginUnit block.
   // Throws WBFL::System::XStructuredLoad: InvalidFileFormat if the root node isn't there,
   // BadVersion if its version is newer than GetRootNodeVersion()
   virtual void OpenDocumentRootNode(WBFL::System::IStructuredLoad* pStrLoad);
   // Called after LoadTheDocument and after loading of plugin data to read a root node EndUnit block.
   // Throws WBFL::System::XStructuredLoad (InvalidFileFormat) if the root node can't be closed
   virtual void CloseDocumentRootNode(WBFL::System::IStructuredLoad* pStrLoad);

   // You must override this method and call AFX_MANAGE_STATE(AfxGetStaticModuleState()) before
   // calling __super::GetStatusBarMessageString(nID,rMessage).
   virtual BOOL GetStatusBarMessageString(UINT nID,CString& rMessage) const = 0;

   // You must override this method and call AFX_MANAGE_STATE(AfxGetStaticModuleState()) before
   // calling __super::GetToolTipMessageString(nID,rMessage).
   virtual BOOL GetToolTipMessageString(UINT nID, CString& rMessage) const = 0;

   // The toolbar state for each document type is stored in the registry.
   // To keep them separate, each document type must supply a name for the toolbar section
   virtual CString GetToolbarSectionName() = 0;

   /////////////////////////////////////
   // UIHints

   // Enable/Disable UI hints
   void EnableUIHints(BOOL bEnable);

   // Returns state of UI hints
   BOOL EnableUIHints() const;

   // Returns UI hints settings
   UINT GetUIHintSettings() const;

   // Sets the UI hints settings
   void SetUIHintSettings(UINT settings);

   // Resets all UI hints. If bPrompt is TRUE, user is prompted before reset
   virtual void ResetUIHints(bool bPrompt=TRUE);

   // Called by the framework when UI hints are reset
   virtual void OnUIHintsReset();

   /////////////////////////////////////
   // Help/Documentation

   // called by the framework when the documentation source changes
   virtual void DocumentationSourceChanged();

   // Returns the documentation set name for this document
   // The default implementation returns the IPluginApp's documentation
   // set name
   virtual CString GetDocumentationSetName();

   // Return the root location for application documentation
   // Can be in the form of a WEB URL (http://www.mysite.com/Documentation/")
   // or a file system URL (C:/Program Files/MyApp/Documentation/")
   // Include the last '/'
   // Documents may use this to build their documentation URLs
   virtual CString GetDocumentationRootLocation() = 0;

   // Return the URL for documentation for the application
   // Called by GetDocumentLocation to form the complete
   // documentation URL. The default documentation URL is:
   // For an Online source
   //     GetDocumentationRootLocation() + m_pszExeName + major.minor version number
   // For a local source
   //     GetDocumentationRootLocation() + m_pszExename
   virtual CString GetDocumentationURL();

   // Returns the name of the documentation map file
   virtual CString GetDocumentationMapFile();

   // Causes the documentation map file to be loaded
   virtual void LoadDocumentationMap();

   // Returns the full documentation URL for the given URL
   virtual std::pair<WBFL::EAF::HelpResult,CString> GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID);


protected:
   //{{AFX_MSG(CEAFDocument)
	afx_msg void OnUpdateViewStatusCenter(CCmdUI* pCmdUI);
	afx_msg void OnViewStatusCenter();
	afx_msg void OnUndo();
	afx_msg void OnUpdateUndo(CCmdUI* pCmdUI);
	afx_msg void OnRedo();
	afx_msg void OnUpdateRedo(CCmdUI* pCmdUI);
   afx_msg void OnOptionsHints();
   //}}AFX_MSG

   virtual HINSTANCE GetResourceInstance();
   virtual void UpdateApplicationIcon();
   virtual void ResetApplicationIcon();

   /// called by the framework to create the main menu object
   virtual std::shared_ptr<WBFL::EAF::Menu> CreateMainMenu();
   /// Called to initialize the main menu
   virtual BOOL InitMainMenu();

   // called by the framework when the status center status changes
   virtual void OnStatusChanged();

   // called by the framework when the contents of the documents are to be deleted
   virtual void DeleteContents();

   /////////////////////////////////////////////////////////////////////
   // Plugins

   /// If you want to support plugins, over ride this method and return the CATID for your doc plugins
   /// default returns CLSID_NULL. If you are supporting plugins and want to manage them, provide a
   /// command handler that calls EAFManagerPlugins
   virtual CATID GetDocumentPluginCATID(); 

   /// called by the framework to load EAFDocumentPlugin objects
   virtual BOOL LoadDocumentPlugins(); 

   /// called by the framework to remove EAFDocumentPlugin objects
   virtual void UnloadDocumentPlugins(); 

   DECLARE_MESSAGE_MAP()

protected:
   BOOL m_bUIHints;
   UINT m_UIHintSettings;

   // Creates this document's transaction manager. The default is a WBFL::EAF::TxnManager; override it to use your own.
   virtual std::unique_ptr<WBFL::EAF::TxnManager> CreateTransactionManager();

private:
   std::shared_ptr<WBFL::EAF::Menu> m_MainMenu;
   std::shared_ptr<WBFL::EAF::PluginCommandManager> m_PluginCommandMgr;
   WBFL::EAF::DocPluginManager m_DocPluginMgr;

   HICON m_hMainFrameBigIcon;
   HICON m_hMainFrameSmallIcon;

   std::unique_ptr<WBFL::EAF::StatusCenter> m_pStatusCenter;
   std::unique_ptr<CStatusCenterDlg> m_pStatusCenterDlg;
   std::shared_ptr<WBFL::EAF::StatusCenterEventSink> m_pStatusCenterEventSink;
   IDType m_StatusCenterEventSinkCookie;

   BOOL m_bUIIntegrated; // true if UI integration happened


   CString m_strDocumentationMapFile;
   std::map<UINT,CString> m_HelpTopics;

   CString m_strSaveTarget; // the file being saved, while OnSaveDocument runs (GetSavePathName)

   mutable std::unique_ptr<WBFL::EAF::TxnManager> m_pTxnManager; // made when first needed (GetTransactionManager)
   mutable std::unique_ptr<WBFL::EAF::ValidationStatus> m_pValidationStatus; // made with the transaction manager


   // called after document is created and initialized (called from CEAFDocTemplate::InitialUpdateFrame with TRUE
   // and OnCloseDocument with FALSE). Encapsulates the overall procedure for UI integration.. Calls
   // DoIntegrateWithUI(bIntegrate) 
   void IntegrateWithUI(BOOL bIntegrate);

   friend CEAFDocTemplate;
   friend CEAFMainFrame;
   friend CMyStatusCenterEventSink;
};


