///////////////////////////////////////////////////////////////////////
// MfcTools - Extension library for MFC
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

#include "StdAfx.h"
#include "Resource.h"
#include <MfcTools\CogoDDX.h>
#include <MfcTools\CustomDDX.h>
#include <Units\Convert.h>
#include <CoordGeom/Station.h>
#include <algorithm>
#include <optional>
#include <cctype>



void DDX_Direction(CDataExchange* pDX,int nIDC,WBFL::COGO::Direction& direction)
{
   HWND hWndCtrl = pDX->PrepareEditCtrl(nIDC);
   ASSERT( ::IsWindow( hWndCtrl ) );

   if (pDX->m_bSaveAndValidate)
   {
      CString strDirection;
      CWnd::FromHandle(hWndCtrl)->GetWindowText(strDirection);

      try
      {
         direction.FromString(std::_tstring(strDirection));
      }
      catch (const WBFL::COGO::XCoordGeom&)
      {
         AfxMessageBox(_T("Invalid Bearing. Valid bearings are of the form\n[N|S] dd (mm (ss.s)) [E|W]\n\nExample: N 25 14 12.5 E\n\nAlso, the total angle may not exceed 90 degrees\n and negative values are not allowed"));
         pDX->Fail();
      }
   }
   else
   {
      ::SetWindowText( hWndCtrl, direction.AsString(_T(",,"),true/*bearing*/,false,true/*condensed*/).c_str() );
   }
}

void DDX_Angle(CDataExchange* pDX,int nIDC,WBFL::COGO::Angle& angle)
{
   HWND hWndCtrl = pDX->PrepareEditCtrl(nIDC);
   ASSERT( ::IsWindow( hWndCtrl ) );

   if (pDX->m_bSaveAndValidate)
   {
      CString strAngle;
      CWnd::FromHandle(hWndCtrl)->GetWindowText(strAngle);

      try
      {
         angle.FromString(std::_tstring(strAngle));
      }
      catch (const WBFL::COGO::XCoordGeom&)
      {
         AfxMessageBox(_T("Invalid format.  Valid angles are of the form\n (+|-)ddd ((mm) (ss.s)) or\n ddd ((mm) (ss.s)) [L|R]\n\nExamples:\n -12 32 45.3\n 14 21 14.3 R"));
         pDX->Fail();
      }
   }
   else
   {
      ::SetWindowText( hWndCtrl, angle.AsString(_T(",,"),false/*unsigned, with L or R*/,true/*condensed*/).c_str() );
   }
}

void DDX_Station( CDataExchange* pDX, int nIDC, Float64& value, bool bUnitModeSI)
{
   DDX_Station(pDX, nIDC, value, bUnitModeSI ? WBFL::Units::StationFormats::SI : WBFL::Units::StationFormats::US);
}

void DDX_Station( CDataExchange* pDX, int nIDC, Float64& value, const WBFL::Units::StationFormat& unitStation )
{
#pragma Reminder("UPDATE: does this need to take station equation zone index into account")
   HWND hWndCtrl = pDX->PrepareEditCtrl(nIDC);

   ASSERT(::IsWindow(hWndCtrl));

   int cLength = ::GetWindowTextLength(hWndCtrl) + 1;
   cLength = (cLength == 1 ? 32 : cLength);
   auto lpszBuffer = std::make_unique<TCHAR[]>(cLength);

   WBFL::COGO::Station station(value);

   if (pDX->m_bSaveAndValidate)
   {
      // Transfer data from the control
      // A variable that has no value yet can be anything, and AsString can't write such a large number
      if (fabs(value) < 1.0e9 && IsUntouchedText(pDX, nIDC, station.AsString(unitStation).c_str()))
      {
         return; // reading the text back would round the station
      }

      ::GetWindowText(hWndCtrl, lpszBuffer.get(), cLength);

      try
      {
         station.FromString(lpszBuffer.get(), unitStation);
      }
      catch (...)
      {
         CString msg(_T("Invalid station"));
         AfxMessageBox(msg, MB_ICONEXCLAMATION);
         pDX->Fail();
      }

      value = station.GetValue();
   }
   else
   {
      std::_tstring strStation;
      try
      {
         strStation = station.AsString(unitStation);
      }
      catch (...)
      {
         // Something got screwed up!!!
         CString msg(_T("Invalid station"));
         AfxMessageBox(msg, MB_ICONEXCLAMATION);
         pDX->Fail();
      }

      ::SetWindowText(hWndCtrl, strStation.c_str());
   }
}

void DDV_GreaterThanStation( CDataExchange* pDX, Float64 station, Float64 stationLimit, bool bUnitModeSI)
{
   DDV_GreaterThanStation(pDX, station, stationLimit, bUnitModeSI ? WBFL::Units::StationFormats::SI : WBFL::Units::StationFormats::US);
}

void DDV_GreaterThanStation(CDataExchange* pDX, Float64 value, Float64 stationLimit, const WBFL::Units::StationFormat& unitStation)
{
#pragma Reminder("UPDATE: does this need to take station equation zone index into account")

   if (!pDX->m_bSaveAndValidate)
   {
      TRACE0("Warning: initial dialog data is out of range.\n");
      return;         // don't stop now
   }

   if (!::IsGT(stationLimit,value))
   {
      WBFL::COGO::Station station(stationLimit);
      auto strLimit = station.AsString(unitStation);

      CString msg;
      msg.Format(_T("Please enter a station that is greater than %s"), strLimit.c_str());
      AfxMessageBox(msg, MB_ICONEXCLAMATION);
      pDX->Fail();
   }
}

void DDV_StationInRange(CDataExchange* pDX, Float64 station, Float64 minStation, Float64 maxStation, bool bUnitModeSI)
{
   DDV_StationInRange(pDX, station, minStation, maxStation, bUnitModeSI ? WBFL::Units::StationFormats::SI : WBFL::Units::StationFormats::US);
}

void DDV_StationInRange(CDataExchange* pDX, Float64 value, Float64 minStation, Float64 maxStation, const WBFL::Units::StationFormat& unitStation)
{
#pragma Reminder("UPDATE: does this need to take station equation zone index into account")

   if (!pDX->m_bSaveAndValidate)
   {
      TRACE0("Warning: initial dialog data is out of range.\n");
      return;         // don't stop now
   }

   if (::IsLT(value,minStation) || ::IsLT(maxStation,value))
   {
      CString msg;
      msg.Format(_T("Please enter a station between %s and %s"), WBFL::COGO::Station(minStation).AsString(unitStation).c_str(),WBFL::COGO::Station(maxStation).AsString(unitStation).c_str());
      AfxMessageBox(msg, MB_ICONEXCLAMATION);
      pDX->Fail();
   }
}

void DDV_Orientation(CDataExchange* pDX, std::_tstring& strOrientation)
{
	if (!pDX->m_bSaveAndValidate)
	{
		return;
	}

   std::transform(strOrientation.begin(),strOrientation.end(),strOrientation.begin(),toupper);

   if ( strOrientation.empty() )
   {
      AfxMessageBox(_T("Orientation must not be blank"),MB_ICONEXCLAMATION);
      pDX->Fail();
      return;
   }

   if ( strOrientation == _T("NORMAL") || (strOrientation.length() == 1 && strOrientation[0] == _T('N') ) )
      return; // valid orientation

   // The orientation is either a skew angle or a direction. FromString throws if the text can't be read.
   std::optional<Float64> skew;
   try
   {
      WBFL::COGO::Angle angle;
      angle.FromString(strOrientation);
      skew = angle.GetValue();
   }
   catch (const WBFL::COGO::XCoordGeom&)
   {
      // not an angle, it can still be a direction
   }

   if (skew)
   {
      constexpr Float64 maxSkew = M_PI*88.0/180.0;
      if ( *skew < -maxSkew || maxSkew < *skew )
      {
         AfxMessageBox(_T("Skew angle must be less than 88 deg"),MB_ICONEXCLAMATION);
         pDX->Fail();
      }
      return;
   }

   try
   {
      WBFL::COGO::Direction direction;
      direction.FromString(strOrientation);
   }
   catch (const WBFL::COGO::XCoordGeom&)
   {
      AfxMessageBox(_T("Orientation is invalid"),MB_ICONEXCLAMATION);
      pDX->Fail();
   }
}
