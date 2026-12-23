#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	TEST_CLASS(TestNumericFormatTool)
	{
	public:
		
		TEST_METHOD(TestDefaults)
		{
			NumericFormatTool tool;
			Assert::IsTrue(NumericFormatTool::Format::Automatic == tool.GetFormat());
			Assert::AreEqual((Uint16)0, tool.GetWidth());
			Assert::AreEqual((Uint16)0, tool.GetPrecision());
      }

		TEST_METHOD(AsString_Automatic)
		{
			NumericFormatTool tool;
			Assert::AreEqual(_T("10.25"), tool.AsString(10.25).c_str());

			tool.SetWidth(10);
			tool.SetPrecision(2);
			Assert::AreEqual(_T("   1.2e+02"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("  1.23e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(3);
			Assert::AreEqual(_T("       123"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T(" 1.235e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(4);
			Assert::AreEqual(_T("     123.5"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("1.2346e+08"), tool.AsString(123456789.0).c_str());
		}

		TEST_METHOD(AsString_Fixed)
		{
			NumericFormatTool tool;

			tool.SetFormat(NumericFormatTool::Format::Fixed);
			Assert::AreEqual(_T("10.250000"), tool.AsString(10.25).c_str());

			tool.SetWidth(10);
			tool.SetPrecision(2);
			Assert::AreEqual(_T("    123.46"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("  1.23e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(3);
			Assert::AreEqual(_T("   123.457"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T(" 1.235e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(4);
			Assert::AreEqual(_T("  123.4568"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("1.2346e+08"), tool.AsString(123456789.0).c_str());
		}

		TEST_METHOD(AsString_Scientific)
		{
			NumericFormatTool tool;

			tool.SetFormat(NumericFormatTool::Format::Scientific);
			Assert::AreEqual(_T("1.025000e+01"), tool.AsString(10.25).c_str());
		
			tool.SetWidth(10);
			tool.SetPrecision(2);
			Assert::AreEqual(_T("  1.23e+02"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("  1.23e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(3);
			Assert::AreEqual(_T(" 1.235e+02"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T(" 1.235e+08"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(4);
			Assert::AreEqual(_T("1.2346e+02"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("1.2346e+08"), tool.AsString(123456789.0).c_str());
		}

		TEST_METHOD(AsString_Engineering)
		{
			NumericFormatTool tool;

			tool.SetFormat(NumericFormatTool::Format::Engineering);
			Assert::AreEqual(_T("10.e+00"), tool.AsString(10.25).c_str());

			tool.SetWidth(10);
			tool.SetPrecision(2);
			Assert::AreEqual(_T("123.4567890e+00"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("123.4567890e+06"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(3);
			Assert::AreEqual(_T("123.4567890e+00"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("123.4567890e+06"), tool.AsString(123456789.0).c_str());

			tool.SetPrecision(4);
			Assert::AreEqual(_T("123.4567890e+00"), tool.AsString(123.456789).c_str());
			Assert::AreEqual(_T("123.4567890e+06"), tool.AsString(123456789.0).c_str());
		}

		TEST_METHOD(Infinity)
		{
			NumericFormatTool tool;
			Assert::AreEqual(_T("INF"), tool.AsString(Float64_Max).c_str());
			Assert::AreEqual(_T("-INF"), tool.AsString(-Float64_Max).c_str());
		}

		TEST_METHOD(AsString_SectionValue)
		{
			NumericFormatTool tool(NumericFormatTool::Format::Fixed, 0, 2);
			Assert::AreEqual(_T("5.00"), tool.AsString(SectionValue(5)).c_str());
			Assert::AreEqual(_T("5.00/7.50"), tool.AsString(SectionValue(5, 7.5)).c_str()); // had a line end

			tool.SetWidth(6);
			Assert::AreEqual(_T("1.00e+05/1.00e+00"), tool.AsString(SectionValue(100000, 1)).c_str());
		}

		TEST_METHOD(AsString_LessThanOne)
		{
			// 0.50 needs 5 places with the sign: the digits left of the decimal point were computed from a negative number
			NumericFormatTool tool(NumericFormatTool::Format::Fixed, 5, 2);
			Assert::AreEqual(_T(" 0.50"), tool.AsString(0.5).c_str());
			Assert::AreEqual(_T(" 0.00"), tool.AsString(0.0).c_str());
			tool.SetWidth(20);
			tool.SetPrecision(Uint16_Max);
			Assert::IsTrue(tool.AsString(5.0).find(_T('e')) != std::_tstring::npos); // no room: scientific
		}

		TEST_METHOD(Copy)
		{
			NumericFormatTool tool(NumericFormatTool::Format::Fixed, 5, 2), copy(tool), assigned;
			assigned = copy;
			Assert::AreEqual((Uint16)5, assigned.GetWidth());
		}

		TEST_METHOD(AsString_SectionValueEngineering)
		{
			NumericFormatTool tool(NumericFormatTool::Format::Engineering);
			Assert::AreEqual(_T("10.e+00/20.e+03"), tool.AsString(SectionValue(10, 20000)).c_str());
		}
	};
}
