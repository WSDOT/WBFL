///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

#include "stdafx.h"
#include "HeadlessAgent.h"
#include <EAF\EAFApp.h>
#include <System\Checks.h>
#include <System\Logger.h>
#include "AgentTools.h"

using namespace WBFL::EAF;

bool HeadlessAgent::RegisterInterfaces()
{
   EAF_AGENT_REGISTER_INTERFACES;

   REGISTER_INTERFACE(IEAFDisplayUnits);
   REGISTER_INTERFACE(IEAFDocument);
   REGISTER_INTERFACE(IEAFStatusCenter);
   REGISTER_INTERFACE(IEAFTransactions);
   REGISTER_INTERFACE(IEAFValidation);
   REGISTER_INTERFACE(IEAFNotification);
   REGISTER_INTERFACE(IEAFProgress);
   REGISTER_INTERFACE(IEAFProjectLog);
   return true;
}

CLSID HeadlessAgent::GetCLSID() const
{
   // {5A0F6C5E-6B0B-4E0B-9C43-2C1C9A6E7D51}
   static constexpr CLSID clsid{ 0x5a0f6c5e, 0x6b0b, 0x4e0b, { 0x9c, 0x43, 0x2c, 0x1c, 0x9a, 0x6e, 0x7d, 0x51 } };
   return clsid;
}

void HeadlessAgent::SetUnitMode(UnitMode unitMode)
{
   if (m_UnitMode == unitMode)
      return;

   Fire_UnitsChanging();
   m_UnitMode = unitMode;
   Fire_UnitsChanged(m_UnitMode);
}

const WBFL::Units::IndirectMeasure& HeadlessAgent::GetIndirectMeasure() const
{
   return WBFL::EAF::GetDisplayUnits(m_UnitMode);
}

void HeadlessAgent::Save()
{
   PRECONDITION(false); // whoever has the HeadlessDocument saves it
}

void HeadlessAgent::SaveAs(LPCTSTR, BOOL)
{
   PRECONDITION(false); // whoever has the HeadlessDocument saves it
}

void HeadlessAgent::LogMessage(WBFL::System::LogSeverity severity, LPCTSTR lpszMsg)
{
   if (WBFL::System::Logger::IsEnabled(severity))
      WBFL::System::Logger::LogText(_T("EAF.Project"), severity, _T(__FILE__), __LINE__, lpszMsg);
}
