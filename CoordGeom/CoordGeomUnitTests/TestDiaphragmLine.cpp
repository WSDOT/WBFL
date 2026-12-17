#include "pch.h"
#include "CppUnitTest.h"
#include "TestHelpers.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;
using namespace WBFL::Geometry;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestDiaphragmLine)
	{
	public:
		
		TEST_METHOD(Test)
		{
			std::vector<std::tuple<IDType, Float64, std::_tstring, ConnectionGeometry, ConnectionGeometry>> piers;
			ConnectionGeometry connection_geometry{ 2.5,MeasurementType::NormalToItem,1.0,MeasurementType::NormalToItem,MeasurementLocation::CenterlineBearing };
			piers.emplace_back(100, 100.0, _T("N"), ConnectionGeometry(), connection_geometry);
			piers.emplace_back(200, 200.0, _T("N"), connection_geometry, ConnectionGeometry());
			auto bridge = CreateBridgeGeometry(0.0, 0.0, 0.0, 0.0, piers, true);

			SingleDiaphragmLineFactory factory;
			factory.SetAlignmentID(999);
			factory.SetDiaphragmLineID(100);
			factory.SetGirderLineID(SideType::Left, 500);
			factory.SetGirderLineID(SideType::Right, 501);
			factory.SetOrientation(_T("N 45 W"));
			factory.SetStation(150.0);
			factory.IsStaggered(false);

			auto vDiaphragmLines = factory.Create(bridge);
			const auto& diaphragm_line = vDiaphragmLines.front();

			Assert::AreEqual((IDType)100, diaphragm_line->GetID());
			Assert::AreEqual(7.0710678118654755, diaphragm_line->Length(500));
			Assert::IsTrue(Point2d(140.0, 10.0) == diaphragm_line->GetPoint(500, EndType::Start));
			Assert::IsTrue(Point2d(145.0, 5.0) == diaphragm_line->GetPoint(500, EndType::End));
		}

      std::shared_ptr<BridgeFramingGeometry> CreateBridge(const std::_tstring& start = _T("N"), const std::_tstring& end = _T("N"))
      {
         // piers at stations 100 and 200 on an alignment along the X-axis. Layout lines 100-104 are at offsets -10, -5, 0, 5, 10
         ConnectionGeometry connection(2.5, MeasurementType::NormalToItem, 1.0, MeasurementType::NormalToItem, MeasurementLocation::CenterlineBearing);
         std::vector<std::tuple<IDType, Float64, std::_tstring, ConnectionGeometry, ConnectionGeometry>> piers;
         piers.emplace_back(100, 100.0, start, ConnectionGeometry(), connection);
         piers.emplace_back(200, 200.0, end, connection, ConnectionGeometry());
         return CreateBridgeGeometry(0, 0, 0, 0, piers, true);
      }

      TEST_METHOD(Copy)
      {
         auto bridge = CreateBridge();
         auto line = DiaphragmLine::Create(bridge, 7, 500, 504, false, Line2d(Point2d(150, 0), Point2d(150, 10)));
         Assert::AreEqual((IDType)7, DiaphragmLine::Create(*line)->GetID());
      }
	};
}
