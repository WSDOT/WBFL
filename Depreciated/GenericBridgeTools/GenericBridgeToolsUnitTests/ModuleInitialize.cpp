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
   // Every class of the libraries that the tests, or the classes they test, can create, and the DLL that has it.
   struct ComClassEntry
   {
      const CLSID* clsid;
      const wchar_t* name;
      const wchar_t* dllName;
   };

   const ComClassEntry g_classesToRegister[] = {
      { &CLSID_StructuredLoad, L"StructuredLoad", L"WBFLTools.dll" },
      { &CLSID_StructuredSave, L"StructuredSave", L"WBFLTools.dll" },
      { &CLSID_StructuredSave2, L"StructuredSave2", L"WBFLTools.dll" },
      { &CLSID_StructuredLoad2, L"StructuredLoad2", L"WBFLTools.dll" },
      { &CLSID_WBFLErrorLog, L"WBFLErrorLog", L"WBFLTools.dll" },
      { &CLSID_ProgressMonitorWindow, L"ProgressMonitorWindow", L"WBFLTools.dll" },
      { &CLSID_LongArray, L"LongArray", L"WBFLTools.dll" },
      { &CLSID_IDArray, L"IDArray", L"WBFLTools.dll" },
      { &CLSID_IndexArray, L"IndexArray", L"WBFLTools.dll" },
      { &CLSID_DblArray, L"DblArray", L"WBFLTools.dll" },
      { &CLSID_BstrArray, L"BstrArray", L"WBFLTools.dll" },
      { &CLSID_UnkArray, L"UnkArray", L"WBFLTools.dll" },
      { &CLSID_LogFile, L"LogFile", L"WBFLTools.dll" },
      { &CLSID_Point2d, L"Point2d", L"WBFLGeometry.dll" },
      { &CLSID_Size2d, L"Size2d", L"WBFLGeometry.dll" },
      { &CLSID_Rect2d, L"Rect2d", L"WBFLGeometry.dll" },
      { &CLSID_Vector2d, L"Vector2d", L"WBFLGeometry.dll" },
      { &CLSID_Point2dCollection, L"Point2dCollection", L"WBFLGeometry.dll" },
      { &CLSID_LineSegment2d, L"LineSegment2d", L"WBFLGeometry.dll" },
      { &CLSID_Line2d, L"Line2d", L"WBFLGeometry.dll" },
      { &CLSID_ShapeProperties, L"ShapeProperties", L"WBFLGeometry.dll" },
      { &CLSID_PolyShape, L"PolyShape", L"WBFLGeometry.dll" },
      { &CLSID_Circle, L"Circle", L"WBFLGeometry.dll" },
      { &CLSID_Rect, L"Rect", L"WBFLGeometry.dll" },
      { &CLSID_Triangle, L"Triangle", L"WBFLGeometry.dll" },
      { &CLSID_PrecastBeam, L"PrecastBeam", L"WBFLGeometry.dll" },
      { &CLSID_PrecastBeam2, L"PrecastBeam2", L"WBFLGeometry.dll" },
      { &CLSID_NUBeam, L"NUBeam", L"WBFLGeometry.dll" },
      { &CLSID_NUDeckedIBeam, L"NUDeckedIBeam", L"WBFLGeometry.dll" },
      { &CLSID_PCIDeckedIBeam, L"PCIDeckedIBeam", L"WBFLGeometry.dll" },
      { &CLSID_BulbTee, L"BulbTee", L"WBFLGeometry.dll" },
      { &CLSID_BulbTee2, L"BulbTee2", L"WBFLGeometry.dll" },
      { &CLSID_TrafficBarrier, L"TrafficBarrier", L"WBFLGeometry.dll" },
      { &CLSID_Point3d, L"Point3d", L"WBFLGeometry.dll" },
      { &CLSID_LineSegment3d, L"LineSegment3d", L"WBFLGeometry.dll" },
      { &CLSID_Size3d, L"Size3d", L"WBFLGeometry.dll" },
      { &CLSID_Vector3d, L"Vector3d", L"WBFLGeometry.dll" },
      { &CLSID_Plane3d, L"Plane3d", L"WBFLGeometry.dll" },
      { &CLSID_Point3dCollection, L"Point3dCollection", L"WBFLGeometry.dll" },
      { &CLSID_GeomUtil, L"GeomUtil", L"WBFLGeometry.dll" },
      { &CLSID_CoordinateXform3d, L"CoordinateXform3d", L"WBFLGeometry.dll" },
      { &CLSID_CoordinateXform2d, L"CoordinateXform2d", L"WBFLGeometry.dll" },
      { &CLSID_CircularSegment, L"CircularSegment", L"WBFLGeometry.dll" },
      { &CLSID_PlateGirder, L"PlateGirder", L"WBFLGeometry.dll" },
      { &CLSID_UBeam, L"UBeam", L"WBFLGeometry.dll" },
      { &CLSID_UBeam2, L"UBeam2", L"WBFLGeometry.dll" },
      { &CLSID_MultiWeb, L"MultiWeb", L"WBFLGeometry.dll" },
      { &CLSID_MultiWeb2, L"MultiWeb2", L"WBFLGeometry.dll" },
      { &CLSID_CompositeShapeItem, L"CompositeShapeItem", L"WBFLGeometry.dll" },
      { &CLSID_CompositeShape, L"CompositeShape", L"WBFLGeometry.dll" },
      { &CLSID_VoidedSlab, L"VoidedSlab", L"WBFLGeometry.dll" },
      { &CLSID_VoidedSlab2, L"VoidedSlab2", L"WBFLGeometry.dll" },
      { &CLSID_BoxBeam, L"BoxBeam", L"WBFLGeometry.dll" },
      { &CLSID_DeckedSlabBeam, L"DeckedSlabBeam", L"WBFLGeometry.dll" },
      { &CLSID_GenericShape, L"GenericShape", L"WBFLGeometry.dll" },
      { &CLSID_BeamShapeFactory, L"BeamShapeFactory", L"WBFLGeometry.dll" },
      { &CLSID_ElasticProperties, L"ElasticProperties", L"WBFLGeometry.dll" },
      { &CLSID_MassProperties, L"MassProperties", L"WBFLGeometry.dll" },
      { &CLSID_CompositeBeam, L"CompositeBeam", L"WBFLGeometry.dll" },
      { &CLSID_CompositeSectionItemEx, L"CompositeSectionItemEx", L"WBFLGeometry.dll" },
      { &CLSID_CompositeSectionEx, L"CompositeSectionEx", L"WBFLGeometry.dll" },
      { &CLSID_Angle, L"Angle", L"WBFLCogo.dll" },
      { &CLSID_Direction, L"Direction", L"WBFLCogo.dll" },
      { &CLSID_CogoModel, L"CogoModel", L"WBFLCogo.dll" },
      { &CLSID_CogoEngine, L"CogoEngine", L"WBFLCogo.dll" },
      { &CLSID_ProfilePoint, L"ProfilePoint", L"WBFLCogo.dll" },
      { &CLSID_VerticalCurve, L"VerticalCurve", L"WBFLCogo.dll" },
      { &CLSID_CircularCurve, L"CircularCurve", L"WBFLCogo.dll" },
      { &CLSID_CompoundCurve, L"CompoundCurve", L"WBFLCogo.dll" },
      { &CLSID_CubicSpline, L"CubicSpline", L"WBFLCogo.dll" },
      { &CLSID_TransitionCurve, L"TransitionCurve", L"WBFLCogo.dll" },
      { &CLSID_ProfileSegment, L"ProfileSegment", L"WBFLCogo.dll" },
      { &CLSID_Profile, L"Profile", L"WBFLCogo.dll" },
      { &CLSID_Widening, L"Widening", L"WBFLCogo.dll" },
      { &CLSID_Superelevation, L"Superelevation", L"WBFLCogo.dll" },
      { &CLSID_SurfaceTemplateSegment, L"SurfaceTemplateSegment", L"WBFLCogo.dll" },
      { &CLSID_SurfaceTemplate, L"SurfaceTemplate", L"WBFLCogo.dll" },
      { &CLSID_Surface, L"Surface", L"WBFLCogo.dll" },
      { &CLSID_Alignment, L"Alignment", L"WBFLCogo.dll" },
      { &CLSID_PathSegment, L"PathSegment", L"WBFLCogo.dll" },
      { &CLSID_Path, L"Path", L"WBFLCogo.dll" },
      { &CLSID_AngleDisplayUnitFormatter, L"AngleDisplayUnitFormatter", L"WBFLCogo.dll" },
      { &CLSID_DirectionDisplayUnitFormatter, L"DirectionDisplayUnitFormatter", L"WBFLCogo.dll" },
      { &CLSID_Station, L"Station", L"WBFLCogo.dll" },
      { &CLSID_StationEquation, L"StationEquation", L"WBFLCogo.dll" },
      { &CLSID_SurfacePoint, L"SurfacePoint", L"WBFLCogo.dll" },
      { &CLSID_SurfaceProfile, L"SurfaceProfile", L"WBFLCogo.dll" },
      { &CLSID_PierLine, L"PierLine", L"WBFLCogo.dll" },
      { &CLSID_GirderLine, L"GirderLine", L"WBFLCogo.dll" },
      { &CLSID_DiaphragmLine, L"DiaphragmLine", L"WBFLCogo.dll" },
      { &CLSID_DeckBoundary, L"DeckBoundary", L"WBFLCogo.dll" },
      { &CLSID_SinglePierLineFactory, L"SinglePierLineFactory", L"WBFLCogo.dll" },
      { &CLSID_AlignmentOffsetLayoutLineFactory, L"AlignmentOffsetLayoutLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SimpleLayoutLineFactory, L"SimpleLayoutLineFactory", L"WBFLCogo.dll" },
      { &CLSID_UniformSpacingLayoutLineFactory, L"UniformSpacingLayoutLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SingleGirderLineFactory, L"SingleGirderLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SimpleGirderLineFactory, L"SimpleGirderLineFactory", L"WBFLCogo.dll" },
      { &CLSID_EqualSpacingDiaphragmLineFactory, L"EqualSpacingDiaphragmLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SingleDiaphragmLineFactory, L"SingleDiaphragmLineFactory", L"WBFLCogo.dll" },
      { &CLSID_ThroughPointDiaphragmLineFactory, L"ThroughPointDiaphragmLineFactory", L"WBFLCogo.dll" },
      { &CLSID_SimpleDeckBoundaryFactory, L"SimpleDeckBoundaryFactory", L"WBFLCogo.dll" },
      { &CLSID_BridgeGeometry, L"BridgeGeometry", L"WBFLCogo.dll" },
      { &CLSID_Rebar, L"Rebar", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarSectionItem, L"RebarSectionItem", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarSection, L"RebarSection", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarRowFacePattern, L"RebarRowFacePattern", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarRowPattern, L"RebarRowPattern", L"WBFLGenericBridge.dll" },
      { &CLSID_CrossBeamRebarPattern, L"CrossBeamRebarPattern", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarLayout, L"RebarLayout", L"WBFLGenericBridge.dll" },
      { &CLSID_FixedLengthRebarLayoutItem, L"FixedLengthRebarLayoutItem", L"WBFLGenericBridge.dll" },
      { &CLSID_BridgeDeckRebarPattern, L"BridgeDeckRebarPattern", L"WBFLGenericBridge.dll" },
      { &CLSID_BridgeDeckRebarLayoutItem, L"BridgeDeckRebarLayoutItem", L"WBFLGenericBridge.dll" },
      { &CLSID_NegativeMomentBridgeDeckRebarLayoutItem, L"NegativeMomentBridgeDeckRebarLayoutItem", L"WBFLGenericBridge.dll" },
      { &CLSID_RebarFactory, L"RebarFactory", L"WBFLGenericBridge.dll" },
      { &CLSID_GenericBridge, L"GenericBridge", L"WBFLGenericBridge.dll" },
      { &CLSID_BridgePier, L"BridgePier", L"WBFLGenericBridge.dll" },
      { &CLSID_PierCollection, L"PierCollection", L"WBFLGenericBridge.dll" },
      { &CLSID_SuperstructureMember, L"SuperstructureMember", L"WBFLGenericBridge.dll" },
      { &CLSID_FlangedGirderEndBlockSegment, L"FlangedGirderEndBlockSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_VoidedSlabEndBlockSegment, L"VoidedSlabEndBlockSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_DeckedSlabBeamEndBlockSegment, L"DeckedSlabBeamEndBlockSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_BoxBeamEndBlockSegment, L"BoxBeamEndBlockSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_UGirderSection2EndBlockSegment, L"UGirderSection2EndBlockSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_TaperedGirderSegment, L"TaperedGirderSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_ThickenedFlangeBulbTeeSegment, L"ThickenedFlangeBulbTeeSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_PrismaticSegment, L"PrismaticSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_PrismaticSuperstructureMemberSegment, L"PrismaticSuperstructureMemberSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_FlangedSplicedGirderSegment, L"FlangedSplicedGirderSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_USplicedGirderSegment, L"USplicedGirderSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_NUSplicedGirderSegment, L"NUSplicedGirderSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_SegmentItem, L"SegmentItem", L"WBFLGenericBridge.dll" },
      { &CLSID_FilteredSegmentCollection, L"FilteredSegmentCollection", L"WBFLGenericBridge.dll" },
      { &CLSID_SuperstructureMemberCollection, L"SuperstructureMemberCollection", L"WBFLGenericBridge.dll" },
      { &CLSID_Column, L"Column", L"WBFLGenericBridge.dll" },
      { &CLSID_ColumnLayout, L"ColumnLayout", L"WBFLGenericBridge.dll" },
      { &CLSID_BearingLayout, L"BearingLayout", L"WBFLGenericBridge.dll" },
      { &CLSID_BasicCrossBeam, L"BasicCrossBeam", L"WBFLGenericBridge.dll" },
      { &CLSID_ScallopedCrossBeam, L"ScallopedCrossBeam", L"WBFLGenericBridge.dll" },
      { &CLSID_PointDefinedCrossBeam, L"PointDefinedCrossBeam", L"WBFLGenericBridge.dll" },
      { &CLSID_Pier, L"Pier", L"WBFLGenericBridge.dll" },
      { &CLSID_Material, L"Material", L"WBFLGenericBridge.dll" },
      { &CLSID_CastingRegion, L"CastingRegion", L"WBFLGenericBridge.dll" },
      { &CLSID_CastingRegions, L"CastingRegions", L"WBFLGenericBridge.dll" },
      { &CLSID_CastSlab, L"CastSlab", L"WBFLGenericBridge.dll" },
      { &CLSID_AlignmentOffsetStrategy, L"AlignmentOffsetStrategy", L"WBFLGenericBridge.dll" },
      { &CLSID_EdgePathStrategy, L"EdgePathStrategy", L"WBFLGenericBridge.dll" },
      { &CLSID_PrecastSlab, L"PrecastSlab", L"WBFLGenericBridge.dll" },
      { &CLSID_OverlaySlab, L"OverlaySlab", L"WBFLGenericBridge.dll" },
      { &CLSID_FlangedGirderSection, L"FlangedGirderSection", L"WBFLGenericBridge.dll" },
      { &CLSID_FlangedGirderSection2, L"FlangedGirderSection2", L"WBFLGenericBridge.dll" },
      { &CLSID_BulbTeeSection, L"BulbTeeSection", L"WBFLGenericBridge.dll" },
      { &CLSID_MultiWebSection, L"MultiWebSection", L"WBFLGenericBridge.dll" },
      { &CLSID_MultiWebSection2, L"MultiWebSection2", L"WBFLGenericBridge.dll" },
      { &CLSID_NUGirderSection, L"NUGirderSection", L"WBFLGenericBridge.dll" },
      { &CLSID_UGirderSection, L"UGirderSection", L"WBFLGenericBridge.dll" },
      { &CLSID_UGirderSection2, L"UGirderSection2", L"WBFLGenericBridge.dll" },
      { &CLSID_VoidedSlabSection, L"VoidedSlabSection", L"WBFLGenericBridge.dll" },
      { &CLSID_VoidedSlabSection2, L"VoidedSlabSection2", L"WBFLGenericBridge.dll" },
      { &CLSID_DeckedSlabBeamSection, L"DeckedSlabBeamSection", L"WBFLGenericBridge.dll" },
      { &CLSID_BoxBeamSection, L"BoxBeamSection", L"WBFLGenericBridge.dll" },
      { &CLSID_GenericBarrier, L"GenericBarrier", L"WBFLGenericBridge.dll" },
      { &CLSID_FShapeBarrier, L"FShapeBarrier", L"WBFLGenericBridge.dll" },
      { &CLSID_SidewalkBarrier, L"SidewalkBarrier", L"WBFLGenericBridge.dll" },
      { &CLSID_LinearTendonSegment, L"LinearTendonSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_ParabolicTendonSegment, L"ParabolicTendonSegment", L"WBFLGenericBridge.dll" },
      { &CLSID_Tendon, L"Tendon", L"WBFLGenericBridge.dll" },
      { &CLSID_OffsetTendon, L"OffsetTendon", L"WBFLGenericBridge.dll" },
      { &CLSID_TendonCollection, L"TendonCollection", L"WBFLGenericBridge.dll" },
      { &CLSID_PrestressingStrand, L"PrestressingStrand", L"WBFLGenericBridge.dll" },
      { &CLSID_NUDeckedBulbTeeSection, L"NUDeckedBulbTeeSection", L"WBFLGenericBridge.dll" },
      { &CLSID_PCIDeckedBulbTeeSection, L"PCIDeckedBulbTeeSection", L"WBFLGenericBridge.dll" },
      { &CLSID_SimpleHaunchDepthFunction, L"SimpleHaunchDepthFunction", L"WBFLGenericBridge.dll" },
      { &CLSID_CompositeHaunchDepthFunction, L"CompositeHaunchDepthFunction", L"WBFLGenericBridge.dll" },
      { &CLSID_FlexRebarLayoutItem, L"FlexRebarLayoutItem", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_EffectiveFlangeWidthDetails, L"EffectiveFlangeWidthDetails", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_EffectiveFlangeWidthTool, L"EffectiveFlangeWidthTool", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_SectionCutTool, L"SectionCutTool", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_PrecastGirder, L"PrecastGirder", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_BridgeGeometryTool, L"BridgeGeometryTool", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandGridModel, L"StrandGridModel", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandPointModel, L"StrandPointModel", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandGrid, L"StrandGrid", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_StrandFillTool, L"StrandFillTool", L"WBFLGenericBridgeTools.dll" },
      { &CLSID_BridgeDeckRebarLayout, L"BridgeDeckRebarLayout", L"WBFLGenericBridgeTools.dll" },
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
      const HRESULT hr = getClassObject(clsid, IID_IClassFactory, reinterpret_cast<void**>(&factory));
      if (hr == CLASS_E_CLASSNOTAVAILABLE) return; // only in the type library
      Assert::AreEqual(S_OK, hr, dllPath.c_str());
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
