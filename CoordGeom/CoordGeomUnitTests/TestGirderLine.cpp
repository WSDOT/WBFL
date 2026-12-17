#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>
#include "TestHelpers.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;
using namespace WBFL::Geometry;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestGirderLine)
	{
	public:
		
		TEST_METHOD(Test)
		{
			std::vector<std::tuple<IDType, Float64, std::_tstring, ConnectionGeometry, ConnectionGeometry>> piers;
			ConnectionGeometry connection_geometry{ 2.5,MeasurementType::NormalToItem,1.0,MeasurementType::NormalToItem,MeasurementLocation::CenterlineBearing };
			piers.emplace_back(100, 100.0, _T("N"), ConnectionGeometry(), connection_geometry);
			piers.emplace_back(200, 200.0, _T("N"), connection_geometry, ConnectionGeometry());
			auto bridge = CreateBridgeGeometry(piers, true);

			auto girder_line = bridge->GetGirderLine(0);
			Assert::AreEqual((IDType)500, girder_line->GetID());
			Assert::AreEqual((IDType)100, girder_line->GetLayoutLineID());
			Assert::IsNotNull(girder_line->GetPierLine(EndType::Start).get());
			Assert::IsNotNull(girder_line->GetPierLine(EndType::End).get());
			Assert::AreEqual(97.0, girder_line->GetGirderLength(), 0.00001);
			Assert::AreEqual(95.0, girder_line->GetSpanLength(), 0.00001);
			Assert::AreEqual(100.0, girder_line->GetLayoutLength(), 0.00001);
			Assert::IsTrue(Point2d(73.639610306789294, 87.781745930520245) == girder_line->GetPierPoint(EndType::Start));
			Assert::IsTrue(Point2d(144.35028842544403, 158.49242404917499) == girder_line->GetPierPoint(EndType::End));
			Assert::IsTrue(Point2d(75.407377259755663, 89.549512883486614) == girder_line->GetBearingPoint(EndType::Start));
			Assert::IsTrue(Point2d(142.58252147247765, 156.72465709620863) == girder_line->GetBearingPoint(EndType::End));
			Assert::IsTrue(Point2d(74.700270478569109, 88.842406102300060) == girder_line->GetEndPoint(EndType::Start));
			Assert::IsTrue(Point2d(143.28962825366420, 157.43176387739518) == girder_line->GetEndPoint(EndType::End));
			Assert::IsNotNull(girder_line->GetPath().get());
			Assert::IsTrue(Direction(M_PI / 4) == girder_line->GetDirection());
			Assert::AreEqual(2.5, girder_line->GetBearingOffset(EndType::Start), 0.00001);
			Assert::AreEqual(2.5, girder_line->GetBearingOffset(EndType::End), 0.00001);
			Assert::AreEqual(1.0, girder_line->GetEndDistance(EndType::Start), 0.00001);
			Assert::AreEqual(1.0, girder_line->GetEndDistance(EndType::End), 0.00001);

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

      std::shared_ptr<GirderLine> CreateGirder(std::shared_ptr<BridgeFramingGeometry> bridge, GirderLineType type, MeasurementType measure, MeasurementLocation location, IDType layoutLineID = 104)
      {
         return GirderLine::Create(bridge, 1, layoutLineID, type, 100, measure, location, 200, measure, location);
      }

      TEST_METHOD(SpacingMeasurement)
      {
         // Piers are skewed 45 degrees so the layout line at offset 10 crosses them at x = 110 and 210
         auto bridge = CreateBridge(_T("N 45 W"), _T("N 45 W"));
         auto normal_bearing = 2.5 * sqrt(2.0); // distance along the girder to a bearing that is offset normal to the pier
         auto normal_end = sqrt(2.0);
         for (auto type : { GirderLineType::Chord, GirderLineType::Path })
         {
            for (auto measure : { MeasurementType::AlongItem, MeasurementType::NormalToItem })
            {
               for (auto location : { MeasurementLocation::PierLine, MeasurementLocation::CenterlineBearing })
               {
                  // the layout line is straight, so the girder is in the same place however the spacing is measured
                  auto girder = CreateGirder(bridge, type, measure, location);
                  Assert::IsTrue(girder->GetPierPoint(EndType::Start) == Point2d(110, -10));
                  Assert::IsTrue(girder->GetPierPoint(EndType::End) == Point2d(210, -10));
                  Assert::AreEqual(100.0, girder->GetLayoutLength(), 1e-6);
                  Assert::AreEqual(100 - 2 * normal_bearing, girder->GetSpanLength(), 1e-6);
                  Assert::AreEqual(100 - 2 * normal_bearing + 2 * normal_end, girder->GetGirderLength(), 1e-6);
                  Assert::IsTrue(girder->GetBearingPoint(EndType::Start) == Point2d(110 + normal_bearing, -10));
                  Assert::IsTrue(girder->GetEndPoint(EndType::End) == Point2d(210 - normal_bearing + normal_end, -10));
                  Assert::AreEqual(normal_bearing, girder->GetBearingOffset(EndType::End), 1e-6);
                  Assert::AreEqual(normal_end, girder->GetEndDistance(EndType::Start), 1e-6);

                  auto [pier1, end1, bearing1, bearing2, end2, pier2] = girder->GetEndPoints();
                  Assert::IsTrue(pier1 == girder->GetPierPoint(EndType::Start));
                  Assert::IsTrue(end1 == girder->GetEndPoint(EndType::Start));
                  Assert::IsTrue(bearing1 == girder->GetBearingPoint(EndType::Start));
                  Assert::IsTrue(bearing2 == girder->GetBearingPoint(EndType::End));
                  Assert::IsTrue(end2 == girder->GetEndPoint(EndType::End));
                  Assert::IsTrue(pier2 == girder->GetPierPoint(EndType::End));
                  Assert::AreEqual((IDType)1, GirderLine::Create(*girder)->GetID());
               }
            }
         }
      }

      TEST_METHOD(CurvedGirder)
      {
         // The layout line is a circular arc, from (100,0) turning left to (200,100)
         auto bridge = CreateBridge();
         auto factory = std::make_shared<SimpleLayoutLineFactory>();
         auto path = Path::Create();
         path->AddPathElement(CircularCurve::Create(Point2d(0, 0), Point2d(400, 0), Point2d(400, 400), 400)); // PC at (0,0), center (0,400)
         factory->AddPath(1, path);
         bridge->AddLayoutLineFactory(factory);

         auto girder = CreateGirder(bridge, GirderLineType::Path, MeasurementType::AlongItem, MeasurementLocation::PierLine, 1);
         Assert::IsTrue(girder->GetPierPoint(EndType::Start) == Point2d(100, 400 - sqrt(400. * 400 - 100. * 100)));
         Assert::IsTrue(girder->GetPierPoint(EndType::End) == Point2d(200, 400 - sqrt(400. * 400 - 200. * 200)));
         auto a1 = asin(0.25), a2 = asin(0.5); // tangent directions at the piers
         Assert::AreEqual(400 * (a2 - a1), girder->GetLayoutLength(), 1e-6);
         auto b1 = 2.5 / cos(a1), b2 = 2.5 / cos(a2);
         Assert::AreEqual(b1, girder->GetBearingOffset(EndType::Start), 1e-6);
         Assert::AreEqual(b2, girder->GetBearingOffset(EndType::End), 1e-6);
         Assert::AreEqual(400 * (a2 - a1) - b1 - b2, girder->GetSpanLength(), 1e-6);
         Assert::AreEqual(400 * (a2 - a1) - b1 - b2 + 1 / cos(a1) + 1 / cos(a2), girder->GetGirderLength(), 1e-6);
         for (auto end : { EndType::Start, EndType::End }) // the bearings and ends are on the curve
         {
            Assert::AreEqual(400.0, girder->GetBearingPoint(end).Distance(Point2d(0, 400)), 1e-6);
            Assert::AreEqual(400.0, girder->GetEndPoint(end).Distance(Point2d(0, 400)), 1e-6);
         }
      }

      TEST_METHOD(InvalidGirders)
      {
         auto bridge = CreateBridge();
         ExpectThrow<XProgrammingError>([&] {CreateGirder(bridge, GirderLineType::Chord, MeasurementType::AlongItem, MeasurementLocation::PierLine, 9999); });
         ExpectThrow<XProgrammingError>([&] {GirderLine::Create(bridge, 1, 100, GirderLineType::Chord, 100, MeasurementType::AlongItem, MeasurementLocation::PierLine, 9999, MeasurementType::AlongItem, MeasurementLocation::PierLine); });

         // this layout line is parallel to the piers, so it never crosses them
         auto factory = std::make_shared<SimpleLayoutLineFactory>();
         auto path = Path::Create();
         path->AddPathElement(PathSegment::Create(0, -100, 0, 100));
         factory->AddPath(1, path);
         bridge->AddLayoutLineFactory(factory);
         for (auto type : { GirderLineType::Chord, GirderLineType::Path })
         {
            Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {CreateGirder(bridge, type, MeasurementType::AlongItem, MeasurementLocation::PierLine, 1); }).GetReasonCode() == XCoordGeom::Reason::NoIntersection);
         }

         // girder spacing can't be at a bearing that is itself located along the girder
         ConnectionGeometry connection(2.5, MeasurementType::AlongItem, 1.0, MeasurementType::AlongItem, MeasurementLocation::PierLine);
         std::vector<std::tuple<IDType, Float64, std::_tstring, ConnectionGeometry, ConnectionGeometry>> piers;
         piers.emplace_back(100, 100.0, _T("N"), ConnectionGeometry(), connection);
         piers.emplace_back(200, 200.0, _T("N"), connection, ConnectionGeometry());
         bridge = CreateBridgeGeometry(0, 0, 0, 0, piers, true);
         for (auto measure : { MeasurementType::AlongItem, MeasurementType::NormalToItem })
         {
            Assert::IsTrue(ExpectThrow<XCoordGeom>([&] {CreateGirder(bridge, GirderLineType::Chord, measure, MeasurementLocation::CenterlineBearing); }).GetReasonCode() == XCoordGeom::Reason::InvalidArgument);
         }
         auto girder = CreateGirder(bridge, GirderLineType::Chord, MeasurementType::AlongItem, MeasurementLocation::PierLine);
         Assert::AreEqual(98.0, girder->GetGirderLength(), 1e-6); // end distance is measured from the pier
      }
	};
}
