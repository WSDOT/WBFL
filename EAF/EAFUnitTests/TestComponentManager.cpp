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

// Tests for the ComponentManager: the component records written by Save must be read back by Load
// unchanged (name, CLSID, DLL path and categories); manifests that can't be used throw XComponent;
// looking up a CLSID that isn't registered. Also that a module isn't used after its DLL was unloaded.

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\ComponentManager.h>
#include <EAF\ComponentModule.h>
#include <System\XProgrammingError.h>
#include <System\ExpectThrow.h>
#include <System\LogSinks.h>
#include <fstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;

namespace EAFUnitTests
{
   namespace
   {
      // {7C1B9D2F-4A6E-4F3B-8D72-2B3C4D5E6F01}
      const CLSID CLSID_ComponentA = { 0x7c1b9d2f, 0x4a6e, 0x4f3b, { 0x8d, 0x72, 0x2b, 0x3c, 0x4d, 0x5e, 0x6f, 0x01 } };
      // {7C1B9D2F-4A6E-4F3B-8D72-2B3C4D5E6F02}
      const CLSID CLSID_ComponentB = { 0x7c1b9d2f, 0x4a6e, 0x4f3b, { 0x8d, 0x72, 0x2b, 0x3c, 0x4d, 0x5e, 0x6f, 0x02 } };
      // {7C1B9D2F-4A6E-4F3B-8D72-2B3C4D5E6F11}
      const CATID CATID_Category1 = { 0x7c1b9d2f, 0x4a6e, 0x4f3b, { 0x8d, 0x72, 0x2b, 0x3c, 0x4d, 0x5e, 0x6f, 0x11 } };
      // {7C1B9D2F-4A6E-4F3B-8D72-2B3C4D5E6F12}
      const CATID CATID_Category2 = { 0x7c1b9d2f, 0x4a6e, 0x4f3b, { 0x8d, 0x72, 0x2b, 0x3c, 0x4d, 0x5e, 0x6f, 0x12 } };

      // A temporary file with the given text, deleted at the end of the test
      struct TempManifest
      {
         explicit TempManifest(const char* text)
         {
            TCHAR dir[MAX_PATH], name[MAX_PATH];
            ::GetTempPath(MAX_PATH, dir);
            ::GetTempFileName(dir, _T("eaf"), 0, name);
            Path = name;
            std::ofstream(Path) << text;
         }
         ~TempManifest() { ::DeleteFile(Path.c_str()); }
         std::_tstring Path;
      };
   }

   TEST_CLASS(TestComponentManager)
   {
   public:
      TEST_METHOD(TheDllOfAComponent_IsFoundInASearchFolder)
      {
         // Without an EAF application, as in a program without windows, the program tells where the plug-ins are. The file isn't a
         // DLL, so the component can't be created, and the log tells which file was tried.
         TempManifest file("not a DLL");
         const std::filesystem::path path(file.Path);
         ComponentManager mgr;
         mgr.RegisterComponent(_T("Component A"), CLSID_ComponentA, path.filename().wstring());

         const auto triedTheFile = [&]
         {
            const auto capture = std::make_shared<WBFL::System::CaptureLogSink>();
            WBFL::System::Logger::AddSink(capture);
            const auto component = mgr.CreateComponent(CLSID_ComponentA);
            WBFL::System::Logger::Reset();
            Assert::IsNull(component.get());
            for (const auto& record : capture->GetRecords())
            {
               if (record.GetMessage().find(std::filesystem::absolute(path).wstring()) != std::_tstring::npos) return true;
            }
            return false;
         };

         Assert::IsFalse(triedTheFile());
         mgr.AddSearchFolder(path.parent_path() / L"There is no such folder");
         mgr.AddSearchFolder(path.parent_path());
         mgr.AddSearchFolder(path.parent_path()); // again does nothing
         Assert::IsTrue(triedTheFile());
      }

      TEST_METHOD(SaveAndLoad_RoundTripsTheManifest)
      {
         TCHAR dir[MAX_PATH], name[MAX_PATH];
         ::GetTempPath(MAX_PATH, dir);
         ::GetTempFileName(dir, _T("eaf"), 0, name);
         std::_tstring manifest(name); // an absolute path, so Load doesn't look in the application's folder

         {
            ComponentManager mgr;
            mgr.RegisterComponent(_T("Component A"), CLSID_ComponentA, _T("C:\\Program Files\\Test App\\Component A.dll"), std::vector<CATID>{ CATID_Category1, CATID_Category2 });
            mgr.RegisterComponent(_T("Component B"), CLSID_ComponentB, _T("ComponentB.dll")); // no category
            mgr.Save(manifest);
         }

         ComponentManager mgr;
         mgr.Load(manifest);
         ::DeleteFile(manifest.c_str());

         const auto& a = mgr.GetComponent(CLSID_ComponentA);
         Assert::AreEqual(std::_tstring(_T("Component A")), a.name);
         Assert::AreEqual(std::_tstring(_T("C:\\Program Files\\Test App\\Component A.dll")), a.dll);
         Assert::AreEqual((size_t)2, a.categories.size());
         Assert::IsTrue(a.categories[0] == CATID_Category1);
         Assert::IsTrue(a.categories[1] == CATID_Category2);

         const auto& b = mgr.GetComponent(CLSID_ComponentB);
         Assert::AreEqual(std::_tstring(_T("Component B")), b.name);
         Assert::AreEqual(std::_tstring(_T("ComponentB.dll")), b.dll);
         Assert::IsTrue(b.categories.empty());

         auto category2 = mgr.GetComponents(CATID_Category2);
         Assert::AreEqual((size_t)1, category2.size());
         Assert::IsTrue(category2.front().clsid == CLSID_ComponentA);
      }

      TEST_METHOD(SaveAndLoad_KeepsNonAsciiNamesAndPaths)
      {
         TCHAR dir[MAX_PATH], name[MAX_PATH];
         ::GetTempPath(MAX_PATH, dir);
         ::GetTempFileName(dir, _T("eaf"), 0, name);
         std::_tstring manifest(name);

         std::_tstring componentName(_T("Br\u00FCcke \u00E9tude \u65E5\u672C")); // not representable in one ANSI code page
         std::_tstring dll(_T("C:\\Ing\u00E9nierie\\\u65E5\u672C.dll"));
         {
            ComponentManager mgr;
            mgr.RegisterComponent(componentName.c_str(), CLSID_ComponentA, dll.c_str());
            mgr.Save(manifest);
         }

         ComponentManager mgr;
         mgr.Load(manifest);
         ::DeleteFile(manifest.c_str());

         const auto& a = mgr.GetComponent(CLSID_ComponentA);
         Assert::AreEqual(componentName, a.name);
         Assert::AreEqual(dll, a.dll);
      }

      TEST_METHOD(Load_Throws_ForABadClsid)
      {
         TempManifest manifest("{ \"Component\": { \"Name\": \"A\", \"CLSID\": \"not a CLSID\", \"dll\": \"A.dll\" } }");
         ComponentManager mgr;
         Assert::IsTrue(XComponent::Reason::ManifestInvalid == WBFL::System::ExpectThrow<XComponent>([&]() { mgr.Load(manifest.Path); }).GetReasonCode());
      }

      TEST_METHOD(Save_Throws_WhenTheFileCantBeOpened)
      {
         TCHAR dir[MAX_PATH];
         ::GetTempPath(MAX_PATH, dir);
         std::_tstring manifest = std::_tstring(dir) + _T("EAFUnitTests_NoSuchFolder\\Test.Manifest");

         ComponentManager mgr;
         mgr.RegisterComponent(_T("Component A"), CLSID_ComponentA, _T("ComponentA.dll"));
         Assert::IsTrue(XComponent::Reason::ManifestNotWritable == WBFL::System::ExpectThrow<XComponent>([&]() { mgr.Save(manifest); }).GetReasonCode());
      }

      TEST_METHOD(Load_Throws_WhenTheFileIsMissing)
      {
         TCHAR dir[MAX_PATH];
         ::GetTempPath(MAX_PATH, dir);
         std::_tstring manifest = std::_tstring(dir) + _T("EAFUnitTests_NoSuchFolder\\Test.Manifest");

         ComponentManager mgr;
         Assert::IsTrue(XComponent::Reason::ManifestNotFound == WBFL::System::ExpectThrow<XComponent>([&]() { mgr.Load(manifest); }).GetReasonCode());
      }

      TEST_METHOD(Load_Throws_WhenTheFileIsntJson)
      {
         TempManifest manifest("this isn't JSON {");
         ComponentManager mgr;
         auto e = WBFL::System::ExpectThrow<XComponent>([&]() { mgr.Load(manifest.Path); });
         Assert::IsTrue(XComponent::Reason::ManifestInvalid == e.GetReasonCode());
         Assert::IsTrue(e.GetCause() != nullptr); // the parser's error
      }

      TEST_METHOD(Load_Throws_ForAnUnknownEntry)
      {
         TempManifest manifest("{ \"Something\": \"else\" }");
         ComponentManager mgr;
         Assert::IsTrue(XComponent::Reason::ManifestInvalid == WBFL::System::ExpectThrow<XComponent>([&]() { mgr.Load(manifest.Path); }).GetReasonCode());
      }

      TEST_METHOD(FindComponent_ReturnsNull_WhenNotRegistered)
      {
         ComponentManager mgr;
         mgr.RegisterComponent(_T("Component A"), CLSID_ComponentA, _T("ComponentA.dll"), std::vector<CATID>{ CATID_Category1 });

         Assert::IsNotNull(mgr.FindComponent(CLSID_ComponentA));
         Assert::IsNull(mgr.FindComponent(CLSID_ComponentB));

         Assert::IsTrue(mgr.IsClassOfCategory(CLSID_ComponentA, CATID_Category1));
         Assert::IsFalse(mgr.IsClassOfCategory(CLSID_ComponentA, CATID_Category2));
         Assert::IsFalse(mgr.IsClassOfCategory(CLSID_ComponentB, CATID_Category1)); // not registered: not of any category

         Assert::IsNull(mgr.CreateComponent(CLSID_ComponentB).get()); // a plug-in that isn't installed
      }

      TEST_METHOD(GetComponent_RequiresARegisteredComponent)
      {
         ComponentManager mgr;
         auto e = WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&]() { mgr.GetComponent(CLSID_ComponentB); });
         Assert::IsTrue(WBFL::System::XProgrammingError::Reason::NotFound == e.GetReasonCode());
      }

      TEST_METHOD(ComponentModule_IsntUsedAfterTerm)
      {
         class TestObject : public ComponentObject {};
         OBJMAP_ENTRY objects[] = { { &CLSID_ComponentA, create_object_fn<TestObject> }, { nullptr, [] { return nullptr; } } };

         auto module = std::make_unique<ComponentModule>();
         module->Init(objects);
         Assert::IsNotNull(ComponentModuleMgr::CreateClassObject(CLSID_ComponentA).get());

         // a DLL that is unloaded: the module manager must not use its module any more
         module->Term();
         module.reset();
         Assert::IsNull(ComponentModuleMgr::CreateClassObject(CLSID_ComponentA).get());
      }
   };
}
