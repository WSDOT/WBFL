#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include "DrawingRecorder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::NumericFormatTool;

namespace GraphingUnitTests
{
	TEST_CLASS(TestAxisXY)
	{
		NumericFormatTool m_Format{ NumericFormatTool::Format::Fixed, 0, 0 };

		static void AssertRange(const AxisXY& axis, Float64 left, Float64 right, Float64 increment)
		{
			Float64 l, r, i;
			axis.GetAxisRange(&l, &r, &i);
			Assert::AreEqual(left, l, 1.0e-9, L"left");
			Assert::AreEqual(right, r, 1.0e-9, L"right");
			Assert::AreEqual(increment, i, 1.0e-9, L"increment");
		}

	public:

		TEST_METHOD(Properties)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, &m_Format);
			Assert::IsTrue(&m_Format == axis.GetValueFormat());
			axis.SetTitleFontSize(20); Assert::AreEqual(20, axis.GetTitleFontSize());
			axis.SetSubtitleFontSize(19); Assert::AreEqual(19, axis.GetSubtitleFontSize());
			axis.SetValueFontSize(18); Assert::AreEqual(18, axis.GetValueFontSize());
			axis.SetValueAngle(450); Assert::AreEqual(450L, axis.GetValueAngle());
			axis.SetTicLocation(AxisXY::TicLocation::Center); Assert::IsTrue(AxisXY::TicLocation::Center == axis.GetTicLocation());
			axis.SetTextLocation(AxisXY::TextLocation::Above); Assert::IsTrue(AxisXY::TextLocation::Above == axis.GetTextLocation());
			axis.SetNumberOfMajorTics(5); Assert::AreEqual(5, axis.GetNumberOfMajorTics());
			axis.SetNumberOfMajorTics(0); Assert::AreEqual(1, axis.GetNumberOfMajorTics());
			axis.SetNumberOfMinorTics(5); Assert::AreEqual(5, axis.GetNumberOfMinorTics());
			axis.SetNumberOfMinorTics(1); Assert::AreEqual(0, axis.GetNumberOfMinorTics());
			axis.SetShowTics(false); Assert::IsFalse(axis.GetShowTics());
			axis.SetShowText(false); Assert::IsFalse(axis.GetShowText());
			axis.SetTitleText(_T("T")); Assert::AreEqual(_T("T"), axis.GetTitleText());
			axis.SetSubtitleText(_T("S")); Assert::AreEqual(_T("S"), axis.GetSubtitleText());
			axis.SetScale(AxisXY::AxisScale::Integral); Assert::IsTrue(AxisXY::AxisScale::Integral == axis.GetScale());
		}

		TEST_METHOD(Preconditions)
		{
			ExpectThrow<XProgrammingError>([&] {AxisXY a(AxisXY::AxisOrientation::X, nullptr); });
			ExpectThrow<XProgrammingError>([&] {AxisXY a(AxisXY::AxisOrientation::X, 0, 100, 0, nullptr); });
			ExpectThrow<XProgrammingError>([&] {AxisXY a(AxisXY::AxisOrientation::X, 100, 100, 0, &m_Format); });

			AxisXY axis;
			DrawingRecorder dc;
			ExpectThrow<XProgrammingError>([&] {axis.Draw(dc); }); // doesn't have a value format
			ExpectThrow<XProgrammingError>([&] {axis.GetThickness(dc); });
			auto e = ExpectThrow<XProgrammingError>([&] {axis.SetValueFormat(nullptr); });
			Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NullArgument);

			axis.SetValueFormat(&m_Format);
			ExpectThrow<XProgrammingError>([&] {axis.GetThickness(nullptr); });
			ExpectThrow<XProgrammingError>([&] {axis.SetTitleFontSize(0); });
			ExpectThrow<XProgrammingError>([&] {axis.SetSubtitleFontSize(0); });
			ExpectThrow<XProgrammingError>([&] {axis.SetValueFontSize(0); });
			ExpectThrow<XProgrammingError>([&] {axis.SetForcedAxisRange(0, 10, 0); });
			ExpectThrow<XProgrammingError>([&] {axis.SetForcedAxisRange(0, 10, -1); });
			ExpectThrow<XProgrammingError>([&] {axis.SetForcedAxisRange(10, 0, 1); });
			ExpectThrow<XProgrammingError>([&] {axis.SetForcedAxisRange(5, 5, 1); });

			axis.SetScale(AxisXY::AxisScale::Logarithmic);
			ExpectThrow<XProgrammingError>([&] {axis.SetNiceAxisRange(0, 10, false); });
			ExpectThrow<XProgrammingError>([&] {axis.SetNiceAxisRange(1, -10, false); });
			axis.SetScale(AxisXY::AxisScale::Integral);
			ExpectThrow<XProgrammingError>([&] {axis.SetNiceAxisRange(1, 10, false); });
		}

		TEST_METHOD(ForcedRange)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, &m_Format);
			axis.SetForcedAxisRange(1, 9, 2);
			AssertRange(axis, 1, 9, 2);
			axis.SetForcedAxisRange(9, 1, -2);
			AssertRange(axis, 9, 1, -2);
		}

		TEST_METHOD(NiceRange_Linear)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, &m_Format);
			axis.SetNumberOfMajorTics(10);
			axis.SetNiceAxisRange(0, 10, false); AssertRange(axis, 0, 10, 1);
			axis.SetNiceAxisRange(10, 0, false); AssertRange(axis, 0, 10, 1); // order doesn't matter
			axis.SetNiceAxisRange(0.3, 97, false); AssertRange(axis, 0, 100, 10);
			axis.SetNiceAxisRange(-0.01, 10.01, false); AssertRange(axis, 0, 10, 2); // slightly past the nice range
			axis.SetNiceAxisRange(0, 0, false); AssertRange(axis, 0, 1, 0.1);

			// move an end that is at zero
			axis.SetNiceAxisRange(0, 9.5, true); AssertRange(axis, -1, 10, 1);
			axis.SetNiceAxisRange(-9.5, 0, true); AssertRange(axis, -10, 1, 1);

			// equal values, the range is widened
			Float64 left, right, increment;
			for (auto value : { 10.0, -10.0 })
			{
				axis.SetNiceAxisRange(value, value, false);
				axis.GetAxisRange(&left, &right, &increment);
				Assert::IsTrue(left < value && value < right && 0 < increment && right - left < 5);
			}

			// one space can't have zero inside of it so there are two
			axis.SetNumberOfMajorTics(1);
			axis.SetNiceAxisRange(-1, 1, false);
			axis.GetAxisRange(&left, &right, &increment);
			Assert::IsTrue(left <= -1 && 1 <= right);
			Assert::AreEqual(2.0, (right - left) / increment, 1.0e-9);
		}

		TEST_METHOD(NiceRange_VerySmallRange)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, &m_Format);
			axis.SetNiceAxisRange(1.0e-10, 2.0e-10, false);
			Float64 left, right, increment;
			axis.GetAxisRange(&left, &right, &increment);
			Assert::IsTrue(left < right && 0 < increment);
		}

		TEST_METHOD(NiceRange_Logarithmic)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, &m_Format);
			axis.SetScale(AxisXY::AxisScale::Logarithmic);
			axis.SetNiceAxisRange(2, 500, false); AssertRange(axis, 1, 1000, 333);
			axis.SetNiceAxisRange(500, 2, false); AssertRange(axis, 1, 1000, 333);
			axis.SetNiceAxisRange(0.05, 0.05, false); AssertRange(axis, 0.01, 0.1, 0.09);
			axis.SetNiceAxisRange(10, 10, false); AssertRange(axis, 10, 100, 90); // a power of 10
		}

		TEST_METHOD(Draw_X)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, 100, 500, 300, &m_Format);
			axis.SetForcedAxisRange(0, 4, 1);
			axis.SetNumberOfMinorTics(2);
			axis.SetTitleText(_T("Title"));
			axis.SetSubtitleText(_T("Subtitle"));

			DrawingRecorder dc;
			axis.Draw(dc);
			// axis line, 5 major tics, 4 minor tics
			Assert::AreEqual((size_t)10, dc.Lines().size());
			const auto& line = dc.Lines().front();
			Assert::AreEqual(100L, line.start.x); Assert::AreEqual(500L, line.end.x);
			Assert::AreEqual(300L, line.start.y); Assert::AreEqual(300L, line.end.y);

			for (int i = 0; i < 5; i++)
			{
				const auto& text = dc.GetText(std::to_wstring((Float64)i));
				Assert::AreEqual((LONG)(100 + 100 * i), text.location.x);
				Assert::AreEqual((UINT)(TA_CENTER | TA_TOP), text.align);
			}

			// below the axis, in order
			auto y1 = dc.GetText(L"0.000000").location.y, y2 = dc.GetText(L"Title").location.y, y3 = dc.GetText(L"Subtitle").location.y;
			Assert::IsTrue(300 < y1 && y1 < y2 && y2 < y3);
			Assert::AreEqual(300L, dc.GetText(L"Title").location.x);

			// values are lined up at their ends if they are rotated
			axis.SetValueAngle(300);
			DrawingRecorder dc2;
			axis.Draw(dc2);
			Assert::AreEqual((UINT)(TA_RIGHT | TA_TOP), dc2.GetText(L"1.000000").align);
			DrawingRecorder dc3;
			auto thickness = axis.GetThickness(dc3);

			axis.SetValueAngle(3900); // more than a full circle
			Assert::AreEqual(thickness, axis.GetThickness(dc3));
		}

		TEST_METHOD(Draw_Y)
		{
			AxisXY axis(AxisXY::AxisOrientation::Y, &m_Format);
			axis.SetOrientation(AxisXY::AxisOrientation::Y, 500, 100, 200); // zero is at the bottom
			axis.SetTextLocation(AxisXY::TextLocation::Above);
			axis.SetForcedAxisRange(-2, 2, 1);
			axis.SetNumberOfMinorTics(2);
			axis.SetTitleText(_T("Title"));
			axis.SetSubtitleText(_T("Subtitle"));

			DrawingRecorder dc;
			axis.Draw(dc);
			Assert::AreEqual((size_t)10, dc.Lines().size());
			for (int i = -2; i < 3; i++)
			{
				const auto& text = dc.GetText(std::to_wstring((Float64)i));
				Assert::AreEqual((LONG)(300 - 100 * i), text.location.y);
				Assert::AreEqual((UINT)(TA_RIGHT | TA_BASELINE), text.align);
			}

			// left of the axis, in order
			auto x1 = dc.GetText(L"0.000000").location.x, x2 = dc.GetText(L"Subtitle").location.x, x3 = dc.GetText(L"Title").location.x;
			Assert::IsTrue(x1 < 200 && x2 < x1 && x3 < x2);
		}

		TEST_METHOD(Draw_Logarithmic)
		{
			for (auto orientation : { AxisXY::AxisOrientation::X, AxisXY::AxisOrientation::Y })
			{
				AxisXY axis(orientation, 0, 300, 100, &m_Format);
				axis.SetScale(AxisXY::AxisScale::Logarithmic);
				axis.SetNiceAxisRange(0.1, 100, false);
				axis.SetNumberOfMinorTics(5);

				DrawingRecorder dc;
				axis.Draw(dc);
				// axis line, 4 major tics, 9 minor tics in 3 powers of 10
				Assert::AreEqual((size_t)(1 + 4 + 27), dc.Lines().size());

				// the value that is less than 1 is shown with a decimal even though the format doesn't have any
				LONG position = 0;
				for (auto value : { L"0.1",L"1.000000",L"10.000000",L"100.000000" })
				{
					const auto& text = dc.GetText(value);
					Assert::AreEqual(position, orientation == AxisXY::AxisOrientation::X ? text.location.x : text.location.y);
					position += 100;
				}
				Assert::AreEqual((Uint16)0, m_Format.GetPrecision());
				Assert::IsTrue(NumericFormatTool::Format::Fixed == m_Format.GetFormat());

				axis.SetValueAngle(300);
				DrawingRecorder dc2;
				axis.Draw(dc2);
				Assert::AreEqual((UINT)(orientation == AxisXY::AxisOrientation::X ? (TA_RIGHT | TA_TOP) : (TA_RIGHT | TA_BASELINE)), dc2.GetText(L"1.000000").align);
			}
		}

		TEST_METHOD(Draw_Logarithmic_ForcedRange)
		{
			// tics are at the powers of 10 that are in the range
			AxisXY axis(AxisXY::AxisOrientation::X, 0, 300, 100, &m_Format);
			axis.SetScale(AxisXY::AxisScale::Logarithmic);
			axis.SetForcedAxisRange(5, 200, 10);
			DrawingRecorder dc;
			axis.Draw(dc);
			Assert::AreEqual((size_t)3, dc.Lines().size());
			Assert::IsNull(dc.FindText(L"1.000000"));
			dc.GetText(L"10.000000");
			dc.GetText(L"100.000000");
		}

		TEST_METHOD(Draw_Integral)
		{
			// values are centered between the tics
			AxisXY axis(AxisXY::AxisOrientation::X, 0, 300, 100, &m_Format);
			axis.SetScale(AxisXY::AxisScale::Integral);
			axis.SetForcedAxisRange(1, 4, 1);
			DrawingRecorder dc;
			axis.Draw(dc);
			Assert::AreEqual(50L, dc.GetText(L"1.000000").location.x);
			Assert::AreEqual(150L, dc.GetText(L"2.000000").location.x);
			Assert::AreEqual(250L, dc.GetText(L"3.000000").location.x);
			Assert::IsNull(dc.FindText(L"4.000000"));
		}

		TEST_METHOD(Draw_WithoutTicsOrText)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, 0, 300, 100, &m_Format);
			axis.SetForcedAxisRange(0, 1, 1);
			axis.SetTitleText(_T("Title"));

			axis.SetShowText(false);
			DrawingRecorder dc;
			axis.Draw(dc);
			Assert::AreEqual((size_t)0, dc.Texts().size());
			Assert::AreEqual((size_t)3, dc.Lines().size());

			axis.SetShowText(true);
			axis.SetShowTics(false);
			DrawingRecorder dc2;
			axis.Draw(dc2);
			Assert::AreEqual((size_t)1, dc2.Texts().size());
			Assert::AreEqual((size_t)1, dc2.Lines().size());

			axis.SetShowText(false);
			DrawingRecorder dc3;
			Assert::AreEqual(0, axis.GetThickness(dc3));
		}

		TEST_METHOD(TicLocation)
		{
			AxisXY axis(AxisXY::AxisOrientation::X, 0, 300, 100, &m_Format);
			axis.SetForcedAxisRange(0, 1, 1);
			axis.SetShowText(false);
			auto tic = [&axis](AxisXY::TicLocation location)
			{
				axis.SetTicLocation(location);
				DrawingRecorder dc;
				axis.Draw(dc);
				auto line = dc.Lines()[1];
				return std::make_pair(min(line.start.y, line.end.y), max(line.start.y, line.end.y));
			};
			auto above = tic(AxisXY::TicLocation::Above);
			Assert::IsTrue(above.first < 100 && above.second == 100);
			auto center = tic(AxisXY::TicLocation::Center);
			Assert::IsTrue(center.first < 100 && 100 < center.second);
			auto below = tic(AxisXY::TicLocation::Below);
			Assert::IsTrue(below.first == 100 && 100 < below.second);
		}

		TEST_METHOD(Thickness)
		{
			for (auto location : { AxisXY::TextLocation::Above, AxisXY::TextLocation::Below })
			{
				AxisXY axis(AxisXY::AxisOrientation::Y, 0, 300, 100, &m_Format);
				axis.SetTextLocation(location);
				DrawingRecorder dc;
				auto none = axis.GetThickness(dc);
				axis.SetTitleText(_T("Title"));
				auto title = axis.GetThickness(dc);
				axis.SetSubtitleText(_T("Subtitle"));
				auto both = axis.GetThickness(dc);
				axis.SetTitleText(_T(""));
				auto subtitle = axis.GetThickness(dc);

				// there must be room for both the title and the subtitle
				Assert::IsTrue(none < title && title < both);
				Assert::IsTrue(none < subtitle && subtitle <= both);
			}
		}
	};
}
