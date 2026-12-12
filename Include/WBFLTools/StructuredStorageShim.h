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

      /// Throws WBFL::System::XStructuredSave if hr is a failure.
      inline void ThrowIfSaveFailed(HRESULT hr)
      {
         if (FAILED(hr))
            throw WBFL::System::XStructuredSave(hr == STRSAVE_E_BADWRITE ? WBFL::System::XStructuredSave::Reason::BadWrite : WBFL::System::XStructuredSave::Reason::Unspecified, _T(__FILE__), __LINE__);
      }
   };
};
