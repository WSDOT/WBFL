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

// Tests for the ComponentManager's manifest: the component records written by Save must be read
// back by Load unchanged (name, CLSID, DLL path and categories).

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\ComponentManager.h>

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
   }

   TEST_CLASS(TestComponentManager)
   {
   public:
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

      TEST_METHOD(Save_Throws_WhenTheFileCantBeOpened)
      {
         TCHAR dir[MAX_PATH];
         ::GetTempPath(MAX_PATH, dir);
         std::_tstring manifest = std::_tstring(dir) + _T("EAFUnitTests_NoSuchFolder\\Test.Manifest");

         ComponentManager mgr;
         mgr.RegisterComponent(_T("Component A"), CLSID_ComponentA, _T("ComponentA.dll"));
         Assert::ExpectException<std::runtime_error>([&]() { mgr.Save(manifest); });
      }
   };
}
