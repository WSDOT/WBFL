///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#include "pch.h"

#include <string>
#include <vector>

namespace
{
   // Every CLSID a ported test in this project instantiates, and which DLL implements
   // it (including WBFL coclasses that other coclasses depend on internally). Add an
   // entry here whenever a newly-ported test needs a coclass that isn't already
   // registered.
   struct ComClassEntry
   {
      const CLSID* clsid;
      const wchar_t* name;
      const wchar_t* dllName;
   };

   const ComClassEntry g_classesToRegister[] = {
      { &CLSID_StrandGrid, L"StrandGrid", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandGridModel, L"StrandGridModel", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandFillTool, L"StrandFillTool", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_IndexArray, L"IndexArray", L"WBFLTools.dll" },
      { &CLSID_Point2d, L"Point2d", L"WBFLGeometry.dll" },
      { &CLSID_Point2dCollection, L"Point2dCollection", L"WBFLGeometry.dll" },
      { &CLSID_Rect2d, L"Rect2d", L"WBFLGeometry.dll" },
      { &CLSID_GeomUtil, L"GeomUtil", L"WBFLGeometry.dll" },
      { &CLSID_Rect, L"Rect", L"WBFLGeometry.dll" },
   };

   std::vector<DWORD> g_cookies;

   // Registers the class object of this DLL for this process only. Per-user registry entries are ignored when the
   // test host runs as administrator, and are left behind when it crashes.
   void RegisterComClass(const CLSID& clsid, const std::wstring& dllPath)
   {
      using GetClassObject = HRESULT(__stdcall*)(REFCLSID, REFIID, void**);
      HMODULE hDll = ::LoadLibraryExW(dllPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
      Assert::IsNotNull(hDll, dllPath.c_str());
      auto getClassObject = reinterpret_cast<GetClassObject>(::GetProcAddress(hDll, "DllGetClassObject"));
      Assert::IsTrue(getClassObject != nullptr, dllPath.c_str());
      CComPtr<IUnknown> factory;
      Assert::AreEqual(S_OK, getClassObject(clsid, IID_IClassFactory, reinterpret_cast<void**>(&factory)), dllPath.c_str());
      DWORD cookie = 0;
      Assert::AreEqual(S_OK, ::CoRegisterClassObject(clsid, factory, CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE, &cookie), dllPath.c_str());
      g_cookies.push_back(cookie);
   }
}

TEST_MODULE_INITIALIZE(ModuleInitialize)
{
   ::CoInitialize(nullptr);

   HMODULE hModule = nullptr;
   ::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&ModuleInitialize), &hModule);

   wchar_t modulePath[MAX_PATH];
   ::GetModuleFileNameW(hModule, modulePath, MAX_PATH);

   std::wstring dir(modulePath);
   dir = dir.substr(0, dir.find_last_of(L'\\')); // ...\RegFreeCOM\x64\Debug

   for (const auto& entry : g_classesToRegister)
   {
      RegisterComClass(*entry.clsid, dir + L"\\" + entry.dllName);
   }
}

TEST_MODULE_CLEANUP(ModuleCleanup)
{
   for (DWORD cookie : g_cookies) ::CoRevokeClassObject(cookie);

   ::CoUninitialize();
}
