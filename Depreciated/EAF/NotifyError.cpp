///////////////////////////////////////////////////////////////////////
// PGSuper - Prestressed Girder SUPERstructure Design and Analysis
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// Not built. From EAFApp.cpp and EAFDocument.cpp until 2026-12-29.
// The application called notify_error for every document after any request that failed, and every report and graph window then showed the
// error, also when nothing had changed. Now a window shows only its own errors (EAFViewGuard.h).

void notify_error(CDocument* pDoc,void* pStuff)
{
   if ( pDoc->IsKindOf(RUNTIME_CLASS(CEAFDocument)) )
   {
      CEAFDocument* pEAFDoc = (CEAFDocument*)pDoc;
      pEAFDoc->OnUpdateError(*((CString*)pStuff));
   }
}

void CEAFDocument::OnUpdateError(const CString& errorMsg)
{
   CString my_string = errorMsg;
   OnUpdateAllViews(0,EAF_HINT_UPDATEERROR,(CObject*)&my_string);
}
