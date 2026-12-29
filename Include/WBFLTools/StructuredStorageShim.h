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

#pragma once

// The WBFLTools persistence shim (COM Migration Plan, Part 2, decision D3).
//
// EAF reads and writes documents through the native WBFL::System::IStructuredLoad/IStructuredSave.
// Application code whose data classes still persist through WBFLTools' COM IStructuredLoad/
// IStructuredSave gets a COM view of the native object here. The COM object is WBFLTools' own
// StructuredLoad/StructuredSave class in wrap mode: it reads or writes through the native object,
// which it doesn't own, open or close. Use it only inside the load or save call that received
// the native pointer.
//
// The helpers below go the other way for errors: they turn the HRESULTs of COM data classes into
// the native exceptions that EAF reports (decision D7).
//
// The shim goes with WBFLTools (Part 5), once applications persist through the native interfaces.

#include <source_location>
#include <string>
#include <WBFLTools\WBFLToolsExp.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include <atlbase.h>
#include <WBFLTools.h>

namespace WBFL
{
   namespace Tools
   {
      /// Returns a COM IStructuredLoad that reads through pStrLoad.
      /// Throws WBFL::System::XStructuredLoad (Unspecified) if it can't be created.
      WBFLTOOLSFUNC CComPtr<::IStructuredLoad> WrapAsCom(WBFL::System::IStructuredLoad* pStrLoad);

      /// Returns a COM IStructuredSave that writes through pStrSave.
      /// Throws WBFL::System::XStructuredSave (Unspecified) if it can't be created.
      /// Raw units (SaveRawUnit) are passed on to IStructuredSave::PutUnit.
      WBFLTOOLSFUNC CComPtr<::IStructuredSave> WrapAsCom(WBFL::System::IStructuredSave* pStrSave);

      /// Maps a COM structured-load HRESULT to the native reason.
      inline WBFL::System::XStructuredLoad::Reason LoadReason(HRESULT hr)
      {
         switch (hr)
         {
         case STRLOAD_E_INVALIDFORMAT: return WBFL::System::XStructuredLoad::Reason::InvalidFileFormat;
         case STRLOAD_E_BADVERSION:    return WBFL::System::XStructuredLoad::Reason::BadVersion;
         case STRLOAD_E_USERDEFINED:   return WBFL::System::XStructuredLoad::Reason::UserDefined; // already reported to the user
         case E_OUTOFMEMORY:           return WBFL::System::XStructuredLoad::Reason::MemoryError;
         default:                      return WBFL::System::XStructuredLoad::Reason::Unspecified;
         }
      }

      /// Throws WBFL::System::XStructuredLoad if hr is a failure; the reason follows LoadReason.
      inline void ThrowIfLoadFailed(HRESULT hr)
      {
         if (FAILED(hr))
            throw WBFL::System::XStructuredLoad(LoadReason(hr), _T(__FILE__), __LINE__);
      }

      /// Reads a property that must be in the file. Throws WBFL::System::XStructuredLoad (MissingProperty if it isn't there).
      /// Use it instead of get_Property without a check: then the variant still has the value of the property that was read before.
      inline void ReadRequired(::IStructuredLoad* pStrLoad, LPCTSTR name, VARIANT* pValue, const std::source_location& where = std::source_location::current())
      {
         const HRESULT hr = pStrLoad->get_Property(name, pValue);
         if (FAILED(hr))
         {
            const std::string file(where.file_name());
            WBFL::System::XStructuredLoad e(hr == STRLOAD_E_INVALIDFORMAT ? WBFL::System::XStructuredLoad::Reason::MissingProperty : LoadReason(hr),
               std::_tstring(file.begin(), file.end()).c_str(), where.line());
            e.AddContext(_T("property"), name);
            throw e;
         }
      }

      /// The largest count that ReadCount accepts. Projects have far fewer of anything. It is only there to refuse a damaged file
      /// before the memory of the computer is used up: -1 girders, for example, is a very large number of girders.
      constexpr Int64 MaxCount = 10000;

      /// Reads the number of items that follow in the file. If the property isn't there, the result is a failure, as it is for
      /// get_Property. Throws WBFL::System::XStructuredLoad (BadValue) if the number is negative or more than MaxCount.
      inline HRESULT ReadCount(::IStructuredLoad* pStrLoad, LPCTSTR name, VARIANT* pValue, const std::source_location& where = std::source_location::current())
      {
         const HRESULT hr = pStrLoad->get_Property(name, pValue);
         if (SUCCEEDED(hr))
         {
            CComVariant count;
            if (FAILED(count.ChangeType(VT_I8, pValue)) || count.llVal < 0 || MaxCount < count.llVal)
            {
               const std::string file(where.file_name());
               WBFL::System::XStructuredLoad e(WBFL::System::XStructuredLoad::Reason::BadValue, std::_tstring(file.begin(), file.end()).c_str(), where.line());
               e.AddContext(_T("property"), name);
               throw e;
            }
         }
         return hr;
      }

      /// ReadCount for a number that must be in the file. Throws WBFL::System::XStructuredLoad (MissingProperty, BadValue).
      inline void ReadRequiredCount(::IStructuredLoad* pStrLoad, LPCTSTR name, VARIANT* pValue, const std::source_location& where = std::source_location::current())
      {
         if (FAILED(ReadCount(pStrLoad, name, pValue, where))) ReadRequired(pStrLoad, name, pValue, where); // it throws
      }

      /// Returns pItem, something that the file refers to by name (a library entry, for example).
      /// Throws WBFL::System::XStructuredLoad (BadValue, with the name) if it wasn't found (nullptr).
      template <class T>
      T* RequireFound(T* pItem, LPCTSTR name, const std::source_location& where = std::source_location::current())
      {
         if (pItem == nullptr)
         {
            const std::string file(where.file_name());
            WBFL::System::XStructuredLoad e(WBFL::System::XStructuredLoad::Reason::BadValue, std::_tstring(file.begin(), file.end()).c_str(), where.line());
            e.AddContext(_T("not found"), name);
            throw e;
         }
         return pItem;
      }

      /// Throws WBFL::System::XStructuredSave if hr is a failure.
      inline void ThrowIfSaveFailed(HRESULT hr)
      {
         if (FAILED(hr))
            throw WBFL::System::XStructuredSave(hr == STRSAVE_E_BADWRITE ? WBFL::System::XStructuredSave::Reason::BadWrite : WBFL::System::XStructuredSave::Reason::Unspecified, _T(__FILE__), __LINE__);
      }
   };
};
