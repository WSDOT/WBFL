// ModuleInitialize.cpp : module-wide test setup/teardown.
//
// This DLL is loaded into a foreign host process (e.g. testhost.exe under Visual
// Studio Test Explorer / vstest.console), which has no knowledge of WBFL's COM
// classes: they are normally activated either via traditional (machine-wide,
// admin-required) registry registration, or via a regfree-COM manifest embedded
// in a controlling EXE (as the legacy CogoTest.exe console app does). Neither
// applies to a DLL hosted inside an arbitrary test-runner process. Instead, this
// file registers the small set of CLSIDs this test project actually uses
// (including transitive dependencies from other WBFL DLLs) for this
// process only (CoRegisterClassObject), from the DLLs beside this one. Nothing is written to
// the registry, and the DLLs of another build are never used.
//
// CogoTest's ported tests have no connection-point event sinks (unlike Fem2d's),
// so this uses plain STA CoInitialize, following Depreciated\RCCapacity\RCCapacityUnitTests\ModuleSetup.cpp
// rather than Depreciated\Fem2d\Fem2dUnitTests\ModuleInitialize.cpp's MTA variant.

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
      { &CLSID_Angle,          L"Angle",          L"WBFLCogo.dll" },
      { &CLSID_Direction,      L"Direction",      L"WBFLCogo.dll" },
      { &CLSID_Station,        L"Station",        L"WBFLCogo.dll" },
      { &CLSID_CircularCurve,  L"CircularCurve",  L"WBFLCogo.dll" },
      { &CLSID_CompoundCurve,  L"CompoundCurve",  L"WBFLCogo.dll" },
      { &CLSID_TransitionCurve,L"TransitionCurve",L"WBFLCogo.dll" },
      { &CLSID_VerticalCurve,  L"VerticalCurve",  L"WBFLCogo.dll" },
      { &CLSID_CubicSpline,    L"CubicSpline",    L"WBFLCogo.dll" },
      { &CLSID_Alignment,      L"Alignment",      L"WBFLCogo.dll" },
      { &CLSID_Profile,        L"Profile",        L"WBFLCogo.dll" },
      { &CLSID_ProfilePoint,   L"ProfilePoint",   L"WBFLCogo.dll" },
      { &CLSID_CogoModel,      L"CogoModel",      L"WBFLCogo.dll" },
      { &CLSID_CogoEngine,     L"CogoEngine",     L"WBFLCogo.dll" },
      { &CLSID_PathSegment,    L"PathSegment",    L"WBFLCogo.dll" },
      { &CLSID_ProfileSegment, L"ProfileSegment", L"WBFLCogo.dll" },
      { &CLSID_Surface,        L"Surface",        L"WBFLCogo.dll" },
      { &CLSID_Superelevation, L"Superelevation", L"WBFLCogo.dll" },
      { &CLSID_Widening,       L"Widening",       L"WBFLCogo.dll" },
      { &CLSID_AngleDisplayUnitFormatter,     L"AngleDisplayUnitFormatter",     L"WBFLCogo.dll" },
      { &CLSID_DirectionDisplayUnitFormatter, L"DirectionDisplayUnitFormatter", L"WBFLCogo.dll" },
      { &CLSID_BridgeGeometry, L"BridgeGeometry", L"WBFLCogo.dll" },
      { &CLSID_SinglePierLineFactory,            L"SinglePierLineFactory",            L"WBFLCogo.dll" },
      { &CLSID_AlignmentOffsetLayoutLineFactory, L"AlignmentOffsetLayoutLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SimpleGirderLineFactory,          L"SimpleGirderLineFactory",          L"WBFLCogo.dll" },
      { &CLSID_UniformSpacingLayoutLineFactory,  L"UniformSpacingLayoutLineFactory",  L"WBFLCogo.dll" },
      { &CLSID_EqualSpacingDiaphragmLineFactory, L"EqualSpacingDiaphragmLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SingleDiaphragmLineFactory,       L"SingleDiaphragmLineFactory",       L"WBFLCogo.dll" },
      { &CLSID_ThroughPointDiaphragmLineFactory, L"ThroughPointDiaphragmLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SimpleDeckBoundaryFactory,        L"SimpleDeckBoundaryFactory",        L"WBFLCogo.dll" },
      { &CLSID_DblArray,       L"DblArray",       L"WBFLTools.dll" },
      { &CLSID_Point2d,        L"Point2d",        L"WBFLGeometry.dll" },
      { &CLSID_Point2dCollection, L"Point2dCollection", L"WBFLGeometry.dll" },
      { &CLSID_Size2d,         L"Size2d",         L"WBFLGeometry.dll" },
      { &CLSID_Vector2d,       L"Vector2d",       L"WBFLGeometry.dll" },
      { &CLSID_Line2d,         L"Line2d",         L"WBFLGeometry.dll" },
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
