///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysLib.h>
#include <System\ComCatMgr.h>

using namespace WBFL::System;

HRESULT ComCatMgr::CreateCategory(LPCTSTR lpszDesc,const CATID& catid)
{ // coverage: COM registration, to be removed with the COM classes
   // Create the standard COM Category Manager
   ICatRegister* pICatReg = nullptr; // coverage: COM registration, to be removed with the COM classes
   HRESULT hr = ::CoCreateInstance( CLSID_StdComponentCategoriesMgr, // coverage: COM registration, to be removed with the COM classes
                                    nullptr,
                                    CLSCTX_ALL,
                                    IID_ICatRegister,
                                    (void**)&pICatReg );
   if ( FAILED(hr) ) // coverage: COM registration, to be removed with the COM classes
      return hr; // coverage: COM registration, to be removed with the COM classes

   // Fill in CATEGORYINFO struct
   CATEGORYINFO CatInfo;
   CatInfo.catid = catid; // coverage: COM registration, to be removed with the COM classes
   CatInfo.lcid = LOCALE_SYSTEM_DEFAULT; // coverage: COM registration, to be removed with the COM classes
   _tcscpy_s(CatInfo.szDescription,lpszDesc); // coverage: COM registration, to be removed with the COM classes

   // Array of categories
   const int nID = 1; // coverage: COM registration, to be removed with the COM classes
   CATID ID[nID];
   ID[0] = catid; // coverage: COM registration, to be removed with the COM classes

   // Register the category
   hr = pICatReg->RegisterCategories(1,&CatInfo); // coverage: COM registration, to be removed with the COM classes
   pICatReg->Release(); // coverage: COM registration, to be removed with the COM classes
   
   return hr; // coverage: COM registration, to be removed with the COM classes
}

HRESULT ComCatMgr::RemoveCategory(const CATID& catid,bool bLeaveIfUsed)
{ // coverage: COM registration, to be removed with the COM classes
   // Create the standard COM Category Manager
   ICatRegister* pICatReg = nullptr; // coverage: COM registration, to be removed with the COM classes
   HRESULT hr = ::CoCreateInstance( CLSID_StdComponentCategoriesMgr, // coverage: COM registration, to be removed with the COM classes
                                    nullptr,
                                    CLSCTX_ALL,
                                    IID_ICatRegister,
                                    (void**)&pICatReg );
   if ( FAILED(hr) ) // coverage: COM registration, to be removed with the COM classes
      return hr; // coverage: COM registration, to be removed with the COM classes

   const int nID = 1; // coverage: COM registration, to be removed with the COM classes
   CATID ID[nID];
   ID[0] = catid; // coverage: COM registration, to be removed with the COM classes

   ICatInformation* pICatInfo = nullptr; // coverage: COM registration, to be removed with the COM classes
   hr = pICatReg->QueryInterface( IID_ICatInformation, (void**)&pICatInfo ); // coverage: COM registration, to be removed with the COM classes

   IEnumCLSID* pIEnumCLSID = nullptr; // coverage: COM registration, to be removed with the COM classes
   hr = pICatInfo->EnumClassesOfCategories( nID, ID, 0, nullptr, &pIEnumCLSID ); // coverage: COM registration, to be removed with the COM classes

   CLSID clsid;
   hr = pIEnumCLSID->Next(1,&clsid,nullptr); // coverage: COM registration, to be removed with the COM classes
   if ( hr != S_FALSE && bLeaveIfUsed ) // coverage: COM registration, to be removed with the COM classes
   {
      // Do nothing
   } // coverage: COM registration, to be removed with the COM classes
   else
   {
      pICatReg->UnRegisterCategories(nID,ID); // coverage: COM registration, to be removed with the COM classes
   }

   pIEnumCLSID->Release(); // coverage: COM registration, to be removed with the COM classes
   pICatInfo->Release(); // coverage: COM registration, to be removed with the COM classes
   pICatReg->Release(); // coverage: COM registration, to be removed with the COM classes
   
   return S_OK; // coverage: COM registration, to be removed with the COM classes
}

HRESULT ComCatMgr::RegWithCategory(const CLSID& clsid,const CATID& catid,bool bReg)
{ // coverage: COM registration, to be removed with the COM classes
   HRESULT hr = S_OK; // coverage: COM registration, to be removed with the COM classes
   ICatRegister* pICatReg = nullptr; // coverage: COM registration, to be removed with the COM classes
   hr = ::CoCreateInstance( CLSID_StdComponentCategoriesMgr, // coverage: COM registration, to be removed with the COM classes
                            nullptr,
                            CLSCTX_ALL,
                            IID_ICatRegister,
                            (void**)&pICatReg );

   if ( FAILED(hr) ) // coverage: COM registration, to be removed with the COM classes
      return hr; // coverage: COM registration, to be removed with the COM classes


   const int nID = 1; // coverage: COM registration, to be removed with the COM classes
   CATID ID[nID];
   ID[0] = catid; // coverage: COM registration, to be removed with the COM classes

   if ( bReg ) // coverage: COM registration, to be removed with the COM classes
   {
      hr = pICatReg->RegisterClassImplCategories( clsid, 1, ID ); // coverage: COM registration, to be removed with the COM classes
      if ( FAILED(hr) ) // coverage: COM registration, to be removed with the COM classes
         return hr; // coverage: COM registration, to be removed with the COM classes
   }
   else
   {
      hr = pICatReg->UnRegisterClassImplCategories( clsid, 1, ID ); // coverage: COM registration, to be removed with the COM classes
      if ( FAILED(hr) ) // coverage: COM registration, to be removed with the COM classes
         return hr; // coverage: COM registration, to be removed with the COM classes
   }

   pICatReg->Release(); // coverage: COM registration, to be removed with the COM classes

   return S_OK; // coverage: COM registration, to be removed with the COM classes
}
