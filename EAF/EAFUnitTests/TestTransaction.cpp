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

#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace EAFUnitTests
{
	class TestTxn : public WBFL::EAF::Transaction
	{
	public:
		virtual std::unique_ptr<WBFL::EAF::Transaction> CreateClone() const override { return std::make_unique<TestTxn>(); }
		virtual std::_tstring Name() const override { return _T("TestTxn"); }
	};

	TEST_CLASS(TestTransaction)
	{
	public:
		
		TEST_METHOD(Test)
		{
			TestTxn txn;
			Assert::IsTrue(txn.Execute());
			Assert::IsFalse(txn.IsRepeatable());
			Assert::IsFalse(txn.IsUndoable());
			Assert::AreEqual(_T("TestTxn"), txn.Name().c_str());

			std::_tostringstream os;
			txn.Log(os);
			Assert::AreEqual(_T("TestTxn"), os.str().c_str());


			auto clone = txn.CreateClone();
			Assert::IsTrue(clone->Execute());
			Assert::IsFalse(clone->IsRepeatable());
			Assert::IsFalse(clone->IsUndoable());
			Assert::AreEqual(_T("TestTxn"), clone->Name().c_str());
		}
	};
}
