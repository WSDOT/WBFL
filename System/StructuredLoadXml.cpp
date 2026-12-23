///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Library General Public
// License as published by the Free Software Foundation; either
// version 2 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Library General Public License for more details.
//
// You should have received a copy of the GNU Library General Public
// License along with this library; if not, write to the Free
// Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
///////////////////////////////////////////////////////////////////////
#include <System\SysLib.h>
#include <System\Logger.h>
#include <System\StructuredLoadXml.h>
#include <istream>
#include <list>
#include <algorithm>
#include <charconv>
#include <limits>
#include <type_traits>
#include <atlconv.h>

#include "FindReplaceAll.h"


using namespace WBFL::System;

namespace
{
   // The most text of a bad value that goes into the exception
   constexpr std::size_t MaxTextInException = 80;

   std::_tstring TextOf(const _variant_t& val)
   {
      if (val.vt == VT_BSTR && val.bstrVal != nullptr)
         return std::_tstring(static_cast<LPCTSTR>(_bstr_t(val.bstrVal)));
      return std::_tstring(); // coverage: the parser gives the value as text
   }

   /// Throws XStructuredLoad (BadValue) for a property whose text isn't a value of the expected type
   [[noreturn]] void ThrowBadValue(const IStructuredLoad* pLoad, LPCTSTR name, const std::_tstring& text, LPCTSTR expected, LPCTSTR file, Uint32 line)
   {
      XStructuredLoad e(XStructuredLoad::Reason::BadValue, file, line, XStructuredLoad::GetLocation(pLoad));
      e.AddContext(_T("property"), std::_tstring(name));
      e.AddContext(_T("text"), text.size() <= MaxTextInException ? text : text.substr(0, MaxTextInException) + _T("..."));
      e.AddContext(_T("expected"), std::_tstring(expected));
      throw e;
   } // coverage: not reached: every path above returns or throws

   bool IsXmlSpace(TCHAR c) { return c == _T(' ') || c == _T('\t') || c == _T('\r') || c == _T('\n'); }

   /// The text without XML white space at either end, as plain ASCII; false if it holds anything else
   bool TrimmedAscii(const std::_tstring& text, std::string* pAscii)
   {
      auto first = std::find_if_not(text.begin(), text.end(), IsXmlSpace);
      auto last = std::find_if_not(text.rbegin(), std::make_reverse_iterator(first), IsXmlSpace).base();
      pAscii->clear();
      for (auto it = first; it != last; ++it)
      {
         if (*it < 0 || 127 < *it)
            return false;
         pAscii->push_back(static_cast<char>(*it));
      }
      return true;
   }

   /// Parses a real number written by StructuredSaveXml (the "C" locale, as std::ostream writes it,
   /// including inf and nan). False if the text is anything else.
   bool ParseFloat(const std::_tstring& text, Float64* pValue)
   {
      std::string ascii;
      if (!TrimmedAscii(text, &ascii) || ascii.empty())
         return false;

      const char* first = ascii.data();
      const char* last = first + ascii.size();
      if (*first == '+')
         first++;

      Float64 value;
      auto [ptr, ec] = std::from_chars(first, last, value, std::chars_format::general);
      if (ec != std::errc() || ptr != last)
         return false;

      *pValue = value;
      return true;
   }

   /// True for the infinities and NaNs written by programs built with Visual C++ before 2015
   /// ("1.#INF", "-1.#IND", "1.#QNAN" and so on)
   bool IsLegacySpecialFloat(const std::_tstring& text)
   {
      for (LPCTSTR special : {_T("#INF"), _T("#IND"), _T("#QNAN"), _T("#SNAN")})
      {
         if (text.find(special) != std::_tstring::npos)
            return true;
      }
      return false;
   }

   /// Parses a decimal integer into an unsigned type, with XML white space at either end.
   /// A negative value wraps, as the reader has always read it: older versions write "not used" markers
   /// such as INVALID_INDEX as -1, which reads back as the type's largest value.
   template <class T>
   bool ParseUnsigned(const std::_tstring& text, T* pValue)
   {
      std::string ascii;
      if (!TrimmedAscii(text, &ascii) || ascii.empty())
         return false;

      const char* first = ascii.data();
      const char* last = first + ascii.size();
      bool bNegative = false;
      if (*first == '+')
      {
         first++; // coverage: the parser's own conversion reads these; needed when the parser is replaced
      }
      else if (*first == '-')
      {
         bNegative = true;
         first++;
      }

      T magnitude;
      auto [ptr, ec] = std::from_chars(first, last, magnitude, 10);
      if (ec != std::errc() || ptr != last)
         return false;

      if (bNegative)
      {
         // only negatives that fit the signed type of the same size, e.g. -1 to -2147483648 for 32 bits
         if (static_cast<T>((std::numeric_limits<std::make_signed_t<T>>::max)()) + 1 < magnitude)
            return false;
         *pValue = static_cast<T>(T(0) - magnitude);
      }
      else
      {
         *pValue = magnitude; // coverage: the parser's own conversion reads these; needed when the parser is replaced
      }
      return true;
   }

   /// Reads a unit's version: the number it starts with, as the reader has always read it (some older files
   /// have versions such as "08.08.02.40", read as 8.08). Older versions wrote it in the user's locale, so a
   /// decimal comma is read as a point. False if the text doesn't start with a number.
   bool ParseVersion(const std::_tstring& text, Float64* pValue)
   {
      std::string ascii;
      if (!TrimmedAscii(text, &ascii) || ascii.empty())
         return false;

      std::replace(ascii.begin(), ascii.end(), ',', '.');
      const char* first = ascii.data();
      const char* last = first + ascii.size();
      if (*first == '+')
         first++;

      Float64 value;
      auto [ptr, ec] = std::from_chars(first, last, value, std::chars_format::general);
      if (ec != std::errc())
         return false;

      *pValue = value;
      return true;
   }

   /// Converts the text with the variant conversion the reader has always used (so every file that
   /// loaded before loads with the same values), then tries a plain unsigned parse for the large
   /// unsigned values older variant conversions refused. Returns false if neither can read it.
   template <class T>
   bool ConvertInteger(const _variant_t& val, T* pValue)
   {
      try
      {
         if constexpr (std::is_same_v<T, Int32>)
            *pValue = (Int32)val;
         else if constexpr (std::is_same_v<T, Uint32>)
            *pValue = (Uint32)val;
         else if constexpr (std::is_same_v<T, Int64>)
            *pValue = (Int64)val;
         else if constexpr (std::is_same_v<T, Uint64>)
            *pValue = (Uint64)val;
         else if constexpr (std::is_same_v<T, LONG>)
            *pValue = (LONG)val;
         else if constexpr (std::is_same_v<T, ULONG>)
            *pValue = (ULONG)val;
         else
            static_assert(sizeof(T) == 0, "unsupported integer type");
         return true;
      }
      catch (const _com_error&)
      {
         if constexpr (std::is_unsigned_v<T>)
            return ParseUnsigned(TextOf(val), pValue);
         else
            return false;
      } // coverage: not reached: every path above returns or throws
   }
}

// This class is implemented with the famous PIMPL idiom.
// This is the implementation class
namespace WBFL
{
   namespace System
   {
      class StructuredLoadXml_Impl : public IStructuredLoad
      {
      public:
         StructuredLoadXml_Impl();
         virtual ~StructuredLoadXml_Impl();

         StructuredLoadXml_Impl(const StructuredLoadXml_Impl&) = delete;
         StructuredLoadXml_Impl& operator=(const StructuredLoadXml_Impl&) = delete;

         void BeginLoad(IStream* pis);
         void EndLoad();
         virtual bool BeginUnit(LPCTSTR name) override;
         virtual bool EndUnit() override;
         virtual Float64 GetVersion() override;
         virtual Float64 GetParentVersion() override;
         virtual std::_tstring GetParentUnit() override;
         virtual Float64 GetTopVersion() override;
         virtual bool Property(LPCTSTR name, std::_tstring* pvalue) override;
         virtual bool Property(LPCTSTR name, Float64* pvalue) override;
         virtual bool Property(LPCTSTR name, Int16* pvalue) override;
         virtual bool Property(LPCTSTR name, Uint16* pvalue) override;
         virtual bool Property(LPCTSTR name, Int32* pvalue) override;
         virtual bool Property(LPCTSTR name, Uint32* pvalue) override;
         virtual bool Property(LPCTSTR name, Int64* pvalue) override;
         virtual bool Property(LPCTSTR name, Uint64* pvalue) override;
         virtual bool Property(LPCTSTR name, LONG* pvalue) override;
         virtual bool Property(LPCTSTR name, ULONG* pvalue) override;
         virtual bool Property(LPCTSTR name, bool* pvalue) override;
         virtual bool Eof() const override;
         virtual std::_tstring GetStateDump() const override;
         virtual std::_tstring GetUnit() const override;
         virtual std::vector<std::_tstring> GetUnitPath() const override;

      private:
         IStream*                        m_pIStream;
         MSXML::IXMLDOMDocumentPtr       m_spDoc; // the top-level document node
         long          m_Level;   // unit nesting level

         // have to keep track of recursive data structure
         struct ListItem
         {
            std::_tstring           Name;
            Float64                Version;
            MSXML::IXMLDOMNodePtr spCurrentUnit;
            MSXML::IXMLDOMNodePtr spCurrentChild;
         };
         using UnitList = std::list<ListItem>;
         using UnitListConstIterator = UnitList::const_iterator;
         UnitList   m_UnitList; // stack of information about current units.

         MSXML::IXMLDOMNodePtr GetCurrentNode(LPCTSTR name);
         bool GetProperty(LPCTSTR name, _variant_t* pval);
         void ReadNext();
      };
   };
};


StructuredLoadXml::StructuredLoadXml():
m_pImp(std::make_unique<StructuredLoadXml_Impl>())
{
   PRECONDITION_NOT_NULL(m_pImp);
}

// why is this declared here? It is what you need to do to get the PIMPL idiom 
// to work with std::unique_ptr<>. See https://www.fluentcpp.com/2017/09/22/make-pimpl-using-unique_ptr/.
StructuredLoadXml::~StructuredLoadXml() = default;

void StructuredLoadXml::BeginLoad(IStream* pis)
{
   m_pImp->BeginLoad(pis);
}

void StructuredLoadXml::EndLoad()
{
   m_pImp->EndLoad();
}

bool StructuredLoadXml::BeginUnit(LPCTSTR name)
{
   return m_pImp->BeginUnit(name);
}

bool StructuredLoadXml::EndUnit()
{
   return m_pImp->EndUnit();
}

Float64 StructuredLoadXml::GetVersion()
{
   return m_pImp->GetVersion();
}

Float64 StructuredLoadXml::GetParentVersion()
{
   return m_pImp->GetParentVersion();
}

std::_tstring StructuredLoadXml::GetParentUnit()
{
   return m_pImp->GetParentUnit();
}

Float64 StructuredLoadXml::GetTopVersion()
{
   return m_pImp->GetTopVersion();
}

bool StructuredLoadXml::Property(LPCTSTR name, std::_tstring* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Float64* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Int16* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Uint16* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Int32* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Uint32* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Int64* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, Uint64* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, LONG* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, ULONG* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Property(LPCTSTR name, bool* pvalue)
{
   return m_pImp->Property(name, pvalue);
}

bool StructuredLoadXml::Eof() const
{
   return m_pImp->Eof();
}

std::_tstring StructuredLoadXml::GetStateDump() const
{
   return m_pImp->GetStateDump();
}

std::_tstring StructuredLoadXml::GetUnit() const
{
   return m_pImp->GetUnit();
}

std::vector<std::_tstring> StructuredLoadXml::GetUnitPath() const
{
   return m_pImp->GetUnitPath();
}


HRESULT CheckLoad(MSXML::IXMLDOMDocument* pDoc);
void ThrowParseError(MSXML::IXMLDOMParseErrorPtr pXMLError, LPCTSTR file, int line);

StructuredLoadXml_Impl::StructuredLoadXml_Impl():
m_Level(0),
m_pIStream(0),
m_spDoc(0)
{
   // make sure com is up and ready
   HRESULT hr = ::CoInitialize(nullptr);
}

StructuredLoadXml_Impl::~StructuredLoadXml_Impl()
{
   if (m_pIStream != 0)
   {
      WBFL_LOG(_T("WBFL.System"), Debug, _T("StructuredLoadXml destroyed before FinishLoad was called"));
   }

   // this is a shitty way to make exception safe, but BeginLoad Forces this...
   if (m_pIStream!=0)
      m_pIStream->Release();

   ::CoUninitialize();
}

//======================== OPERATORS  =======================================
//======================== OPERATIONS =======================================

void StructuredLoadXml_Impl::BeginLoad(IStream* pis)
{
   PRECONDITION_NOT_NULL(pis);
   PRECONDITIONX(m_pIStream == nullptr, _T("BeginLoad was called again without EndLoad"));

   if (!m_UnitList.empty())
      m_UnitList.clear(); // coverage: EndLoad has emptied it

   HRESULT hr = 0;

   try
   {
      m_pIStream = pis;
      m_pIStream->AddRef();

      // create our document
      MSXML::IXMLDOMDocumentPtr pDoc(__uuidof(MSXML::DOMDocument60));
      if (!(bool)pDoc)
      {
         THROW_LOAD(CantInitializeTheParser,this); // coverage: only if the COM parser fails
      }

      m_spDoc = pDoc;

      // Load document and make sure it loads correctly
      m_spDoc->load(m_pIStream);
      if (m_pIStream==nullptr)
      {
         THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
      }

      hr = CheckLoad(m_spDoc);
      if (FAILED(hr))
      {
         THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
      }

      // make sure document is not empty
      if (m_spDoc->hasChildNodes())
      {
         // first node must be 'xml' node
         MSXML::IXMLDOMNodePtr xmlnode = m_spDoc->firstChild;
         _bstr_t nodenm = xmlnode->nodeName;
         if (nodenm!=_bstr_t("xml") && nodenm!=_bstr_t("XML"))
            THROW_LOAD(InvalidFileFormat,this);

         // push our top-level collection onto the stack
         ListItem tmp;
         tmp.Name = _T("Document");
         tmp.Version = 0.0;
         tmp.spCurrentChild = pDoc->GetdocumentElement();
         tmp.spCurrentUnit =  pDoc;

         m_UnitList.push_back(tmp);
      }
      else
      {
         THROW_LOAD(InvalidFileFormat,this); // coverage: an empty file is a parse error, found above
      }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
   }
}

void StructuredLoadXml_Impl::EndLoad()
{
   PRECONDITIONX(m_pIStream != nullptr, _T("EndLoad was called without BeginLoad"));
   if (m_Level != 0)
   {
      WBFL_LOG(_T("WBFL.System"), Debug, _T("BeginUnit-EndUnit mismatch in structured load"));
   }

   // free up com resources
   m_pIStream->Release();
   m_pIStream = 0;

   if (!m_UnitList.empty())
      m_UnitList.clear();

   m_spDoc.Release();
   m_spDoc = 0;

}

bool StructuredLoadXml_Impl::BeginUnit(LPCTSTR name)
{
   std::_tstring strName(name);
   PRECONDITION(std::none_of(strName.begin(), strName.end(), [](TCHAR t) { return _istspace(t) != 0; })); // name can't have spaces
   bool retval = false;

   try
   {
      // look for an element in current collection with name
      MSXML::IXMLDOMNodePtr ptest = GetCurrentNode(name);
      if ((bool)ptest)
      {
         // get the version of the unit. A unit without a version attribute has version 0.
         // The version is read in the "C" locale, as StructuredSaveXml writes it.
         Float64 vers=0.0;
         MSXML::IXMLDOMNodePtr versionNode = ptest->attributes->getNamedItem("version");
         if ((bool)versionNode)
         {
            std::_tstring text(static_cast<LPCTSTR>(versionNode->text));
            if (!ParseVersion(text, &vers))
               ThrowBadValue(this, (strName + _T(" version")).c_str(), text, _T("a version number"), _T(__FILE__), __LINE__);
         }

         // push new unit onto the stack
         m_Level++;
         ListItem tmp;
         tmp.Name = strName;
         tmp.Version = vers;
         if (ptest->hasChildNodes())
            tmp.spCurrentChild = ptest->firstChild;
         else
            tmp.spCurrentChild = 0;

         tmp.spCurrentUnit = ptest;

         m_UnitList.push_back(tmp);
         retval = true; // got our work done
      }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
   }

   //WATCH(_T("BeginUnit: ") << m_UnitList.back().Name);

   return retval;
}

bool StructuredLoadXml_Impl::EndUnit()
{

   try
   {
      // can't go negative here.
      if (m_Level<=0)
         THROW_LOAD(InvalidFileFormat,this);

      //WATCH(_T("EndUnit: ") << m_UnitList.back().Name);

      // climb back up the tree
      m_UnitList.pop_back();
      m_Level--;
      ReadNext(); // go on to next node
      return true;
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
   }
}

Float64 StructuredLoadXml_Impl::GetVersion()
{
   PRECONDITION(!m_UnitList.empty());
   return m_UnitList.back().Version;
}

Float64 StructuredLoadXml_Impl::GetParentVersion()
{
   PRECONDITIONX(m_UnitList.size() >= 2, _T("There must be an open unit with a parent"));
   UnitListConstIterator it = m_UnitList.end(); // one past end
   it--; // last item in the list (this is the current unit)
   it--; // back up one, this is the parent
   return (*it).Version;
}

std::_tstring StructuredLoadXml_Impl::GetParentUnit()
{
   PRECONDITIONX(m_UnitList.size() >= 2, _T("There must be an open unit with a parent"));
   UnitListConstIterator it = m_UnitList.end(); // one past end
   it--; // last item in the list (this is the current unit)
   it--; // back up one, this is the parent
   return (*it).Name;
}

Float64 StructuredLoadXml_Impl::GetTopVersion()
{
   PRECONDITIONX(m_UnitList.size() >= 2, _T("There must be an open unit with a parent"));
   // dummy document node is first in stack - top node is second
   UnitListConstIterator it = m_UnitList.begin();
   it ++;
   return it->Version;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, std::_tstring* pvalue)
{
   bool retval = false;
   _variant_t val;
   if (GetProperty(name, &val))
   {
      // need to take out special characters &,',",<,>
      std::_tstring tmp = TextOf(val);
      find_replace_all(&tmp, _T("&amp;"),_T("&"));
      find_replace_all(&tmp, _T("&lt;"),_T("<"));
      find_replace_all(&tmp, _T("&gt;"),_T(">"));
      find_replace_all(&tmp, _T("&sq;"),_T("'"));
      find_replace_all(&tmp, _T("&dq;"),_T("\""));
      *pvalue = tmp;
      retval = true;
   }

   return retval;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Float64* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   std::_tstring text = TextOf(val);
   Float64 value;
   if (ParseFloat(text, &value))
   {
      *pvalue = value;
   }
   else if (std::all_of(text.begin(), text.end(), IsXmlSpace))
   {
      // An empty value reads as 0, as it always has (some files have one, e.g. <SweepGrowthHauling />)
      *pvalue = 0.0;
   }
   else if (IsLegacySpecialFloat(text))
   {
      // Read as the reader has always read them (the number before the '#'), so old files load with the same values
      *pvalue = _tcstod(text.c_str(), nullptr);
   }
   else
   {
      ThrowBadValue(this, name, text, _T("a real number"), _T(__FILE__), __LINE__);
   }

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Int16* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   // read as 32 bits and truncated, as it always has been, so every file reads as before
   // (some files have values out of range here, e.g. a -755957760 that has always read as 0)
   Int32 value;
   if (!ConvertInteger(val, &value))
      ThrowBadValue(this, name, TextOf(val), _T("a 16-bit integer"), _T(__FILE__), __LINE__);

   *pvalue = (Int16)value;
   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Uint16* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   // read as 32 bits and truncated, as it always has been, so every file reads as before
   // (-1, a "not used" marker, reads as 65535)
   Uint32 value;
   if (!ConvertInteger(val, &value))
      ThrowBadValue(this, name, TextOf(val), _T("a 16-bit unsigned integer"), _T(__FILE__), __LINE__);

   *pvalue = (Uint16)value;
   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Int32* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 32-bit integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Uint32* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 32-bit unsigned integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Int64* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 64-bit integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, Uint64* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 64-bit unsigned integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, LONG* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 32-bit integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, ULONG* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   if (!ConvertInteger(val, pvalue))
      ThrowBadValue(this, name, TextOf(val), _T("a 32-bit unsigned integer"), _T(__FILE__), __LINE__);

   return true;
}

bool StructuredLoadXml_Impl::Property(LPCTSTR name, bool* pvalue)
{
   _variant_t val;
   if (!GetProperty(name, &val))
      return false;

   try
   {
      *pvalue = (bool)val;
   }
   catch (const _com_error&)
   {
      ThrowBadValue(this, name, TextOf(val), _T("true or false"), _T(__FILE__), __LINE__);
   } // coverage: not reached: every path above returns or throws

   return true;
}

bool StructuredLoadXml_Impl::Eof() const
{
   // doesn't make any sense in this context
   return false;
}

std::_tstring StructuredLoadXml_Impl::GetStateDump() const
{
   // use Dump
   std::_tostringstream os;
   os << _T("Dump for StructuredLoadXml_Impl") << std::endl;
   os << _T("  Level       = ") << m_Level << std::endl;
   os << _T("  Units: <name, version> ") << std::endl;
   for (UnitListConstIterator it=m_UnitList.begin(); it!=m_UnitList.end(); it++)
      os <<_T("    <")<<(*it).Name<<_T(", ")<<(*it).Version<<_T(">")<<std::endl;
   return os.str(); 
}

std::vector<std::_tstring> StructuredLoadXml_Impl::GetUnitPath() const
{
   std::vector<std::_tstring> path;
   bool bDocument = true; // the first item is the XML document itself, not a unit
   for (const auto& item : m_UnitList)
   {
      if (bDocument)
      {
         bDocument = false;
         continue;
      }

      std::_tstring name = item.Name;
      if (item.spCurrentUnit)
      {
         // index among the siblings of the same name, shown only if there are several
         _bstr_t nodeName = item.spCurrentUnit->nodeName;
         long index = 0;
         bool bSeveral = false;
         for (MSXML::IXMLDOMNodePtr sibling = item.spCurrentUnit->previousSibling; sibling; sibling = sibling->previousSibling)
         {
            if (sibling->nodeName == nodeName)
            {
               index++;
               bSeveral = true;
            }
         }
         for (MSXML::IXMLDOMNodePtr sibling = item.spCurrentUnit->nextSibling; sibling && !bSeveral; sibling = sibling->nextSibling)
         {
            if (sibling->nodeName == nodeName)
               bSeveral = true;
         }

         if (bSeveral)
         {
            std::_tostringstream os;
            os << name << _T("[") << index << _T("]");
            name = os.str();
         }
      }
      path.emplace_back(std::move(name));
   }
   return path;
}

std::_tstring StructuredLoadXml_Impl::GetUnit() const
{
   PRECONDITION(!m_UnitList.empty());
   const MSXML::IXMLDOMNodePtr& rUnit = m_UnitList.back().spCurrentUnit;

   _bstr_t bstrXML = rUnit->xml;

   return std::_tstring((LPTSTR)bstrXML);
}

////////////////////////////////////////////////////////////////////////////
// Helper function: Check load results
////////////////////////////////////////////////////////////////////////////
HRESULT CheckLoad(MSXML::IXMLDOMDocument* pDoc)
{
    // And since we don't have the VARIANT_BOOL from load we
    // need to check the parse Error errorCode property to see
    // if everything went ok.
   LONG errorCode = E_FAIL;
   HRESULT hr=S_OK;
   try
   {
       MSXML::IXMLDOMParseErrorPtr pXMLError = pDoc->parseError;
       long code = pXMLError->errorCode;
       if (code != 0)
       {
           ThrowParseError(pXMLError,_T(__FILE__),__LINE__);
       }
       else
       {
           //WATCH(_T("XML document loaded successfully"));
       }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      hr = errorCode; // coverage: only if the COM parser fails
   }
   return hr;
}

////////////////////////////////////////////////////////////////////////////
// Helper function: Report parsing error information
////////////////////////////////////////////////////////////////////////////
void ThrowParseError(MSXML::IXMLDOMParseErrorPtr pXMLError, LPCTSTR file, int lineno)
{
   long line, linePos;
   LONG errorCode;
   _bstr_t pBURL, pBReason;
   std::_tostringstream os;

   // create and throw and exception
   XStructuredLoad except(XStructuredLoad::Reason::InvalidFileFormat, file, lineno );

   try
   {
      line = pXMLError->line;
      linePos = pXMLError->linepos;
      errorCode = pXMLError->errorCode;
      pBURL = pXMLError->url;
      pBReason = pXMLError->reason;

      if (line > 0)
      {
        except.AddContext(_T("line"), line);
        except.AddContext(_T("column"), linePos);
        if ((LPTSTR)pBReason)
           except.AddContext(_T("parser"), std::_tstring((LPTSTR)pBReason));

        os << _T("Error in xml file on line ")<< line<<_T(", position ")<<linePos;
        if ( (LPTSTR)pBURL )
           os <<_T(" in \"")<<(LPTSTR)pBURL; // coverage: a stream has no address
        os <<_T("\" Reason was ")<<(LPTSTR)pBReason; 
      }
      else
      {
         os<<_T("Error in xml file - location unknown");
      }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      // the details are best effort; the parse error is thrown without them
   } // coverage: not reached: every path above returns or throws

  if (os.str().size()>0)
     except.SetExtendedMessage(os.str().c_str());

  throw except;
} // coverage: not reached: every path above returns or throws

MSXML::IXMLDOMNodePtr StructuredLoadXml_Impl::GetCurrentNode(LPCTSTR name)
{
   PRECONDITION(!m_UnitList.empty());
   _bstr_t bname(name);
   const MSXML::IXMLDOMNodePtr& rback = m_UnitList.back().spCurrentChild;
   if ((bool)rback)
   {
      _bstr_t nodenm = rback->nodeName;
      if (nodenm == bname)
         return rback;
      else
         return nullptr;
   } // coverage: not reached: every path above returns or throws
   else
      return nullptr;
} // coverage: not reached: every path above returns or throws

bool StructuredLoadXml_Impl::GetProperty(LPCTSTR name, _variant_t* pval)
{
   bool retval = false;
   try
   {
      // look for an element in current collection with name
      MSXML::IXMLDOMNodePtr ptest = GetCurrentNode(name);
      if ((bool)ptest)
      {
         // ask parser if a Property was last parsed item
         if (MSXML::NODE_ELEMENT==ptest->nodeType)
         {
            *pval = ptest->nodeTypedValue;
            // read the next node
            ReadNext(); 
            retval = true; // got our work done
         }
      }
   }
   catch(const _com_error&)
   { // coverage: only if the COM parser fails
      THROW_LOAD(InvalidFileFormat,this); // coverage: only if the COM parser fails
   }

   return retval;
}

void StructuredLoadXml_Impl::ReadNext()
{
   PRECONDITION(!m_UnitList.empty());
   MSXML::IXMLDOMNodePtr& rback = m_UnitList.back().spCurrentChild;

   PRECONDITION((bool)rback); // there must be a current node to move on from
   rback = rback->nextSibling;
}