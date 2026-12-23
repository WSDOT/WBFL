#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestTokenizer)
	{
	public:
		
		TEST_METHOD(Test)
		{
			Tokenizer t(_T(","));
			t.push_back(_T("30.0,40.0,50.0"));
			std::vector<std::_tstring> expected{_T("30.0"), _T("40.0"), _T("50.0")};
			std::vector<Float64> expected_double{30.0, 40.0, 50.0};
			std::vector<long> expected_long{30, 40, 50};
			std::vector<unsigned long> expected_ulong{30, 40, 50};
			std::vector<short> expected_short{30, 40, 50};
			std::vector<unsigned short> expected_ushort{30, 40, 50};
			int i = 0;
			for (auto iter = t.begin(); iter != t.end(); iter++, i++)
			{
				auto value = (*iter);
				Assert::AreEqual(expected[i].c_str(), value.c_str());
				Float64 v;
				Assert::IsTrue(Tokenizer::ParseDouble(value.c_str(), &v));
				Assert::AreEqual(expected_double[i], v);

				long l;
				Assert::IsFalse(Tokenizer::ParseLong(value.c_str(), &l));
				Assert::AreEqual(expected_long[i], l);

				unsigned long ul;
				Assert::IsFalse(Tokenizer::ParseULong(value.c_str(), &ul));
				Assert::AreEqual(expected_ulong[i], ul);

				short s;
				Assert::IsFalse(Tokenizer::ParseShort(value.c_str(), &s));
				Assert::AreEqual(expected_short[i], s);

				unsigned short us;
				Assert::IsFalse(Tokenizer::ParseUShort(value.c_str(), &us));
				Assert::AreEqual(expected_ushort[i], us);
			}
      }

      template <class T, class F>
      void Check(F parse, LPCTSTR text, bool bExpected, T expected)
      {
         T value = 99;
         Assert::AreEqual(bExpected, parse(text, &value), text);
         Assert::IsTrue(expected == value, text);
      }

      TEST_METHOD(ParseDouble)
      {
         auto f = Tokenizer::ParseDouble;
         Check(f, _T("5.25"), true, 5.25);
         Check(f, _T(" \t-5.25e2"), true, -525.0);
         Check(f, _T("5.0 \t"), true, 5.0); // blanks at the end were an error
         Check(f, _T("5.0 6"), false, 5.0);
         Check(f, _T("5.0a"), false, 5.0);
         Check(f, _T(""), false, 0.0); // was 0
         Check(f, _T("  "), false, 0.0);
         Check(f, _T("abc"), false, 0.0);
         Check(f, _T("1e999"), false, HUGE_VAL);
         Check(f, _T("inf"), false, HUGE_VAL);
         Float64 value;
         Assert::IsFalse(f(_T("nan"), &value));
         ExpectThrow<XProgrammingError>([&] { Tokenizer::ParseDouble(nullptr, &value); });
         ExpectThrow<XProgrammingError>([&] { Tokenizer::ParseDouble(_T("1"), nullptr); });
      }

      TEST_METHOD(ParseIntegers)
      {
         Check(Tokenizer::ParseLong, _T(" -12 "), true, -12L);
         Check(Tokenizer::ParseLong, _T("2147483647"), true, LONG_MAX); // was an error
         Check(Tokenizer::ParseLong, _T("2147483648"), false, LONG_MAX);
         Check(Tokenizer::ParseLong, _T("99999999999999999999"), false, LONG_MAX);
         Check(Tokenizer::ParseLong, _T(""), false, 0L);
         Check(Tokenizer::ParseLong, _T("x"), false, 0L);
         Check(Tokenizer::ParseULong, _T("4294967295"), true, ULONG_MAX);
         Check(Tokenizer::ParseULong, _T("-5"), false, 0UL); // was 4294967291
         Check<short>(Tokenizer::ParseShort, _T("-32768"), true, SHRT_MIN);
         Check<short>(Tokenizer::ParseShort, _T("70000"), false, SHRT_MAX); // was 4464
         Check<unsigned short>(Tokenizer::ParseUShort, _T("65535"), true, USHRT_MAX);
         Check<unsigned short>(Tokenizer::ParseUShort, _T("65546"), false, USHRT_MAX); // was 10
         long value;
         ExpectThrow<XProgrammingError>([&] { Tokenizer::ParseLong(nullptr, &value); });
         ExpectThrow<XProgrammingError>([&] { Tokenizer::ParseLong(_T("1"), nullptr); });
      }

      TEST_METHOD(Tokens)
      {
         LPCTSTR delims[] = { _T(","), _T(" "), nullptr };
         Tokenizer t(delims);
         Assert::IsTrue(t.empty());
         t.push_back(std::_tstring(_T(",a, b,,c ")));
         Assert::AreEqual((size_t)3, t.size());
         Assert::IsTrue(t.size() <= t.max_size());
         Assert::AreEqual(_T("a"), t[0].c_str());
         const Tokenizer& ct = t;
         Assert::AreEqual(_T("c"), ct[2].c_str());
         ExpectThrow<XProgrammingError>([&] { t[3]; });
         ExpectThrow<XProgrammingError>([&] { ct[3]; });
         Assert::AreEqual(_T("c"), t.rbegin()->c_str());
         Assert::AreEqual(_T("c"), ct.rbegin()->c_str());
         Assert::IsTrue(t.rend() - t.rbegin() == 3 && ct.rend() - ct.rbegin() == 3 && ct.end() - ct.begin() == 3);

         Tokenizer other(_T(","));
         Assert::IsTrue(other != t);
         other = t;
         other = *&other;
         Assert::IsTrue(other == t && t == t);
         other.push_back(_T("b"));
         Assert::IsTrue(t < other);

         std::_tistringstream is(_T("x y\nz")); // the last line has no line end
         is >> t;
         Assert::AreEqual((size_t)2, t.size());
         is >> t;
         Assert::AreEqual(_T("z"), t[0].c_str());

         std::_tostringstream os;
         Tokenizer none((LPCTSTR)nullptr); // no delimiter: one token
         none.push_back(_T("a,b"));
         Assert::AreEqual((size_t)1, none.size());
      }

		TEST_METHOD(ParseDouble_VerySmall)
		{
			Float64 d = 1;
			Assert::IsTrue(Tokenizer::ParseDouble(_T("1e-400"), &d)); // reads as zero, not as an error
			Assert::AreEqual(0.0, d);
			Assert::IsFalse(Tokenizer::ParseDouble(_T("1e400"), &d));
		}
	};
}
