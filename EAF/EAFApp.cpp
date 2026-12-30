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

// EAFApp.cpp : implementation file
//

#include "stdafx.h"
#include <System\Logger.h>
#include <System\LogSinks.h>
#include <System\CrashDump.h>
#include <System\DateTime.h>
#include <System\DeferredDeleter.h>
#include <System\XLogger.h>

#include "resource.h"
#include <EAF\EAFMainFrame.h>
#include <EAF\EAFDocManager.h>
#include <EAF\PluginManagerBase.h>
#include <EAF\EAFSplashScreen.h>
#include <EAF\EAFBrokerDocument.h>
#include <EAF\EAFProjectLog.h>
#include <EAF\EAFUtilities.h>
#include <EAF\EAFDataRecoveryHandler.h>
#include <EAF\EAFUIBoundary.h>
#include <EAF\EAFCommandLineBoundary.h>
#include <AgentTools.h>

#include <MFCTools\Exceptions.h>
#include <MFCTools\VersionInfo.h>
#include <MfcTools\Prompts.h>

#include <EAF\EAFAboutDlg.h>
#include "UnitsDlg.h"
#include "TipDlg.h"
#include "AutoSaveDlg.h"
#include "ProblemReportDlg.h"

#include "custsite.h"


#include "EAFHelpWindowThread.h"

#include <iostream>
#include <filesystem>

// Error handling helpers
void save_doc(CDocument* pDoc,void* pStuff);
void find_modified_doc(CDocument* pDoc,void* pStuff);
void discard_results(CDocument* pDoc,void* pStuff);
void log_error(CDocument* pDoc,void* pStuff);

namespace
{
   // Exit codes of a program closed by an error (the terminate handler's is WBFL::EAF::UI::TerminateExitCode,
   // a failed command-line command's WBFL::EAF::CommandLine::CommandFailedExitCode)
   constexpr int FatalErrorExitCode = 1;
   constexpr int UnexpectedErrorExitCode = 2;
}

// Unit configuration helps
WBFL::Units::IndirectMeasure init_si_units();
WBFL::Units::IndirectMeasure init_english_units();

const WBFL::Units::IndirectMeasure& WBFL::EAF::GetDisplayUnits(WBFL::EAF::UnitMode unitMode)
{
   static const WBFL::Units::IndirectMeasure si = init_si_units();
   static const WBFL::Units::IndirectMeasure us = init_english_units();
   return unitMode == WBFL::EAF::UnitMode::SI ? si : us;
}

#define ID_REPLACE_FILE (WM_USER+1)

// Found this hack to enable connecting to console via cout in an MFC app at:
// https://stackoverflow.com/questions/5094502/how-do-i-write-to-stdout-from-an-mfc-program
void EnableCoutForMFC()
{
   if (AttachConsole(ATTACH_PARENT_PROCESS))
   {
      FILE* pCout;
      freopen_s(&pCout, "CONOUT$", "w", stdout);
      std::cout.clear();
      std::wcout.clear();
   }
}


/////////////////////////////////////////////////////////////////////////////
// CEAFApp

IMPLEMENT_DYNAMIC(CEAFApp, CWinApp)

CEAFApp::CEAFApp() :
m_strWindowPlacementFormat("%u,%u,%d,%d,%d,%d,%d,%d,%d,%d")
{
   m_bShowLegalNotice = TRUE;
   m_bTipsEnabled = false;
   m_bUseOnlineDocumentation = TRUE;
   m_bCommandLineMode = FALSE;
   m_CommandLineDisplayMode = CEAFCommandLineInfo::cldDefault,

   m_bPresentingFailure = false;
   m_ErrorExitCode = 0;

   m_bUseHelpWindow = TRUE;
   m_pHelpWindowThread = nullptr;

   m_bAutoSaveEnabled = TRUE;
   m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
   //m_nAutosaveInterval = 5/*minutes*/ * 60/*60seconds per minute*/ * 1000/*1000 milliseconds per second*/; // default is autosave every 5 minutes this is how you would change it

   m_PluginCommandMgr = std::make_shared<WBFL::EAF::PluginCommandManager>();
   m_PluginAppManager = std::make_shared<WBFL::EAF::PluginAppManager>();
   m_ComponentInfoManager = std::make_shared<WBFL::EAF::ComponentInfoManager>();

   // if this assert fires, we've used more than commands then are
   // reserved for EAF standard processing
   CHECK(EAF_TOOLBAR_MENU_LAST < EAF_FIRST_USER_COMMAND);
}

CEAFApp::~CEAFApp()
{
   m_pDocTemplateRegistrar = nullptr;
   m_PluginCommandMgr = nullptr;
   m_PluginAppManager = nullptr;
   m_ComponentInfoManager = nullptr;
}

int CEAFApp::Run() 
{
   // Failures are caught in PumpMessage, OnIdle and the window procedures (EAFUIBoundary.h)
   int retval = CWinApp::Run();

   // When an error closed the program from inside a modal loop, the loop ended with AfxPostQuitMessage(0),
   // so the error's exit code is kept here
   if (m_ErrorExitCode != 0)
   {
      return m_ErrorExitCode;
   }

   // A command-line run whose command failed (its reason is in the .err file)
   if (WBFL::EAF::CommandLine::IsActive() && WBFL::EAF::CommandLine::HasFailed())
   {
      return WBFL::EAF::CommandLine::CommandFailedExitCode;
   }

   return retval;
}

int CEAFApp::DoMessageBox(LPCTSTR lpszPrompt, UINT nType, UINT nIDPrompt)
{
   if (WBFL::EAF::CommandLine::IsActive())
   {
      // A command-line run: nobody can answer. The message goes to the .err file and the log, and the run fails.
      WBFL::EAF::CommandLine::ReportError(lpszPrompt ? lpszPrompt : _T(""));
      return WBFL::EAF::CommandLine::GetCautiousAnswer(nType);
   }

   return CWinApp::DoMessageBox(lpszPrompt, nType, nIDPrompt);
}

BOOL CEAFApp::PumpMessage()
{
   BOOL bResult = TRUE;
   try
   {
      bResult = CWinApp::PumpMessage();
   }
   catch (CException*)
   {
      throw; // MFC's own exceptions keep their path
   }
   catch (...) // conformance: the UI host's boundary
   {
      WBFL::EAF::UI::ReportException(std::current_exception(), _T("Message loop"));
   }

   PresentPendingFailures();
   return bResult;
}

BOOL CEAFApp::OnIdle(LONG lCount)
{
   try
   {
      return CWinApp::OnIdle(lCount);
   }
   catch (CException*)
   {
      throw; // MFC's own exceptions keep their path
   }
   catch (...) // conformance: the UI host's boundary
   {
      // reporting it wakes the message loop, which presents it
      WBFL::EAF::UI::ReportException(std::current_exception(), _T("Idle processing"));
      return FALSE;
   }
}

void CEAFApp::PresentPendingFailures()
{
   if (m_bPresentingFailure)
   {
      return; // one is being presented (a message box is open); the others wait for it
   }

   struct Presenting
   {
      bool& m_bFlag;
      explicit Presenting(bool& bFlag) : m_bFlag(bFlag) { m_bFlag = true; }
      ~Presenting() { m_bFlag = false; }
   };

   // Failures that happen while one is presented (its message box runs its own message loop) are presented next
   for (;;)
   {
      auto failures = WBFL::EAF::UI::TakePendingFailures();
      if (failures.empty() || m_ErrorExitCode != 0)
      {
         return; // nothing more, or the program is already closing (they're in the log)
      }

      const WBFL::EAF::Failure& failure = WBFL::EAF::UI::GetWorstFailure(failures); // the rest are in the log

      Presenting presenting(m_bPresentingFailure);
      OnFailure(failure);
   }
}

bool CEAFApp::IsBatchRun() const
{
   return m_pCommandLineInfo && m_pCommandLineInfo->m_bCommandLineMode;
}

void CEAFApp::OnFailure(const WBFL::EAF::Failure& failure)
{
   if (WBFL::EAF::CommandLine::IsActive())
   {
      // a command-line run: the failure goes to the .err file too, and the run fails
      WBFL::EAF::CommandLine::ReportFailure(failure);
   }

   switch (failure.Kind)
   {
   case WBFL::EAF::FailureKind::RequestFailed:
   {
      CString msg;
      if (failure.UserMessage.empty())
      {
         VERIFY(msg.LoadString(IDS_E_REQUESTFAILED));
      }
      else
      {
         msg = failure.UserMessage.c_str();
      }

      m_LastError = msg;
      if (!IsBatchRun())
      {
         AfxMessageBox(msg, MB_OK | MB_ICONWARNING);
      }
      // The reports and graphs aren't told: nothing changed, so what they show is still right. A view that
      // fails itself shows its own message (CEAFDocument::OnViewFailed).
      break;
   }

   case WBFL::EAF::FailureKind::Fatal:
      OnFatalError(failure);
      break;

   default:
      OnUnexpectedError(failure);
      break;
   }
}

void CEAFApp::OnFatalError(const WBFL::EAF::Failure& failure)
{
   CString msg;
   if (failure.UserMessage.empty())
   {
      VERIFY(msg.LoadString(IDS_E_UNEXPECTED));
   }
   else
   {
      msg = failure.UserMessage.c_str();
   }
   CloseAfterError(msg, failure.AttemptSave, FatalErrorExitCode, failure.DumpFile);
}

void CEAFApp::OnUnexpectedError(const WBFL::EAF::Failure& failure)
{
   // The input is known to be right if the edit was put back. The results aren't, because a calculation can have run on the
   // edit's input, so they go too. A command-line run stops: there is no one to go on.
   if (failure.EditPutBack && !IsBatchRun())
   {
      bool bDiscarded = true;
      ForEachDoc(discard_results, &bDiscarded);
      if (bDiscarded)
      {
         WBFL_LOG(WBFL::EAF::UI::LogCategory, Info, _T("The edit was put back and the results were discarded. The program goes on"));
         CString strSeeLog, msg;
         AfxFormatString1(strSeeLog, IDS_E_SEELOG, GetLogFileName());
         AfxFormatString1(msg, IDS_E_EDIT_UNEXPECTED, strSeeLog);
         m_LastError = msg;
         AfxMessageBox(msg, MB_OK | MB_ICONWARNING);
         return;
      }
   }

   CString msg;
   VERIFY(msg.LoadString(IDS_E_UNEXPECTED));
   CloseAfterError(msg, true, UnexpectedErrorExitCode, failure.DumpFile);
}

void CEAFApp::CloseAfterError(const CString& message, bool bOfferSave, int exitCode, const std::filesystem::path& dumpFile)
{
   m_ErrorExitCode = exitCode;

   if (!IsBatchRun())
   {
      bool bModified = false;
      ForEachDoc(find_modified_doc, &bModified);
      bOfferSave = bOfferSave && bModified; // otherwise there is nothing to save

      CString strSeeLog;
      AfxFormatString1(strSeeLog, IDS_E_SEELOG, GetLogFileName());
      if (!dumpFile.empty())
      {
         CString strDump;
         AfxFormatString1(strDump, IDS_E_DUMPSAVED, dumpFile.c_str());
         strSeeLog += _T("\n\n") + strDump;
      }
      CString msg;
      AfxFormatString2(msg, bOfferSave ? IDS_FATAL_MSG_SAVE : IDS_FATAL_MSG_NOSAVE, message, strSeeLog);
      if (AfxMessageBox(msg, (bOfferSave ? MB_YESNO : MB_OK) | MB_ICONEXCLAMATION) == IDYES)
      {
         ForEachDoc(save_doc, nullptr);
      }
   }

   WBFL_LOG(WBFL::EAF::UI::LogCategory, Critical, _T("The program is closing because of an error (exit code {})"), exitCode);
   AfxPostQuitMessage(exitCode);
}

namespace
{
   // %APPDATA%\<app>
   std::filesystem::path GetAppDataFolder(LPCTSTR lpszAppName)
   {
      std::filesystem::path folder;
      LPWSTR path = nullptr;
      if (SUCCEEDED(::SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, NULL, &path)))
      {
         folder = std::filesystem::path(path) / lpszAppName;
      }
      ::CoTaskMemFree((void*)path);
      return folder;
   }

   constexpr IndexType InteractiveLogsKept = 10;   // S6
   constexpr IndexType CommandLineLogsKept = 1000; // a whole regression run's logs (one per model)
   constexpr IndexType DumpsKept = 3;              // S9
}

CString CEAFApp::GetLogFolder() const
{
   if (m_SessionFiles.has_value())
   {
      return m_SessionFiles->GetFolder().c_str();
   }

   // before InitLogging, or the folder couldn't be created
   return (GetAppDataFolder(m_pszAppName) / _T("Logs")).c_str();
}

CString CEAFApp::GetLogFileName() const
{
   if (m_SessionFiles.has_value())
   {
      return m_SessionFiles->GetFile(_T(".log")).c_str();
   }

   CString strNone;
   strNone.Format(_T("(no log file: the folder %s couldn't be created)"), GetLogFolder().GetString());
   return strNone;
}

void CEAFApp::InitLogging(const CEAFCommandLineInfo& cmdInfo)
{
   using namespace WBFL::System;

   bool bCommandLine = cmdInfo.m_bCommandLineMode ? true : false;
   IndexType nKeep = bCommandLine ? CommandLineLogsKept : InteractiveLogsKept;
   auto appData = GetAppDataFolder(m_pszAppName);

   std::_tstring strFailed; // why the log file couldn't be opened, logged once a sink exists
   try
   {
      // Earlier versions wrote one <app>.log, overwritten at every start. It's replaced by the session logs.
      std::error_code ec;
      std::filesystem::remove(appData / (std::_tstring(m_pszAppName) + _T(".log")), ec);

      auto folder = appData / _T("Logs");
      if (bCommandLine)
      {
         folder /= _T("CommandLine"); // so command-line and test runs never push out interactive sessions' logs
      }

      m_SessionFiles.emplace(folder, m_pszAppName);
      Logger::AddSink(std::make_shared<TextFileLogSink>(m_SessionFiles->GetFile(_T(".log"))));
      m_SessionFiles->Prune(_T(".log"), nKeep);

      if (cmdInfo.m_bVerboseLogging || cmdInfo.m_bJsonLog)
      {
         Logger::AddSink(std::make_shared<JsonLinesFileLogSink>(m_SessionFiles->GetFile(_T(".jsonl"))));
      }
      m_SessionFiles->Prune(_T(".jsonl"), nKeep);

      CrashDump::Configure(*m_SessionFiles, DumpsKept);

      // Full-memory dumps are a developer setting (S9)
      TCHAR szDump[16] = _T("");
      if (::GetEnvironmentVariable(_T("WBFL_CRASHDUMP"), szDump, _countof(szDump)) && _tcsicmp(szDump, _T("full")) == 0)
      {
         CrashDump::SetFullMemory(true);
      }
   }
   catch (const std::exception&) // the folder or a file can't be created
   {
      // The program runs without a log file (the debug window still has the records)
      m_SessionFiles.reset();
      strFailed = WBFL::System::XBase::DescribeException(std::current_exception());
   }

   CrashDump::InstallUnhandledExceptionFilter();

   if (::IsDebuggerPresent())
   {
      Logger::AddSink(std::make_shared<DebugWindowLogSink>());
   }

   if (!strFailed.empty())
   {
      WBFL_LOG(_T("EAF.App"), Error, _T("The log file couldn't be opened: {}"), strFailed);
   }

   // Levels: the WBFL_LOG environment variable, then the command line
   Logger::ConfigureFromEnvironment();
   if (cmdInfo.m_bVerboseLogging)
   {
      Logger::Verbosity(LogSeverity::Debug);
   }
   for (const auto& settings : cmdInfo.m_LogSettings)
   {
      try
      {
         Logger::Configure(settings);
      }
      catch (const WBFL::System::XLogger&)
      {
         WBFL_LOG(_T("EAF.App"), Warning, _T("The logging option /v:{} was ignored: it can't be read"), settings);
      }
   }

   // Product and version number
   CString strExe = m_pszAppName;
   strExe += _T(".exe");

   CVersionInfo verInfo;
   if (verInfo.Load(strExe))
   {
      WBFL_LOG(_T("EAF.App"), Info, _T("{} Version {}"), (LPCTSTR)verInfo.GetProductName(), (LPCTSTR)verInfo.GetProductVersionAsString());
   }
   else
   {
      WBFL_LOG(_T("EAF.App"), Info, _T("Product Version Information not available"));
   }
   WBFL_LOG(_T("EAF.App"), Info, _T("Command line: {}"), ::GetCommandLine());
}

WBFL::EAF::INotificationService& CEAFApp::GetNotificationService()
{
   return m_NotificationService;
}

BOOL CEAFApp::InitInstance()
{
   if (!CWinApp::InitInstance())
   {
      return FALSE;
   }

   // The last resort for a failure nothing catches (EAFUIBoundary.h). Until the main window exists, a failure
   // caught at a boundary is announced to this thread.
   WBFL::EAF::UI::InstallTerminateHandler();
   WBFL::EAF::UI::SetPresenter(nullptr, ::GetCurrentThreadId());
   WBFL::EAF::Boundary::SetAsideMemory(); // for the time when there is none left

   // Initialize OLE libraries
	if (!SUCCEEDED(OleInitialize(nullptr)))
	{
		AfxMessageBox(_T("OLE initialization failed. Make sure that the OLE libraries are the correct version."));
		return FALSE;
	}

   m_pCommandLineInfo = std::make_unique<CEAFCommandLineInfo>();

   // Parse command line for standard shell commands, DDE, file open
   CEAFCommandLineInfo& cmdInfo = GetCommandLineInfo();
   ParseCommandLine(cmdInfo);

   // The session's log files, crash dumps and logging levels; until now, records are kept only by the flight recorder
   InitLogging(cmdInfo);

   // What the terminate handler tells the user. A command-line run only logs.
   CString strTerminate;
   AfxFormatString1(strTerminate, IDS_E_TERMINATE, GetLogFileName());
   CString strDumpNote;
   VERIFY(strDumpNote.LoadString(IDS_E_DUMPNOTE));
   WBFL::EAF::UI::SetTerminateMessage(m_pszAppName, (LPCTSTR)strTerminate, (LPCTSTR)strDumpNote, !cmdInfo.m_bCommandLineMode);

   CString manifest;
   manifest.Format(_T("Manifest.%s"), GetManifestApplicationName().c_str());
   LoadManifest(manifest);

   // Get the units system set up 
   InitDisplayUnits();

   // Change the registry key under which our settings are stored.
	SetRegistryKey(GetRegistryKey());
   RegistryInit();

   // more initialization before we can do any work
   GetPluginAppManager()->SetParent(this);
   GetComponentInfoManager()->SetParent(this);
   GetComponentInfoManager()->SetCATID(GetComponentInfoCategoryID());
   m_pDocManager = CreateDocumentManager();
   m_pDocTemplateRegistrar = CreateDocTemplateRegistrar();

   CCustomOccManager *pMgr = new CCustomOccManager;
   AfxEnableControlContainer(pMgr); // for CEAFReportView / IE Web Browser plug-in

   // Don't display a new window on startup (Q141725)
   if ( cmdInfo.m_nShellCommand == CCommandLineInfo::FileNew )
   {
      cmdInfo.m_nShellCommand = CCommandLineInfo::FileNothing;
   }

   // The only default MFC command line options that are supported are Nothing, Open, and RestartByRestartManager
   // Any other options (such as /dde, /p, /pt, etc) should result in the command line usage
   // message being displayed
   if ( cmdInfo.m_nShellCommand != CCommandLineInfo::FileNothing && 
        cmdInfo.m_nShellCommand != CCommandLineInfo::FileOpen &&
        cmdInfo.m_nShellCommand != CCommandLineInfo::RestartByRestartManager
      )
   {
      cmdInfo.m_bError = TRUE;
   }

   if ( cmdInfo.m_bError )
   {
      DisplayCommandLineErrorMessage();
      return FALSE;
   }

   if ( !cmdInfo.m_bCommandLineMode )
   {
      // Show legal notice if not in command line mode
      if ( ShowLegalNoticeAtStartup() == EAFAcceptanceType::Reject )
         return FALSE; // License was not accepted
   }

   // create main MDI Frame window
   m_pMainWnd = CreateMainFrame();
   if ( !m_pMainWnd )
   {
      return FALSE;
   }
   WBFL::EAF::UI::SetPresenter(m_pMainWnd->GetSafeHwnd(), ::GetCurrentThreadId());

   // Show splash screen (does nothing if splash screen is disabled)
   CEAFSplashScreen::SetSplashScreenInfo(GetSplashScreenInfo());
   if ( !cmdInfo.m_bCommandLineMode && cmdInfo.m_bShowSplash )
   {
      CEAFSplashScreen::Show(m_pMainWnd);
   }

   // Register the document templates... this is where the "plug-ins" get integrated
   // into the application framework
   if ( !RegisterDocTemplates() )
   {
      return FALSE;
   }

   // Give app plugins an opportunity to integrate with the UI
   if ( !AppPluginUIIntegration(true) )
   {
      return FALSE;	
   }

   // Done with splash screen
   CEAFSplashScreen::Hide();

   if ( cmdInfo.m_bUsageMessage )
   {
      ShowUsageMessage();
      return FALSE;
   }

   if (cmdInfo.m_bCommandLineMode && (cmdInfo.m_CommandLineDisplayMode == CEAFCommandLineInfo::cldEchoProgress || cmdInfo.m_CommandLineDisplayMode == CEAFCommandLineInfo::cldSilent))
   {
      // We are hiding UI 
      m_CommandLineDisplayMode = cmdInfo.m_CommandLineDisplayMode;

      m_nCmdShow = SW_HIDE; // Hide UI if told from command line

      if (m_CommandLineDisplayMode == CEAFCommandLineInfo::cldEchoProgress)
      {
         // Enable writing to cout via iostream
         EnableCoutForMFC();
         std::_tcout << _T("Starting ") << m_pszAppName << _T(" from command line.") << std::endl;
      }
   }
   else
   {
      // show UI
      m_CommandLineDisplayMode = CEAFCommandLineInfo::cldDefault;
   }

   // The main window has been initialized, so show and update it.
   m_pMainWnd->ShowWindow(m_nCmdShow);
   m_pMainWnd->SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOREDRAW);
   m_pMainWnd->UpdateWindow();

   if ( 0 < cmdInfo.m_nParams && cmdInfo.m_bCommandLineMode)
   {
      // running in command line mode, without UI
      RunCommandLine(cmdInfo);
   }
   else
   {
      if (0 < cmdInfo.m_nParams && (cmdInfo.m_nShellCommand == CCommandLineInfo::FileOpen || cmdInfo.m_nShellCommand == CCommandLineInfo::RestartByRestartManager))
      {
         // there are command parameters, and it's a file name.
         // process the file name so it opens the file.
         // After a restart by Windows, this opens the autosaved project instead (RestartInstance)
         OpenFileFromCommandLine(cmdInfo);
      }
      
      LoadDocumentationMap();

      if (!cmdInfo.m_bCommandLineMode)
      {
         OfferProblemReport();
      }

      if (!IsFirstRun() && (IsTipOfTheDayEnabled() && !cmdInfo.m_bCommandLineMode))
      {
         ShowTipOfTheDay();
      }

      // Start the help window thread
      if (m_bUseHelpWindow)
      {
         m_pHelpWindowThread = (CEAFHelpWindowThread*)AfxBeginThread(RUNTIME_CLASS(CEAFHelpWindowThread));
      }

      if (IsFirstRun() && !cmdInfo.m_bCommandLineMode)
      {
         OnFirstRun();
      }

#if defined _DEBUG
      // This is the UI host: in an interactive Debug run with no debugger attached, a failed precondition
      // shows a dialog offering to debug or continue. Command-line runs never show it.
      WBFL::Debug::Checks::EnablePreconditionDialog(!cmdInfo.m_bCommandLineMode);
#endif
   }

	return TRUE;
}

int CEAFApp::ExitInstance()
{
   WBFL::EAF::UI::SetPresenter(nullptr, ::GetCurrentThreadId()); // the main window is gone
   WBFL::EAF::CommandLine::RemoveMessageBoxHook();

   // if the help window thread exists, tell it to quit
   if ( m_pHelpWindowThread )
   {
      m_pHelpWindowThread->PostThreadMessage(WM_TERMINATE_HELP_WINDOW_THREAD,0,0);
      ::WaitForSingleObject(m_pHelpWindowThread->m_hThread,INFINITE); // wait for the help window thread to terminate, otherwise we will get memory leaks
   }

	int result = CWinApp::ExitInstance(); // must call before UnloadPlugins

   // the document manager is usually deleted in CWinApp::~CWinApp, however,
   // when the plug in manager unloads the plug-ins, the DLLs from where the
   // document templates were created are unloaded from memory. this causes
   // all sorts of problems when the base class deletes the document manager.
   //
   // delete the document manager here, which will cause the doc templates to
   // be deleted, before the plug-in DLLs are unloaded.
   if ( m_pDocManager )
   {
      delete m_pDocManager;
   }

   m_pDocManager = nullptr;

   // Caches still being deleted in the background may hold objects from the plug-in DLLs: finish before they're unloaded
   WBFL::System::DeferredDeleter::DrainAll();

   GetPluginAppManager()->UnloadPlugins();
   m_PluginCommandMgr->Clear();
   GetComponentInfoManager()->UnloadPlugins();

   RegistryExit();

   WBFL::EAF::ComponentManager::Terminate(); // causes all of the plug-in DLLs to be unloaded

   ::OleUninitialize();

   WBFL_LOG(_T("EAF.App"), Info, _T("The program ended (exit code {})"), result);
   WBFL::System::Logger::Flush();

   return result;

}

void CEAFApp::RegistryInit()
{
	LoadStdProfileSettings(10);  // Load standard INI file options (including MRU) ... make the MRU list be 10 items long
   CString strDefaultLegalNotice = GetLocalMachineString(_T("Settings"),_T("LegalNotice"), _T("On"));

   CString strLegalNotice = GetProfileString(_T("Settings"),_T("LegalNotice"),strDefaultLegalNotice);
   if ( strLegalNotice.CompareNoCase(_T("On")) == 0 )
   {
      m_bShowLegalNotice = TRUE;
   }
   else
   {
      m_bShowLegalNotice = FALSE;
   }

   // the "default" time of last run will be the install time less one day so that if the
   // "LastRun" setting is not in the registry, this will look like there was a new install
   // prior to this run
   //
   // "LastRunDay" is a Julian day number. Earlier versions saved "LastRun", seconds since 1901, which is more than the
   // registry's 32 bits hold from February 6, 2037. It's read when a version that saves "LastRunDay" hasn't run yet.
   Uint32 last_run_day = GetProfileInt(_T("Settings"),_T("LastRunDay"),0);
   Uint32 last_run = GetProfileInt(_T("Settings"),_T("LastRun"),0);
   if (last_run_day != 0)
      m_LastRunDate = WBFL::System::FromJulianDay(last_run_day);
   else if (last_run != 0)
      m_LastRunDate = WBFL::System::GetLocalDate(WBFL::System::FromSecondsSince1901(last_run));
   else
      m_LastRunDate = std::chrono::sys_days{ GetInstallDate() } - std::chrono::days{ 1 };

   CString strDocs = GetProfileString(_T("Settings"),_T("Documentation"),_T("Online"));
   m_bUseOnlineDocumentation = (strDocs.CompareNoCase(_T("Online")) == 0 ? TRUE : FALSE);
}

void CEAFApp::RegistryExit()
{
   VERIFY(WriteProfileString( _T("Settings"),_T("LegalNotice"),m_bShowLegalNotice ? _T("On") : _T("Off") ));

   WriteProfileInt(_T("Settings"),_T("LastRunDay"),WBFL::System::ToJulianDay(WBFL::System::GetLocalDate()));

   WriteProfileString(_T("Settings"),_T("Documentation"),m_bUseOnlineDocumentation == TRUE ? _T("Online") : _T("Offline"));
}

std::_tstring CEAFApp::GetManifestApplicationName() const
{
   return m_pszAppName;
}

CEAFCommandLineInfo& CEAFApp::GetCommandLineInfo()
{
   return *m_pCommandLineInfo;
}

CString CEAFApp::GetDocumentationURL()
{
   CString strURL;

   CString strExe( m_pszExeName );
   strExe += _T(".exe");

   CVersionInfo verInfo;
   verInfo.Load(strExe);
   
   CString strVersion = verInfo.GetProductVersionAsString(false);

   std::_tstring v(strVersion);
   auto count = std::count(std::begin(v), std::end(v), _T('.'));

   // remove the hot fix and build/release number
   for (auto i = 0; i < count - 1; i++)
   {
      int pos = strVersion.ReverseFind(_T('.')); // find the last '.'
      strVersion = strVersion.Left(pos);
   }

   strURL.Format(_T("%s%s/%s/"),GetDocumentationRootLocation(),m_pszExeName,strVersion);

   return strURL;
}

std::pair<WBFL::EAF::HelpResult,CString> CEAFApp::GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID)
{
   CString strDocSetName(lpszDocSetName);
   if ( GetDocumentationSetName() == strDocSetName )
   {
      // we are looking in our own documentation set
      std::map<UINT,CString>::iterator found(m_HelpTopics.find(nHID));
      if ( found == m_HelpTopics.end() )
      {
         return { WBFL::EAF::HelpResult::TopicNotFound,CString() };
      }

      CString strBaseURL = GetDocumentationURL();
      CString strURL;
      strURL.Format(_T("%s%s"), strBaseURL, found->second);
      return { WBFL::EAF::HelpResult::OK,strURL };
   }
   else
   {
      // look in the documentation sets of our app plug-ins
      POSITION pos = m_pDocManager->GetFirstDocTemplatePosition();
      while ( pos != nullptr )
      {
         CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)m_pDocManager->GetNextDocTemplate( pos );
         auto pluginApp = pTemplate->GetPluginApp();
         if (pluginApp->GetDocumentationSetName() == strDocSetName )
         {
            return pluginApp->GetDocumentLocation(lpszDocSetName,nHID);
         }
      }
   }

   return { WBFL::EAF::HelpResult::DocSetNotFound,CString() };
}

void CEAFApp::UseOnlineDocumentation(BOOL bUseOnLine)
{
   if ( m_bUseOnlineDocumentation != bUseOnLine )
   {
      m_bUseOnlineDocumentation = bUseOnLine;
      
      m_strDocumentationMapFile.Empty();

      // Load the documentation map for the main executable program
      LoadDocumentationMap();

      CEAFDocument* pDoc = EAFGetDocument();
      if ( pDoc )
      {
         pDoc->DocumentationSourceChanged();
         pDoc->LoadDocumentationMap();
      }
   }
}

BOOL CEAFApp::UseOnlineDocumentation() const
{
   return m_bUseOnlineDocumentation;
}

void CEAFApp::HelpWindowNavigate(LPCTSTR lpszURL)
{
   if (m_pHelpWindowThread)
   {
      m_pHelpWindowThread->Navigate(lpszURL);
   }
   else
   {
      ::ShellExecute(m_pMainWnd->GetSafeHwnd(), _T("open"),lpszURL, 0, 0, SW_SHOWDEFAULT);
   }
}

void CEAFApp::ShowUsageMessage()
{
   CEAFCommandLineInfo& cmdInfo = GetCommandLineInfo();
   ASSERT( cmdInfo.m_bUsageMessage );

   CString strUsage;
   strUsage.Format(_T("%s"),cmdInfo.GetUsageMessage());
   
   IndexType nPlugins = GetPluginAppManager()->GetPluginCount();
   for ( IndexType idx = 0; idx < nPlugins; idx++ )
   {
      auto pluginApp = GetPluginAppManager()->GetPlugin(idx);

      auto appCmdLine = std::dynamic_pointer_cast<WBFL::EAF::IAppCommandLine>(pluginApp);
      if ( appCmdLine )
      {
         strUsage += _T("\n\n");

         CString strAppName = pluginApp->GetName();
         CString strAppOptions;
         strAppOptions.Format(_T("%s <app options>\n"),strAppName);
         strUsage += strAppOptions;

         CString str = appCmdLine->GetUsageMessage();
         strUsage += str;
      }
   }

   AfxMessageBox(strUsage,MB_OK | MB_ICONINFORMATION);
}

void CEAFApp::DisplayCommandLineErrorMessage()
{
   CEAFCommandLineInfo& cmdInfo = GetCommandLineInfo();
   CString strMsg = cmdInfo.GetErrorMessage();
   AfxMessageBox(strMsg,MB_OK | MB_ICONSTOP);
}

CMDIFrameWnd* CEAFApp::CreateMainFrame()
{
	CEAFMainFrame* pMainFrame = new CEAFMainFrame;
	if (!pMainFrame->LoadFrame(IDR_MAINFRAME))
   {
      delete pMainFrame;
		return nullptr;
   }

   return pMainFrame;
}

CDocManager* CEAFApp::CreateDocumentManager()
{
   return new CEAFDocManager;
}

std::shared_ptr<WBFL::EAF::DocTemplateRegistrar> CEAFApp::CreateDocTemplateRegistrar()
{
   return std::make_shared<WBFL::EAF::DocTemplateRegistrar>();
}

CString CEAFApp::GetAppLocation() const
{
   TCHAR szBuff[_MAX_PATH];
   ::GetModuleFileName(AfxGetInstanceHandle(), szBuff, _MAX_PATH);
   CString filename(szBuff);

   CFileFind finder;
   finder.FindFile(filename);
   finder.FindNextFile();

   CString filePath = finder.GetFilePath();
   filePath.Replace( finder.GetFileName(), _T("") );

   return filePath;
}

void CEAFApp::LoadManifest(LPCTSTR manifest)
{
   std::_tostringstream os;
   os << _T("Loading manifests of type ") << manifest;
   WBFL::System::Logger::Debug(os.str());

   std::_tstring extension(manifest);

   auto search_directories = GetSearchDirectories();

   // A manifest that can't be read is logged and skipped; the others are still loaded
   for (const auto& directory : search_directories)
   {
      try
      {
         for (const auto& entry : std::filesystem::directory_iterator((LPCTSTR)directory)) {
            if (entry.is_regular_file())
            {
               auto filename = entry.path().filename()._tstring();
               if (extension.size() < filename.size() && filename.substr(filename.size() - extension.size()) == extension)
               {
                  WBFL_LOG(_T("EAF.App"), Debug, _T("Loading Manifest: {}"), entry.path()._tstring());
                  try
                  {
                     WBFL::EAF::ComponentManager::GetInstance().Load(entry.path()._tstring());
                  }
                  catch (const std::exception& e) // XComponent, or a manifest the JSON reader rejects
                  {
                     WBFL::System::Logger::Exception(_T("EAF.App"), e);
                  }
               }
            }
         }
      }
      catch (const std::filesystem::filesystem_error& e) // the folder can't be read
      {
         WBFL::System::Logger::Exception(_T("EAF.App"), e);
      }
   }
}

void CEAFApp::OnLogging()
{
   int result = AfxRBChoose(_T("Logging"), _T("Select logging verbosity"), _T("Minimal\nVerbose"),WBFL::System::Logger::Verbosity() == WBFL::System::Logger::Severity::Info ? 0 : 1);
   if (result == 0)
      WBFL::System::Logger::Verbosity(WBFL::System::Logger::Severity::Info); // logs Info, Warning, Error
   else
      WBFL::System::Logger::Verbosity(WBFL::System::Logger::Severity::Debug); // logs Debug, Info, Warning, Error
}

void CEAFApp::OnOpenLogFolder()
{
   CString strFolder = GetLogFolder();
   std::error_code ec;
   std::filesystem::create_directories((LPCTSTR)strFolder, ec);
   if ((INT_PTR)::ShellExecute(nullptr, _T("explore"), strFolder, nullptr, nullptr, SW_SHOWNORMAL) <= 32)
   {
      WBFL_LOG(_T("EAF.App"), Warning, _T("The log folder {} couldn't be opened"), (LPCTSTR)strFolder);
      AfxMessageBox(strFolder, MB_OK | MB_ICONINFORMATION); // at least say where it is
   }
}

namespace
{
   void add_to_problem_report(CDocument* pDoc, void* pStuff)
   {
      if (auto* pEAFDoc = dynamic_cast<CEAFDocument*>(pDoc))
      {
         auto& report = *static_cast<WBFL::System::ProblemReport*>(pStuff);
         report.Collect(_T("The project"), [pEAFDoc](WBFL::System::ProblemReport& r) { pEAFDoc->AddToProblemReport(r); });
      }
   }
}

void CEAFApp::AddToProblemReport(WBFL::System::ProblemReport& report)
{
   ForEachDoc(add_to_problem_report, &report);
   if (m_SessionFiles.has_value())
   {
      WBFL::System::Logger::Flush(); // so that the log is complete
      report.Collect(_T("The logs"), [this](WBFL::System::ProblemReport& r) { WBFL::System::AddSessionFiles(r, *m_SessionFiles); });
   }
   report.Collect(_T("The versions"), WBFL::System::AddVersions);
}

void CEAFApp::OnProblemReport()
{
   WBFL::System::ProblemReport report;
   {
      CWaitCursor wait;
      AddToProblemReport(report);
   }
   CProblemReportDlg dlg(report);
   dlg.DoModal();
}

void CEAFApp::OfferProblemReport()
{
   // A crash dump is written for a crash and for an error that closes the program, and for nothing else. The session
   // before this one is another one at the next start, so this comes only once. A restart by Windows for an update
   // leaves no dump.
   if (!m_SessionFiles.has_value()) return;

   const auto previous = WBFL::System::GetPreviousSession(*m_SessionFiles);
   if (previous.empty() || WBFL::System::GetCrashDumps(*m_SessionFiles, previous).empty()) return;

   CString strMsg;
   AfxFormatString1(strMsg, IDS_PROBLEMREPORT_OFFER, m_pszAppName);
   if (AfxMessageBox(strMsg, MB_YESNO | MB_ICONQUESTION) == IDYES)
   {
      OnProblemReport();
   }
}

void CEAFApp::EnableTipOfTheDay(LPCTSTR lpszTipFile)
{
   if ( lpszTipFile == nullptr )
   {
      m_bTipsEnabled = false;
      m_TipFiles.clear();
   }
   else
   {
      m_bTipsEnabled = true;
      m_TipFiles.push_back(lpszTipFile);
   }
}

void CEAFApp::EnableTipOfTheDay(const std::vector<CString>& vTipFiles)
{
   if ( vTipFiles.size() == 0 )
   {
      m_bTipsEnabled = false;
      m_TipFiles.clear();
   }
   else
   {
      m_bTipsEnabled = true;
      m_TipFiles = vTipFiles;
   }
}

bool CEAFApp::IsTipOfTheDayEnabled()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   BOOL bTipsEnabled = GetProfileInt(_T("Tip"),_T("StartUp"),TRUE);
   return bTipsEnabled && m_bTipsEnabled;
}

void CEAFApp::ShowTipOfTheDay(void)
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
	CTipDlg dlg(m_TipFiles,EAFGetMainFrame());
	dlg.DoModal();
}

void CEAFApp::OnFirstRun()
{
   // Do nothing be default
}

BOOL CEAFApp::IsDocLoaded()
{
   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   CEAFDocument* pDoc = pMainFrame->GetDocument();
   return (pDoc == nullptr ? FALSE : TRUE);
}

BEGIN_MESSAGE_MAP(CEAFApp, CWinApp)
	//{{AFX_MSG_MAP(CEAFApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_MSG_MAP
   ON_COMMAND(EAFID_LOGGING, OnLogging)
   ON_COMMAND(EAFID_OPEN_LOG_FOLDER, OnOpenLogFolder)
   ON_COMMAND(EAFID_PROBLEM_REPORT, OnProblemReport)
   ON_COMMAND(EAFID_TIPOFTHEDAY, ShowTipOfTheDay)
	ON_COMMAND(EAFID_APP_LEGAL, OnAppLegal)
   ON_COMMAND(EAFID_HELP_SOURCE,OnHelpSource)
   ON_UPDATE_COMMAND_UI(EAFID_HELP_SOURCE,OnUpdateHelpSource)
   ON_COMMAND(EAFID_HELP_VIEWER, OnHelpViewer)

	// Standard file based document commands
	ON_COMMAND(ID_FILE_NEW, OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)

   // Standard unit mode commands
	ON_COMMAND(EAFID_EDIT_UNITS, OnEditUnits)
   ON_COMMAND(EAFID_UNITS_SI,OnSIUnits)
   ON_UPDATE_COMMAND_UI(EAFID_UNITS_SI, OnUpdateSIUnits)
   ON_COMMAND(EAFID_UNITS_US,OnUSUnits)
   ON_UPDATE_COMMAND_UI(EAFID_UNITS_US, OnUpdateUSUnits)

   ON_COMMAND(EAFID_OPTIONS_AUTOSAVE, OnAutoSave)

	// Standard print setup command
	ON_COMMAND(ID_FILE_PRINT_SETUP, CWinApp::OnFilePrintSetup)
   ON_COMMAND(ID_APP_ABOUT, &CEAFApp::OnAppAbout)

   ON_COMMAND(ID_REPLACE_FILE,&CEAFApp::OnReplaceFile)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEAFApp message handlers
BOOL CEAFApp::RegisterDocTemplates()
{
   if ( !GetComponentInfoManager()->LoadPlugins(FALSE) ) // always attempt to load
   {
      return FALSE;
   }

   WBFL::System::Logger::Info(_T("Initializing Application Information Components"));
   if ( !GetComponentInfoManager()->InitPlugins() )
   {
      return FALSE;
   }

   if ( !CreateApplicationPlugins() )
   {
      return FALSE;
   }

   WBFL::System::Logger::Info(_T("Initializing Plugin Applications"));
   if ( !GetPluginAppManager()->InitPlugins() )
   {
      return FALSE;
   }
   
   WBFL::System::Logger::Info(_T("Registering Document Templates"));
   if ( !GetPluginAppManager()->RegisterDocTemplates(this) )
   {
      return FALSE;
   }

   return TRUE;
}

BOOL CEAFApp::AppPluginUIIntegration(BOOL bIntegrate)
{
   if ( bIntegrate )
   {
      CEAFSplashScreen::SetText(_T("Integrating components into the user interface"));
   }

   GetPluginAppManager()->IntegrateWithUI(bIntegrate);
   return TRUE;
}

void CEAFApp::OnAppLegal() 
{
   ShowLegalNotice();	
}

void CEAFApp::OnHelpSource()
{
   UseOnlineDocumentation(!m_bUseOnlineDocumentation);
}

void CEAFApp::OnHelpViewer()
{
   int result = AfxRBChoose(_T("Documentation Viewer"), _T("Select the documentation viewer.\n\nA restart of the application is required for this change to take effect."), _T("Built-in viewer\nDefault web browser"), m_bUseHelpWindow ? 0 : 1, TRUE);
   if (result != -1)
   {
      m_bUseHelpWindow = (result == 0 ? TRUE : FALSE);
   }
}

void CEAFApp::OnUpdateHelpSource(CCmdUI* pCmdUI)
{
   pCmdUI->SetText(m_bUseOnlineDocumentation ? _T("Use local documentation") : _T("Use online documentation"));
}

void CEAFApp::OnFileNew()
{
   // Before creating a new document, save the open document
   // if it is modified and then close it.
   if ( SaveAllModified() )
   {
      CloseAllDocuments( FALSE );
      CWinApp::OnFileNew();
   }
}

void CEAFApp::OnFileOpen()
{
   // Before creating a new document, save the open document
   // if it is modified and then close it.
   if ( SaveAllModified() )
   {
      CloseAllDocuments( FALSE );
      CWinApp::OnFileOpen();
   }
}

void CEAFApp::OnEditUnits() 
{
   CUnitsDlg dlg;

   dlg.m_Units = (m_Units == WBFL::EAF::UnitMode::US ? 0 : 1);
   if ( dlg.DoModal() )
   {
      WBFL::EAF::UnitMode newunits = dlg.m_Units == 0 ? WBFL::EAF::UnitMode::US : WBFL::EAF::UnitMode::SI;
      SetUnitsMode( newunits );
   }
	
}

void CEAFApp::OnSIUnits()
{
   SetUnitsMode( WBFL::EAF::UnitMode::SI );
}

void CEAFApp::OnUpdateSIUnits(CCmdUI* pCmdUI)
{
   pCmdUI->SetRadio( m_Units == WBFL::EAF::UnitMode::SI );
}

void CEAFApp::OnUSUnits()
{
   SetUnitsMode( WBFL::EAF::UnitMode::US );
}

void CEAFApp::OnUpdateUSUnits(CCmdUI* pCmdUI)
{
   pCmdUI->SetRadio( m_Units == WBFL::EAF::UnitMode::US );
}

void CEAFApp::OnAutoSave()
{
   CAutoSaveDlg dlg;
   dlg.bEnabled = m_bAutoSaveEnabled;
   dlg.interval = GetAutoSaveInterval() / 60000; // value is in milliseconds - we want it in minutes
   if(dlg.DoModal() == IDOK)
   {
      EnableAutoSave(dlg.bEnabled,dlg.interval*60000); // need to set the value in milliseconds
   }
}

CDocument* CEAFApp::OpenDocumentFile(LPCTSTR lpszFileName) 
{
   // make sure the document has a valid file extension before opening
   CDocument* pDoc = nullptr;

   CString file_ext;
   CString file_name(lpszFileName);
	int charpos = file_name.ReverseFind('.');
	if (0 <= charpos)
   {
		file_ext = file_name.Right(file_name.GetLength() - charpos);
   }

   bool bExtensionMatched = false;
   int templateIdx = 0; // keep track of which template is associated with the file that got opened. we'll need to record this in the registry so that the File > Open dialog uses this type next time
   POSITION pos = m_pDocManager->GetFirstDocTemplatePosition();
   while ( pos != nullptr )
   {
      CDocTemplate* pTemplate = m_pDocManager->GetNextDocTemplate( pos );

      CString str;
      if ( pTemplate->GetDocString(str,CDocTemplate::filterExt) )
      {
         int token_pos = 0;
         CString strExt = str.Tokenize(_T(";"),token_pos);
         if ( strExt != _T("") )
         {
            templateIdx++;
         }

         while ( strExt != _T("") )
         {
            if ( file_ext.CompareNoCase(strExt) == 0 )
            {
               bExtensionMatched = true;
               pos = nullptr; // kills the outer while loop
               break; // break out of this while loop
            }

            strExt = str.Tokenize(_T(";"),token_pos);
         }

      }
   }

   if ( bExtensionMatched )
   {
      // The current project must be closed before opening the new one
      if (m_pDocManager && m_pDocManager->SaveAllModified())
      {
         m_pDocManager->CloseAllDocuments(FALSE);
         pDoc = CWinApp::OpenDocumentFile(lpszFileName);

         CEAFApp* pApp = EAFGetApp();
         pApp->WriteProfileInt(_T("Settings"),_T("LastFileType"),templateIdx);
      }
   }
   else
   {
      CString strMsg;
      strMsg.Format(_T("%s is not a valid file for this application. Please select a different file"),lpszFileName);
      ::AfxMessageBox(strMsg,MB_ICONEXCLAMATION|MB_OK);
   }

   return pDoc;
}

void CEAFApp::ReplaceDocumentFile(LPCTSTR lpszFileName)
{
   // Call this method, instead of OpenDocumentFile when you want to close the current file
   // and open a new file. This command posts a message and returns so that the calling
   // function can finish. Once, finished, the ID_REPLACE_FILE command notification is
   // then processed by OnReplaceFile. 
   m_ReplacementFileName = lpszFileName;
   EAFGetMainFrame()->PostMessage(WM_COMMAND,ID_REPLACE_FILE,0);
}

void CEAFApp::OnReplaceFile()
{
   OpenDocumentFile(m_ReplacementFileName);
}

LRESULT CEAFApp::ProcessWndProcException(CException* e, const MSG* pMsg) 
{
   LRESULT lResult = 0L;

	if ( e->IsKindOf(RUNTIME_CLASS(CXShutDown)) || e->IsKindOf(RUNTIME_CLASS(CMemoryException)) )
   {
      std::_tstring error_msg;
      BOOL bAttemptSave;

      if ( e->IsKindOf(RUNTIME_CLASS(CXShutDown)) )
      {
         CXShutDown* pXShutDown = (CXShutDown*)e;
         pXShutDown->GetErrorMessage( &error_msg );
         bAttemptSave = pXShutDown->AttemptSave();
      }
      else
      {
         WBFL::EAF::Boundary::ReleaseMemory(); // so that the log, the message and the save work
         TCHAR szCause[255];
         CMemoryException* pXMemory = (CMemoryException*)e;
         pXMemory->GetErrorMessage(szCause,255);
         error_msg = szCause;
         bAttemptSave = TRUE;
      }

      if ( e->IsKindOf(RUNTIME_CLASS(CXShutDown)) )
      {
         CXShutDown* pXShutDown = (CXShutDown*)e;
         ForEachDoc(log_error,(void*)pXShutDown);
      }
      else
      {
         WBFL_LOG(WBFL::EAF::UI::LogCategory, Critical, _T("Out of memory: {}"), error_msg);
      }

      auto dumpFile = WBFL::System::CrashDump::Write(); // a Critical outcome (S9); still inside MFC's catch block
      CloseAfterError(error_msg.c_str(), bAttemptSave ? true : false, FatalErrorExitCode, dumpFile);
      lResult = 1L;
   }
   else if ( e->IsKindOf(RUNTIME_CLASS(CXUnwind) ) )
   {
      CXUnwind* pXUnwind = (CXUnwind*)e;
      std::_tstring error_msg;
      pXUnwind->GetErrorMessage( &error_msg );
      m_LastError = error_msg.c_str();
      AfxMessageBox( error_msg.c_str(),  MB_OK | MB_ICONWARNING ); // the views aren't told, as in OnFailure
      lResult = 1L;
   }
   else
   {
      lResult = CWinApp::ProcessWndProcException(e, pMsg);
   }

	return lResult;
}

void CEAFApp::ForEachDoc(DocCallback pfn,void* pStuff)
{
   CEAFApp* pApp = EAFGetApp();
   POSITION tplpos = pApp->GetFirstDocTemplatePosition();
   while ( tplpos != nullptr )
   {
      CDocTemplate* pTpl = pApp->GetNextDocTemplate( tplpos );

      POSITION docpos = pTpl->GetFirstDocPosition();
      while ( docpos != nullptr )
      {
         CDocument* pDoc = pTpl->GetNextDoc( docpos );
         (*pfn)(pDoc,pStuff);
      }
   }
}

BOOL CEAFApp::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo) 
{
   BOOL bResult = CWinApp::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);

   if ( bResult )
   {
      return bResult; // message was handled
   }

   auto [bSuccess, nPluginCmdID, pCallback] = m_PluginCommandMgr->GetCommandCallback(nID);
   if ( bSuccess && pCallback )
   {
      // process the callback command
      bResult = pCallback->OnCommandMessage((UINT)nPluginCmdID,nCode,pExtra,pHandlerInfo);
      if ( bResult )
         return bResult;
   }

   return FALSE; // message was NOT handled, continue routing
}

CDataRecoveryHandler *CEAFApp::GetDataRecoveryHandler()
{
   // NOTE: This is a copy/paste from CWinApp::GetDataRecovery handler.
   // we want the exact same implementation, except we want to create our own data recovery handler object
   static BOOL bTriedOnce = FALSE;

   // Since the application restart and application recovery are supported only on Windows
   // Vista and above, we don't need a recovery handler on Windows versions less than Vista.
   if (SupportsRestartManager() || SupportsApplicationRecovery())
   {
      if (!bTriedOnce && m_pDataRecoveryHandler == NULL)
      {
         // WE CHANGED THE RECOVERY HANDLER TYPE HERE!!!
         //m_pDataRecoveryHandler = new CDataRecoveryHandler(m_dwRestartManagerSupportFlags, m_nAutosaveInterval);
         m_pDataRecoveryHandler = new CEAFDataRecoveryHandler(m_dwRestartManagerSupportFlags, m_nAutosaveInterval);
         if (!m_pDataRecoveryHandler->Initialize())
         {
            delete m_pDataRecoveryHandler;
            m_pDataRecoveryHandler = NULL;
         }
      }
   }

   bTriedOnce = TRUE;
   return m_pDataRecoveryHandler;
}

BOOL CEAFApp::RestartInstance()
{
   // Offers the projects that were autosaved before the restart
   CWinApp::RestartInstance();

   // The recovery copy was opened under its temporary name, and got the project's name back afterwards. Show that
   // name. MFC adds "[Recovered]" to it until the project is saved.
   auto* pDocument = EAFGetDocument();
   if (pDocument && !GetDataRecoveryHandler()->GetNormalDocumentTitle(pDocument).IsEmpty())
   {
      EAFGetMainFrame()->UpdateFrameTitle(pDocument->GetTitle());
   }

   // MFC creates a new document if this returns FALSE, because its programs have no main window without one.
   // Ours has one already, and the user would get the New Project window without asking for it.
   return TRUE;
}

CRecentFileList* CEAFApp::GetRecentFileList()
{
   return m_pRecentFileList;
}

std::shared_ptr<WBFL::EAF::DocTemplateRegistrar> CEAFApp::GetDocTemplateRegistrar()
{
   return m_pDocTemplateRegistrar;
}

std::shared_ptr<WBFL::EAF::PluginAppManager> CEAFApp::GetPluginAppManager()
{
   return m_PluginAppManager;
}

std::shared_ptr<WBFL::EAF::PluginCommandManager> CEAFApp::GetPluginCommandManager()
{
   return m_PluginCommandMgr;
}

std::shared_ptr<WBFL::EAF::ComponentInfoManager> CEAFApp::GetComponentInfoManager()
{
   return m_ComponentInfoManager;
}

void CEAFApp::InitDisplayUnits()
{
   WBFL::Units::System::SetMassUnit( WBFL::Units::Measure::Kilogram );
   WBFL::Units::System::SetLengthUnit( WBFL::Units::Measure::Meter );
   WBFL::Units::System::SetTimeUnit( WBFL::Units::Measure::Second );
   WBFL::Units::System::SetTemperatureUnit( WBFL::Units::Measure::Celsius );
   WBFL::Units::System::SetAngleUnit( WBFL::Units::Measure::Radian );

   m_DisplayUnits.emplace(WBFL::EAF::UnitMode::SI, WBFL::EAF::GetDisplayUnits(WBFL::EAF::UnitMode::SI));
   m_DisplayUnits.emplace(WBFL::EAF::UnitMode::US, WBFL::EAF::GetDisplayUnits(WBFL::EAF::UnitMode::US));
   SetUnitsMode(WBFL::EAF::UnitMode::US);
}

void CEAFApp::UpdateDisplayUnits()
{
   m_pDisplayUnits = &m_DisplayUnits.at(m_Units);
}

const WBFL::Units::IndirectMeasure* CEAFApp::GetDisplayUnits() const
{
   return m_pDisplayUnits;
}

WBFL::EAF::UnitMode CEAFApp::GetUnitsMode() const
{
   return m_Units;
}

void CEAFApp::SetUnitsMode(WBFL::EAF::UnitMode newVal)
{
   if ( m_Units != newVal )
   {
      Fire_UnitsChanging();
      m_Units = newVal;
      UpdateDisplayUnits();
      Fire_UnitsChanged();
   }
}

void CEAFApp::AddUnitModeListener(iUnitModeListener* pListener)
{
   m_UnitModeListeners.insert(pListener);
}

void CEAFApp::RemoveUnitModeListener(iUnitModeListener* pListener)
{
   m_UnitModeListeners.erase(pListener);
}

std::chrono::year_month_day CEAFApp::GetInstallDate()
{
   HKEY hKey = GetUninstallRegistryKey();

   CString strProductCode = GetProductCode();

   CString strDate = GetLocalMachineString(hKey,strProductCode,_T("InstallDate"),_T("191001015"));
   int year  = _ttoi(strDate.Left(4));
   int month = _ttoi(strDate.Mid(4,2));
   int day   = _ttoi(strDate.Right(2));

   std::chrono::year_month_day date{ std::chrono::year{ year }, std::chrono::month(month), std::chrono::day(day) };
   if (!date.ok())
   {
      date = { std::chrono::year{ 1910 }, std::chrono::January, std::chrono::day{ 15 } }; // the default, if the installer's date can't be read
   }
   return date;
}

std::chrono::year_month_day CEAFApp::GetLastRunDate()
{
   return m_LastRunDate;
}

BOOL CEAFApp::IsFirstRun()
{
   return ( GetLastRunDate() < GetInstallDate() ) ? TRUE : FALSE;
}

void CEAFApp::GetAutoSaveInfo(BOOL* pbAutoSave, int* pAutoSaveInterval)
{
   CString strAutoSaveDefault = GetLocalMachineString(_T("Options"), _T("AutoSave"), _T("true"));
   int default_interval = GetLocalMachineInt(_T("Options"), _T("AutoSaveInterval"), 5*60*1000);
   CString strAutoSave = GetProfileString(_T("Options"), _T("AutoSave"), strAutoSaveDefault);
   *pbAutoSave = (strAutoSave == _T("true") ? true : false);
   *pAutoSaveInterval = GetProfileInt(_T("Options"), _T("AutoSaveInterval"), default_interval);
   if (*pAutoSaveInterval < 1 * 60 * 1000)
   {
      *pAutoSaveInterval = 1 * 60 * 1000; // never let autosave interval be less than 1 minute
   }
}

void CEAFApp::SaveAutoSaveInfo(BOOL bAutoSave, int AutoSaveInterval)
{
   VERIFY(WriteProfileString(_T("Options"), _T("AutoSave"), bAutoSave ? _T("true") : _T("false")));
   VERIFY(WriteProfileInt(_T("Options"), _T("AutoSaveInterval"), AutoSaveInterval < 1*60*1000 ? 1*60*1000 : AutoSaveInterval)); // don't save a value less than 1 minute
}

int CEAFApp::GetAutoSaveInterval()
{
   CDataRecoveryHandler* pHandler = GetDataRecoveryHandler();
   if (pHandler)
   {
      return pHandler->GetAutosaveInterval();
   }
   else
   {
      return 5 * 60 * 1000; // 5 minute as default
   }
}

CEAFCommandLineInfo::CommandLineDisplayMode CEAFApp::GetCommandLineMode() const
{
   return m_CommandLineDisplayMode;
}

void CEAFApp::SetAutoSaveState(BOOL bEnable, int interval)
{
   m_bAutoSaveEnabled = bEnable;
   if (m_bAutoSaveEnabled)
   {
      m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
      RegisterWithRestartManager(SupportsApplicationRecovery(), _T(""));
   }
   else
   {
      m_dwRestartManagerSupportFlags = 0;
      UnregisterApplicationRestart();
      UnregisterApplicationRecoveryCallback();
   }

   CDataRecoveryHandler* pHandler = GetDataRecoveryHandler();
   if (pHandler)
   {
      pHandler->SetAutosaveInterval(interval);// converts minutes to milliseconds
      pHandler->SetSaveDocumentInfoOnIdle(m_bAutoSaveEnabled);
   }

   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   if (pMainFrame)
   {
      pMainFrame->GetStatusBar()->AutoSaveEnabled(m_bAutoSaveEnabled);
   }
}

void CEAFApp::EnableAutoSave(BOOL bEnable, int interval)
{
   SetAutoSaveState(bEnable, interval);

   CEAFDocument* pDocument = EAFGetDocument();
   if (m_bAutoSaveEnabled && pDocument)
   {
      // if we are turning on AutoSave, save the document now
      pDocument->DoFileSave();
   }

   SaveAutoSaveInfo(m_bAutoSaveEnabled, interval);
}

BOOL CEAFApp::IsAutoSaveEnabled()
{
   return m_bAutoSaveEnabled;
}

CEAFMDISnapper& CEAFApp::GetMDIWndSnapper()
{
   return m_MDISnapper;
}

void CEAFApp::Fire_UnitsChanging()
{
   for ( const auto& pListener : m_UnitModeListeners)
   {
      pListener->OnUnitsModeChanging();
   }
}

void CEAFApp::Fire_UnitsChanged()
{
   for (const auto& pListener : m_UnitModeListeners)
   {
      pListener->OnUnitsModeChanged(m_Units);
   }
}

void CEAFApp::OnMainFrameClosing()
{
   m_PluginCommandMgr->Clear(); // make sure all the plugin commands are cleared
}

void CEAFApp::OnAppAbout()
{
   OnAbout();
}

void CEAFApp::OnAbout()
{
   CEAFAboutDlg dlg;
   dlg.DoModal();
}

BOOL CEAFApp::PreTranslateMessage(MSG* pMsg)
{
   if ( CEAFSplashScreen::PreTranslateAppMessage(pMsg) )
   {
      return TRUE;
   }

   return CWinApp::PreTranslateMessage(pMsg);
}

void CEAFApp::RunCommandLine(CEAFCommandLineInfo& cmdInfo)
{
   // This runs in InitInstance, before the message loop, so the UI boundary (PumpMessage) doesn't cover it.
   // Failures go to the .err file named by the command's handler, or until then to one next to the input file
   // (in the log's folder when there's no input file); no message box is shown.
   std::filesystem::path errorFile;
   if (cmdInfo.m_strFileName.IsEmpty())
   {
      errorFile = std::filesystem::path((LPCTSTR)GetLogFolder()) / (std::_tstring(m_pszAppName) + _T(".err"));
   }
   else
   {
      errorFile = (LPCTSTR)cmdInfo.m_strFileName;
      errorFile.replace_extension(_T(".err"));
   }

   CString strHeader;
   strHeader.Format(_T("Error running the command line: %s"), ::GetCommandLine());

   WBFL::EAF::CommandLine::BeginRun(errorFile.native(), (LPCTSTR)strHeader, (LPCTSTR)GetLogFileName(), m_CommandLineDisplayMode == CEAFCommandLineInfo::cldEchoProgress);
   WBFL::EAF::CommandLine::InstallMessageBoxHook(); // removed in ExitInstance

   bool bSucceeded = WBFL::EAF::CommandLine::Run(std::_tstring(), std::_tstring(), _T("Command line"), [&] { ProcessCommandLineOptions(cmdInfo); });
   if (!bSucceeded)
   {
      // ProcessCommandLineOptions didn't get to close the program, so close it here
      WBFL::EAF::CommandLine::Run(std::_tstring(), std::_tstring(), _T("Closing after the command line failed"), [&]
         {
            CloseAllDocuments(TRUE);
            if (m_pMainWnd)
            {
               m_pMainWnd->DestroyWindow();
            }
         });
      AfxPostQuitMessage(WBFL::EAF::CommandLine::CommandFailedExitCode);
   }
}

void CEAFApp::OpenFileFromCommandLine(CEAFCommandLineInfo& cmdInfo)
{
   // A file named on the command line (a double-click) opens before the message loop starts: a failure is
   // caught here and presented once the loop runs (EAFUIBoundary.h)
   try
   {
      ProcessCommandLineOptions(cmdInfo);
   }
   catch (CException* pException)
   {
      TCHAR szCause[512] = _T("");
      pException->GetErrorMessage(szCause, _countof(szCause));
      pException->Delete();
      WBFL_LOG(WBFL::EAF::UI::LogCategory, Error, _T("Opening {}: {}"), (LPCTSTR)cmdInfo.m_strFileName, szCause);
      AfxMessageBox(szCause, MB_OK | MB_ICONEXCLAMATION);
   }
   catch (...) // conformance: the UI host's boundary
   {
      WBFL::EAF::UI::ReportException(std::current_exception(), _T("Opening the file named on the command line"));
   }
}

void CEAFApp::ProcessCommandLineOptions(CEAFCommandLineInfo& cmdInfo)
{
   m_bCommandLineMode = TRUE;

   // Give MFC first crack at the command line
	if ( !ProcessShellCommand(cmdInfo) )
   {
      cmdInfo.m_bError = TRUE;
      cmdInfo.m_bCommandLineMode = TRUE; // will cause an application shutdown
   }

   if (cmdInfo.m_nShellCommand == CCommandLineInfo::RestartByRestartManager)
   {
      // don't continue processing the command line if there was a restart
      m_bCommandLineMode = FALSE; // the user takes over from here
      return;
   }

   if ( !cmdInfo.m_bError && 1 <= cmdInfo.m_nParams)
   {
      // If a document was opened when processing the shell command, get the doc template
      // and then the app plugin... let the app plugin deal with command line options
      CEAFMainFrame* pMainFrame = EAFGetMainFrame();
      CEAFDocument* pDoc = pMainFrame->GetDocument();
      if ( pDoc )
      {
         ASSERT( cmdInfo.m_nShellCommand == CCommandLineInfo::FileOpen );

         // get the template
         CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();

         // get the plugin
         auto pluginApp = pTemplate->GetPluginApp();
         auto appCmdLine = std::dynamic_pointer_cast<WBFL::EAF::IAppCommandLine>(pluginApp);
         if ( appCmdLine )
         {
            // let the plugin to deal with the command line
            appCmdLine->ProcessCommandLineOptions(cmdInfo);
            if ( cmdInfo.m_bError )
            {
               cmdInfo.m_bCommandLineMode = TRUE; // will cause an application shutdown
            }
         }
      }
      else
      {
         // otherwise, if no document, try to figure out which app plugin deals with it.
         BOOL bHandled = false;
         if ( cmdInfo.m_bTargetApp )
         {
            // the target app plugin was specified on the command line... find the plugin and
            // let it process the command line...
            auto pluginApp = GetPluginAppManager()->FindPlugin(cmdInfo.GetTargetApp());
            if ( pluginApp )
            {
               auto appCmdLine = std::dynamic_pointer_cast<WBFL::EAF::IAppCommandLine>(pluginApp);
               if ( appCmdLine )
               {
                  bHandled = appCmdLine->ProcessCommandLineOptions(cmdInfo);
               }
            }
            else
            {
               // The specified app plug-in wasn't found
               bHandled = true;
               cmdInfo.m_bError = true;
               cmdInfo.m_bCommandLineMode = TRUE;

               // this would be the place to tailor the error message
               // cmdInfo.SetErrorCode(specified app is invalid);
            }
         }
         
         if ( !bHandled && !cmdInfo.m_bError )
         {
            IndexType nPlugins = GetPluginAppManager()->GetPluginCount();
            for ( IndexType idx = 0; idx < nPlugins; idx++ )
            {
               auto pluginApp = GetPluginAppManager()->GetPlugin(idx);

               auto appCmdLine = std::dynamic_pointer_cast<WBFL::EAF::IAppCommandLine>(pluginApp);
               if ( appCmdLine )
               {
                  bHandled = appCmdLine->ProcessCommandLineOptions(cmdInfo);
                  if ( bHandled )
                  {
                     break;
                  }
               }
            }
         }

         // none of the plug-ins dealt with it...
         // the parameters are not correct
         if ( !bHandled )
         {
            cmdInfo.m_bError = true;
            cmdInfo.m_bCommandLineMode = TRUE;
         }
      }
   }

   if ( cmdInfo.m_bError )
   {
      DisplayCommandLineErrorMessage();
   }

   m_bCommandLineMode = false;

   // We are doing command line processing, and it should have already happened...
   // At this point, the application is done running.
   // Close the documents and post a WM_QUIT message. This will cause
   // the application to close normally and do all of its necessary cleanup.
   if ( cmdInfo.m_bCommandLineMode )
   {
      CloseAllDocuments(TRUE);
      if ( m_pMainWnd )
      {
         m_pMainWnd->DestroyWindow();
      }
      AfxPostQuitMessage(0);
   }
}

/////////////////////////////////////////////////////////////////////////////
// Helpers for saving/restoring window state
BOOL CEAFApp::ReadWindowPlacement(const CString& strSection,const CString& strKey,LPWINDOWPLACEMENT pwp)
{
   CString strBuffer = GetProfileString(strSection, strKey);

   if (strBuffer.IsEmpty())
   {
      return FALSE;
   }

   WINDOWPLACEMENT wp;
   int nRead = _stscanf_s(strBuffer, m_strWindowPlacementFormat,
      &wp.flags, &wp.showCmd,
      &wp.ptMinPosition.x, &wp.ptMinPosition.y,
      &wp.ptMaxPosition.x, &wp.ptMaxPosition.y,
      &wp.rcNormalPosition.left, &wp.rcNormalPosition.top,
      &wp.rcNormalPosition.right, &wp.rcNormalPosition.bottom);

   if (nRead != 10)
   {
      return FALSE;
   }

   wp.length = sizeof wp;
   *pwp = wp;

   return TRUE;
}

void CEAFApp::WriteWindowPlacement(const CString& strSection,const CString& strKey,LPWINDOWPLACEMENT pwp)
{
   TCHAR szBuffer[sizeof("-32767")*8 + sizeof("65535")*2];

   wsprintf(szBuffer, m_strWindowPlacementFormat,
      pwp->flags, pwp->showCmd,
      pwp->ptMinPosition.x, pwp->ptMinPosition.y,
      pwp->ptMaxPosition.x, pwp->ptMaxPosition.y,
      pwp->rcNormalPosition.left, pwp->rcNormalPosition.top,
      pwp->rcNormalPosition.right, pwp->rcNormalPosition.bottom);

   WriteProfileString(strSection, strKey, szBuffer);
}

// returns key for HKEY_LOCAL_MACHINE\Software\Washington State Department of Transportation\PGSuper"
// responsibility of the caller to call RegCloseKey() on the returned HKEY
// key is not created if missing (
HKEY CEAFApp::GetAppLocalMachineRegistryKey(REGSAM samDesired)
{
	ASSERT(m_pszRegistryKey != nullptr);
	ASSERT(m_pszProfileName != nullptr);

	HKEY hAppKey = nullptr;
	HKEY hSoftKey = nullptr;
	HKEY hCompanyKey = nullptr;


   // open the "software" key
   LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("software"), 0, samDesired, &hSoftKey);
	if ( result == ERROR_SUCCESS)
	{
      // open the "Washington State Department of Transportation" key
      result = RegOpenKeyEx(hSoftKey, m_pszRegistryKey, 0, samDesired, &hCompanyKey);
		if (result == ERROR_SUCCESS)
		{
         // Open the "PGSuper" key
			result = RegOpenKeyEx(hCompanyKey, m_pszProfileName, 0, samDesired, &hAppKey);
		}
	}

	if (hSoftKey != nullptr)
   {
		RegCloseKey(hSoftKey);
   }
	
   if (hCompanyKey != nullptr)
   {
		RegCloseKey(hCompanyKey);
   }

	return hAppKey;
}

// returns key for:
//      HKEY_LOCAL_MACHINE\"Software"\Washington State Department of Transportation\PGSuper\lpszSection
// responsibility of the caller to call RegCloseKey() on the returned HKEY
HKEY CEAFApp::GetLocalMachineSectionKey(LPCTSTR lpszSection,REGSAM samDesired)
{
	HKEY hAppKey = GetAppLocalMachineRegistryKey(samDesired);
	if (hAppKey == nullptr)
   {
		return nullptr;
   }

   return GetLocalMachineSectionKey(hAppKey,lpszSection,samDesired);
}

HKEY CEAFApp::GetLocalMachineSectionKey(HKEY hAppKey,LPCTSTR lpszSection,REGSAM samDesired)
{
	ASSERT(lpszSection != nullptr);

	HKEY hSectionKey = nullptr;

	LONG result = RegOpenKeyEx(hAppKey, lpszSection, 0, samDesired, &hSectionKey);
	RegCloseKey(hAppKey);
	return hSectionKey;
}

UINT CEAFApp::GetLocalMachineInt(LPCTSTR lpszSection, LPCTSTR lpszEntry,int nDefault)
{
	HKEY hAppKey = GetAppLocalMachineRegistryKey(KEY_READ);
	if (hAppKey == nullptr)
   {
		return nDefault;
   }

   return GetLocalMachineInt(hAppKey,lpszSection,lpszEntry,nDefault);
}

UINT CEAFApp::GetLocalMachineInt(HKEY hAppKey,LPCTSTR lpszSection, LPCTSTR lpszEntry,int nDefault)
{
	ASSERT(lpszSection != nullptr);
	ASSERT(lpszEntry != nullptr);
	ASSERT(m_pszRegistryKey != nullptr);

	HKEY hSecKey = GetLocalMachineSectionKey(hAppKey,lpszSection,KEY_READ);
	if (hSecKey == nullptr)
   {
		return nDefault;
   }

	DWORD dwValue;
	DWORD dwType;
	DWORD dwCount = sizeof(DWORD);
	LONG lResult = RegQueryValueEx(hSecKey, (LPTSTR)lpszEntry, nullptr, &dwType,(LPBYTE)&dwValue, &dwCount);

	RegCloseKey(hSecKey);
	if (lResult == ERROR_SUCCESS)
	{
		ASSERT(dwType == REG_DWORD);
		ASSERT(dwCount == sizeof(dwValue));
		return (UINT)dwValue;
	}
	return nDefault;
}

CString CEAFApp::GetLocalMachineString(LPCTSTR lpszSection, LPCTSTR lpszEntry,LPCTSTR lpszDefault)
{
	HKEY hAppKey = GetAppLocalMachineRegistryKey(KEY_READ);
	if (hAppKey == nullptr)
   {
		return lpszDefault;
   }

   return GetLocalMachineString(hAppKey,lpszSection,lpszEntry,lpszDefault);
}

CString CEAFApp::GetLocalMachineString(HKEY hAppKey,LPCTSTR lpszSection, LPCTSTR lpszEntry,LPCTSTR lpszDefault)
{
	ASSERT(lpszSection != nullptr);
	ASSERT(lpszEntry != nullptr);
	ASSERT(m_pszRegistryKey != nullptr);
	HKEY hSecKey = GetLocalMachineSectionKey(hAppKey,lpszSection,KEY_READ);
	if (hSecKey == nullptr)
   {
		return lpszDefault;
   }
	CString strValue;
	DWORD dwType, dwCount;
	LONG lResult = RegQueryValueEx(hSecKey, (LPTSTR)lpszEntry, nullptr, &dwType, nullptr, &dwCount);
	if (lResult == ERROR_SUCCESS)
	{
		ASSERT(dwType == REG_SZ);
		lResult = RegQueryValueEx(hSecKey, (LPTSTR)lpszEntry, nullptr, &dwType,
			(LPBYTE)strValue.GetBuffer(dwCount/sizeof(TCHAR)), &dwCount);
		strValue.ReleaseBuffer();
	}
	RegCloseKey(hSecKey);
	if (lResult == ERROR_SUCCESS)
	{
		ASSERT(dwType == REG_SZ);
		return strValue;
	}
	return lpszDefault;
}

HKEY CEAFApp::GetUninstallRegistryKey()
{
	HKEY hSoftKey = nullptr;
	HKEY hCompanyKey = nullptr;
   HKEY hWinKey = nullptr;
   HKEY hCVKey = nullptr;
   HKEY hUninstallKey = nullptr;


   // open the "software" key
   LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("software"), 0, KEY_READ, &hSoftKey);
	if ( result == ERROR_SUCCESS)
	{
      // open the "Microsoft" key
      result = RegOpenKeyEx(hSoftKey, _T("Microsoft"), 0,  KEY_READ, &hCompanyKey);
		if (result == ERROR_SUCCESS)
		{
         // Open the "Windows" key
			result = RegOpenKeyEx(hCompanyKey, _T("Windows"), 0, KEY_READ, &hWinKey);

         if (result == ERROR_SUCCESS)
		   {
            // Open the "CurrentVersion" key
			   result = RegOpenKeyEx(hWinKey, _T("CurrentVersion"), 0, KEY_READ, &hCVKey);
            if (result == ERROR_SUCCESS)
		      {
               // Open the "Uninstall" key
			      result = RegOpenKeyEx(hCVKey, _T("Uninstall"), 0, KEY_READ, &hUninstallKey);
		      }
		   }
		}
	}

	if (hSoftKey != nullptr)
   {
		RegCloseKey(hSoftKey);
   }
	
   if (hCompanyKey != nullptr)
   {
		RegCloseKey(hCompanyKey);
   }
	
   if (hWinKey != nullptr)
   {
		RegCloseKey(hWinKey);
   }
	
   if (hCVKey != nullptr)
   {
		RegCloseKey(hCVKey);
   }

	return hUninstallKey;
}

EAFAcceptanceType CEAFApp::ShowLegalNoticeAtStartup(void)
{
   if ( m_bShowLegalNotice )
   {
      return ShowLegalNotice(TRUE);
   }

   return EAFAcceptanceType::Accept;
}

EAFAcceptanceType CEAFApp::ShowLegalNotice(BOOL bGiveChoice)
{
   CWnd* pWnd = AfxGetMainWnd();
   CEAFLegalNoticeWiz wiz(pWnd, EAFLicenseType::AROSL);
   wiz.GiveChoice(bGiveChoice);
   wiz.ShowLegalNoticeAgain(m_bShowLegalNotice);
   INT_PTR result = wiz.DoModal();
   m_bShowLegalNotice = wiz.ShowLegalNoticeAgain();

   return (result == IDCANCEL) ? EAFAcceptanceType::Reject : EAFAcceptanceType::Accept;
}

CString CEAFApp::GetDocumentationSetName()
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   return AfxGetAppName();
}

CString CEAFApp::GetDocumentationMapFile()
{
   if ( UseOnlineDocumentation() && !m_strOnlineDocumentationMapFile.IsEmpty() )
   {
      // if we are using online documentation and we have the file name, no need to get it again
      m_strDocumentationMapFile = m_strOnlineDocumentationMapFile;
   }

   if ( m_strDocumentationMapFile.IsEmpty() )
   {
      m_strDocumentationMapFile = EAFGetDocumentationMapFile(GetDocumentationSetName(),GetDocumentationURL());

      if ( UseOnlineDocumentation() )
      {
         m_strOnlineDocumentationMapFile = m_strDocumentationMapFile;
      }
   }

   return m_strDocumentationMapFile;
}

void CEAFApp::LoadDocumentationMap()
{
   CString mapFileName(GetDocumentationMapFile());
   VERIFY(EAFLoadDocumentationMap(mapFileName,m_HelpTopics));
}

std::vector<CString> CEAFApp::GetSearchDirectories() const
{
   std::vector<CString> search_directories;

   // Always look in the application folder first
   CString app_location = GetAppLocation();
   search_directories.emplace_back(app_location);

   // Also look in the directories defined in the application path environment variable
   CString env_variable(m_pszAppName);
   env_variable += _T("_PATH");
   env_variable.MakeUpper();

   TCHAR directories[MAX_PATH];
   DWORD result = GetEnvironmentVariable(env_variable, directories, MAX_PATH);
   if (result != 0)
   {
      TCHAR* next_token = nullptr;;
      TCHAR* token = _tcstok_s(directories, _T(";"),&next_token);
      while (token != nullptr)
      {
         search_directories.emplace_back(token);
         token = _tcstok_s(nullptr, _T(";"),&next_token);
      }
   }

   return search_directories;
}

////////////////////////////////////////////////////
IMPLEMENT_DYNAMIC(CEAFPluginApp, CEAFApp)

CEAFPluginApp::~CEAFPluginApp()
{
   m_PluginManager = nullptr;
}

BOOL CEAFPluginApp::InitInstance()
{
   GetPluginManager()->SetParent(this);

   if ( !CEAFApp::InitInstance() )
   {
      return FALSE;
   }

   return TRUE;
}

int CEAFPluginApp::ExitInstance()
{
   GetPluginManager()->UnloadPlugins();
   return CEAFApp::ExitInstance();
}

BEGIN_MESSAGE_MAP(CEAFPluginApp, CEAFApp)
	//{{AFX_MSG_MAP(CEAFPluginApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_MSG_MAP
	ON_COMMAND(EAFID_MANAGE_APP_PLUGINS, OnManageApplicationPlugins)
	ON_UPDATE_COMMAND_UI(EAFID_MANAGE_APP_PLUGINS, OnUpdateManageApplicationPlugins)
END_MESSAGE_MAP()


std::shared_ptr<WBFL::EAF::PluginManager> CEAFPluginApp::GetPluginManager()
{
   return m_PluginManager;
}

void CEAFPluginApp::OnUpdateManageApplicationPlugins(CCmdUI* pCmdUI)
{
   pCmdUI->SetText(_T("Project Types"));
}

void CEAFPluginApp::OnManageApplicationPlugins()
{
   std::vector<CEAFPluginState> pluginStates = EAFManageApplicationPlugins(_T("Manage Project Types"),nullptr,GetPluginAppCategoryID(),EAFGetMainFrame());
   for ( const auto& state : pluginStates)
   {
      auto pPluginMgr = GetPluginAppManager();

      if ( state.StateChanged() )
      {
         if ( state.InitiallyEnabled() )
         {
            // was initially enabled, now it is disabled
            auto pluginApp = pPluginMgr->FindPlugin(state.GetCLSID());
            pluginApp->IntegrateWithUI(FALSE);
            
            pPluginMgr->RemovePlugin(state.GetCLSID());

            // find all document templates associated with this plugin and remove them
            POSITION pos = m_pDocManager->GetFirstDocTemplatePosition();
            while ( pos != nullptr )
            {
               POSITION current_pos = pos;
               CEAFDocTemplate* pTemplate = (CEAFDocTemplate*)(m_pDocManager->GetNextDocTemplate( pos ));
               auto my_plugin_app = pTemplate->GetPluginApp();
               if ( my_plugin_app == pluginApp )
               {
                  ((CEAFDocManager*)m_pDocManager)->RemoveDocTemplate(current_pos);
               }
            }

            WriteProfileString(_T("Plugins"),state.GetCLSIDString(),_T("Disabled"));
         }
         else
         {
            // was not initially enabled, but it is now enabled
            auto pluginApp = WBFL::EAF::ComponentManager::GetInstance().CreateComponent<WBFL::EAF::IPluginApp>(state.GetCLSID());
            if ( pluginApp )
            {
               pPluginMgr->AddPlugin( state.GetCLSID(), pluginApp );
               pluginApp->IntegrateWithUI(TRUE); // must come after AddPlugin

               std::vector<CEAFDocTemplate*> vDocTemplates = pluginApp->CreateDocTemplates();
               for ( const auto& pDocTemplate : vDocTemplates)
               {
                  if ( pDocTemplate )
                  {
                     pDocTemplate->SetPluginApp(pluginApp);
                     m_pDocManager->AddDocTemplate( pDocTemplate );
                  }
               }

               WriteProfileString(_T("Plugins"),state.GetCLSIDString(),_T("Enabled"));
            }
            else
            {
               AfxMessageBox(_T("Error creating plugin"));
            }
         }
      }
   }
}

BOOL CEAFPluginApp::CreateApplicationPlugins()
{
   // Register the application's document templates.  Document templates
	//  serve as the connection between documents, frame windows and views.
   GetPluginAppManager()->SetCATID(GetPluginAppCategoryID());
   if ( !GetPluginAppManager()->LoadPlugins() )
   {
      return FALSE;
   }

   return TRUE;
}

BOOL CEAFPluginApp::CreatePlugins()
{
   GetPluginManager()->SetCATID(GetPluginCategoryID());
   if ( !GetPluginManager()->LoadPlugins() )
   {
      return FALSE;
   }

   return TRUE;
}

BOOL CEAFPluginApp::RegisterDocTemplates()
{
   if ( !CreatePlugins() )
   {
      return FALSE;
   }

   if ( !GetPluginManager()->InitPlugins() )
   {
      return FALSE;
   }

   return CEAFApp::RegisterDocTemplates();
}

BOOL CEAFPluginApp::AppPluginUIIntegration(BOOL bIntegrate)
{
   CEAFApp::AppPluginUIIntegration(bIntegrate);
   GetPluginManager()->IntegrateWithUI(bIntegrate);
   return TRUE;
}

void CEAFPluginApp::LoadDocumentationMap()
{
   CEAFApp::LoadDocumentationMap();

   GetPluginManager()->LoadDocumentationMaps();
}

std::pair<WBFL::EAF::HelpResult,CString> CEAFPluginApp::GetDocumentLocation(LPCTSTR lpszDocSetName,UINT nHID)
{
   auto result = CEAFApp::GetDocumentLocation(lpszDocSetName,nHID);
   if ( result.first == WBFL::EAF::HelpResult::DocSetNotFound )
   {
      result = GetPluginManager()->GetDocumentLocation(lpszDocSetName,nHID);
   }
   return result;
}

void save_doc(CDocument* pDoc,void* pStuff)
{
   if ( !pDoc->IsModified() ) return;

   auto* pEAFDoc = dynamic_cast<CEAFDocument*>(pDoc);
   if ( !pEAFDoc )
   {
      pDoc->DoFileSave(); // not one of EAF's documents: it has no recovery file
      return;
   }

   CString msg;
   const auto recoveryFile = pEAFDoc->SaveRecoveryFile();
   if ( recoveryFile.empty() )
   {
      VERIFY(msg.LoadString(IDS_E_RECOVERYFILE));
      AfxMessageBox(msg, MB_OK | MB_ICONEXCLAMATION);
   }
   else
   {
      AfxGetApp()->AddToRecentFileList(recoveryFile.c_str());
      AfxFormatString1(msg, IDS_RECOVERYFILE_SAVED, recoveryFile.c_str());
      AfxMessageBox(msg, MB_OK | MB_ICONINFORMATION);
   }
}

void find_modified_doc(CDocument* pDoc,void* pStuff)
{
   if ( pDoc->IsModified() ) *static_cast<bool*>(pStuff) = true;
}

void discard_results(CDocument* pDoc,void* pStuff)
{
   auto* pEAFDoc = dynamic_cast<CEAFDocument*>(pDoc);
   if ( !pEAFDoc || !pEAFDoc->DiscardResults() ) *static_cast<bool*>(pStuff) = false;
}

void log_error(CDocument* pDoc,void* pStuff)
{
   CXShutDown* pXShutDown = (CXShutDown*)pStuff;
   if ( pDoc->IsKindOf(RUNTIME_CLASS(CEAFBrokerDocument)) )
   {
      CEAFBrokerDocument* pBrokerDoc = (CEAFBrokerDocument*)pDoc;

      //CComPtr<IBroker> pBroker;
      //pBrokerDoc->GetBroker(&pBroker);

      auto pBroker = pBrokerDoc->GetBroker();
      GET_IFACE2(pBroker,IEAFProjectLog,pLog);

      std::_tstring error_message;
      pXShutDown->GetErrorMessage( &error_message );

      CString msg;
      msg.Format(_T("%s\nFile : %s\nLine : %d\n"), error_message.c_str(), pXShutDown->GetFile().c_str(), pXShutDown->GetLine() );

      pLog->LogMessage( WBFL::System::LogSeverity::Critical, msg );
   }
}



WBFL::Units::IndirectMeasure init_si_units()
{
   WBFL::Units::IndirectMeasure im;
   im.Name = _T("SI");
   
   im.StationFormat = WBFL::Units::StationFormats::SI;

   im.Scalar.Width = 8;
   im.Scalar.Precision = 3;
   im.Scalar.Format = WBFL::System::NumericFormatTool::Format::Fixed;

   im.Percentage.Width = 7;
   im.Percentage.Precision = 2;
   im.Percentage.Format = WBFL::System::NumericFormatTool::Format::Fixed;

   im.ComponentDim.Update(    WBFL::Units::Measure::Millimeter,                0.01,  8, 1, WBFL::System::NumericFormatTool::Format::Fixed );
   im.XSectionDim.Update(     WBFL::Units::Measure::Meter,                     0.001, 7, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SpanLength.Update(      WBFL::Units::Measure::Meter,                     0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.AlignmentLength.Update( WBFL::Units::Measure::Meter,                     0.001,16, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Deflection.Update(    WBFL::Units::Measure::Millimeter,                  0.01,  8, 1, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Area.Update(            WBFL::Units::Measure::Millimeter2,               0.01,  9, 4, WBFL::System::NumericFormatTool::Format::Automatic);
   im.MomentOfInertia.Update( WBFL::Units::Measure::Millimeter4,               0.01,  9, 4, WBFL::System::NumericFormatTool::Format::Automatic);
   im.SectModulus.Update(     WBFL::Units::Measure::Millimeter3,               0.01,  9, 4, WBFL::System::NumericFormatTool::Format::Automatic);
   im.AvOverS.Update(         WBFL::Units::Measure::Millimeter2PerMeter,       0.01, 12, 4, WBFL::System::NumericFormatTool::Format::Automatic);
   im.Stress.Update(          WBFL::Units::Measure::MPa,                       0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ModE.Update(            WBFL::Units::Measure::MPa,                       0.001,13, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.GeneralForce.Update(    WBFL::Units::Measure::Kilonewton,                0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Tonnage.Update(         WBFL::Units::Measure::Kilonewton,                0.001, 9, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Shear.Update(           WBFL::Units::Measure::Kilonewton,                0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Moment.Update(          WBFL::Units::Measure::KilonewtonMeter,           0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SmallMoment.Update(     WBFL::Units::Measure::NewtonMillimeter,          0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Angle.Update(           WBFL::Units::Measure::Degree,                    0.001, 7, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.RadAngle.Update(        WBFL::Units::Measure::Radian,                   1.0e-5, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Density.Update(         WBFL::Units::Measure::KgPerMeter3,               0.001, 8, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.MassPerLength.Update(   WBFL::Units::Measure::KgPerMeter,                0.001, 5, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ForcePerLength.Update(  WBFL::Units::Measure::KilonewtonPerMeter,        0.001, 8, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.MomentPerAngle.Update(  WBFL::Units::Measure::KiloNewtonMeterPerRadian,  0.001, 8, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Time.Update(            WBFL::Units::Measure::Hour,                      0.001, 5, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Time2.Update(           WBFL::Units::Measure::Day,                       0.001, 9, 0, WBFL::System::NumericFormatTool::Format::Automatic);
   im.Time3.Update(           WBFL::Units::Measure::Day,                       0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ForceLength2.Update(    WBFL::Units::Measure::KilonewtonMeter2,          0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SqrtPressure.Update(    WBFL::Units::Measure::SqrtMPa,                   0.001, 9, 4, WBFL::System::NumericFormatTool::Format::Fixed );
   im.PerLength.Update(       WBFL::Units::Measure::PerMeter,                 1.0e-9,14, 8, WBFL::System::NumericFormatTool::Format::Fixed);
   im.Curvature.Update(       WBFL::Units::Measure::PerMillimeter,            1.0e-9,14, 8, WBFL::System::NumericFormatTool::Format::Fixed);
   im.SmallStress.Update(     WBFL::Units::Measure::Pa,                        0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.WindPressure.Update(    WBFL::Units::Measure::Pa,                        0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Temperature.Update(        WBFL::Units::Measure::Celsius,                       0.01, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed);
   im.Velocity.Update(        WBFL::Units::Measure::KilometerPerHour,          0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed);

   return im;
}

WBFL::Units::IndirectMeasure init_english_units()
{
   WBFL::Units::IndirectMeasure im;

   im.Name = _T("English");

   im.StationFormat = WBFL::Units::StationFormats::US;

   im.Scalar.Width = 8;
   im.Scalar.Precision = 3;
   im.Scalar.Format = WBFL::System::NumericFormatTool::Format::Fixed;

   im.Percentage.Width = 7;
   im.Percentage.Precision = 2;
   im.Percentage.Format = WBFL::System::NumericFormatTool::Format::Fixed;

   im.ComponentDim.Update(    WBFL::Units::Measure::Inch,            0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.XSectionDim.Update(     WBFL::Units::Measure::Feet,            0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SpanLength.Update(      WBFL::Units::Measure::Feet,            0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.AlignmentLength.Update( WBFL::Units::Measure::Feet,            0.001,16, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Deflection.Update(      WBFL::Units::Measure::Inch,            0.001, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Area.Update(            WBFL::Units::Measure::Inch2,           0.001,10, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.MomentOfInertia.Update( WBFL::Units::Measure::Inch4,           0.001,12, 1, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SectModulus.Update(     WBFL::Units::Measure::Inch3,           0.001,12, 1, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Stress.Update(          WBFL::Units::Measure::KSI,            1.0e-5, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.AvOverS.Update(         WBFL::Units::Measure::Inch2PerFoot,   1.0e-7, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ModE.Update(            WBFL::Units::Measure::KSI,            1.0e-5,10, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.GeneralForce.Update(    WBFL::Units::Measure::Kip,            1.0e-5, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Tonnage.Update(         WBFL::Units::Measure::Ton,             0.001, 9, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Shear.Update(           WBFL::Units::Measure::Kip,            1.0e-5, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Moment.Update(          WBFL::Units::Measure::KipFeet,        1.0e-5, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SmallMoment.Update(     WBFL::Units::Measure::KipInch,        1.0e-5, 9, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Angle.Update(           WBFL::Units::Measure::Degree,          0.001, 7, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.RadAngle.Update(        WBFL::Units::Measure::Radian,         1.0e-5, 9, 5, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Density.Update(         WBFL::Units::Measure::KipPerFeet3,     0.001, 6, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.MassPerLength.Update(   WBFL::Units::Measure::LbfPerFeet,      0.001, 5, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ForcePerLength.Update(  WBFL::Units::Measure::KipPerFoot,     1.0e-5, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.MomentPerAngle.Update(  WBFL::Units::Measure::KipInchPerRadian,0.001,10, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Time.Update(            WBFL::Units::Measure::Hour,            0.001, 5, 0, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Time2.Update(           WBFL::Units::Measure::Day,             0.001, 9, 0, WBFL::System::NumericFormatTool::Format::Automatic);
   im.Time3.Update(           WBFL::Units::Measure::Day,             0.001, 9, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.ForceLength2.Update(    WBFL::Units::Measure::KipInch2,        0.001, 9, 2, WBFL::System::NumericFormatTool::Format::Fixed );
   im.SqrtPressure.Update(    WBFL::Units::Measure::SqrtKSI,         0.001, 9, 4, WBFL::System::NumericFormatTool::Format::Fixed );
   im.PerLength.Update(       WBFL::Units::Measure::PerFeet,        1.0e-5, 9, 4, WBFL::System::NumericFormatTool::Format::Fixed);
   im.Curvature.Update(       WBFL::Units::Measure::PerInch,        1.0e-9,14, 8, WBFL::System::NumericFormatTool::Format::Fixed);
   im.SmallStress.Update(     WBFL::Units::Measure::KSF,            1.0e-5, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.WindPressure.Update(    WBFL::Units::Measure::PSF,            1.0e-5, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed );
   im.Temperature.Update(        WBFL::Units::Measure::Fahrenheit,         0.01, 8, 3, WBFL::System::NumericFormatTool::Format::Fixed);
   im.Velocity.Update(        WBFL::Units::Measure::MilePerHour,    1.0e-5, 8, 2, WBFL::System::NumericFormatTool::Format::Fixed );

   return im;
}
