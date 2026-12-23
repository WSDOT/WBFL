// Makes the COM classes that the bonded reinforcement calculations use available to these tests.
//
// The test host has no manifest for WBFL's COM classes. The class objects of the DLLs next to this one are registered for this
// process only, so nothing is written to the registry and the tests can't use the classes of another build.

#include "pch.h"
#include "CppUnitTest.h"

#include <initguid.h>
#include <WBFLGenericBridge_i.c>
#include <WBFLGeometry_i.c>
#include <WBFLRCCapacity_i.c>
#include <WBFLTools_i.c>

#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
   struct ComClass
   {
      const CLSID* clsid;
      const wchar_t* dll;
   };

   const ComClass classes[] = {
      { &CLSID_Point2d, L"WBFLGeometry.dll" },
      { &CLSID_Point2dCollection, L"WBFLGeometry.dll" },
      { &CLSID_Point3d, L"WBFLGeometry.dll" },
      { &CLSID_Plane3d, L"WBFLGeometry.dll" },
      { &CLSID_Line2d, L"WBFLGeometry.dll" },
      { &CLSID_Vector2d, L"WBFLGeometry.dll" },
      { &CLSID_Rect, L"WBFLGeometry.dll" },
      { &CLSID_Rect2d, L"WBFLGeometry.dll" },
      { &CLSID_Size2d, L"WBFLGeometry.dll" },
      { &CLSID_GenericShape, L"WBFLGeometry.dll" },
      { &CLSID_GeomUtil, L"WBFLGeometry.dll" },
      { &CLSID_GeneralSection, L"WBFLRCCapacity.dll" },
      { &CLSID_GeneralSectionSolver, L"WBFLRCCapacity.dll" },
      { &CLSID_UnkArray, L"WBFLTools.dll" },
      { &CLSID_DblArray, L"WBFLTools.dll" },
      { &CLSID_WBFLErrorLog, L"WBFLTools.dll" },
      { &CLSID_Rebar, L"WBFLGenericBridge.dll" },
      { &CLSID_RebarSection, L"WBFLGenericBridge.dll" },
      { &CLSID_RebarSectionItem, L"WBFLGenericBridge.dll" },
   };

   std::vector<DWORD> cookies;
}

TEST_MODULE_INITIALIZE(RegisterComClasses)
{
   ::CoInitialize(nullptr);

   HMODULE hModule = nullptr;
   ::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&RegisterComClasses), &hModule);
   wchar_t path[MAX_PATH];
   ::GetModuleFileNameW(hModule, path, MAX_PATH);
   std::wstring folder(path);
   folder.erase(folder.find_last_of(L'\\') + 1);

   using GetClassObject = HRESULT(__stdcall*)(REFCLSID, REFIID, void**);
   for (const auto& c : classes)
   {
      HMODULE hDll = ::LoadLibraryExW((folder + c.dll).c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
      Assert::IsNotNull(hDll, c.dll);
      auto getClassObject = reinterpret_cast<GetClassObject>(::GetProcAddress(hDll, "DllGetClassObject"));
      Assert::IsTrue(getClassObject != nullptr, c.dll);
      CComPtr<IUnknown> factory;
      Assert::AreEqual(S_OK, getClassObject(*c.clsid, IID_IClassFactory, reinterpret_cast<void**>(&factory)), c.dll);
      DWORD cookie = 0;
      Assert::AreEqual(S_OK, ::CoRegisterClassObject(*c.clsid, factory, CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE, &cookie), c.dll);
      cookies.push_back(cookie);
   }
}

TEST_MODULE_CLEANUP(RevokeComClasses)
{
   for (DWORD cookie : cookies) ::CoRevokeClassObject(cookie);
   ::CoUninitialize();
}
