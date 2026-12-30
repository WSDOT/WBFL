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

// EAFApp.h : header file
//

#include <EAF\EAFExp.h>
#include <EAF\EAFTypes.h>
#include <EAF\PluginAppManager.h>
#include <EAF\PluginManager.h>
#include <EAF\PluginCommandManager.h>
#include <EAF\DocTemplateRegistrar.h>
#include <EAF\EAFSplashScreen.h>
#include <EAF\EAFCommandLineInfo.h>
#include <EAF\EAFMDISnapper.h>
#include <EAF\EAFLegalNoticeWiz.h>
#include <EAF\Boundary.h>
#include <EAF\EAFUINotificationService.h>
#include <System\SessionFiles.h>
#include <System\ProblemReport.h>
#include <chrono>
#include <optional>

#include <Units\Units.h>

typedef void(*DocCallback)(CDocument* pDoc,void* pStuff); 

class iUnitModeListener
{
public:
   virtual void OnUnitsModeChanging() = 0;
   virtual void OnUnitsModeChanged(WBFL::EAF::UnitMode newUnitMode) = 0;
};

#include <EAF\ApplicationComponentInfo.h>
namespace WBFL
{
   namespace EAF
   {
	  using ComponentInfoManager = PluginManagerBase<ApplicationComponentInfo, CEAFApp>;
   };
};


class CEAFHelpWindowThread;

namespace WBFL::EAF
{
   /// Returns the display units for a unit mode. They don't depend on the application, so programs without one (command lines, tests) use
   /// the same units as the windows.
   EAFFUNC const WBFL::Units::IndirectMeasure& GetDisplayUnits(WBFL::EAF::UnitMode unitMode);
}

/////////////////////////////////////////////////////////////////////////////
// CEAFApp class
// Basic EAF Application class based on MFC's doc/view architecture
class EAFCLASS CEAFApp : public CWinApp
{
	DECLARE_DYNAMIC(CEAFApp)
protected:
	CEAFApp();           // protected constructor used by dynamic creation

// Attributes
public:
   virtual CEAFCommandLineInfo& GetCommandLineInfo();

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEAFApp)
	public:
	virtual int Run() override;
	virtual BOOL InitInstance() override;
	virtual int ExitInstance() override;
	virtual LRESULT ProcessWndProcException(CException* e, const MSG* pMsg) override;
	virtual BOOL PumpMessage() override;
	virtual BOOL OnIdle(LONG lCount) override;
   virtual int DoMessageBox(LPCTSTR lpszPrompt, UINT nType, UINT nIDPrompt) override;
	virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo) override;
   virtual CDocument* OpenDocumentFile(LPCTSTR lpszFileName) override;
   virtual void ReplaceDocumentFile(LPCTSTR lpszFileName);
	//}}AFX_VIRTUAL

   virtual CDataRecoveryHandler *GetDataRecoveryHandler();
   virtual BOOL RestartInstance() override;

   CRecentFileList* GetRecentFileList();
   std::shared_ptr<WBFL::EAF::DocTemplateRegistrar> GetDocTemplateRegistrar();
   std::shared_ptr<WBFL::EAF::PluginAppManager> GetPluginAppManager();
   std::shared_ptr<WBFL::EAF::PluginCommandManager> GetPluginCommandManager();
   std::shared_ptr<WBFL::EAF::ComponentInfoManager> GetComponentInfoManager();

   BOOL ReadWindowPlacement(const CString& strSection,const CString& strKey,LPWINDOWPLACEMENT pwp);
   void WriteWindowPlacement(const CString& strSection,const CString& strKey,LPWINDOWPLACEMENT pwp);

   // Registry helper functions
   UINT GetLocalMachineInt(LPCTSTR lpszSection, LPCTSTR lpszEntry,int nDefault);
   CString GetLocalMachineString(LPCTSTR lpszSection, LPCTSTR lpszEntry,LPCTSTR lpszDefault);

   EAFAcceptanceType ShowLegalNoticeAtStartup(void);
   CString GetAppLocation() const;

   std::vector<CString> GetSearchDirectories() const;

   /// @brief Loads every manifest file whose name ends with manifest_extension.
   /// The framework calls it with `Manifest.<Application>`, which matches manifests named `<Type>.Manifest.<Application>`.
   /// For example, Application.Manifest.BridgeLink is the application manifest for BridgeLink.
   /// Manifests are searched for in the folders returned by GetSearchDirectories: first the application folder, then all of the folders
   /// specified in the application directory path environment variable. The application directory path
   /// environment variable is the m_pszAppName variable in upper case with _PATH appended (e.g. BRIDGELINK_PATH).
   /// Each manifest found is loaded with WBFL::EAF::ComponentManager::Load.
   /// @param manifest_extension the end of the manifest file names to load, such as `Manifest.BridgeLink`
   void LoadManifest(LPCTSTR manifest_extension);

   BOOL IsDocLoaded();

   void ForEachDoc(DocCallback pfn,void* pStuff);

   virtual void OnMainFrameClosing(); // called by the framework when the main frame window is about to close

   // Returns the name of the documentation set. This name is appended to
   // the URL returned by GetDocumentationRootLocation()
   // The default information returns AfxGetAppName();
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

   // Gets the full URL for the document associated with help id nHID
   virtual std::pair<WBFL::EAF::HelpResult,CString> GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID);

   // Toggles between online and local sources for documentation
   void UseOnlineDocumentation(BOOL bUseOnLine);

   // Returns true if an online source is being used for documentation
   BOOL UseOnlineDocumentation() const;

   void HelpWindowNavigate(LPCTSTR lpszURL);

// Implementation
protected:
	virtual ~CEAFApp();

   virtual CString GetProductCode() = 0;
   virtual CEAFSplashScreenInfo GetSplashScreenInfo() = 0;
   virtual LPCTSTR GetRegistryKey() = 0;
   virtual BOOL CreateApplicationPlugins() = 0;

   virtual CMDIFrameWnd* CreateMainFrame();

   virtual CDocManager* CreateDocumentManager();
   virtual std::shared_ptr<WBFL::EAF::DocTemplateRegistrar> CreateDocTemplateRegistrar();

   // Calls CreateDocPlugins and then completes the document template
   // registration process
   virtual BOOL RegisterDocTemplates();

   // Called by the framework when an app plugin integrates into the UI
   virtual BOOL AppPluginUIIntegration(BOOL bIntegrate);

   // called by the framework during InitInstance() when registry settings need to be read
   virtual void RegistryInit();

   // called by the framework during ExitInstance() when registry settings need to be saved
   virtual void RegistryExit();

   // returns the name of the application for purposes of loading manifest files.
   // The default is m_pszAppName.
   virtual std::_tstring GetManifestApplicationName() const;


   void EnableTipOfTheDay(LPCTSTR lpszTipFile);
   void EnableTipOfTheDay(const std::vector<CString>& vTipFiles);
   bool IsTipOfTheDayEnabled();
	virtual void ShowTipOfTheDay(void);

   virtual void OnFirstRun();

   virtual CATID GetComponentInfoCategoryID() = 0;

	// Generated message map functions
	//{{AFX_MSG(CEAFApp)
		// NOTE - the ClassWizard will add and remove member functions here.
	afx_msg void OnAppLegal();
   afx_msg void OnHelpSource();
   afx_msg void OnUpdateHelpSource(CCmdUI* pCmdUI);
   afx_msg void OnHelpViewer();
   afx_msg void OnFileNew();
   afx_msg void OnFileOpen();
	afx_msg void OnEditUnits();
   afx_msg void OnSIUnits();
   afx_msg void OnUpdateSIUnits(CCmdUI* pCmdUI);
   afx_msg void OnUSUnits();
   afx_msg void OnUpdateUSUnits(CCmdUI* pCmdUI);
   afx_msg void OnAutoSave();
   afx_msg void OnLogging();
   afx_msg void OnOpenLogFolder();
   afx_msg void OnProblemReport();
	//}}AFX_MSG
   afx_msg void OnReplaceFile();
   CString m_ReplacementFileName;

   virtual void OnAbout();

public:
   WBFL::EAF::UnitMode GetUnitsMode() const;
   void SetUnitsMode(WBFL::EAF::UnitMode newVal);
   const WBFL::Units::IndirectMeasure* GetDisplayUnits() const;

   void AddUnitModeListener(iUnitModeListener* pListener);
   void RemoveUnitModeListener(iUnitModeListener* pListener);

   std::chrono::year_month_day GetInstallDate();
   std::chrono::year_month_day GetLastRunDate();
   BOOL IsFirstRun();

   BOOL IsCommandLineMode() { return m_bCommandLineMode; }

   // Don't show UI. Must be in command line mode
   CEAFCommandLineInfo::CommandLineDisplayMode GetCommandLineMode() const; 

   /// The user turns AutoSave on or off: the choice is stored, and turning it on saves the open document.
   virtual void EnableAutoSave(BOOL bEnable, int interval);

   /// Turns AutoSave, and the registration for a restart by Windows, on or off for this session only. The user's
   /// stored choice and the open document aren't touched: a project that was just opened must not be saved, because
   /// that would convert an old file without asking. The interval is in milliseconds.
   void SetAutoSaveState(BOOL bEnable, int interval);

   BOOL IsAutoSaveEnabled();
   int GetAutoSaveInterval();
   virtual void GetAutoSaveInfo(BOOL* pbAutosave, int* pAutosaveInterval);
   virtual void SaveAutoSaveInfo(BOOL bAutosave, int AutosaveInterval);

   CEAFMDISnapper& GetMDIWndSnapper();

   /// Returns the folder that holds this session's log, JSON Lines file and crash dumps:
   /// %APPDATA%\<app>\Logs, or Logs\CommandLine for a command-line run (devdocs "Logging", "Files").
   CString GetLogFolder() const;

   /// Returns this session's log file, with its full path. Messages that mention the log give it.
   CString GetLogFileName() const;

   /// Returns the notification service: how code that may run without a dialog (document open and save, the
   /// Status Center, agents) tells the user something or asks a question (NotificationService.h). EAF's is
   /// WBFL::EAF::UI::NotificationService: message boxes in an interactive session, the .err file and the log in a
   /// command-line run.
   virtual WBFL::EAF::INotificationService& GetNotificationService();

   /// Adds what support needs to look into a problem: the logs and crash dumps, the versions and the open documents
   /// (CEAFDocument::AddToProblemReport). Something that can't be added is noted in the report. The Create Problem
   /// Report window uses it, and any other host can.
   virtual void AddToProblemReport(WBFL::System::ProblemReport& report);

   /// Presents a failure that a UI boundary caught (EAFUIBoundary.h). The framework calls it on the main thread,
   /// once the window procedure that failed has returned; the failure is already logged. A request that failed
   /// (XUnwind) is reported and the program carries on. A fatal error (XShutDown) goes to OnFatalError and an
   /// unexpected one to OnUnexpectedError.
   virtual void OnFailure(const WBFL::EAF::Failure& failure);

protected:
   /// Called for a fatal error (XShutDown): tells the user, offers to save if the failure allows it, and closes the program.
   virtual void OnFatalError(const WBFL::EAF::Failure& failure);

   /// Called for a failure nobody planned for: a programming error, an exception nobody translated, out of memory.
   /// If the error happened inside an edit that was put back completely, and every document can discard its results, nothing
   /// is damaged: this tells the user that the change couldn't be made, and the program goes on. Otherwise it can't tell
   /// whether the project is still right, so it offers to save, and closes (devdocs "Error Handling", "After an unexpected error").
   virtual void OnUnexpectedError(const WBFL::EAF::Failure& failure);

   /// Tells the user about an error the program can't go on after, offers to save the changed projects in recovery files
   /// (CEAFDocument::SaveRecoveryFile) when bOfferSave is true, and
   /// closes the program with exitCode. The message gives the log's path, and the crash dump's if there is one.
   /// A command-line run only closes: there's no one to ask.
   void CloseAfterError(const CString& message, bool bOfferSave, int exitCode, const std::filesystem::path& dumpFile = {});

   /// Offers a problem report if the session before this one ended with an error. It comes after the project is opened
   /// or recovered, so that the project is in the report.
   void OfferProblemReport();

   /// Sets up logging for the session once the command line is known: the session log and, with /v or /log:json,
   /// the JSON Lines file, the old files' retention, crash dumps and the unhandled-exception filter, and the
   /// levels from WBFL_LOG and the command line (devdocs "Logging").
   void InitLogging(const CEAFCommandLineInfo& cmdInfo);

protected:
   // Called during InitInstance when command line parameters need to be handled
   virtual void ProcessCommandLineOptions(CEAFCommandLineInfo& cmdInfo);

   // Called when the user starts the application with the /? or /help flags
   // Displays command line usage parameters
   virtual void ShowUsageMessage();

   // Called by the framework when the command line parameters are invalid
   // Display an informational message to the user before the application closes
   virtual void DisplayCommandLineErrorMessage();

protected:
   HKEY GetAppLocalMachineRegistryKey(REGSAM samDesired);
   HKEY GetUninstallRegistryKey();
   HKEY GetLocalMachineSectionKey(LPCTSTR lpszSection,REGSAM samDesired);
   HKEY GetLocalMachineSectionKey(HKEY hAppKey,LPCTSTR lpszSection,REGSAM samDesired);
   UINT GetLocalMachineInt(HKEY hAppKey,LPCTSTR lpszSection, LPCTSTR lpszEntry,int nDefault);
   CString GetLocalMachineString(HKEY hAppKey,LPCTSTR lpszSection, LPCTSTR lpszEntry,LPCTSTR lpszDefault);

   virtual CString GetDocumentationMapFile();
   virtual void LoadDocumentationMap();

   BOOL m_bUseHelpWindow; // went TRUE, the built-in EAF Help Browser Window is used to display help content, otherwise the help documents are opened with the default shell action.
   // this setting cannot be changed while the application is running. If you add a UI element to toggle this setting, the application must restart.
   // this is because I could never get the viewer thread to start properly after InitInstance was called.

private:
   friend CEAFHelpWindowThread;
   CEAFHelpWindowThread* m_pHelpWindowThread;

   BOOL m_bUseOnlineDocumentation; // set to TRUE if documentation is from an online source
   CString m_strOnlineDocumentationMapFile;
   CString m_strDocumentationMapFile; // name of documentation map file
   std::map<UINT,CString> m_HelpTopics; // maps a help topic ID to the topic file name

   CString m_LastError;

   void PresentPendingFailures();
   void RunCommandLine(CEAFCommandLineInfo& cmdInfo); // a command-line run, inside the command-line boundary (EAFCommandLineBoundary.h)
   void OpenFileFromCommandLine(CEAFCommandLineInfo& cmdInfo); // a file named on the command line (double-click), inside the UI boundary
   bool IsBatchRun() const; // a command-line run (the parsed options; IsCommandLineMode() is also TRUE when a file is opened by double-click)
   bool m_bPresentingFailure;
   int m_ErrorExitCode; // set when an error closes the program
   WBFL::EAF::UI::NotificationService m_NotificationService;

   std::vector<CString> m_TipFiles;
   bool m_bTipsEnabled;

   BOOL m_bAutoSaveEnabled; // TRUE If AutoSave mode is enabled

   BOOL m_bCommandLineMode; // set to TRUE if the application is running in command line mode
   CEAFCommandLineInfo::CommandLineDisplayMode m_CommandLineDisplayMode;  // display mode if in command line mode

   std::chrono::year_month_day m_LastRunDate{};

   // Manages legal notice at application start up
	EAFAcceptanceType ShowLegalNotice(BOOL bGiveChoice = FALSE);
   BOOL m_bShowLegalNotice;

   // Display Units
   void InitDisplayUnits();
   void UpdateDisplayUnits();
   std::map<WBFL::EAF::UnitMode, WBFL::Units::IndirectMeasure> m_DisplayUnits; // the display units of each unit mode
   const WBFL::Units::IndirectMeasure* m_pDisplayUnits; // current setting
   WBFL::EAF::UnitMode m_Units;
   std::set<iUnitModeListener*> m_UnitModeListeners;
   void Fire_UnitsChanging();
   void Fire_UnitsChanged();

   std::shared_ptr<WBFL::EAF::DocTemplateRegistrar> m_pDocTemplateRegistrar;
   std::shared_ptr<WBFL::EAF::PluginCommandManager> m_PluginCommandMgr;
   std::shared_ptr<WBFL::EAF::PluginAppManager> m_PluginAppManager;
   std::shared_ptr<WBFL::EAF::ComponentInfoManager> m_ComponentInfoManager;

   CString m_strWindowPlacementFormat;

   std::unique_ptr<CEAFCommandLineInfo> m_pCommandLineInfo;

   CEAFMDISnapper m_MDISnapper;

   std::optional<WBFL::System::SessionFiles> m_SessionFiles; // empty if the log folder couldn't be created

	DECLARE_MESSAGE_MAP()

public:
   afx_msg void OnAppAbout();
   virtual BOOL PreTranslateMessage(MSG* pMsg) override;
};

/////////////////////////////////////////////////////////////////////////////
// CEAFPluginApp class
// Extends the basic application type to include plug-in applications
class EAFCLASS CEAFPluginApp : public CEAFApp
{
	DECLARE_DYNAMIC(CEAFPluginApp)
public:
   ~CEAFPluginApp();

   BOOL InitInstance() override;
   int ExitInstance() override;

   // Category information for plug-in applications
   virtual LPCTSTR GetPluginAppCategoryName() = 0;
   virtual CATID GetPluginAppCategoryID() = 0;

   // Category information for plug-ins to the main application
   virtual LPCTSTR GetPluginCategoryName() = 0;
   virtual CATID GetPluginCategoryID() = 0;
   
   afx_msg void OnUpdateManageApplicationPlugins(CCmdUI* pCmdUI);
   afx_msg void OnManageApplicationPlugins();

	DECLARE_MESSAGE_MAP()

   std::shared_ptr<WBFL::EAF::PluginManager> GetPluginManager();

protected:

   std::shared_ptr<WBFL::EAF::PluginManager> m_PluginManager = std::make_shared<WBFL::EAF::PluginManager>();;

   BOOL RegisterDocTemplates();
   BOOL AppPluginUIIntegration(BOOL bIntegrate);
   virtual BOOL CreatePlugins();
   BOOL CreateApplicationPlugins() override;
   void LoadDocumentationMap() override;
   std::pair<WBFL::EAF::HelpResult,CString> GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID) override;
};
