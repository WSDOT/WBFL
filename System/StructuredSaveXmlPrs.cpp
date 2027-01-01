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
#include <System\StructuredSaveXml.h>
#include <System\XStructuredSave.h>
#include <System\XProgrammingError.h>
#include <istream>
#include <iomanip>
#include <cmath>
#include <optional>
#include <cctype>
#include "FindReplaceAll.h"

#include <list>

using namespace WBFL::System;

// This class is implemented with the famous PIMPL idiom.
// This is the implementation class
namespace WBFL
{
   namespace System
   {
      class SYSCLASS StructuredSaveXml_Impl : public IStructuredSave
      {
      public:
         StructuredSaveXml_Impl();
         virtual ~StructuredSaveXml_Impl();

         StructuredSaveXml_Impl(const StructuredSaveXml_Impl&) = delete;
         StructuredSaveXml_Impl& operator=(const StructuredSaveXml_Impl&) = delete;

         void BeginSave(IStream* pis);
         void EndSave();
         virtual void BeginUnit(LPCTSTR name, Float64 version=0.0);
         virtual void EndUnit();
         virtual Float64 GetVersion();
         virtual Float64 GetParentVersion();
         virtual std::_tstring GetParentUnit();
         virtual Float64 GetTopVersion();
         virtual void Property(LPCTSTR name, LPCTSTR value);
         virtual void Property(LPCTSTR name, Float64 value);
         virtual void Property(LPCTSTR name, Int16 value);
         virtual void Property(LPCTSTR name, Uint16 value);
         virtual void Property(LPCTSTR name, Int32 value);
         virtual void Property(LPCTSTR name, Uint32 value);
         virtual void Property(LPCTSTR name, Int64 value);
         virtual void Property(LPCTSTR name, Uint64 value);
         virtual void Property(LPCTSTR name, LONG value);
         virtual void Property(LPCTSTR name, ULONG value);
         virtual void Property(LPCTSTR name, bool value);

         virtual void PutUnit(LPCTSTR xml);

      private:
         IStream*                        m_pOStream;
         MSXML::IXMLDOMDocumentPtr       m_spDoc;
         MSXML::IXMLDOMNodePtr           m_spCurrentUnit;
         long          m_Level; // unit nesting level
         using ListItem = std::pair<std::_tstring, Float64>;
         using UnitList = std::list<ListItem>;
         using UnitListConstIterator = UnitList::const_iterator;
         UnitList   m_UnitList; // stack of information about current units.

         // The first value that can't be saved. EndSave throws it. See Property(LPCTSTR,Float64).
         std::optional<XStructuredSave> m_BadValue;


         MSXML::IXMLDOMNodePtr MakeChildNode(LPCTSTR name, Float64 vers=0.0);
      };
   };
};

StructuredSaveXml::StructuredSaveXml():
m_pImp(std::make_unique<StructuredSaveXml_Impl>())
{
   PRECONDITION_NOT_NULL(m_pImp);
}

// why is this declared here? It is what you need to do to get the PIMPL idiom 
// to work with std::unique_ptr<>. See https://www.fluentcpp.com/2017/09/22/make-pimpl-using-unique_ptr/.
StructuredSaveXml::~StructuredSaveXml() = default;

void StructuredSaveXml::BeginSave(IStream* pis)
{
   m_pImp->BeginSave(pis);
}

void StructuredSaveXml::EndSave()
{
   m_pImp->EndSave();
}

void StructuredSaveXml::BeginUnit(LPCTSTR name, Float64 version)
{
   m_pImp->BeginUnit(name,version);
}

void StructuredSaveXml::EndUnit()
{
   m_pImp->EndUnit();
}

Float64 StructuredSaveXml::GetVersion()
{
   return m_pImp->GetVersion();
}

Float64 StructuredSaveXml::GetParentVersion()
{
   return m_pImp->GetParentVersion();
}

std::_tstring StructuredSaveXml::GetParentUnit()
{
   return m_pImp->GetParentUnit();
}

Float64 StructuredSaveXml::GetTopVersion()
{
   return m_pImp->GetTopVersion();
}

void StructuredSaveXml::Property(LPCTSTR name, LPCTSTR value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Float64 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Int16 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Uint16 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Int32 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Uint32 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Int64 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, Uint64 value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, LONG value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, ULONG value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::Property(LPCTSTR name, bool value)
{
   m_pImp->Property(name,value);
}

void StructuredSaveXml::PutUnit(LPCTSTR xml)
{
   m_pImp->PutUnit(xml);
}


StructuredSaveXml_Impl::StructuredSaveXml_Impl():
m_pOStream(0),
m_Level(0),
m_spDoc(0),
m_spCurrentUnit(0)
{
   // make sure com is up and ready
   HRESULT hr = ::CoInitialize(nullptr);
}

StructuredSaveXml_Impl::~StructuredSaveXml_Impl()
{
   if (m_pOStream != nullptr)
      m_pOStream->Release(); // the save failed, or EndSave wasn't called

   ::CoUninitialize();
}

namespace
{
   /// Passes the parser's writes on to a stream and remembers if one of them failed.
   /// Lives on the stack for one call of save, so it isn't reference counted.
   class WriteChecker : public IStream
   {
   public:
      explicit WriteChecker(IStream* pStream) : m_pStream(pStream) {}
      bool Failed() const { return m_bFailed; }

      HRESULT STDMETHODCALLTYPE Write(const void* pv, ULONG cb, ULONG* pcbWritten) override
      {
         ULONG written = 0;
         HRESULT hr = m_pStream->Write(pv, cb, &written);
         if (FAILED(hr) || written != cb) m_bFailed = true;
         if (pcbWritten) *pcbWritten = written;
         return hr;
      }

      HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
      {
         if (riid == IID_IUnknown || riid == IID_ISequentialStream || riid == IID_IStream)
         {
            *ppv = static_cast<IStream*>(this);
            return S_OK;
         }
         *ppv = nullptr; // coverage: only if the COM parser fails
         return E_NOINTERFACE; // coverage: only if the COM parser fails
      }
      ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
      ULONG STDMETHODCALLTYPE Release() override { return 1; }

      HRESULT STDMETHODCALLTYPE Read(void*, ULONG, ULONG*) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER*) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE Commit(DWORD) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE Revert() override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE Stat(STATSTG*, DWORD) override { return E_NOTIMPL; } // coverage: the parser only writes
      HRESULT STDMETHODCALLTYPE Clone(IStream**) override { return E_NOTIMPL; } // coverage: the parser only writes

   private:
      IStream* m_pStream;
      bool m_bFailed = false;
   };
}

void StructuredSaveXml_Impl::BeginSave(IStream* pis)
{
   PRECONDITION_NOT_NULL(pis);
   PRECONDITIONX(m_pOStream == nullptr, _T("BeginSave was called again without EndSave"));

   if ((bool)m_spCurrentUnit)
      m_spCurrentUnit.Release(); // coverage: only if the COM parser fails

   HRESULT hr = 0;
   m_BadValue.reset();

   try
   {
      m_pOStream = pis;
      m_pOStream->AddRef();

      // create our document
      MSXML::IXMLDOMDocumentPtr pDoc(__uuidof(MSXML::DOMDocument60));
      if (!(bool)pDoc)
      {
         WBFL_THROW(XStructuredSave, CantInitializeTheParser); // coverage: only if the COM parser fails
      }

      // add a processing instruction for xml
      _bstr_t targ("xml");
      _bstr_t data("version=\"1.0\""); 
      MSXML::IXMLDOMProcessingInstructionPtr pi = pDoc->createProcessingInstruction (targ, data);
      pDoc->appendChild(pi);

      m_spDoc = pDoc;
      m_spCurrentUnit = pDoc;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, CantInitializeTheParser); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::EndSave()
{
   PRECONDITIONX(m_pOStream != nullptr, _T("EndSave was called without BeginSave"));
   CHECKX(m_Level==0,_T("Error: BeginUnit-EndUnit mismatch in structured save"));

   if (m_BadValue)
   {
      throw *m_BadValue; // nothing has been written to the stream
   }

   try
   {
      // The parser reports success even if the stream couldn't be written (a full disk), so check the writes here
      WriteChecker checker(m_pOStream);
      m_spDoc->save(static_cast<IStream*>(&checker));
      if (checker.Failed())
      {
         WBFL_THROW(XStructuredSave, BadWrite);
      }

      // free up com resources
      m_pOStream->Release();
      m_pOStream = 0;

      m_spCurrentUnit.Release();
      m_spCurrentUnit = 0;

      m_spDoc.Release();
      m_spDoc = 0;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::BeginUnit(LPCTSTR name, Float64 version)
{
   
   try
   {
     MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name, version);
     if (!(bool)pchild)
         WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

     // walk down to next level
     m_spCurrentUnit = pchild;
     m_Level++;
     m_UnitList.emplace_back(name,version);
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::EndUnit()
{
   PRECONDITIONX(0 < m_Level, _T("EndUnit was called without BeginUnit"));

   try
   {
      // pop back up the tree
      m_spCurrentUnit = m_spCurrentUnit->parentNode;
      m_UnitList.pop_back();
      m_Level--;

   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }

}

Float64 StructuredSaveXml_Impl::GetVersion()
{
   PRECONDITION(!m_UnitList.empty());
   return m_UnitList.back().second;
}

Float64 StructuredSaveXml_Impl::GetParentVersion()
{
   PRECONDITIONX(m_UnitList.size() >= 2, _T("There must be an open unit with a parent"));
   UnitListConstIterator iter = m_UnitList.end();
   iter--;
   iter--;
   return (*iter).second;
}

std::_tstring StructuredSaveXml_Impl::GetParentUnit()
{
   PRECONDITIONX(m_UnitList.size() >= 2, _T("There must be an open unit with a parent"));
   UnitListConstIterator iter = m_UnitList.end();
   iter--;
   iter--;
   return (*iter).first;
}

Float64 StructuredSaveXml_Impl::GetTopVersion()
{
   PRECONDITION(!m_UnitList.empty());
   return m_UnitList.front().second;
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, LPCTSTR value)
{

   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      // first need to take out special characters &,',",<,>
      std::_tstring tmp(value);
      find_replace_all(&tmp, _T("&") , _T("&amp;"));
      find_replace_all(&tmp, _T("<") , _T("&lt;" ));
      find_replace_all(&tmp, _T(">") , _T("&gt;" ));
      find_replace_all(&tmp, _T("'") , _T("&sq;" ));
      find_replace_all(&tmp, _T("\""), _T("&dq;" ));

      _variant_t val(tmp.c_str());
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Float64 value)
{
   if (!std::isfinite(value))
   {
      // An infinite value, or one that isn't a number, comes from an error in a calculation or in the input. It isn't saved, because
      // the file couldn't be read again. The error is thrown at the end and not here: many savers use the COM interfaces, where it
      // would become an HRESULT that they don't check, and the file would be written without the property.
      if (!m_BadValue)
      {
         std::_tstring units;
         for (const auto& unit : m_UnitList)
         {
            if (!units.empty()) units += _T(" > ");
            units += unit.first;
         }
         m_BadValue.emplace(XStructuredSave::Reason::BadValue, _T(__FILE__), __LINE__);
         m_BadValue->AddContext(_T("units"), units);
         m_BadValue->AddContext(_T("property"), name);
         m_BadValue->AddContext(_T("value"), value);
      }
      return;
   }

   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      std::_tostringstream os;
      os.imbue(std::locale::classic());
      os << std::setprecision(17) << value;
      pchild->text = _bstr_t(os.str().c_str());
      // RAB: 11/29/2007
      // coercing the variant to a string causes the floating point number to be
      // formatted according to the locale. This is problematic as the decimal separator
      // could either be a '.' or a ','. Using the string stream above seems to solve this 
      // problem
//      _variant_t val(value);
//      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Int16 value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      _variant_t val(value);
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Uint16 value)
{
   Property(name, (Uint32)value);
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Int32 value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      _variant_t val(value);
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Uint32 value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      std::_tostringstream os;
      os<<value;
      _variant_t val(os.str().c_str());
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Int64 value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      _variant_t val(value);
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, Uint64 value)
{
   if (value == INVALID_INDEX)
   {
      // an index or a count that isn't used is -1 in the file. It reads back as INVALID_INDEX
      Property(name, (Int32)-1);
      return;
   }

   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      std::_tostringstream os;
      os<<value;
      _variant_t val(os.str().c_str());
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, LONG value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      _variant_t val(value);
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, ULONG value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      std::_tostringstream os;
      os<<value;
      _variant_t val(os.str().c_str());
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::Property(LPCTSTR name, bool value)
{
   try
   {
      MSXML::IXMLDOMNodePtr pchild = MakeChildNode(name);
      if (!(bool)pchild)
        WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

      // made node, now do data conversion
      _variant_t val(value);
      pchild->text = (_bstr_t)val;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }
}

void StructuredSaveXml_Impl::PutUnit(LPCTSTR xml)
{
   MSXML::IXMLDOMDocumentPtr pDoc(__uuidof(MSXML::DOMDocument60));
   pDoc->loadXML(_bstr_t(xml));

   MSXML::IXMLDOMNodePtr pNewNode = pDoc->firstChild;
   m_spCurrentUnit->appendChild(pNewNode);
}

////////////////////////////////////////////////////////////////////////////
// Helper function: Make a named child node
////////////////////////////////////////////////////////////////////////////
MSXML::IXMLDOMNodePtr StructuredSaveXml_Impl::MakeChildNode(LPCTSTR name, Float64 vers)
{
   std::_tstring strName(name);
   PRECONDITIONX(std::none_of(strName.begin(), strName.end(), [](TCHAR t) { return _istspace(t) != 0; }), _T("Node names cannot contain spaces"));


   MSXML::IXMLDOMNodePtr pchild;
   try
   {
     _variant_t type((long)MSXML::NODE_ELEMENT);
     MSXML::IXMLDOMNodePtr pnewunit = m_spDoc->createNode(type, name, "");
     if (!(bool)pnewunit)
         WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

     pchild = m_spCurrentUnit->appendChild(pnewunit);
     if (!(bool)pchild)
         WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails

     if (vers!=0.0)
     {
        // we have a version - com-style cast to an element and set the version
        MSXML::IXMLDOMElementPtr pel;
        HRESULT hr = pchild->QueryInterface(__uuidof(MSXML::IXMLDOMElement), (void**)&pel);
        if (SUCCEEDED(hr) && pel!=0)
        {
           // written in the "C" locale, as Property(Float64) writes numbers, so the file reads the same everywhere
           std::_tostringstream os;
           os.imbue(std::locale::classic());
           os << vers;
           pel->setAttribute("version",_variant_t(os.str().c_str()));
        }
        else
        {
           CHECK(0); // eating our own dog food here. this should be impossible. // coverage: only if the COM parser fails
        }
     }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      WBFL_THROW(XStructuredSave, BadWrite); // coverage: only if the COM parser fails
   }

   return pchild;
}