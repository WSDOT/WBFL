///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipluating the Generic Bridge Modeling
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

/// Creates many COM objects of one class quickly. CoCreateInstance looks up the class every time, which takes far longer than
/// creating a small object, such as a point. This looks up the class once and keeps its class factory.
/// Use it as a member of the COM object that creates the instances, so the class factory is released with it.
class CObjectFactory
{
public:
   explicit CObjectFactory(REFCLSID clsid) : m_CLSID(clsid) {}
   CObjectFactory(const CObjectFactory&) = delete;
   CObjectFactory& operator=(const CObjectFactory&) = delete;

   template <class T>
   HRESULT CreateInstance(T** ppObject)
   {
      if (m_ClassFactory == nullptr)
      {
         HRESULT hr = ::CoGetClassObject(m_CLSID, CLSCTX_ALL, nullptr, IID_PPV_ARGS(&m_ClassFactory));
         if (FAILED(hr))
            return hr;
      }
      return m_ClassFactory->CreateInstance(nullptr, IID_PPV_ARGS(ppObject));
   }

private:
   const CLSID m_CLSID;
   CComPtr<IClassFactory> m_ClassFactory;
};
