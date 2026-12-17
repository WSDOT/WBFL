#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Units;

namespace UnitsUnitTests
{
	TEST_CLASS(TestUnitValueNumericalFormatTools)
	{
	public:
		
		TEST_METHOD(Test)
		{
			IndirectMeasure id;
			LengthTool tool(id.SpanLength);
			Float64 span_length = ConvertToSysUnits(100.0, Measure::Feet);
   		Assert::AreEqual(_T("3.048e+01"), tool.AsString(span_length).c_str());
		}

		TEST_METHOD(UnitTool_ConvertsAndTags)
		{
			IndirectMeasure id;
			id.SpanLength.Update(Measure::Feet, 0.001, 8, 2, WBFL::System::NumericFormatTool::Format::Fixed);
			LengthTool tool(id.SpanLength);
			Assert::AreEqual(100.0, tool.Convert(ConvertToSysUnits(100.0, Measure::Feet)), 1.0e-9);
			Assert::AreEqual(Measure::Feet.UnitTag(), tool.UnitTag());
			Assert::IsTrue(&tool.GetType() == &id.SpanLength);
			Assert::IsTrue(tool.AsString(id.SpanLength.Tol / 20) == tool.AsString(0.0));
		}

		TEST_METHOD(ScalarTool_NoConversionNoTag)
		{
			IndirectMeasure id;
			ScalarTool tool(id.Scalar);
			Assert::AreEqual(1.25, tool.Convert(1.25));
			Assert::IsTrue(tool.UnitTag().empty());
			Assert::AreEqual(_T("   1.250"), tool.AsString(1.25).c_str());
		}
	};
}
