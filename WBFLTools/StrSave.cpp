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

// StrSave.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include <WBFLTools.h>
#include "StrSave.h"
#include <atlbase.h>
#include <WBFLAtlExt.h>
#include <System\Logger.h>


/////////////////////////////////////////////////////////////////////////////
// CStrSave

CStrSave::CStrSave()
{
   m_bOpen = FALSE;
   m_pStrSave = &m_StrSave;
   m_bWrapped = false;
   m_bFailed = false;
}

void CStrSave::Wrap(WBFL::System::IStructuredSave* pStrSave)
{
   ATLASSERT(pStrSave != nullptr && !m_bOpen);
   m_pStrSave = pStrSave;
   m_bWrapped = true;
}

CStrSave::~CStrSave()
{
   // Close doesn't throw if the file can't be written. An exception from a destructor would end the program.
   if (m_bOpen && FAILED(CStrSave::Close()))
      WBFL_LOG(_T("WBFL.Tools"), Error, _T("A file that wasn't closed couldn't be written"));
}

/////////////////////////////////////////////////////////////////////////////
// IStructuredSave
STDMETHODIMP CStrSave::Open(LPCTSTR name)
{
   if (m_bWrapped)
      return E_UNEXPECTED; // a wrapped writer is already open

   if (m_bOpen || m_bFailed)
      return E_UNEXPECTED;

   CComBSTR bnam(name);
   
   if ( !m_File.open( bnam, false ) )
      return STRSAVE_E_CANTOPEN;

   try
   {
      m_StrSave.BeginSave( &m_File);
      m_bOpen = TRUE;
   }
   catch(WBFL::System::XStructuredSave& e )
   {
      m_bFailed = true;
      return HandleException( e );
   }

	return S_OK;
}

STDMETHODIMP CStrSave::BeginUnit( LPCTSTR name, Float64 ver)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   try
   {
      m_pStrSave->BeginUnit( name, ver );
   }
   catch(WBFL::System::XStructuredSave& e )
   {
      return HandleException( e );
   }

	return S_OK;
}

STDMETHODIMP CStrSave::put_Property( LPCTSTR name, VARIANT newVal)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   try
   {
      switch ( newVal.vt)
      {
      case VT_BSTR:
         {
         CString str( newVal.bstrVal );
         m_pStrSave->Property( name, str );
         break;
         }

      case VT_R8:
         m_pStrSave->Property( name, newVal.dblVal );
         break;

      case VT_I2:
         m_pStrSave->Property( name, newVal.iVal );
         break;

      case VT_UI2:
         m_pStrSave->Property( name, newVal.uiVal );
         break;

      case VT_I4:
         m_pStrSave->Property( name, newVal.lVal );
         break;

      case VT_UI4:
         if ( newVal.ulVal == INVALID_INDEX )
            m_pStrSave->Property( name, -1 );
         else
            m_pStrSave->Property( name, (Uint32)newVal.ulVal );
         break;

      case VT_I8:
         m_pStrSave->Property( name, newVal.llVal );
         break;

      case VT_UI8:
         if ( newVal.ullVal == INVALID_INDEX )
            m_pStrSave->Property(name,-1);
         else
            m_pStrSave->Property( name, (Uint64)newVal.ullVal );
         break;

      case VT_UINT:
         m_pStrSave->Property( name, (UINT)newVal.uintVal );
         break;

      case VT_BOOL:
         m_pStrSave->Property( name, (newVal.boolVal == VARIANT_TRUE ? true : false) );
         break;

      default:
         // all other kinds not supported
         _ASSERTE(false);
      }
   }
      catch(WBFL::System::XStructuredSave& e )
   {
      return HandleException( e );
   }

	return S_OK;
}

STDMETHODIMP CStrSave::get_TopVersion(Float64 *pVal)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   *pVal = m_pStrSave->GetTopVersion();

	return S_OK;
}

STDMETHODIMP CStrSave::get_Version(Float64 *pVal)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   *pVal = m_pStrSave->GetVersion();

	return S_OK;
}

STDMETHODIMP CStrSave::get_ParentVersion(Float64 *pVal)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   auto* pXml = dynamic_cast<WBFL::System::StructuredSaveXml*>(m_pStrSave);
   if (pXml == nullptr)
      return E_NOTIMPL; // the wrapped writer doesn't offer it

   *pVal = pXml->GetParentVersion();

	return S_OK;
}

STDMETHODIMP CStrSave::get_ParentUnit(BSTR* pParentUnit)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   USES_CONVERSION;
   auto* pXml = dynamic_cast<WBFL::System::StructuredSaveXml*>(m_pStrSave);
   if (pXml == nullptr)
      return E_NOTIMPL; // the wrapped writer doesn't offer it

   *pParentUnit = T2BSTR(pXml->GetParentUnit().c_str());
   return S_OK;
}

STDMETHODIMP CStrSave::EndUnit()
{
   if (!CanWrite())
      return E_UNEXPECTED;

   try 
   {
      m_pStrSave->EndUnit();
   }
   catch(WBFL::System::XStructuredSave& e )
   {
      return HandleException( e );
   }

   return S_OK;
}

STDMETHODIMP CStrSave::Close()
{
   if (m_bWrapped)
      return S_OK; // the owner of the wrapped writer closes it

   if (!m_bOpen)
      return E_UNEXPECTED;

   m_bOpen = FALSE; // even if the write fails: it isn't tried again when this object is destroyed
   try
   {
      m_StrSave.EndSave();
   }
   catch(WBFL::System::XStructuredSave& e )
   {
      m_bFailed = true;
      return HandleException( e );
   }

   return S_OK;
}

STDMETHODIMP CStrSave::SaveRawUnit(LPCTSTR unitXML)
{
   if (!CanWrite())
      return E_UNEXPECTED;

   m_pStrSave->PutUnit(unitXML);
   return S_OK;
}

/////////////////////////////////////////////////
////////////////////////////////////////////////

HRESULT CStrSave::HandleException(WBFL::System::XStructuredSave& e )
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
   HRESULT hr = E_FAIL;

   switch( e.GetReasonCode() )
   {
      case WBFL::System::XStructuredSave::Reason::BadWrite:
         hr = STRSAVE_E_BADWRITE;
         break;
   }

   return hr;
}

HRESULT CStrSave::HandleException2(WBFL::System::XStructuredSave& e)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

   switch( e.GetReasonCode() )
   {
      case WBFL::System::XStructuredSave::Reason::BadWrite:
         return Error(STRSAVE_E_BADWRITE-STRSAVE_E_FIRST,IID_IStructuredSave,IDS_E_BADWRITE);
         break;
   }

   return E_FAIL;
}

//HRESULT CStrSave::Open(/*[in]*/ LPCTSTR strFileName)
//{
//   _bstr_t bstrFileName(strFileName);
//   if ( !m_File.open( bstrFileName, false ) )
//      return STRSAVE_E_CANTOPEN;
//
//   m_bOpen = TRUE;
//
//   // :TODO: Error check stream
//   try
//   {
//      m_StrSave.BeginSave( &m_File);
//   }
//   catch( sysXStructuredSave& e )
//   {
//      return HandleException2( e );
//   }
//
//	return S_OK;
//}
//
//HRESULT CStrSave::BeginUnit(/*[in]*/ LPCTSTR strUnit,/*[in]*/ Float64 ver)
//{
//   try
//   {
//      m_StrSave.BeginUnit( strUnit, ver );
//   }
//   catch( sysXStructuredSave& e )
//   {
//      return HandleException2( e );
//   }
//
//	return S_OK;
//}
//
//HRESULT CStrSave::EndUnit()
//{
//   try 
//   {
//      m_StrSave.EndUnit();
//   }
//   catch( sysXStructuredSave& e )
//   {
//      return HandleException2( e );
//   }
//
//   return S_OK;
//}
//
//HRESULT CStrSave::get_Version(/*[out, retval]*/ Float64 *pVal)
//{
//   *pVal = m_StrSave.GetVersion();
//
//	return S_OK;
//}
//
//HRESULT CStrSave::get_ParentVersion(/*[out, retval]*/ Float64 *pVal)
//{
//   *pVal = m_StrSave.GetParentVersion();
//
//	return S_OK;
//}
//
//HRESULT CStrSave::get_TopVersion(/*[out, retval]*/ Float64 *pVal)
//{
//   *pVal = m_StrSave.GetTopVersion();
//
//	return S_OK;
//}
//
//HRESULT CStrSave::put_Property(/*[in]*/ LPCTSTR strPropName, /*[in]*/ VARIANT newVal)
//{
//   try
//   {
//      switch ( newVal.vt)
//      {
//      case VT_BSTR:
//         {
//         CString str( newVal.bstrVal );
//         m_StrSave.Property( strPropName, str );
//         break;
//         }
//
//      case VT_R8:
//         m_StrSave.Property( strPropName, newVal.dblVal );
//         break;
//
//      case VT_I2:
//         m_StrSave.Property( strPropName, newVal.iVal );
//         break;
//
//      case VT_UI2:
//         m_StrSave.Property( strPropName, newVal.uiVal );
//         break;
//
//      case VT_I4:
//         m_StrSave.Property( strPropName, newVal.lVal );
//         break;
//
//      case VT_UI4:
//         m_StrSave.Property( strPropName, newVal.ulVal );
//         break;
//
//      case VT_BOOL:
//         m_StrSave.Property( strPropName, (newVal.boolVal == VARIANT_TRUE ? true : false) );
//         break;
//
//      default:
//         // all other kinds not supported
//         _ASSERTE(false);
//      }
//   }
//   catch( sysXStructuredSave& e )
//   {
//      return HandleException2( e );
//   }
//
//	return S_OK;
//}
//
//HRESULT CStrSave::Close()
//{
//   try
//   {
//      m_StrSave.EndSave();
//      m_bOpen = FALSE;
//   }
//   catch( sysXStructuredSave& e )
//   {
//      return HandleException2( e );
//   }
//
//   return S_OK;
//}
