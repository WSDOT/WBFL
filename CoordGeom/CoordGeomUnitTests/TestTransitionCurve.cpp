#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestTransitionCurve)
	{
	public:
      void Verify(Float64 L, const TransitionCurve* pCurve, std::array<std::pair<Float64, Float64>, 6>& values)
      {
         static Float64 tol = 0.0001;
         auto size = values.size();
         for (auto i = 0; i < size; i++)
         {
            Float64 s = i * L / (size - 1);
            auto p = pCurve->PointOnCurve(s);

            Assert::IsTrue(IsEqual(values[i].first,  p.X(),tol));
            Assert::IsTrue(IsEqual(values[i].second, p.Y(), tol));
         }
      }

		TEST_METHOD(Test)
		{
         // CCW (left) curves
         Float64 R1 = 0;
         Float64 R2 = 50;
         Float64 L = 100;

         auto curve = TransitionCurve::Create();
         curve->Init(WBFL::Geometry::Point2d(0, 0), 0.0, R1, R2, L, TransitionCurveType::Clothoid);

         std::array<std::pair<Float64, Float64>, 6> values1
         {
            std::make_pair(0.0, 0.0),
            std::make_pair(19.9968, 0.266636),
            std::make_pair(39.8977, 2.12944),
            std::make_pair(59.2271, 7.13362),
            std::make_pair(76.7848, 16.5738),
            std::make_pair(90.4524, 31.0268)
         };
         Verify(L, curve.get(), values1);

         R1 = 300;
         std::array<std::pair<Float64, Float64>, 6> values2
         {
            std::make_pair(0,0),
            std::make_pair(19.97187, 0.88820),
            std::make_pair(39.63382, 4.42091),
            std::make_pair(58.18139, 11.78118),
            std::make_pair(74.11022, 23.75110),
            std::make_pair(85.22522, 40.24331)
         };

         curve->Init(WBFL::Geometry::Point2d(0,0), 0.0, R1, R2, L, TransitionCurveType::Clothoid);
         Verify(L, curve.get(), values2);

         // CW (right) curves
         R1 = 0;
         R2 = -50;
         curve->Init(WBFL::Geometry::Point2d(0,0), 0.0, R1, R2, L, TransitionCurveType::Clothoid);

         std::array<std::pair<Float64, Float64>, 6> values3
         {
            std::make_pair(0, 0),
            std::make_pair(19.9968, -0.266636),
            std::make_pair(39.8977, -2.12944),
            std::make_pair(59.2271, -7.13362),
            std::make_pair(76.7848, -16.5738),
            std::make_pair(90.4524, -31.0268)
         };
         Verify(L, curve.get(), values3);

         R1 = -50;
         R2 = 0;
         curve->Init(WBFL::Geometry::Point2d(0, 0), 0.0, R1, R2, L, TransitionCurveType::Clothoid);

         std::array<std::pair<Float64, Float64>, 6> values4
         {
            std::make_pair(0, 0),
            std::make_pair(19.54647, -3.69195),
            std::make_pair(36.97658, -13.36569),
            std::make_pair(51.63114, -26.92699),
            std::make_pair(63.95115, -42.66656),
            std::make_pair(74.97983, -59.34922)
         };
         Verify(L, curve.get(), values4);
      }

      TEST_METHOD(Test2)
      {
         // This test is based on a clothoid spiral modeled in https://github.com/buildingSMART/IFC4.x-IF/blob/main/IFC-files/Linear-placement-sleepers/ACCA/ACCA_sleepers-linear-placement-cant-explicit.ifc
         // The reported CartesianPosition is listed at https://github.com/buildingSMART/IFC4.x-IF/tree/main/IFC-files/Linear-placement-sleepers/ACCA
         // The Sleeper_01 occurs at 25.0 m from the start of the clothoid.
         // The tangent direction is reported as RefDirection [9.99987996536315E-1, -4.89967175285863E-3, 0.] [x;y;z vectors]
         Float64 A = -273.861278752584;
         Float64 L = 150;
         Float64 R = A * A / L;
         auto curve = TransitionCurve::Create(WBFL::Geometry::Point2d(400, 0), 0.0, 0, -R, L, TransitionCurveType::Clothoid);

         {
            auto point = curve->PointOnCurve(25.0);
            Assert::AreEqual(424.999956597257, point.X(), 0.001);
            Assert::AreEqual(-3.47221791639346E-2, point.Y(), 0.001);
            auto direction = curve->GetBearing(25.0);
            WBFL::COGO::Direction expected(atan2(-4.89967175285863E-3, 9.99987996536315E-1));
            Assert::AreEqual(expected.GetValue(), direction.GetValue(), 0.001);
            Assert::AreEqual(9.99987996536315E-1, cos(direction.GetValue()), 0.001);
            Assert::AreEqual(-4.89967175285863E-3, sin(direction.GetValue()), 0.001);
         }

         {
            auto point = curve->PointOnCurve(26.0);
            Assert::AreEqual(425.999944499428, point.X(), 0.001);
            Assert::AreEqual(-3.96218504544269E-2, point.Y(), 0.001);
            auto direction = curve->GetBearing(26.0);
            WBFL::COGO::Direction expected(atan2(-4.89967175285863E-3, 9.99987996536315E-1));
            Assert::AreEqual(expected.GetValue(), direction.GetValue(), 0.001);
            Assert::AreEqual(9.99987996536315E-1, cos(direction.GetValue()), 0.001);
            Assert::AreEqual(-4.89967175285863E-3, sin(direction.GetValue()), 0.001);
         }
      }

      TEST_METHOD(BetweenTwoCurves)
      {
         // neither end has an infinite radius. Values are from numerical integration of the curvature
         using namespace WBFL::Geometry;
         auto curve = TransitionCurve::Create(Point2d(0, 0), 0.0, -50, -300, 100, TransitionCurveType::Clothoid);
         std::array<std::pair<Float64, Float64>, 6> values
         {
            std::make_pair(0, 0),
            std::make_pair(19.5343, -3.73458),
            std::make_pair(36.80349, -13.67348),
            std::make_pair(50.86411, -27.83275),
            std::make_pair(61.84369, -44.52171),
            std::make_pair(70.51365, -62.53548)
         };
         Verify(100, curve.get(), values);
         Assert::AreEqual(-50.0, curve->GetRadius(0), 1e-9);
         Assert::AreEqual(-300.0, curve->GetRadius(100), 1e-9);
         Assert::AreEqual(2 / (-1.0 / 50 - 1.0 / 300), curve->GetRadius(50), 1e-9); // curvature varies linearly
         Assert::IsTrue(curve->GetCurveDirection() == CurveDirection::Right);
         Float64 turn = 100 * (1.0 / 50 + 1.0 / 300) / 2; // average curvature times length
         Assert::AreEqual(2 * M_PI - turn, curve->GetEndDirection().GetValue(), 1e-9);
      }

      TEST_METHOD(Properties)
      {
         using namespace WBFL::Geometry;
         auto curve = TransitionCurve::Create(Point2d(0, 0), 0.0, 0, 50, 100, TransitionCurveType::Clothoid);
         Assert::IsTrue(curve->GetStart() == Point2d(0, 0));
         Assert::IsTrue(curve->GetStartDirection() == Direction(0.0));
         Assert::AreEqual(0.0, curve->GetStartRadius());
         Assert::AreEqual(50.0, curve->GetEndRadius());
         Assert::IsTrue(curve->GetTransitionType() == TransitionCurveType::Clothoid);
         Assert::IsTrue(curve->GetCurveDirection() == CurveDirection::Left);
         Assert::AreEqual(1.0, curve->GetAngle().GetValue(), 1e-9); // L/2R
         Assert::IsTrue(curve->GetEnd() == Point2d(90.45242, 31.02683));
         Assert::AreEqual(90.45242, curve->GetX(), 1e-4);
         Assert::AreEqual(31.02683, curve->GetY(), 1e-4);
         Assert::AreEqual(31.02683 / sin(1.0), curve->GetShortTangent(), 1e-4);
         Assert::AreEqual(90.45242 - 31.02683 / tan(1.0), curve->GetLongTangent(), 1e-4);
         Assert::IsTrue(curve->GetPI() == Point2d(90.45242 - 31.02683 / tan(1.0), 0));
         Assert::AreEqual((size_t)2, curve->GetKeyPoints().size());
         auto points = curve->Divide(4);
         Assert::AreEqual((size_t)5, points.size());
         Assert::IsTrue(points[1] == curve->PointOnCurve(25));

         // the same spiral in the other direction
         auto reverse = TransitionCurve::Create(curve->GetEnd(), Direction(1.0 + M_PI), -50, 0, 100, TransitionCurveType::Clothoid);
         Assert::IsTrue(reverse->GetEnd() == Point2d(0, 0));
         Assert::AreEqual(curve->GetX(), reverse->GetX(), 1e-6);
         Assert::AreEqual(curve->GetY(), reverse->GetY(), 1e-6);
         Assert::IsTrue(reverse->PointOnCurve(30) == curve->PointOnCurve(70));

         // moving takes everything along
         auto copy = TransitionCurve::Create(*curve);
         auto clone = curve->Clone();
         curve->Offset(10, 20);
         curve->Move(5, Direction(0.0));
         Assert::IsTrue(curve->GetStartPoint() == Point2d(15, 20));
         Assert::IsTrue(curve->PointOnCurve(50) == copy->PointOnCurve(50) + Size2d(15, 20));
         Assert::IsTrue(curve->GetPI() == copy->GetPI() + Size2d(15, 20));
         Assert::IsTrue(clone->GetStartPoint() == Point2d(0, 0));

         // locate a point
         auto normal = copy->GetNormal(50);
         Assert::AreEqual(5.0, copy->LocatePoint(50, OffsetType::Normal, 5, normal).Distance(copy->PointOnCurve(50)), 1e-9);

         ExpectThrow<XProgrammingError>([] {TransitionCurve::Create(Point2d(0, 0), 0.0, 50, 50, 100, TransitionCurveType::Clothoid); });
         ExpectThrow<XProgrammingError>([] {TransitionCurve::Create(Point2d(0, 0), 0.0, -50, 100, 100, TransitionCurveType::Clothoid); });
         ExpectThrow<XProgrammingError>([] {TransitionCurve::Create(Point2d(0, 0), 0.0, 0, 100, 0, TransitionCurveType::Clothoid); });
      }

      TEST_METHOD(ProjectAndIntersect)
      {
         using namespace WBFL::Geometry;
         struct { Float64 R1, R2; } radii[]{ {0,50},{50,0},{0,-50},{-50,0},{300,50},{50,300},{-300,-50},{-50,-300} };
         for (auto [R1, R2] : radii)
         {
            auto curve = TransitionCurve::Create(Point2d(10, 20), 0.5, R1, R2, 100, TransitionCurveType::Clothoid);

            // points on the curve and both tangents
            for (Float64 s : { -30.0, 0.0, 25.0, 60.0, 100.0, 130.0 })
            {
               auto expected = curve->PointOnCurve(s);
               auto [point, distance, bOnProjection] = curve->ProjectPoint(expected);
               Assert::IsTrue(point == expected);
               Assert::AreEqual(s, distance, 1e-4);
               Assert::AreEqual(s < 0 || 100 < s, bOnProjection);
               Assert::AreEqual(s, curve->DistanceFromStart(expected), 1e-4);

               // a point that is offset from the curve
               auto offset = curve->LocatePoint(s, OffsetType::Normal, 2.0, curve->GetNormal(s));
               Assert::AreEqual(s, curve->DistanceFromStart(offset), 1e-4);

               // a line across the curve there
               auto points = curve->Intersect(Line2d(expected, Vector2d(1.0, curve->GetNormal(s))), true, true);
               Assert::IsTrue(std::any_of(points.begin(), points.end(), [&](const auto& p) {return p.Distance(expected) < 1e-4; }));
            }

            // the chord crosses twice, in order along the curve
            auto p1 = curve->PointOnCurve(20);
            auto p2 = curve->PointOnCurve(80);
            for (const auto& line : { Line2d(p1,p2), Line2d(p2,p1) })
            {
               auto points = curve->Intersect(line, true, true);
               Assert::AreEqual((size_t)2, points.size());
               Assert::IsTrue(points[0].Distance(p1) < 1e-4);
               Assert::IsTrue(points[1].Distance(p2) < 1e-4);
            }

            // tangents, only if they're wanted
            Line2d back(curve->PointOnCurve(-10), Vector2d(1.0, Direction(0.5 + M_PI / 2)));
            Assert::AreEqual((size_t)0, curve->Intersect(back, false, false).size());
            Assert::IsTrue(curve->Intersect(back, true, false).front() == curve->PointOnCurve(-10));

            // a tangent line touches the curve once
            Line2d tangent(curve->PointOnCurve(50), Vector2d(1.0, curve->GetBearing(50)));
            auto points = curve->Intersect(tangent, false, false);
            Assert::AreEqual((size_t)1, points.size());
            Assert::IsTrue(points.front().Distance(curve->PointOnCurve(50)) < 0.1);
         }
      }

      TEST_METHOD(SubpathAndOffsetPath)
      {
         using namespace WBFL::Geometry;
         auto curve = TransitionCurve::Create(Point2d(0, 0), 0.0, 0, 50, 100, TransitionCurveType::Clothoid);
         Assert::IsTrue(curve->CreateSubpath(-10, 0).empty());
         Assert::IsTrue(curve->CreateSubpath(100, 120).empty());
         Assert::AreEqual(100.0, curve->CreateSubpath(0, 100).front()->GetLength(), 1e-9);
         auto part = curve->CreateSubpath(-10, 60).front();
         Assert::IsTrue(part->GetStartPoint() == Point2d(0, 0));
         Assert::IsTrue(part->GetEndPoint() == curve->PointOnCurve(60));
         Assert::AreEqual(60.0, part->GetLength(), 0.01);

         // one spline for a gentle curve, two if it turns more than 90 degrees
         auto sharp = TransitionCurve::Create(Point2d(0, 0), 0.0, 0, -30, 100, TransitionCurveType::Clothoid);
         struct { std::shared_ptr<TransitionCurve> curve; size_t count; } cases[]{ {curve,1},{sharp,2} };
         for (const auto& [c, count] : cases)
         {
            for (auto offset : { -5.0, 5.0 })
            {
               auto offset_path = c->CreateOffsetPath(offset);
               Assert::AreEqual(count, offset_path.size());
               Assert::IsTrue(offset_path.front()->GetStartPoint() == Point2d(0, -offset));
               for (const auto& element : offset_path)
               {
                  for (int i = 0; i <= 10; i++)
                  {
                     auto point = element->PointOnCurve(i * element->GetLength() / 10);
                     Assert::AreEqual(5.0, point.Distance(std::get<0>(c->ProjectPoint(point))), 0.02);
                  }
               }
            }
         }
         Assert::IsTrue(sharp->CreateOffsetPath(500).empty()); // the offset is beyond the center of the curve
      }

      TEST_METHOD(OffsetLongSpiral)
      {
         // a long spiral that turns 1.16 radians (from regression model ReverseSpirals_East). 10 points
         // put the offset path up to 57 mm out of place
         using namespace WBFL::Geometry;
         for (auto R : { 287.57755, -287.57755 })
         {
            auto curve = TransitionCurve::Create(Point2d(0, 0), 0.0, 0, R, 666.77113, TransitionCurveType::Clothoid);
            for (auto offset : { -1.8288, 1.8288 })
            {
               auto offset_path = curve->CreateOffsetPath(offset);
               Assert::AreEqual((size_t)1, offset_path.size());
               for (int i = 0; i <= 200; i++)
               {
                  auto point = offset_path.front()->PointOnCurve(i * offset_path.front()->GetLength() / 200);
                  Assert::AreEqual(fabs(offset), point.Distance(std::get<0>(curve->ProjectPoint(point))), 0.0005);
               }
            }
         }

         // the number of points depends on the angle, not on the length
         auto gentle = TransitionCurve::Create(Point2d(0, 0), 0.0, 0, 3000, 666.77113, TransitionCurveType::Clothoid);
         auto spline = std::dynamic_pointer_cast<CubicSpline>(gentle->CreateOffsetPath(1.8288).front());
         Assert::AreEqual((IndexType)10, spline->GetPointCount());
      }
   };
}
