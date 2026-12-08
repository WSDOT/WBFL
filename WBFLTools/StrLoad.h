///////////////////////////////////////////////////////////////////////
// CORE - Core elements of the Agent-Broker Architecture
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

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000
// StrLoad.h : header file
//

#include <System\StructuredLoadXML.h>
#include <System\FileStream.h>
#include <iostream>
#include <fstream>

/////////////////////////////////////////////////////////////////////////////
// CStrLoad command target
class ATL_NO_VTABLE CStrLoad : 
	public CComObjectRootEx<CComSingleThreadModel>,
	public CComCoClass<CStrLoad, &CLSID_StructuredLoad>,
   public IStructuredLoad
{
public:
	CStrLoad()
	{
      m_pStrLoad = &m_StrLoad;
      m_bOpen = FALSE;
      m_bWrapped = false;
	}

   virtual ~CStrLoad()
   {
   }

DECLARE_REGISTRY_RESOURCEID(IDR_STRLOAD)

DECLARE_PROTECT_FINAL_CONSTRUCT()

BEGIN_COM_MAP(CStrLoad)
	COM_INTERFACE_ENTRY(IStructuredLoad)
END_COM_MAP()


   /// Wrap mode (the WBFLTools persistence shim, WBFL::Tools::WrapAsCom): this object reads through
   /// pStrLoad, an already-open native reader that it doesn't own, open or close.
   void Wrap(WBFL::System::IStructuredLoad* pStrLoad);

// IStructuredLoad
public:
	STDMETHOD(Open)(/*[in]*/ LPCTSTR name) override;
	STDMETHOD(BeginUnit)(/*[in]*/ LPCTSTR name) override;
	STDMETHOD(EndUnit)() override;
	STDMETHOD(get_Version)(/*[out, retval]*/ Float64 *pVal) override;
	STDMETHOD(get_ParentVersion)(/*[out, retval]*/ Float64 *pVal) override;
	STDMETHOD(get_TopVersion)(/*[out, retval]*/ Float64 *pVal) override;
	STDMETHOD(get_Property)(/*[in]*/ LPCTSTR name, /*[out, retval]*/ VARIANT *pVal) override;
   STDMETHOD(get_ParentUnit)(BSTR* pParentUnit) override;
   STDMETHOD(EndOfStorage)() override;
	STDMETHOD(Close)() override;
   STDMETHOD(LoadRawUnit)(/*[out]*/ BSTR* pbstrUnit) override;

private:
   WBFL::System::StructuredLoadXml m_StrLoad;
   WBFL::System::FileStream m_File;
   BOOL m_bOpen;
   WBFL::System::IStructuredLoad* m_pStrLoad; // m_StrLoad, or the wrapped reader
   bool m_bWrapped;

   HRESULT HandleException( WBFL::System::XStructuredLoad& e );
   HRESULT HandleException2(WBFL::System::XStructuredLoad& e );

   //HRESULT Open(/*[in]*/ LPCTSTR bstrFile);
   //HRESULT BeginUnit(/*[in]*/ LPCTSTR bstrUnit);
   //HRESULT get_EndUnit(/*[out,retval]*/VARIANT_BOOL* bEnd);
   //HRESULT get_Version(/*[out, retval]*/ Float64 *pVal);
   //HRESULT get_ParentVersion(/*[out, retval]*/ Float64 *pVal);
   //HRESULT get_TopVersion(/*[out, retval]*/ Float64 *pVal);
   //HRESULT get_Property(/*[in]*/ LPCTSTR bstrPropName, /*[out, retval]*/ VARIANT *pVal);
   //HRESULT get_EndOfStorage(/*[out,retval]*/VARIANT_BOOL* bEnd);
   //HRESULT Close();
};

OBJECT_ENTRY_AUTO(CLSID_StructuredLoad,CStrLoad)

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Developer Studio will insert additional declarations immediately before the previous line.

