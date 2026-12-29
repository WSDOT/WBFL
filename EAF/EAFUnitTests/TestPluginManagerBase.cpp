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

// Tests for PluginManagerBase's index access.

#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <EAF\PluginManagerBase.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace EAFUnitTests
{
   namespace
   {
      struct FakeParent {};
      struct FakePlugin
      {
         int nInit = 0;
         bool Init(FakeParent*) { nInit++; return true; }
      };
   }

   TEST_CLASS(TestPluginManagerBase)
   {
   public:
      TEST_METHOD(ADuplicatePluginIsIgnored)
      {
         const CLSID clsid = { 0x5d1c7a42, 0x0b7e, 0x4f0e, { 0x9a, 0x11, 0x3c, 0x52, 0x8e, 0x61, 0x7d, 0x04 } };
         WBFL::EAF::PluginManagerBase<FakePlugin, FakeParent> mgr;
         auto first = std::make_shared<FakePlugin>();
         auto second = std::make_shared<FakePlugin>();
         Assert::IsTrue(mgr.AddPlugin(clsid, first));
         Assert::IsFalse(mgr.AddPlugin(clsid, second));
         Assert::AreEqual((IndexType)1, mgr.GetPluginCount());
         Assert::IsTrue(mgr.FindPlugin(clsid) == first);
         Assert::AreEqual(1, first->nInit);
         Assert::AreEqual(0, second->nInit);
      }

      TEST_METHOD(GetPlugin_Empty_Precondition)
      {
         WBFL::EAF::PluginManagerBase<FakePlugin, FakeParent> mgr;
         Assert::AreEqual((IndexType)0, mgr.GetPluginCount());

         auto e = ExpectThrow<XProgrammingError>([&] { mgr.GetPlugin((IndexType)0); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }
   };
}
