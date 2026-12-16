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

#include "StdAfx.h"
#include <EAF\EAFDocTemplate.h>
#include <EAF\EAFBrokerDocument.h>
#include <EAF\EAFMainFrame.h>

#include <afximpl.h>


IMPLEMENT_DYNAMIC(CEAFDocTemplate,CMultiDocTemplate)


CEAFDocTemplate::CEAFDocTemplate(UINT nIDResource,
   std::shared_ptr<WBFL::EAF::ICommandCallback> pCallback,
   CRuntimeClass* pDocClass,
   CRuntimeClass* pFrameClass,
   CRuntimeClass* pViewClass,
   HMENU hSharedMenu,
   int maxViewCount) :
   CMultiDocTemplate(nIDResource, pDocClass, pFrameClass, pViewClass)
{
   m_pCommandCallback = pCallback;

   m_pCreateData = nullptr;

   m_bSharedMenu = FALSE;
   if (hSharedMenu != nullptr)
   {
	  m_bSharedMenu = TRUE;
	  m_hMenuShared = hSharedMenu;
   }
   m_MaxViewCount = maxViewCount;

   m_pTemplateItem = nullptr;

   CString strFileNewName;
   GetDocString(strFileNewName, CDocTemplate::fileNewName);
   m_TemplateGroup.SetGroupName(strFileNewName);

   m_AccelTable = std::make_shared<WBFL::EAF::AcceleratorTable>();
}

CEAFDocTemplate::~CEAFDocTemplate()
{
   if ( m_bSharedMenu )
   {
      // This prevents the base class virtual destructor from
      // destroying the menu resource (i.e. it checks to make
      // sure the handle isn't nullptr)
      //
      // See MSKB Article ID: Q118435, "Sharing Menus Between MDI Child Windows"

      m_hMenuShared = nullptr;
   }
}

void CEAFDocTemplate::LoadTemplate()
{
   CMultiDocTemplate::LoadTemplate();

   m_AccelTable->Init(EAFGetApp()->GetPluginCommandManager());
   m_AccelTable->AddAccelTable(m_hAccelTable, GetCommandCallback());

   m_hAccelTable = nullptr;
}

void CEAFDocTemplate::CreateDefaultItem(HICON hIcon)
{
   CString strExtName;
   GetDocString(strExtName,CDocTemplate::filterExt);

   CString strFileName;
   GetDocString(strFileName,CDocTemplate::fileNewName);

   CString strItemName;
   if ( strExtName != _T("") )
      strItemName.Format(_T("%s (%s)"),strFileName,strExtName);
   else
      strItemName = strFileName;
 
   m_TemplateGroup.AddItem( new CEAFTemplateItem(this,strItemName,nullptr,hIcon) );
}

static void DiscardNewDocument(CDocument* pDocument, CFrameWnd* pFrame); // below

CDocument* CEAFDocTemplate::OpenDocumentFile(LPCTSTR lpszPathName, BOOL bAddToMRU, BOOL bMakeVisible)
{
   // We don't want to call the base class version
   //CDocument* pDocument = CMultiDocTemplate::OpenDocumentFile(lpszPathName, bAddToMRU, bMakeVisible);

   CDocument* pDocument = nullptr;
   CEAFDocument* pEAFDoc = nullptr;
   CFrameWnd* pFrame = nullptr;

   try
   {
	   pDocument = CreateNewDocument();
	   if (pDocument == nullptr)
	   {
		   TRACE(traceAppMsg, 0, _T("CEAFDocTemplate::CreateNewDocument returned nullptr.\n"));
		   AfxMessageBox(AFX_IDP_FAILED_TO_CREATE_DOC);
		   return nullptr;
	   }
	   ASSERT_VALID(pDocument);
      ASSERT_KINDOF(CEAFDocument,pDocument);
      pEAFDoc = (CEAFDocument*)pDocument;

	   BOOL bAutoDelete = pDocument->m_bAutoDelete; // capture current state
	   pDocument->m_bAutoDelete = FALSE;   // don't destroy if something goes wrong during CreateNewFrame
	   pFrame = CreateNewFrame(pDocument, nullptr);
	   pDocument->m_bAutoDelete = bAutoDelete; // reset state

	   if (pFrame == nullptr)
	   {
		   AfxMessageBox(AFX_IDP_FAILED_TO_CREATE_DOC);
		   delete pDocument;       // explicit delete on error
		   return nullptr;
	   }
	   ASSERT_VALID(pFrame);

      pEAFDoc->OnCreateInitialize();

      if ( !DoOpenDocumentFile(lpszPathName,bMakeVisible,pEAFDoc,pFrame) )
      {
         // the user has been told what failed
         DiscardNewDocument(pDocument, pFrame);
         return nullptr;
      }
   }
   catch(WBFL::System::XStructuredLoad& e)
   {
      std::_tstring msg = e.GetErrorMessage();

      CString strMsg;
      strMsg.Format(_T("An error occurred while opening %s\n\n%s"),lpszPathName,msg.c_str());
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, (LPCTSTR)strMsg);

      DiscardNewDocument(pDocument, pFrame);
      return nullptr;
   }
   catch (...) // conformance: cleanup only; the exception goes on to the boundary
   {
      DiscardNewDocument(pDocument, pFrame);
      throw;
   }

	InitialUpdateFrame(pFrame, pDocument, bMakeVisible);

   CEAFMainFrame* pMainFrame = EAFGetMainFrame();
   pMainFrame->HideMainFrameToolBar();
   pMainFrame->HideStartPage();

   pEAFDoc->OnCreateFinalize();

   return pDocument;
}

// Discards a document that failed to open, with its frame, exactly once. Destroying the frame deletes the
// document (and the frame itself), so neither may be used afterwards.
static void DiscardNewDocument(CDocument* pDocument, CFrameWnd* pFrame)
{
   if (pFrame)
   {
      if (pDocument)
      {
         pDocument->m_bAutoDelete = TRUE; // pDocument is deleted when the frame window is destroyed
      }
      pFrame->DestroyWindow();
   }
   else
   {
      delete pDocument; // no frame yet: nothing else owns it
   }
}

// Returns FALSE if the document couldn't be created or opened (the user has been told why). It doesn't destroy
// the frame: OpenDocumentFile, the caller, discards the document and its frame.
BOOL CEAFDocTemplate::DoOpenDocumentFile(LPCTSTR lpszPathName,BOOL bMakeVisible,CEAFDocument* pDocument,CFrameWnd* pFrame)
{
   SetDefaultTitle(pDocument);
	if (lpszPathName == nullptr)
	{
		// create a new document - with default document name

		// avoid creating temporary compound file when starting up invisible
		if (!bMakeVisible)
			pDocument->m_bEmbedded = TRUE;

      CString strTemplateFile;
      if (m_pTemplateItem)
      {
         strTemplateFile = m_pTemplateItem->GetTemplateFilePath();
      }

      if ( strTemplateFile.IsEmpty() )
      {
		   if (!pDocument->OnNewDocument())
		   {
			   // user has be alerted to what failed in OnNewDocument
			   TRACE(traceAppMsg, 0, _T("CEAFDocument::OnNewDocument returned FALSE.\n"));
			   return FALSE;
		   }
      }
      else
      {
		   if (!pDocument->OnNewDocumentFromTemplate(strTemplateFile))
		   {
			   // user has be alerted to what failed in OnNewDocumentFromTemplate
			   TRACE(traceAppMsg, 0, _T("CEAFDocument::OnNewDocumentFromTemplate returned FALSE.\n"));
			   return FALSE;
		   }
      }

		// it worked, now bump untitled count
		m_nUntitledCount++;
	}
	else
	{
		// open an existing document
		CWaitCursor wait;
		if (!pDocument->OnOpenDocument(lpszPathName))
		{
			// user has be alerted to what failed in OnOpenDocument
			TRACE(traceAppMsg, 0, _T("CEAFDocument::OnOpenDocument returned FALSE.\n"));
			return FALSE;
		}
	}

   return TRUE;
}

CString CEAFDocTemplate::GetTemplateGroupItemDescription(const CEAFTemplateItem* pItem) const
{
   CString strDesc;
   strDesc.Format(_T("Create a new %s"),pItem->GetName());
   return strDesc;
}

void CEAFDocTemplate::SetTemplateItem(const CEAFTemplateItem* pItem)
{
   m_pTemplateItem = pItem;
}

const CEAFTemplateItem* CEAFDocTemplate::GetTemplateItem() const
{
   return m_pTemplateItem;
}

const CEAFTemplateGroup* CEAFDocTemplate::GetTemplateGroup() const
{
   return &m_TemplateGroup;
}

UINT CEAFDocTemplate::GetResourceID() const
{
   return m_nIDResource;
}

std::shared_ptr<WBFL::EAF::ICommandCallback> CEAFDocTemplate::GetCommandCallback()
{
   return m_pCommandCallback;
}

void CEAFDocTemplate::SetPluginApp(std::weak_ptr<WBFL::EAF::IPluginApp> plugin)
{
   m_pPlugin = plugin;
}

std::shared_ptr<WBFL::EAF::IPluginApp> CEAFDocTemplate::GetPluginApp()
{
   return m_pPlugin.lock();
}

CDocTemplate::Confidence CEAFDocTemplate::MatchDocType(LPCTSTR lpszPathName,CDocument*& rpDocMatch)
{
   // There seems to be a bug in the base-class version so we are going to do this ourselves.

	ASSERT(lpszPathName != nullptr);
	rpDocMatch = nullptr;

	// go through all documents
	POSITION pos = GetFirstDocPosition();
	while (pos != nullptr)
	{
		CDocument* pDoc = GetNextDoc(pos);
		if (AfxComparePath(pDoc->GetPathName(), lpszPathName))
		{
			// already open
			rpDocMatch = pDoc;
			return yesAlreadyOpen;
		}
	}

	// see if it matches our default suffix
	CString strFilterExt;
	if (GetDocString(strFilterExt, CDocTemplate::filterExt) &&
	  !strFilterExt.IsEmpty())
	{
		// see if extension matches
      // This is where the bug is in the base-class version... there can be more than
      // one valid extension in the strFilterExt string, separated with ;.
		ASSERT(strFilterExt[0] == '.');
		LPCTSTR lpszDot = ::PathFindExtension(lpszPathName);
		if (lpszDot != nullptr)
        {
           int iStart = 0;
           do
           {
               CString strExtension = strFilterExt.Tokenize(_T(";"),iStart);

               if ( iStart != -1 )
               {
                  if(::AfxComparePath(lpszDot, static_cast<const TCHAR *>(strExtension)))
                  {
			          return yesAttemptNative; // extension matches, looks like ours
                  }
               }
           }
           while (iStart != -1);

        }
	}

	// otherwise we will guess it may work
	return yesAttemptForeign;
}

std::shared_ptr<WBFL::EAF::AcceleratorTable> CEAFDocTemplate::GetAcceleratorTable()
{
   return m_AccelTable;
}

int CEAFDocTemplate::GetMaxViewCount() const
{
   return m_MaxViewCount;
}

CRuntimeClass* CEAFDocTemplate::GetViewClass()
{
   return m_pViewClass;
}

void CEAFDocTemplate::SetViewCreationData(LPVOID pCreateData)
{
   m_pCreateData = pCreateData;
}

LPVOID CEAFDocTemplate::GetViewCreationData()
{
   return m_pCreateData;
}
