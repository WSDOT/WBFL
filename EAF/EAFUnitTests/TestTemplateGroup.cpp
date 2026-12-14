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

// Tests for CEAFTemplateGroup::FindGroup, which searches the whole tree of template groups.

#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\EAFTemplateGroup.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace EAFUnitTests
{
   namespace
   {
      CEAFTemplateGroup* NewGroup(LPCTSTR name)
      {
         auto* pGroup = new CEAFTemplateGroup;
         pGroup->SetGroupName(name);
         return pGroup;
      }
   }

   TEST_CLASS(TestTemplateGroup)
   {
   public:
      // root -> A -> B -> C, and root -> D
      TEST_METHOD(FindGroup_ReturnsTheMatchingGroupAtEveryLevel)
      {
         CEAFTemplateGroup root;
         auto* A = NewGroup(_T("A"));
         auto* B = NewGroup(_T("B"));
         auto* C = NewGroup(_T("C"));
         auto* D = NewGroup(_T("D"));
         root.AddGroup(A);
         root.AddGroup(D);
         A->AddGroup(B);
         B->AddGroup(C);

         Assert::IsTrue(root.FindGroup(_T("A")) == A);
         Assert::IsTrue(root.FindGroup(_T("B")) == B);
         Assert::IsTrue(root.FindGroup(_T("C")) == C);
         Assert::IsTrue(root.FindGroup(_T("D")) == D);
         Assert::IsTrue(A->FindGroup(_T("C")) == C);
         Assert::IsNull(root.FindGroup(_T("X")));

         const CEAFTemplateGroup& croot = root;
         Assert::IsTrue(croot.FindGroup(_T("B")) == B);
         Assert::IsTrue(croot.FindGroup(_T("C")) == C);
         Assert::IsNull(croot.FindGroup(_T("X")));
      }
   };
}
