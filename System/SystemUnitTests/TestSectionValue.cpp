#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestSectionValue)
	{
	public:
		
		TEST_METHOD(Constructors)
		{
			SectionValue v1;
			Assert::AreEqual(0.0, v1.Left());
			Assert::AreEqual(0.0, v1.Right());

			SectionValue v2(5.0, 1.0);
			Assert::AreEqual(5.0, v2.Left());
			Assert::AreEqual(1.0, v2.Right());

			SectionValue v3(v2);
			Assert::AreEqual(5.0, v3.Left());
			Assert::AreEqual(1.0, v3.Right());
		}

		TEST_METHOD(Operators)
		{
			SectionValue v;
			v = 10;
			Assert::AreEqual(10.0, v.Left());
			Assert::AreEqual(10.0, v.Right());

			v += 10;
			Assert::AreEqual(20.0, v.Left());
			Assert::AreEqual(20.0, v.Right());

			v -= 40;
			Assert::AreEqual(-20.0, v.Left());
			Assert::AreEqual(-20.0, v.Right());
		
			v *= -2;
			Assert::AreEqual(40.0, v.Left());
			Assert::AreEqual(40.0, v.Right());

			v /= 4;
			Assert::AreEqual(10.0, v.Left());
			Assert::AreEqual(10.0, v.Right());

			v = -v;
			Assert::AreEqual(-10.0, v.Left());
			Assert::AreEqual(-10.0, v.Right());

			v.Left() = 1;
			v.Right() = 1;
			Assert::AreEqual(1.0, v.Left());
			Assert::AreEqual(1.0, v.Right());

			v += SectionValue(3, 5);
			Assert::AreEqual(4.0, v.Left());
			Assert::AreEqual(6.0, v.Right());

			v -= SectionValue(5, 3);
			Assert::AreEqual(-1.0, v.Left());
			Assert::AreEqual(3.0, v.Right());

			v *= SectionValue(10, 10);
			Assert::AreEqual(-10.0, v.Left());
			Assert::AreEqual(30.0, v.Right());

			v /= SectionValue(100, 100);
			Assert::AreEqual(-0.1, v.Left());
			Assert::AreEqual(0.3, v.Right());
		}

		TEST_METHOD(AsString)
		{
			SectionValue v(10.0);
			Assert::AreEqual(_T("10"), v.AsString().c_str());

			v += SectionValue(10, 20);
			Assert::AreEqual(_T("20\\30"), v.AsString().c_str());
		}

		TEST_METHOD(BinaryOperators)
		{
			auto check = [](const SectionValue& v, Float64 left, Float64 right) { Assert::AreEqual(left, v.Left()); Assert::AreEqual(right, v.Right()); };
			SectionValue a(2, 4), b(4, 16);
			check(a + b, 6, 20);
			check(b - a, 2, 12);
			check(a * b, 8, 64);
			check(b / a, 2, 4);
			check(a * 3., 6, 12);
			check(3. * a, 6, 12);
			check(b / 2., 2, 8);
			check(8. / a, 4, 2); // was a / 8
			Assert::IsTrue(a == SectionValue(2, 4));
			Assert::IsFalse(a == SectionValue(2, 5));
			a = b;
			check(a, 4, 16);

			std::_tostringstream os;
			os << b << _T(" ") << SectionValue(3);
			Assert::AreEqual(_T("4\\16 3"), os.str().c_str());
		}

		TEST_METHOD(Assign)
		{
			SectionValue a(1, 2), b;
			b = a;
			Assert::IsTrue(b == a && b.Left() == 1 && b.Right() == 2);
		}
	};
}
