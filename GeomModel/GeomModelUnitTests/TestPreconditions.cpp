#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;
using WBFL::System::XProgrammingError;

// An index outside its range is a caller's bug: the shapes throw XProgrammingError (kind IndexOutOfRange),
// not XGeometry. Every shape that takes an index has a test here.
namespace GeomModelUnitTests
{
   template <class F>
   static void ExpectBadIndex(F&& f)
   {
      auto e = WBFL::System::ExpectThrow<XProgrammingError>(std::forward<F>(f));
      Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   // Each FlangedBeam knows how many flanges, webs and mating surfaces it has; the first index past the count fails
   static void CheckFlangedBeam(const char* name, const FlangedBeam& beam)
   {
      Logger::WriteMessage(name);
      ExpectBadIndex([&] { beam.GetTopFlangeLocation(beam.GetTopFlangeCount()); });
      ExpectBadIndex([&] { beam.GetTopFlangeWidth(beam.GetTopFlangeCount()); });
      ExpectBadIndex([&] { beam.GetBottomFlangeLocation(beam.GetBottomFlangeCount()); });
      ExpectBadIndex([&] { beam.GetBottomFlangeWidth(beam.GetBottomFlangeCount()); });
      ExpectBadIndex([&] { beam.GetWebPlane(beam.GetWebCount()); });
      ExpectBadIndex([&] { beam.GetMatingSurfaceWidth(beam.GetMatingSurfaceCount()); });
      ExpectBadIndex([&] { beam.GetMatingSurfaceLocation(beam.GetMatingSurfaceCount()); });

      // the last valid index of each doesn't fail
      if (0 < beam.GetTopFlangeCount())
      {
         beam.GetTopFlangeLocation(beam.GetTopFlangeCount() - 1);
         beam.GetTopFlangeWidth(beam.GetTopFlangeCount() - 1);
      }
      if (0 < beam.GetBottomFlangeCount())
      {
         beam.GetBottomFlangeLocation(beam.GetBottomFlangeCount() - 1);
         beam.GetBottomFlangeWidth(beam.GetBottomFlangeCount() - 1);
      }
   }

   TEST_CLASS(TestPreconditions)
   {
   public:
      TEST_METHOD(FlangedBeams)
      {
         CheckFlangedBeam("BulbTee", BulbTee());
         CheckFlangedBeam("FIBeam", FIBeam());
         CheckFlangedBeam("NUBeam", NUBeam());
         CheckFlangedBeam("NUDeckedIBeam", NUDeckedIBeam());
         CheckFlangedBeam("PCIDeckedIBeam", PCIDeckedIBeam());
         CheckFlangedBeam("PrecastBeam", PrecastBeam());
         CheckFlangedBeam("UBeam", UBeam());
         CheckFlangedBeam("UBeam2", UBeam2());
      }

      TEST_METHOD(UBeamWebs)
      {
         UBeam u;
         ExpectBadIndex([&] { u.GetSlope(2); });
         ExpectBadIndex([&] { u.GetWebLocation(2); });
         u.GetSlope(1);
         u.GetWebLocation(1);

         UBeam2 u2;
         ExpectBadIndex([&] { u2.GetSlope(2); });
         ExpectBadIndex([&] { u2.GetWebLocation(2); });
         u2.GetSlope(1);
         u2.GetWebLocation(1);
      }

      TEST_METHOD(MultiWebs)
      {
         MultiWeb mw;
         mw.SetWebCount(3);
         ExpectBadIndex([&] { mw.GetWebLocation(3); });
         mw.GetWebLocation(2);

         MultiWeb2 mw2;
         mw2.SetWebCount(3);
         ExpectBadIndex([&] { mw2.GetWebLocation(3); });
         ExpectBadIndex([&] { mw2.GetAvgWebWidth(3); });
         mw2.GetWebLocation(2);
         mw2.GetAvgWebWidth(2);

         // a multi-web beam has at least 2 webs
         Assert::ExpectException<XProgrammingError>([&] { mw2.SetWebCount(1); });
         mw2.SetWebCount(2);
      }

      TEST_METHOD(VoidedShapes)
      {
         BoxBeam box;
         box.SetVoidCount(2);
         ExpectBadIndex([&] { box.GetVoidShape(2); });

         VoidedSlab slab;
         slab.SetVoidCount(2);
         ExpectBadIndex([&] { slab.GetVoidShape(2); });

         VoidedSlab2 slab2;
         slab2.SetVoidCount(2);
         ExpectBadIndex([&] { slab2.GetVoidShape(2); });

         DeckedSlabBeam decked;
         decked.SetVoidCount(1);
         ExpectBadIndex([&] { decked.GetVoidShape(1); });
      }

      TEST_METHOD(CompositeShapeIndices)
      {
         CompositeShape shape;
         ExpectBadIndex([&] { shape.GetShape(0); });
         ExpectBadIndex([&] { shape.RemoveShape(0); });

         shape.AddShape(WBFL::Geometry::Rectangle(), CompositeShape::ShapeType::Solid);
         const CompositeShape& cshape = shape;
         ExpectBadIndex([&] { shape.GetShape(1); });
         ExpectBadIndex([&] { cshape.GetShape(1); });
         ExpectBadIndex([&] { cshape.GetShapeType(1); });
         ExpectBadIndex([&] { shape.RemoveShape(1); });
         Assert::IsNotNull(shape.GetShape(0).get());
         shape.GetShapeType(0);
         shape.RemoveShape(0);
         Assert::AreEqual((IndexType)0, shape.GetShapeCount());
      }

      TEST_METHOD(SectionIndices)
      {
         Section section;
         ExpectBadIndex([&] { section.GetComponent(0); });
         ExpectBadIndex([&] { section.RemoveComponent(0); });

         section.AddComponent(WBFL::Geometry::Rectangle(), 1, 1, 0, 0, SectionComponent::ComponentType::Structural);

         // the index just past the end is out of range (it used to pass the check)
         const Section& csection = section;
         ExpectBadIndex([&] { section.GetComponent(1); });
         ExpectBadIndex([&] { csection.GetComponent(1); });
         ExpectBadIndex([&] { section.RemoveComponent(1); });
         section.GetComponent(0);
         section.RemoveComponent(0);
      }

      TEST_METHOD(PolygonIndices)
      {
         WBFL::Geometry::Polygon polygon;
         polygon.AddPoint(0, 0);
         polygon.AddPoint(10, 0);
         polygon.AddPoint(10, 10);

         ExpectBadIndex([&] { polygon.GetPoint(3); });
         ExpectBadIndex([&] { polygon.ReplacePoint(3, 1, 1); });
         ExpectBadIndex([&] { polygon.ReplacePoint(3, Point2d(1, 1)); });
         ExpectBadIndex([&] { polygon.RemovePoint(3); });
         polygon.GetPoint(2);

         // with symmetry the mirrored points count too
         WBFL::Geometry::Polygon sym;
         sym.SetSymmetry(WBFL::Geometry::Polygon::Symmetry::X);
         sym.AddPoint(10, 1);
         sym.AddPoint(0, 1);
         Assert::AreEqual((IndexType)4, sym.GetCount());
         sym.GetPoint(3);
         ExpectBadIndex([&] { sym.GetPoint(4); });
         ExpectBadIndex([&] { sym.RemovePoint(4); });
         ExpectBadIndex([&] { sym.ReplacePoint(2, 1, 1); }); // only the defined points can be replaced

         polygon.RemovePoint(2);
         Assert::AreEqual((IndexType)2, polygon.GetCount());
      }

      TEST_METHOD(Divide_NeedsAtLeastOneSpace)
      {
         WBFL::Geometry::Arc arc(Point2d(10, 0), Point2d(0, 0), Point2d(-10, 0));
         Assert::ExpectException<XProgrammingError>([&] { arc.Divide(0); });
         Assert::ExpectException<XProgrammingError>([&] { arc.Divide(INVALID_INDEX); });
         Assert::AreEqual((size_t)2, arc.Divide(1).size());

         LineSegment2d segment(Point2d(0, 0), Point2d(10, 0));
         Assert::ExpectException<XProgrammingError>([&] { segment.Divide(0); });
         Assert::ExpectException<XProgrammingError>([&] { segment.Divide(INVALID_INDEX); });
         Assert::AreEqual((size_t)2, segment.Divide(1).size());
      }

      TEST_METHOD(SetMagnitude_MustNotBeNegative)
      {
         Vector2d v2(3, 4);
         Assert::ExpectException<XProgrammingError>([&] { v2.SetMagnitude(-1); });
         v2.SetMagnitude(0);
         Vector3d v3(3, 4, 0);
         Assert::ExpectException<XProgrammingError>([&] { v3.SetMagnitude(-1); });
         v3.SetMagnitude(0);
      }

      TEST_METHOD(GeometricOperations_UnitVector)
      {
         // the line of action must be given as a unit vector
         Point3d point(1, 2, 3), origin(0, 0, 0);
         Vector3d notUnit(0, 0, 2);
         Assert::ExpectException<XProgrammingError>([&] { GeometricOperations::GlobalToLocal(origin, notUnit, 0.5, point); });
         Assert::ExpectException<XProgrammingError>([&] { GeometricOperations::LocalToGlobal(origin, notUnit, 0.5, point); });
         GeometricOperations::GlobalToLocal(origin, Vector3d(0, 0, 1), 0.5, point);
         GeometricOperations::LocalToGlobal(origin, Vector3d(0, 0, 1), 0.5, point);
      }

      TEST_METHOD(IsPointInTriangle_NeedsATriangle)
      {
         // three points on a line enclose no area
         auto e = WBFL::System::ExpectThrow<XGeometry>([&] { GeometricOperations::IsPointInTriangle(Point2d(1, 1), Point2d(0, 0), Point2d(1, 1), Point2d(2, 2)); });
         Assert::IsTrue(e.GetReasonCode() == XGeometry::Reason::InvalidShape);
         Assert::IsTrue(GeometricOperations::IsPointInTriangle(Point2d(1, 1), Point2d(0, 0), Point2d(4, 0), Point2d(0, 4)));
      }

      TEST_METHOD(AddPoint_MustBeFinite)
      {
         WBFL::Geometry::Polygon polygon;
         const Float64 inf = std::numeric_limits<Float64>::infinity();
         const Float64 nan = std::numeric_limits<Float64>::quiet_NaN();
         Assert::ExpectException<XProgrammingError>([&] { polygon.AddPoint(nan, 0); });
         Assert::ExpectException<XProgrammingError>([&] { polygon.AddPoint(0, inf); });
         Assert::AreEqual((IndexType)0, polygon.GetCount());
         polygon.AddPoint(1, 2);
         Assert::AreEqual((IndexType)1, polygon.GetCount());
      }

      TEST_METHOD(NormalizeAngle_MustBeFinite)
      {
         // an infinite angle can never be brought into range
         Assert::ExpectException<XProgrammingError>([&] { GeometricOperations::NormalizeAngle(-std::numeric_limits<Float64>::infinity()); });
         Assert::ExpectException<XProgrammingError>([&] { GeometricOperations::NormalizeAngle(std::numeric_limits<Float64>::quiet_NaN()); });
         Assert::AreEqual(PI_OVER_2, GeometricOperations::NormalizeAngle(PI_OVER_2 - TWO_PI), 1.0e-12);
      }

      TEST_METHOD(RotationVector_MustHaveADirection)
      {
         CoordinateXform3d xform;
         auto e = WBFL::System::ExpectThrow<XGeometry>([&] { xform.SetRotationVector(Vector3d(0, 0, 0)); });
         Assert::IsTrue(e.GetReasonCode() == XGeometry::Reason::ZeroMagnitude);
      }
   };
}
