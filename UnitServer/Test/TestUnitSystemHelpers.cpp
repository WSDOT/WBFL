///////////////////////////////////////////////////////////////////////
// UnitServer - Unit Conversion and Display Unit Management Library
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

// TestUnitSystemHelpers.cpp: tests the application and document unit system helpers
//

#include "stdafx.h"
#include "TestUnitSystemHelpers.h"
#include <WBFLUnitServer\UnitSystemHelpers.h>

static void CheckDisplayUnit(IDisplayUnitGroup* pGroup, LPCOLESTR tag, UnitSystemType expectedSystem)
{
   CComPtr<IDisplayUnit> du;
   TRY_TEST(pGroup->get_Item(CComBSTR(tag), &du), S_OK);
   TRY_TEST(du != nullptr, true);
   if (!du) return;

   UnitSystemType system;
   TRY_TEST(du->get_UnitSystem(&system), S_OK);
   TRY_TEST(system, expectedSystem);

   VARIANT_BOOL bIsDefault;
   TRY_TEST(du->IsDefault(&bIsDefault), S_OK);
   TRY_TEST(bIsDefault, VARIANT_TRUE);
}

static CComBSTR FormatWith(IDisplayUnitGroup* pGroup, LPCOLESTR tag, Float64 value, VARIANT_BOOL bShowUnitTag)
{
   CComPtr<IDisplayUnit> du;
   pGroup->get_Item(CComBSTR(tag), &du);
   CComBSTR str;
   if (du) du->Format(value, bShowUnitTag, &str);
   return str;
}

void CTestUnitSystemHelpers::Test()
{
   //
   // Application unit system
   //
   CComPtr<IAppUnitSystem> appUnitSystem;
   TRY_TEST(WBFLCreateAppUnitSystem(&appUnitSystem), TRUE);
   TRY_TEST(appUnitSystem != nullptr, true);
   if (!appUnitSystem) return;

   // system units
   CComPtr<IUnitServer> unitServer;
   TRY_TEST(appUnitSystem->get_UnitServer(&unitServer), S_OK);
   CComBSTR mass, length, time, temperature, angle;
   unitServer->get_Mass(&mass);
   unitServer->get_Length(&length);
   unitServer->get_Time(&time);
   unitServer->get_Temperature(&temperature);
   unitServer->get_Angle(&angle);
   TRY_TEST(mass == CComBSTR("kg"), true);
   TRY_TEST(length == CComBSTR("m"), true);
   TRY_TEST(time == CComBSTR("sec"), true);
   TRY_TEST(temperature == CComBSTR("C"), true);
   TRY_TEST(angle == CComBSTR("rad"), true);

   // display unit groups
   CComPtr<IDisplayUnitMgr2> dum;
   TRY_TEST(appUnitSystem->get_DisplayUnitMgr(&dum), S_OK);
   IndexType nGroups;
   TRY_TEST(dum->get_Count(&nGroups), S_OK);
   TRY_TEST(nGroups, 2);

   CComPtr<IDisplayUnitGroup> spanLength;
   TRY_TEST(dum->get_Item(CComBSTR("SpanLength"), &spanLength), S_OK);
   TRY_TEST(spanLength != nullptr, true);
   if (spanLength)
   {
      CComBSTR unitType;
      spanLength->get_UnitType(&unitType);
      TRY_TEST(unitType == CComBSTR("Length"), true);
      IndexType nUnits;
      TRY_TEST(spanLength->get_Count(&nUnits), S_OK);
      TRY_TEST(nUnits, 2);
      CheckDisplayUnit(spanLength, OLESTR("m"), unitsSI);
      CheckDisplayUnit(spanLength, OLESTR("ft"), unitsUS);
   }

   CComPtr<IDisplayUnitGroup> station;
   TRY_TEST(dum->get_Item(CComBSTR("Station"), &station), S_OK);
   TRY_TEST(station != nullptr, true);
   if (station)
   {
      CComBSTR unitType;
      station->get_UnitType(&unitType);
      TRY_TEST(unitType == CComBSTR("Length"), true);
      IndexType nUnits;
      TRY_TEST(station->get_Count(&nUnits), S_OK);
      TRY_TEST(nUnits, 2);
      CheckDisplayUnit(station, OLESTR("m"), unitsSI);
      CheckDisplayUnit(station, OLESTR("ft"), unitsUS);

      // station formatting: SI has 3 offset digits, US has 2; values are in base units (m)
      // With the unit tag, the "+" annotation separates the parts; without it, a space does.
      TRY_TEST(FormatWith(station, OLESTR("m"), 1234.5678, VARIANT_TRUE) == CComBSTR("1+234.568"), true);
      TRY_TEST(FormatWith(station, OLESTR("ft"), 1234.5678 * 0.3048, VARIANT_TRUE) == CComBSTR("12+34.57"), true);
      TRY_TEST(FormatWith(station, OLESTR("m"), 1234.5678, VARIANT_FALSE) == CComBSTR("1 234.568"), true);
      TRY_TEST(FormatWith(station, OLESTR("ft"), 1234.5678 * 0.3048, VARIANT_FALSE) == CComBSTR("12 34.57"), true);
   }

   //
   // Document unit system
   //
   CComPtr<IDocUnitSystem> docUnitSystem;
   WBFLCreateDocUnitSystem(appUnitSystem, &docUnitSystem);
   TRY_TEST(docUnitSystem != nullptr, true);
   if (!docUnitSystem) return;

   CComPtr<IAppUnitSystem> docsAppUnitSystem;
   TRY_TEST(docUnitSystem->get_AppUnitSystem(&docsAppUnitSystem), S_OK);
   TRY_TEST(docsAppUnitSystem.IsEqualObject(appUnitSystem), true);

   // the document converts through the application's display unit groups
   CComPtr<IUnitModeController> umc;
   docUnitSystem->get_UnitModeController(&umc);
   if (umc)
   {
      umc->put_UnitMode(umSI);
      Float64 value;
      TRY_TEST(docUnitSystem->ConvertToDisplayUnits(10.0, CComBSTR("SpanLength"), &value), S_OK);
      TRY_TEST(IsEqual(value, 10.0), true);

      umc->put_UnitMode(umUS);
      TRY_TEST(docUnitSystem->ConvertToDisplayUnits(3.048, CComBSTR("SpanLength"), &value), S_OK);
      TRY_TEST(IsEqual(value, 10.0), true);
   }
}
