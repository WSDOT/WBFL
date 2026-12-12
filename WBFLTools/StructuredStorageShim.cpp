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

#include "StdAfx.h"
#include "resource.h"
#include <WBFLTools\StructuredStorageShim.h>
#include "StrLoad.h"
#include "StrSave.h"

CComPtr<::IStructuredLoad> WBFL::Tools::WrapAsCom(WBFL::System::IStructuredLoad* pStrLoad)
{
   CComObject<CStrLoad>* pObject;
   if (pStrLoad == nullptr || FAILED(CComObject<CStrLoad>::CreateInstance(&pObject)))
      throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::Reason::Unspecified, _T(__FILE__), __LINE__);

   CComPtr<::IStructuredLoad> result(pObject);
   pObject->Wrap(pStrLoad);
   return result;
}

CComPtr<::IStructuredSave> WBFL::Tools::WrapAsCom(WBFL::System::IStructuredSave* pStrSave)
{
   CComObject<CStrSave>* pObject;
   if (pStrSave == nullptr || FAILED(CComObject<CStrSave>::CreateInstance(&pObject)))
      throw WBFL::System::XStructuredSave(WBFL::System::XStructuredSave::Reason::Unspecified, _T(__FILE__), __LINE__);

   CComPtr<::IStructuredSave> result(pObject);
   pObject->Wrap(pStrSave);
   return result;
}
