#include "pch.h"
#include "CppUnitTest.h"
#include <System/CheckedRead.h>
#include <System/XmlMutator.h>
#include <System/StructuredLoadXml.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestRebarPool)
	{
	public:
		
		TEST_METHOD(Test)
		{
			std::vector<WBFL::Materials::Rebar::Size> sizes{WBFL::Materials::Rebar::Size::bs3, WBFL::Materials::Rebar::Size::bs4, WBFL::Materials::Rebar::Size::bs5, WBFL::Materials::Rebar::Size::bs6, WBFL::Materials::Rebar::Size::bs7, WBFL::Materials::Rebar::Size::bs8, WBFL::Materials::Rebar::Size::bs9, WBFL::Materials::Rebar::Size::bs10, WBFL::Materials::Rebar::Size::bs11, WBFL::Materials::Rebar::Size::bs14, WBFL::Materials::Rebar::Size::bs18};
			std::vector<WBFL::Materials::Rebar::Type> types{WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Type::A706, WBFL::Materials::Rebar::Type::A1035};
			std::vector<WBFL::Materials::Rebar::Grade> grades{WBFL::Materials::Rebar::Grade::Grade40, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Grade::Grade75, WBFL::Materials::Rebar::Grade::Grade80, WBFL::Materials::Rebar::Grade100, WBFL::Materials::Rebar::Grade::Grade120};

			auto pool = RebarPool::GetInstance();

			for (auto type : types)
			{
				for (auto grade : grades)
				{
					for (auto size : sizes)
					{
						const auto* rebar = pool->FindRebar(type, grade, size);
						auto key = pool->GetRebarKey(rebar);
						const auto* same_rebar = pool->FindRebar(key);
						Assert::IsTrue(rebar == same_rebar);
					}
				}
			}
		}

		TEST_METHOD(GetRebar_KnownBar_SameAsFindRebar)
		{
			auto pool = RebarPool::GetInstance();
			const auto* found = pool->FindRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs5);
			Assert::IsNotNull(found);
			Assert::IsTrue(found == pool->GetRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bs5));
			Assert::IsTrue(found == pool->GetRebar(pool->GetRebarKey(found)));
		}

		TEST_METHOD(FindRebar_UnknownKey_ReturnsNull)
		{
			Assert::IsNull(RebarPool::GetInstance()->FindRebar(-12345));
		}

		TEST_METHOD(GetRebar_UnknownKey_Precondition)
		{
			auto e = ExpectThrow<XProgrammingError>([] { RebarPool::GetInstance()->GetRebar(-12345); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(GetRebar_NoSuchBar_Precondition)
		{
			// the pool has no bar of size bsNone
			auto e = ExpectThrow<XProgrammingError>([] { RebarPool::GetInstance()->GetRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade::Grade60, WBFL::Materials::Rebar::Size::bsNone); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
		}

		TEST_METHOD(FindOldRebar)
		{
			std::vector<Int32> old_keys{-1, 0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 18};
			std::vector<WBFL::Materials::Rebar::Size> sizes{WBFL::Materials::Rebar::Size::bsNone, WBFL::Materials::Rebar::Size::bsNone, WBFL::Materials::Rebar::Size::bs3, WBFL::Materials::Rebar::Size::bs4, WBFL::Materials::Rebar::Size::bs5, WBFL::Materials::Rebar::Size::bs6, WBFL::Materials::Rebar::Size::bs7, WBFL::Materials::Rebar::Size::bs8, WBFL::Materials::Rebar::Size::bs9, WBFL::Materials::Rebar::Size::bs10, WBFL::Materials::Rebar::Size::bs11, WBFL::Materials::Rebar::Size::bs14, WBFL::Materials::Rebar::Size::bs18};

			auto key_iter = old_keys.begin();
			auto end = old_keys.end();
			auto size_iter = sizes.begin();
			for (; key_iter != end; key_iter++, size_iter++)
			{
				auto bar = RebarPool::FindOldRebar(*key_iter);
				Assert::IsTrue(bar.has_value());
				Assert::IsTrue(bar->Grade == WBFL::Materials::Rebar::Grade::Grade60);
				Assert::IsTrue(bar->Type == WBFL::Materials::Rebar::Type::A615);
				Assert::IsTrue(bar->Size == *size_iter);
			}

			// every other key is unknown, also the size codes of newer files
			for (Int32 key = -5; key <= 5000; key++)
			{
				bool bKnown = std::find(old_keys.begin(), old_keys.end(), key) != old_keys.end();
				Assert::AreEqual(bKnown, RebarPool::FindOldRebar(key).has_value());
			}
		}

		TEST_METHOD(ReadOldRebar)
		{
			auto read = [](const std::string& body)
			{
				auto stream = WBFL::System::CreateMemoryStream("<?xml version=\"1.0\"?>\n<ShearZones version=\"2\">" + body + "</ShearZones>");
				WBFL::System::StructuredLoadXml load;
				load.BeginLoad(stream.get());
				WBFL::System::BeginRequiredUnit(&load, _T("ShearZones"));
				return RebarPool::ReadOldRebar(&load, _T("BarSize"));
			};
			using Rebar = WBFL::Materials::Rebar;
			using WBFL::System::XStructuredLoad;

			auto bar = read("<BarSize>5</BarSize>");
			Assert::IsTrue(bar.Size == Rebar::Size::bs5 && bar.Type == Rebar::Type::A615 && bar.Grade == Rebar::Grade::Grade60);
			Assert::IsTrue(read("<BarSize>-1</BarSize>").Size == Rebar::Size::bsNone);

			// an unknown bar: the error says which property and value
			auto e = ExpectThrow<XStructuredLoad>([&] { read("<BarSize>12</BarSize>"); });
			Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::BadValue);
			auto field = [&e](LPCTSTR name) { for (const auto& f : e.GetContext()) { if (f.Name == name) return f.Value; } return std::_tstring(); };
			Assert::AreEqual(std::_tstring(_T("BarSize")), field(_T("property")));
			Assert::AreEqual(std::_tstring(_T("12")), field(_T("text")));

			// the property isn't there
			e = ExpectThrow<XStructuredLoad>([&] { read("<Other>5</Other>"); });
			Assert::IsTrue(e.GetReasonCode() == XStructuredLoad::Reason::MissingProperty);
		}
	};
}
