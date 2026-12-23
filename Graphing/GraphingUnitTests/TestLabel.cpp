#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include <Graphing/Label.h>
#include "DrawingRecorder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GraphingUnitTests
{
	TEST_CLASS(TestLabel)
	{
		static PointMapper GetMapper()
		{
			// one world unit is 10 device units
			PointMapper mapper;
			mapper.SetWorldExt(100, 100);
			mapper.SetWorldOrg(0, 0);
			mapper.SetDeviceExt(1000, 1000);
			mapper.SetDeviceOrg(500, 500);
			return mapper;
		}

	public:

		TEST_METHOD(Properties)
		{
			Label label;
			Assert::IsTrue(Point(0, 0) == label.GetHookPoint());
			Assert::IsTrue(Label::HorizontalPosition::Center == label.GetHorizontalPosition());
			Assert::IsTrue(Label::VerticalPosition::Middle == label.GetVerticalPosition());
			Assert::AreEqual((Uint32)10, label.GetPointSize());
			Assert::AreEqual((IndexType)0, label.GetLineCount());
			Assert::AreEqual(_T(""), label.GetLabel().c_str());

			label.SetHookPoint(Point(1, 2));
			label.SetHorizontalPosition(Label::HorizontalPosition::Right);
			label.SetVerticalPosition(Label::VerticalPosition::Top);
			label.SetPointSize(12);
			Assert::IsTrue(Point(1, 2) == label.GetHookPoint());
			Assert::IsTrue(Label::HorizontalPosition::Right == label.GetHorizontalPosition());
			Assert::IsTrue(Label::VerticalPosition::Top == label.GetVerticalPosition());
			Assert::AreEqual((Uint32)12, label.GetPointSize());

			label.SetLocation(Point(3, 4), Label::HorizontalPosition::Left, Label::VerticalPosition::Bottom);
			Assert::IsTrue(Point(3, 4) == label.GetHookPoint());
			Assert::IsTrue(Label::HorizontalPosition::Left == label.GetHorizontalPosition());
			Assert::IsTrue(Label::VerticalPosition::Bottom == label.GetVerticalPosition());

			ExpectThrow<XProgrammingError>([&] {label.SetPointSize(0); });
		}

		TEST_METHOD(Lines)
		{
			Label label(Point(0, 0), _T("First\nThe second\n3rd\nLast"));
			Assert::AreEqual((IndexType)4, label.GetLineCount());
			Assert::AreEqual(_T("First\nThe second\n3rd\nLast"), label.GetLabel().c_str());

			DrawingRecorder dc;
			label.Draw(dc, GetMapper());
			Assert::AreEqual((size_t)4, dc.Texts().size());
			Assert::AreEqual(L"First", dc.Texts()[0].text.c_str());
			Assert::AreEqual(L"The second", dc.Texts()[1].text.c_str());
			Assert::AreEqual(L"3rd", dc.Texts()[2].text.c_str());
			Assert::AreEqual(L"Last", dc.Texts()[3].text.c_str());

			label.SetLabel(_T("One"));
			Assert::AreEqual((IndexType)1, label.GetLineCount());
			Assert::AreEqual(_T("One"), label.GetLabel().c_str());

			// nothing to draw
			DrawingRecorder dc2;
			Label().Draw(dc2, GetMapper());
			Assert::AreEqual((size_t)0, dc2.Texts().size());
		}

		TEST_METHOD(BoundingBox)
		{
			auto mapper = GetMapper();
			DrawingRecorder dc;
			Label label(Point(10, 20), _T("Some text\nMore"));
			auto size = label.GetSize(dc, mapper);
			Assert::IsTrue(0 < size.Dx() && 0 < size.Dy());
			Assert::AreEqual(label.GetLineHeight(dc) / 10.0, label.GetLineHeight(dc, mapper), 1.0e-9);
			Assert::AreEqual(2 * label.GetLineHeight(dc, mapper), size.Dy(), 1.0e-9);

			auto check = [&](Label::HorizontalPosition h, Label::VerticalPosition v, Float64 left, Float64 bottom)
			{
				label.SetLocation(Point(10, 20), h, v);
				auto box = label.GetBoundingBox(dc, mapper);
				Assert::AreEqual(left, box.Left(), 1.0e-9);
				Assert::AreEqual(bottom, box.Bottom(), 1.0e-9);
				Assert::AreEqual(size.Dx(), box.Width(), 1.0e-9);
				Assert::AreEqual(size.Dy(), box.Height(), 1.0e-9);
			};
			check(Label::HorizontalPosition::Left, Label::VerticalPosition::Top, 10, 20 - size.Dy());
			check(Label::HorizontalPosition::Center, Label::VerticalPosition::Middle, 10 - size.Dx() / 2, 20 - size.Dy() / 2);
			check(Label::HorizontalPosition::Right, Label::VerticalPosition::Bottom, 10 - size.Dx(), 20);
		}
	};
}
