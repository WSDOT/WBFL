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
#include <EAF\EAFMainFrame.h>
#include <EAF\EAFPluginState.h>
#include <EAF\EAFTypes.h>
#include <EAF\Broker.h>
#include <vector>
#include <map>

class CEAFApp;
namespace WBFL
{
   namespace EAF
   {
      class StatusItem;
   };
};

// Returns the main application object
EAFFUNC CEAFApp* EAFGetApp();

// Returns the broker of the open project, or nullptr if there isn't one (WBFL::EAF::Broker::GetCurrent). It doesn't need windows.
// This is for code that has no other way to get to the broker, such as a dialog. Agents have a pointer to their broker, and give it
// to the objects they use: when several projects are open in one program, this function can't tell which one is meant.
EAFFUNC std::shared_ptr<WBFL::EAF::Broker> EAFGetBroker();

// Displays a dialog for enabling/disabling plugin components. catid is the component
// category ID of the type of plugin to be managed.
EAFFUNC std::vector<CEAFPluginState> EAFManageApplicationPlugins(LPCTSTR lpszTitle,LPCTSTR lpszText,const CATID& catid,CWnd* pParent = nullptr, CWinApp* pApp=nullptr,UINT helpID=0,LPCTSTR lpszAppName=nullptr);

// Returns the main frame window
EAFFUNC CEAFMainFrame* EAFGetMainFrame();

// Returns the document object
EAFFUNC CEAFDocument* EAFGetDocument();

// Returns the currently active view
EAFFUNC CView* EAFGetActiveView();

// Displays the common status center item message dialog box
EAFFUNC WBFL::EAF::StatusItemDisplayReturn EAFShowStatusMessage(std::shared_ptr<WBFL::EAF::StatusItem> pStatusItem,WBFL::EAF::StatusSeverityType severity,BOOL bRemoveableOnError,BOOL bEnableEdit,LPCTSTR lpszDocSetName=nullptr,UINT helpID=0);

// Compares IIDs
EAFFUNC bool operator<(REFIID a,REFIID b);

// Displays the standard Hints dialog. Returns TRUE if the user never wants to see this hint again
EAFFUNC BOOL EAFShowUIHints(LPCTSTR lpszText,LPCTSTR lpszTitle = _T("Hints"));

// Retrieves a file from an HTTP server.
EAFFUNC WBFL::EAF::HttpGetResult EAFGetFileFromHTTPServer(const CString& strFileURL, const CString& strLocalTargetFile);

// Returns the name of the documentation map (.DM) file
EAFFUNC CString EAFGetDocumentationMapFile(LPCTSTR lpszDocSetName,LPCTSTR lpszDocumentationURL);

// Causes the specified documentation map file to be loaded and fills topicMap with the help topic ID mapping 
// returns TRUE if successful
EAFFUNC BOOL EAFLoadDocumentationMap(LPCTSTR lpszDocMapFile,std::map<UINT,CString>& topicMap);

// The same, but throws WBFL::EAF::XUnwind if the file can't be read. For implementations of LoadDocumentationMap in agents and plug-ins.
EAFFUNC void EAFReadDocumentationMap(LPCTSTR lpszDocMapFile,std::map<UINT,CString>& topicMap);

// Returns true if more than one instance of the current program is running. This is a bad condition for updating configurations
EAFFUNC bool EAFAreOtherProgramInstancesRunning();
