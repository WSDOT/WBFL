#include "pch.h"
#include "CppUnitTest.h"
#include <Units\Units.h>
#include <System/ExpectThrow.h>
#include <limits>
#include <functional>
#include <set>
#include "DrawingRecorder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using WBFL::System::NumericFormatTool;

namespace GraphingUnitTests
{
	TEST_CLASS(TestGraphXY)
	{
		NumericFormatTool m_Format{ NumericFormatTool::Format::Fixed, 0, 2 };
		const RECT m_Rect{ 0, 0, 800, 600 };

		// the edges of the plotting area
		struct Area { LONG left, top, right, bottom; };
		static Area GetPlotArea(GraphXY& graph)
		{
			DrawingRecorder dc;
			const auto& mapper = graph.GetClientAreaPointMapper(dc);
			auto org = mapper.GetWorldOrg();
			auto ext = mapper.GetWorldExt();
			Area area;
			mapper.WPtoDP(org.X() - ext.Dx() / 2, org.Y() - ext.Dy() / 2, &area.left, &area.bottom);
			mapper.WPtoDP(org.X() + ext.Dx() / 2, org.Y() + ext.Dy() / 2, &area.right, &area.top);
			return area;
		}

		// the axis and the grid line at the axis can be one pixel apart. they are the same position
		static void AddPosition(std::set<LONG>& positions, LONG position)
		{
			if (positions.count(position - 1) == 0 && positions.count(position + 1) == 0) positions.insert(position);
		}

		// positions of the lines that cross the full height of the plotting area
		static std::set<LONG> VerticalLines(DrawingRecorder& dc, const Area& area)
		{
			std::set<LONG> positions;
			for (const auto& line : dc.Lines())
			{
				if (line.start.x == line.end.x && abs(line.start.y - line.end.y) == area.bottom - area.top) AddPosition(positions, line.start.x);
			}
			return positions;
		}

		// positions of the lines that cross the full width of the plotting area
		static std::set<LONG> HorizontalLines(DrawingRecorder& dc, const Area& area)
		{
			std::set<LONG> positions;
			for (const auto& line : dc.Lines())
			{
				if (line.start.y == line.end.y && abs(line.start.x - line.end.x) == area.right - area.left) AddPosition(positions, line.start.y);
			}
			return positions;
		}

		static Rect GetWorld(GraphXY& graph)
		{
			DrawingRecorder dc;
			const auto& mapper = graph.GetClientAreaPointMapper(dc);
			auto org = mapper.GetWorldOrg();
			auto ext = mapper.GetWorldExt();
			return Rect(org.X() - ext.Dx() / 2, org.Y() - ext.Dy() / 2, org.X() + ext.Dx() / 2, org.Y() + ext.Dy() / 2);
		}

		static void AssertRect(Float64 left, Float64 bottom, Float64 right, Float64 top, const Rect& rect, Float64 tol = 1.0e-6)
		{
			Assert::AreEqual(left, rect.Left(), tol, L"left");
			Assert::AreEqual(bottom, rect.Bottom(), tol, L"bottom");
			Assert::AreEqual(right, rect.Right(), tol, L"right");
			Assert::AreEqual(top, rect.Top(), tol, L"top");
		}

		static void AssertPositions(const std::vector<Float64>& expected, const std::set<LONG>& actual)
		{
			Assert::AreEqual(expected.size(), actual.size());
			auto iter = actual.begin();
			for (auto e : expected) Assert::AreEqual(e, (Float64)*iter++, 1.01); // whole pixels
		}

	public:
		
		TEST_METHOD(Test)
		{
			WBFL::Units::LengthData DUMMY(WBFL::Units::Measure::Meter);
			WBFL::Units::LengthTool DUMMY_TOOL(DUMMY);
			GraphXY graph(&DUMMY_TOOL,&DUMMY_TOOL);

			auto series1 = graph.CreateDataSeries(_T("Series1"), PS_SOLID, 1, RGB(10, 10, 10));
			auto series2 = graph.CreateDataSeries(_T("Series2"), PS_SOLID, 1, RGB(10, 10, 10));

			GraphXY::DataSeries data1{Point(0, 0), Point(10, 10), Point(20, 20)};
			graph.AddPoints(series1, data1);

			GraphXY::DataSeries data2{Point(0, 0), Point(10, 10), Point(20, 20), Point(20, 20)};
			graph.AddPoints(series2, data2);

			Assert::AreEqual((IndexType)2, graph.GetDataSeriesCount());
			Assert::AreEqual((IndexType)3, graph.GetPointCount(series1));
			Assert::AreEqual((IndexType)4, graph.GetPointCount(series2));
			Assert::IsTrue(Rect(0,0,20,20) == graph.GetRawWorldRect());

			graph.RemoveDataSeries(series1);
			Assert::AreEqual((IndexType)1, graph.GetDataSeriesCount());
		}

		TEST_METHOD(CreateDataSeries_AfterRemove)
		{
			// the cookie of a new data series must not be the cookie of one that is still in the graph
			GraphXY graph(&m_Format, &m_Format);
			auto series1 = graph.CreateDataSeries(_T("One"), PS_SOLID, 1, RGB(1, 1, 1));
			auto series2 = graph.CreateDataSeries(_T("Two"), PS_SOLID, 1, RGB(2, 2, 2));
			graph.RemoveDataSeries(series1);
			auto series3 = graph.CreateDataSeries(_T("Three"), PS_SOLID, 1, RGB(3, 3, 3));

			Assert::AreNotEqual(series2, series3);
			Assert::AreEqual((IndexType)2, graph.GetDataSeriesCount());
			Assert::AreEqual(series3, graph.FindDataSeries(_T("Three")));
			Assert::AreEqual(series2, graph.FindDataSeries(_T("Two")));
			Assert::AreEqual(INVALID_INDEX, graph.FindDataSeries(_T("One")));

			graph.ClearData();
			Assert::AreEqual((IndexType)0, graph.GetDataSeriesCount());
			Assert::AreEqual((IndexType)0, graph.CreateDataSeries());
		}

		TEST_METHOD(DataSeries)
		{
			GraphXY graph(&m_Format, &m_Format);
			auto series = graph.CreateDataSeries(nullptr, PS_DASH, 3, RGB(1, 2, 3));
			auto empty = graph.CreateDataSeries();

			std::_tstring label;
			int style, width;
			COLORREF color;
			graph.GetDataSeriesData(series, &label, &style, &width, &color);
			Assert::AreEqual(_T(""), label.c_str());
			Assert::AreEqual(PS_DASH, style);
			Assert::AreEqual(3, width);
			Assert::AreEqual((COLORREF)RGB(1, 2, 3), color);

			graph.SetPenStyle(series, PS_DOT, 4, RGB(4, 5, 6));
			graph.SetDataSeriesLabel(series, _T("First"));
			graph.GetDataSeriesData(series, &label, &style, &width, &color);
			Assert::AreEqual(_T("First"), label.c_str());
			Assert::AreEqual(PS_DOT, style);
			Assert::AreEqual(4, width);
			Assert::AreEqual((COLORREF)RGB(4, 5, 6), color);

			graph.SetDataLabel(series, _T("Second"));
			Assert::AreEqual(series, graph.FindDataSeries(_T("Second")));

			graph.AddPoint(series, Point(1, 2));
			graph.AddPoint(series, Point(3, 4));
			GraphXY::DataSeries points;
			graph.GetDataSeriesPoints(series, &points);
			Assert::AreEqual((size_t)2, points.size());
			Assert::IsTrue(Point(1, 2) == points[0]);
			Assert::IsTrue(Point(3, 4) == points[1]);

			// only the data series with points
			Assert::IsTrue(std::vector<IndexType>{series} == graph.GetCookies());
			Assert::AreEqual((IndexType)0, graph.GetPointCount(empty));

			graph.SetPoints(series, { Point(5,6) });
			Assert::AreEqual((IndexType)1, graph.GetPointCount(series));
			graph.ClearPoints(series);
			Assert::AreEqual((IndexType)0, graph.GetPointCount(series));
			Assert::AreEqual((IndexType)2, graph.GetDataSeriesCount());
		}

		TEST_METHOD(UnknownCookie_Precondition)
		{
			GraphXY graph(&m_Format, &m_Format);
			const IndexType cookie = 5;
			std::_tstring label;
			int style, width;
			COLORREF color;
			GraphXY::DataSeries points;
			std::vector<std::function<void()>> calls{
				[&] {graph.SetDataSeriesLabel(cookie, _T("X")); },
				[&] {graph.SetDataLabel(cookie, _T("X")); },
				[&] {graph.GetDataSeriesData(cookie, &label, &style, &width, &color); },
				[&] {graph.GetDataSeriesPoints(cookie, &points); },
				[&] {graph.AddPoint(cookie, Point(0, 0)); },
				[&] {graph.AddPoints(cookie, points); },
				[&] {graph.SetPoints(cookie, points); },
				[&] {graph.ClearPoints(cookie); },
				[&] {graph.GetPointCount(cookie); },
				[&] {graph.RemoveDataSeries(cookie); },
				[&] {graph.SetPenStyle(cookie, PS_SOLID, 1, RGB(0, 0, 0)); }
			};
			for (auto& call : calls)
			{
				auto e = ExpectThrow<XProgrammingError>(call);
				Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
			}
		}

		TEST_METHOD(Properties)
		{
			GraphXY graph(&m_Format, &m_Format);

			graph.SetTitle(_T("Title"));
			graph.SetTitleSize(20);
			graph.SetSubtitle(_T("Subtitle"));
			graph.SetSubtitleSize(18);
			graph.SetAxisTitleSize(16);
			graph.SetAxisSubtitleSize(15);
			Assert::AreEqual(_T("Title"), graph.GetTitle());
			Assert::AreEqual(20L, graph.GetTitleSize());
			Assert::AreEqual(_T("Subtitle"), graph.GetSubtitle());
			Assert::AreEqual(18L, graph.GetSubtitleSize());
			Assert::AreEqual(16L, graph.GetAxisTitleSize());
			Assert::AreEqual(15L, graph.GetAxisSubtitleSize());

			graph.SetXAxisTitle(_T("X")); graph.SetXAxisSubtitle(_T("Xs"));
			graph.SetYAxisTitle(_T("Y")); graph.SetYAxisSubtitle(_T("Ys"));
			Assert::AreEqual(_T("X"), graph.GetXAxisTitle());
			Assert::AreEqual(_T("Xs"), graph.GetXAxisSubtitle());
			Assert::AreEqual(_T("Y"), graph.GetYAxisTitle());
			Assert::AreEqual(_T("Ys"), graph.GetYAxisSubtitle());

			NumericFormatTool xFormat, yFormat;
			graph.SetXAxisValueFormat(&xFormat); graph.SetYAxisValueFormat(&yFormat);
			Assert::IsTrue(&xFormat == graph.GetXAxisValueFormat());
			Assert::IsTrue(&yFormat == graph.GetYAxisValueFormat());

			graph.SetXAxisNumberOfMinorTics(3); graph.SetYAxisNumberOfMinorTics(4);
			graph.SetXAxisNumberOfMajorTics(8); graph.SetYAxisNumberOfMajorTics(9);
			graph.SetXAxisLabelAngle(300); graph.SetYAxisLabelAngle(450);
			Assert::AreEqual(3L, graph.GetXAxisNumberOfMinorTics());
			Assert::AreEqual(4L, graph.GetYAxisNumberOfMinorTics());
			Assert::AreEqual(8L, graph.GetXAxisNumberOfMajorTics());
			Assert::AreEqual(9L, graph.GetYAxisNumberOfMajorTics());
			Assert::AreEqual(300L, graph.GetXAxisLabelAngle());
			Assert::AreEqual(450L, graph.GetYAxisLabelAngle());

			graph.SetMinimumZoomBounds(2, 3);
			Float64 height, width;
			graph.GetMinimumZoomBounds(&height, &width);
			Assert::AreEqual(2.0, height);
			Assert::AreEqual(3.0, width);
			ExpectThrow<XProgrammingError>([&] {graph.SetMinimumZoomBounds(0, 1); });
			ExpectThrow<XProgrammingError>([&] {graph.SetMinimumZoomBounds(1, 0); });

			graph.SetMinimumSize(1, 2, 3, 4);
			Float64 x1, x2, y1, y2;
			graph.GetMinimumSize(&x1, &x2, &y1, &y2);
			Assert::AreEqual(1.0, x1); Assert::AreEqual(2.0, x2);
			Assert::AreEqual(3.0, y1); Assert::AreEqual(4.0, y2);

			graph.SetLegendBorderStyle(GraphXY::Style::Boundary);
			Assert::IsTrue(GraphXY::Style::Boundary == graph.GetLegendBorderStyle());
			graph.SetClientAreaColor(RGB(9, 8, 7));
			Assert::AreEqual((COLORREF)RGB(9, 8, 7), graph.GetClientAreaColor());
			graph.DrawGrid(false); Assert::IsFalse(graph.DrawGrid());
			graph.DrawLegend(false); Assert::IsFalse(graph.DrawLegend());
			graph.PinYAxisAtZero(false); Assert::IsFalse(graph.PinYAxisAtZero());
			graph.IsotropicAxes(true); Assert::IsTrue(graph.IsotropicAxes());
			graph.HorizontalControlLine(false); Assert::IsFalse(graph.HorizontalControlLine());

			graph.SetOutputRect(m_Rect);
			RECT rect = graph.GetOutputRect();
			Assert::IsTrue(::EqualRect(&m_Rect, &rect) != 0);

			// an integral axis can't have a nice range
			graph.SetXAxisScale(AxisXY::AxisScale::Integral);
			graph.SetYAxisScale(AxisXY::AxisScale::Integral);
			Assert::IsFalse(graph.XAxisNiceRange());
			Assert::IsFalse(graph.YAxisNiceRange());
			graph.XAxisNiceRange(true);
			graph.YAxisNiceRange(true);
			Assert::IsTrue(AxisXY::AxisScale::Linear == graph.GetXAxisScale());
			Assert::IsTrue(AxisXY::AxisScale::Linear == graph.GetYAxisScale());

			graph.SetXAxisForcedRange(0, 10, 1);
			Assert::IsTrue(graph.IsXAxisRangeForced());
			Assert::IsFalse(graph.XAxisNiceRange());
			graph.XAxisNiceRange(false);
			Assert::IsFalse(graph.IsXAxisRangeForced());

			ExpectThrow<XProgrammingError>([&] {GraphXY bad(nullptr, &m_Format); });
		}

		TEST_METHOD(EmptyGraph)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.SetXAxisNumberOfMajorTics(10);
			graph.SetYAxisNumberOfMajorTics(10);
			AssertRect(0, 0, 1, 1, GetWorld(graph)); // 1x1

			graph.SetXAxisScale(AxisXY::AxisScale::Logarithmic);
			graph.SetYAxisScale(AxisXY::AxisScale::Logarithmic);
			AssertRect(-1, -1, 0, 0, GetWorld(graph)); // 0.1 to 1.0
		}

		TEST_METHOD(WorldRange)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.XAxisNiceRange(false);
			graph.YAxisNiceRange(false);
			auto series = graph.CreateDataSeries(_T("S"), PS_SOLID, 1, RGB(0, 0, 0));
			graph.AddPoints(series, { Point(2,5),Point(12,10) });

			AssertRect(2, 0, 12, 10, GetWorld(graph)); // Y is pinned at zero
			graph.PinYAxisAtZero(false);
			AssertRect(2, 5, 12, 10, GetWorld(graph));

			graph.IsotropicAxes(true); // wider than high
			AssertRect(2, 2.5, 12, 12.5, GetWorld(graph));
			graph.SetPoints(series, { Point(2,5),Point(4,15) }); // higher than wide
			AssertRect(-2, 5, 8, 15, GetWorld(graph));
			graph.IsotropicAxes(false);

			graph.SetMinimumSize(0, 20, -5, 25);
			AssertRect(0, -5, 20, 25, GetWorld(graph));

			graph.SetXAxisForcedRange(-1, 30, 1);
			AssertRect(-1, -5, 30, 25, GetWorld(graph));
		}

		TEST_METHOD(MinimumZoom)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.XAxisNiceRange(false);
			graph.YAxisNiceRange(false);
			graph.PinYAxisAtZero(false);
			graph.SetMinimumZoomBounds(4, 2);
			auto series = graph.CreateDataSeries();
			graph.AddPoint(series, Point(10, 20));
			AssertRect(9, 18, 11, 22, GetWorld(graph));

			// logarithmic ranges must remain greater than zero
			graph.SetXAxisScale(AxisXY::AxisScale::Logarithmic);
			graph.SetYAxisScale(AxisXY::AxisScale::Logarithmic);
			graph.SetPoints(series, { Point(0.5,0.5) });
			AssertRect(log10(0.5 / 3), log10(0.5 / 5), log10(0.5 * 3), log10(0.5 * 5), GetWorld(graph));
		}

		TEST_METHOD(NiceRange_ConstantNegativeValue)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.PinYAxisAtZero(false);
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(0,-10),Point(10,-10) });
			auto world = GetWorld(graph);
			Assert::IsTrue(world.Bottom() < -10 && -10 < world.Top());
			Assert::IsTrue(world.Top() - world.Bottom() < 5);
		}

		TEST_METHOD(LinearGrid)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.XAxisNiceRange(false);
			graph.YAxisNiceRange(false); // the grid lines were drawn without end
			graph.SetXAxisNumberOfMajorTics(5); // 4 spaces
			graph.SetYAxisNumberOfMajorTics(3); // 2 spaces
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(0,0),Point(8,10) });

			auto area = GetPlotArea(graph);
			Float64 w = area.right - area.left, h = area.bottom - area.top;
			DrawingRecorder dc;
			graph.Draw(dc);
			AssertPositions({ area.left + 0.0, area.left + w / 4, area.left + w / 2, area.left + 3 * w / 4, area.left + w }, VerticalLines(dc, area));
			AssertPositions({ area.top + 0.0, area.top + h / 2, area.top + h }, HorizontalLines(dc, area));

			Assert::AreEqual((size_t)1, dc.Curves().size());
			const auto& curve = dc.Curves().front();
			Assert::AreEqual(area.left, curve[0].x); Assert::AreEqual(area.bottom, curve[0].y);
			Assert::AreEqual(area.right, curve[1].x); Assert::AreEqual(area.top, curve[1].y);

			// one major tic is one space
			graph.SetXAxisNumberOfMajorTics(1);
			graph.SetYAxisNumberOfMajorTics(1);
			area = GetPlotArea(graph);
			DrawingRecorder dc2;
			graph.Draw(dc2);
			Assert::AreEqual((size_t)2, VerticalLines(dc2, area).size());
			Assert::AreEqual((size_t)2, HorizontalLines(dc2, area).size());
		}

		TEST_METHOD(LogarithmicGrid)
		{
			// grid lines are at the powers of 10, wherever the range starts
			for (auto start : { 0.01, 0.1, 1.0, 10.0, 1000.0 })
			{
				GraphXY graph(&m_Format, &m_Format);
				graph.SetOutputRect(m_Rect);
				graph.SetXAxisScale(AxisXY::AxisScale::Logarithmic);
				graph.SetYAxisScale(AxisXY::AxisScale::Logarithmic);
				auto series = graph.CreateDataSeries();
				graph.AddPoints(series, { Point(start,start),Point(1000 * start,100 * start) }); // 3 and 2 powers of 10

				auto area = GetPlotArea(graph);
				Float64 w = area.right - area.left, h = area.bottom - area.top;
				DrawingRecorder dc;
				graph.Draw(dc);
				AssertPositions({ area.left + 0.0, area.left + w / 3, area.left + 2 * w / 3, area.left + w }, VerticalLines(dc, area));
				AssertPositions({ area.top + 0.0, area.top + h / 2, area.top + h }, HorizontalLines(dc, area));
			}
		}

		TEST_METHOD(LogarithmicAxis_ValuesThatCannotBePlotted)
		{
			// zero and negative values don't have a logarithm. they leave a gap in the curve.
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.SetXAxisScale(AxisXY::AxisScale::Logarithmic);
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(0,1),Point(1,1),Point(10,2),Point(-1,3),Point(10,3),Point(100,4),Point(100,5) });

			auto world = GetWorld(graph);
			Assert::AreEqual(0.0, world.Left(), 1.0e-6);
			Assert::AreEqual(2.0, world.Right(), 1.0e-6);

			DrawingRecorder dc;
			graph.Draw(dc);
			Assert::AreEqual((size_t)2, dc.Curves().size());
			Assert::AreEqual((size_t)2, dc.Curves()[0].size());
			Assert::AreEqual((size_t)3, dc.Curves()[1].size());

			// none of the points can be plotted
			graph.SetPoints(series, { Point(0,1),Point(-5,2) });
			Assert::AreEqual(-1.0, GetWorld(graph).Left(), 1.0e-6);
			DrawingRecorder dc2;
			graph.Draw(dc2);
			Assert::AreEqual((size_t)0, dc2.Curves().size());

			// the user's range has to be greater than zero
			graph.SetXAxisForcedRange(0, 10, 1);
			DrawingRecorder dc3;
			ExpectThrow<XProgrammingError>([&] {graph.Draw(dc3); });
		}

		TEST_METHOD(ValuesThatAreNotFinite)
		{
			// they leave a gap in the curve and don't have an effect on the range
			const Float64 infinity = std::numeric_limits<Float64>::infinity();
			for (auto value : { infinity, -infinity, std::numeric_limits<Float64>::quiet_NaN() })
			{
				GraphXY graph(&m_Format, &m_Format);
				graph.SetOutputRect(m_Rect);
				auto series = graph.CreateDataSeries();
				graph.AddPoints(series, { Point(0,0),Point(1,10),Point(2,value),Point(value,5),Point(3,5),Point(4,10),Point(5,0) });
				AssertRect(0, 0, 5, 10, GetWorld(graph));

				DrawingRecorder dc;
				graph.Draw(dc);
				Assert::AreEqual((size_t)2, dc.Curves().size());
				Assert::AreEqual((size_t)2, dc.Curves()[0].size());
				Assert::AreEqual((size_t)3, dc.Curves()[1].size());
			}
		}

		TEST_METHOD(RangeTooBigForANumber)
		{
			// the range overflows. the graph is drawn without horizontal grid lines
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(0,-1.7e308),Point(1,1.7e308) });
			DrawingRecorder dc;
			graph.Draw(dc);
			Assert::IsTrue(dc.Lines().size() < 1000);
		}

		TEST_METHOD(IntegralAxes)
		{
			// values are replaced by the point's number
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.SetXAxisScale(AxisXY::AxisScale::Integral);
			graph.SetYAxisScale(AxisXY::AxisScale::Integral);
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(50,-7),Point(20,3),Point(90,12),Point(10,5) });
			AssertRect(1, 1, 4, 4, GetWorld(graph));

			auto area = GetPlotArea(graph);
			Float64 w = area.right - area.left, h = area.bottom - area.top;
			DrawingRecorder dc;
			graph.Draw(dc);
			AssertPositions({ area.left + 0.0, area.left + w / 3, area.left + 2 * w / 3, area.left + w }, VerticalLines(dc, area));
			AssertPositions({ area.top + 0.0, area.top + h / 3, area.top + 2 * h / 3, area.top + h }, HorizontalLines(dc, area));
			const auto& curve = dc.Curves().front();
			Assert::AreEqual(area.left, curve[0].x); Assert::AreEqual(area.bottom, curve[0].y);
			Assert::AreEqual(area.right, curve[3].x); Assert::AreEqual(area.top, curve[3].y);

			// one point still has a range
			graph.SetPoints(series, { Point(50,-7) });
			AssertRect(1, 1, 2, 2, GetWorld(graph));
		}

		TEST_METHOD(ControlLine)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.DrawGrid(false);
			graph.SetGridPenStyle(PS_DOT, 1, RGB(1, 1, 1));
			graph.SetHorizontalControlLinePenStyle(PS_DASH, 1, RGB(2, 2, 2));
			auto series = graph.CreateDataSeries();
			graph.AddPoints(series, { Point(0,-10),Point(10,10) });

			LONG x, y;
			{
				DrawingRecorder dc;
				graph.GetClientAreaPointMapper(dc).WPtoDP(0, 0, &x, &y);
			}
			auto area = GetPlotArea(graph);
			DrawingRecorder dc;
			graph.Draw(dc);
			auto lines = HorizontalLines(dc, area);
			Assert::AreEqual((size_t)2, lines.size()); // the X axis and the control line
			Assert::IsTrue(lines.count(y) == 1); // at Y=0

			// zero isn't in the range
			graph.PinYAxisAtZero(false);
			graph.SetPoints(series, { Point(0,100),Point(10,110) });
			area = GetPlotArea(graph);
			DrawingRecorder dc2;
			graph.Draw(dc2);
			Assert::AreEqual((size_t)1, HorizontalLines(dc2, area).size()); // only the X axis
		}

		TEST_METHOD(TitlesAndLegend)
		{
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.SetTitle(_T("My Title"));
			graph.SetSubtitle(_T("My Subtitle"));
			graph.SetXAxisTitle(_T("X Title"));
			graph.SetYAxisTitle(_T("Y Title"));
			for (int i = 0; i < 12; i++)
			{
				CString label;
				label.Format(_T("A long name for data series %d"), i);
				graph.AddPoints(graph.CreateDataSeries(label, PS_SOLID, 1, RGB(0, 0, 0)), { Point(0,0),Point(1,i) });
			}
			graph.CreateDataSeries(_T("No points"), PS_SOLID, 1, RGB(0, 0, 0));
			graph.AddPoints(graph.CreateDataSeries(), { Point(0,0),Point(1,1) }); // no label

			DrawingRecorder dc;
			graph.Draw(dc);
			Assert::AreEqual(400L, dc.GetText(L"My Title").location.x); // centered
			Assert::AreEqual((UINT)(TA_CENTER | TA_BASELINE), dc.GetText(L"My Title").align);
			Assert::IsTrue(dc.GetText(L"My Title").location.y < dc.GetText(L"My Subtitle").location.y);
			dc.GetText(L"X Title");
			dc.GetText(L"Y Title");

			// every label is drawn in a cell, on more than one row
			std::set<LONG> rows;
			for (int i = 0; i < 12; i++)
			{
				const auto& text = dc.GetText(L"A long name for data series " + std::to_wstring(i));
				rows.insert(text.location.y);
			}
			Assert::IsTrue(1 < rows.size());
			Assert::AreEqual((size_t)12, dc.RectangleCount());
			Assert::IsNull(dc.FindText(L"No points"));

			graph.SetLegendBorderStyle(GraphXY::Style::Boundary);
			DrawingRecorder dc2;
			graph.Draw(dc2);
			Assert::AreEqual((size_t)1, dc2.RectangleCount());

			graph.SetLegendBorderStyle(GraphXY::Style::None);
			DrawingRecorder dc3;
			graph.Draw(dc3);
			Assert::AreEqual((size_t)0, dc3.RectangleCount());

			graph.DrawLegend(false);
			DrawingRecorder dc4;
			graph.Draw(dc4);
			Assert::IsNull(dc4.FindText(L"A long name for data series 0"));
		}

		TEST_METHOD(OutputRectLocation)
		{
			// moving the output rectangle moves the graph. it doesn't change the graph's size
			GraphXY graph(&m_Format, &m_Format);
			graph.AddPoints(graph.CreateDataSeries(_T("Data"), PS_SOLID, 1, RGB(0, 0, 0)), { Point(0,0),Point(1,1) });
			graph.SetOutputRect(m_Rect);
			auto a = GetPlotArea(graph);
			graph.SetOutputRect({ 100, 1000, 900, 1600 });
			auto b = GetPlotArea(graph);
			Assert::AreEqual(a.left + 100, b.left);
			Assert::AreEqual(a.right + 100, b.right);
			Assert::AreEqual(a.top + 1000, b.top);
			Assert::AreEqual(a.bottom + 1000, b.bottom);
		}

		TEST_METHOD(FirstDrawing)
		{
			// the layout is the same every time the graph is drawn
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.SetYAxisTitle(_T("Y Title"));
			graph.AddPoints(graph.CreateDataSeries(), { Point(0,0),Point(1,100000) });
			auto first = GetPlotArea(graph);
			auto second = GetPlotArea(graph);
			Assert::AreEqual(second.left, first.left);
			Assert::AreEqual(second.bottom, first.bottom);
		}

		TEST_METHOD(SmallOutputRect)
		{
			// there isn't room for the axes so only the curve is drawn
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect({ 0, 0, 40, 40 });
			graph.SetXAxisTitle(_T("X Title"));
			graph.AddPoints(graph.CreateDataSeries(), { Point(0,0),Point(1,1) });
			DrawingRecorder dc;
			graph.Draw(dc);
			Assert::IsNull(dc.FindText(L"X Title"));
			Assert::AreEqual((size_t)0, dc.Lines().size());
			Assert::AreEqual((size_t)1, dc.Curves().size());
		}

		TEST_METHOD(ManyPoints)
		{
			// more points than a 16 bit integer can count
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			GraphXY::DataSeries points;
			for (int i = 0; i < 40000; i++) points.emplace_back(i, i % 100);
			graph.AddPoints(graph.CreateDataSeries(), points);
			DrawingRecorder dc;
			graph.Draw(dc);
			size_t nPoints = 0;
			for (const auto& curve : dc.Curves()) nPoints += curve.size();
			Assert::IsTrue(points.size() <= nPoints); // Windows can record the curve in more than one part
		}

		TEST_METHOD(Draw_ReleasesResources)
		{
			// a process can only have 10,000 GDI objects
			GraphXY graph(&m_Format, &m_Format);
			graph.SetOutputRect(m_Rect);
			graph.AddPoints(graph.CreateDataSeries(_T("Data"), PS_SOLID, 1, RGB(0, 0, 0)), { Point(0,0),Point(1,1) });
			auto draw = [&graph]() {DrawingRecorder dc; graph.Draw(dc); };
			draw();
			auto before = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
			for (int i = 0; i < 50; i++) draw();
			auto after = ::GetGuiResources(::GetCurrentProcess(), GR_GDIOBJECTS);
			Assert::IsTrue(after < before + 10);
		}
	};
}
